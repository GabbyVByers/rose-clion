
/*
 *   Source [font.c]
 */

#include "font.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdckdint.h>

static constexpr int      FONT_MAX_COMPOSITE_DEPTH  = 8;
static constexpr size_t   FONT_MAX_COMPONENTS       = 4096;
static constexpr size_t   FONT_MAX_OUTLINE_POINTS   = 1 << 20;
static constexpr size_t   FONT_MAX_OUTLINE_CONTOURS = 1 << 16;
static constexpr uint32_t FONT_MAX_BITMAP_SIZE      = 16384;
static constexpr float    FONT_MAX_BITMAP_OFFSET    = 1.0e9f;

static constexpr uint32_t FONT_TAG_TRUETYPE   = 0x00010000;
static constexpr uint32_t FONT_TAG_TRUE       = 0x74727565;
static constexpr uint32_t FONT_TAG_OTTO       = 0x4F54544F;
static constexpr uint32_t FONT_TAG_COLLECTION = 0x74746366;
static constexpr uint32_t FONT_HEAD_MAGIC     = 0x5F0F3CF5;

static constexpr uint8_t FONT_POINT_ON_CURVE = 0x01;
static constexpr uint8_t FONT_POINT_X_SHORT  = 0x02;
static constexpr uint8_t FONT_POINT_Y_SHORT  = 0x04;
static constexpr uint8_t FONT_POINT_REPEAT   = 0x08;
static constexpr uint8_t FONT_POINT_X_SAME   = 0x10;
static constexpr uint8_t FONT_POINT_Y_SAME   = 0x20;

static constexpr uint16_t FONT_COMPONENT_ARG_WORDS  = 0x0001;
static constexpr uint16_t FONT_COMPONENT_ARG_XY     = 0x0002;
static constexpr uint16_t FONT_COMPONENT_SCALE      = 0x0008;
static constexpr uint16_t FONT_COMPONENT_MORE       = 0x0020;
static constexpr uint16_t FONT_COMPONENT_XY_SCALE   = 0x0040;
static constexpr uint16_t FONT_COMPONENT_TWO_BY_TWO = 0x0080;

typedef struct {
	const uint8_t* data;
	size_t size;
} table_t;

struct font_t {
	uint8_t* data;
	table_t  glyf;
	table_t  loca;
	table_t  hmtx;
	table_t  cmap;
	table_t  kern;
	uint16_t cmap_format;
	uint16_t units_per_em;
	uint16_t num_glyphs;
	uint16_t num_hmetrics;
	int16_t  ascent;
	int16_t  descent;
	int16_t  line_gap;
	bool     long_loca;
};

typedef struct {
	float x, y;
	bool on_curve;
} point_t;

typedef struct {
	point_t* points;
	size_t   point_count;
	size_t   point_capacity;
	size_t*  ends;
	size_t   end_count;
	size_t   end_capacity;
	size_t   components;
} outline_t;

typedef struct {
	float*   cells;
	uint32_t width;
	uint32_t height;
} raster_t;

static uint16_t font_read_u16(const uint8_t*);
static int16_t  font_read_i16(const uint8_t*);
static uint32_t font_read_u32(const uint8_t*);
static float    font_read_f2dot14(const uint8_t*);
static int      font_read_file(const char*, uint8_t**, size_t*);
static int      font_init(uint8_t*, size_t, font_t**);
static int      font_find_table(const uint8_t*, size_t, size_t, const char*, table_t*);
static int      font_find_cmap(const table_t*, table_t*, uint16_t*);
static void     font_find_kern(const table_t*, table_t*);
static uint32_t font_cmap_format4(const table_t*, uint32_t);
static uint32_t font_cmap_format12(const table_t*, uint32_t);

static int      font_glyph_data(const font_t*, uint32_t, table_t*);
static bool     font_outline_reserve(outline_t*, size_t, size_t);
static int      font_outline_glyph(const font_t*, outline_t*, uint32_t, const float[6], int);
static int      font_outline_simple(outline_t*, const table_t*, int, const float[6]);
static int      font_outline_composite(const font_t*, outline_t*, const table_t*, const float[6], int);
static void     font_outline_free(outline_t*);

static void     font_raster_line(raster_t*, float, float, float, float);
static void     font_raster_quad(raster_t*, float, float, float, float, float, float);
static void     font_raster_contour(raster_t*, const point_t*, size_t);

/*
 *   API
 */

int font_load(const char* path, font_t** font)
{
	if (!path || !font) {
		return FONT_ERROR_INVALID_ARGUMENTS;
	}
	
	uint8_t* data = nullptr;
	size_t size = 0;
	
	int status = font_read_file(path, &data, &size);
	if (status != FONT_SUCCESS) {
		return status;
	}
	
	status = font_init(data, size, font);
	if (status != FONT_SUCCESS) {
		free(data);
	}
	
	return status;
}

int font_load_memory(const void* data, const size_t size, font_t** font)
{
	if (!data || !font) {
		return FONT_ERROR_INVALID_ARGUMENTS;
	}
	
	uint8_t* copy = malloc(size > 0 ? size : 1);
	if (!copy) {
		return FONT_ERROR_OUT_OF_MEMORY;
	}
	
	memcpy(copy, data, size);
	
	const int status = font_init(copy, size, font);
	if (status != FONT_SUCCESS) {
		free(copy);
	}
	
	return status;
}

void font_free(font_t* font)
{
	if (!font) {
		return;
	}
	
	free(font->data);
	free(font);
}

const char* font_error(const int status)
{
	switch (status) {
		case FONT_SUCCESS:                 return "success";
		case FONT_ERROR_OUT_OF_MEMORY:     return "out of memory";
		case FONT_ERROR_INVALID_ARGUMENTS: return "invalid arguments (NULL pointer or non-positive scale)";
		case FONT_ERROR_FILE_CANT_OPEN:    return "could not open file";
		case FONT_ERROR_FILE_CANT_READ:    return "could not read file";
		case FONT_ERROR_BAD_SIGNATURE:     return "not a TrueType font (bad signature)";
		case FONT_ERROR_UNSUPPORTED:       return "unsupported font (CFF outlines or no Unicode character map)";
		case FONT_ERROR_MISSING_TABLE:     return "font is missing a required table";
		case FONT_ERROR_CORRUPT:           return "corrupt or malformed font data";
		case FONT_ERROR_TOO_LARGE:         return "rendered glyph too large";
		default: return "unknown";
	}
}

float font_scale(const font_t* font, const float pixel_height)
{
	if (!font) {
		return 0.0f;
	}
	
	const int height = font->ascent - font->descent;
	return pixel_height / (float)(height > 0 ? height : font->units_per_em);
}

void font_vmetrics(const font_t* font, int* ascent, int* descent, int* line_gap)
{
	if (ascent) {
		*ascent = font ? font->ascent : 0;
	}
	
	if (descent) {
		*descent = font ? font->descent : 0;
	}
	
	if (line_gap) {
		*line_gap = font ? font->line_gap : 0;
	}
}

uint32_t font_glyph_index(const font_t* font, const uint32_t codepoint)
{
	if (!font) {
		return 0;
	}
	
	const uint32_t glyph = font->cmap_format == 12
		? font_cmap_format12(&font->cmap, codepoint)
		: font_cmap_format4(&font->cmap, codepoint);
	
	return glyph < font->num_glyphs ? glyph : 0;
}

void font_glyph_hmetrics(const font_t* font, const uint32_t glyph, int* advance, int* left_bearing)
{
	int glyph_advance = 0;
	int glyph_bearing = 0;
	
	if (font && glyph < font->num_glyphs) {
		const uint8_t* hmtx = font->hmtx.data;
		const uint32_t num_hmetrics = font->num_hmetrics;
		
		if (glyph < num_hmetrics) {
			glyph_advance = font_read_u16(hmtx + (size_t)glyph * 4);
			glyph_bearing = font_read_i16(hmtx + (size_t)glyph * 4 + 2);
		}
		else {
			glyph_advance = font_read_u16(hmtx + (size_t)(num_hmetrics - 1) * 4);
			glyph_bearing = font_read_i16(hmtx + (size_t)num_hmetrics * 4 + (size_t)(glyph - num_hmetrics) * 2);
		}
	}
	
	if (advance) {
		*advance = glyph_advance;
	}
	
	if (left_bearing) {
		*left_bearing = glyph_bearing;
	}
}

int font_glyph_kerning(const font_t* font, const uint32_t left, const uint32_t right)
{
	if (!font || !font->kern.data || left > 0xFFFF || right > 0xFFFF) {
		return 0;
	}
	
	const uint32_t key = (left << 16) | right;
	size_t lo = 0;
	size_t hi = font->kern.size / 6;
	
	while (lo < hi) {
		const size_t mid = lo + (hi - lo) / 2;
		const uint8_t* pair = font->kern.data + mid * 6;
		const uint32_t pair_key = font_read_u32(pair);
		
		if (pair_key < key) {
			lo = mid + 1;
		}
		else if (pair_key > key) {
			hi = mid;
		}
		else {
			return font_read_i16(pair + 4);
		}
	}
	
	return 0;
}

int font_glyph_render(const font_t* font, const uint32_t glyph, const float scale, bitmap_t* bitmap)
{
	if (!font || !bitmap || glyph >= font->num_glyphs || !(scale > 0.0f) || !isfinite(scale)) {
		return FONT_ERROR_INVALID_ARGUMENTS;
	}
	
	static constexpr float identity[6] = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
	
	outline_t outline = {};
	raster_t raster = {};
	uint8_t* pixels = nullptr;
	
	int status = font_outline_glyph(font, &outline, glyph, identity, 0);
	if (status != FONT_SUCCESS) {
		goto cleanup;
	}
	
	if (outline.point_count == 0) {
		*bitmap = (bitmap_t) {};
		goto cleanup;
	}
	
	float min_x = INFINITY, min_y = INFINITY, max_x = -INFINITY, max_y = -INFINITY;
	for (size_t i = 0; i < outline.point_count; i++) {
		point_t* point = &outline.points[i];
		point->x =  point->x * scale;
		point->y = -point->y * scale;
		min_x = fminf(min_x, point->x);
		min_y = fminf(min_y, point->y);
		max_x = fmaxf(max_x, point->x);
		max_y = fmaxf(max_y, point->y);
	}
	
	const float left   = floorf(min_x);
	const float top    = floorf(min_y);
	const float right  = ceilf(max_x);
	const float bottom = ceilf(max_y);
	
	if (fabsf(left) > FONT_MAX_BITMAP_OFFSET || fabsf(top) > FONT_MAX_BITMAP_OFFSET ||
		right - left > (float)FONT_MAX_BITMAP_SIZE || bottom - top > (float)FONT_MAX_BITMAP_SIZE) {
		status = FONT_ERROR_TOO_LARGE;
		goto cleanup;
	}
	
	const uint32_t width  = (uint32_t)(right - left);
	const uint32_t height = (uint32_t)(bottom - top);
	
	if (width == 0 || height == 0) {
		*bitmap = (bitmap_t) {};
		goto cleanup;
	}
	
	const size_t count = (size_t)width * height;
	
	raster = (raster_t) {
		.cells  = calloc(count + 2, sizeof(float)),
		.width  = width,
		.height = height,
	};
	pixels = malloc(count);
	if (!raster.cells || !pixels) {
		status = FONT_ERROR_OUT_OF_MEMORY;
		goto cleanup;
	}
	
	for (size_t i = 0; i < outline.point_count; i++) {
		outline.points[i].x -= left;
		outline.points[i].y -= top;
	}
	
	size_t first = 0;
	for (size_t i = 0; i < outline.end_count; i++) {
		font_raster_contour(&raster, outline.points + first, outline.ends[i] - first);
		first = outline.ends[i];
	}
	
	float coverage = 0.0f;
	for (size_t i = 0; i < count; i++) {
		coverage += raster.cells[i];
		const float value = fminf(fabsf(coverage), 1.0f);
		pixels[i] = (uint8_t)(value * 255.0f + 0.5f);
	}
	
	*bitmap = (bitmap_t) {
		.pixels = pixels,
		.width  = width,
		.height = height,
		.xoff   = (int32_t)left,
		.yoff   = (int32_t)top,
	};
	pixels = nullptr;
	
cleanup:
	free(pixels);
	free(raster.cells);
	font_outline_free(&outline);
	return status;
}

/*
 *   Parse Internal
 */

static uint16_t font_read_u16(const uint8_t* p)
{
	return (uint16_t)(((uint32_t)p[0] << 8) | (uint32_t)p[1]);
}

static int16_t font_read_i16(const uint8_t* p)
{
	return (int16_t)font_read_u16(p);
}

static uint32_t font_read_u32(const uint8_t* p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static float font_read_f2dot14(const uint8_t* p)
{
	return (float)font_read_i16(p) / 16384.0f;
}

static int font_read_file(const char* path, uint8_t** data_out, size_t* size_out)
{
	FILE* f = fopen(path, "rb");
	if (!f) {
		return FONT_ERROR_FILE_CANT_OPEN;
	}
	
	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return FONT_ERROR_FILE_CANT_READ;
	}
	
	const long size = ftell(f);
	if (size < 0 || fseek(f, 0, SEEK_SET) != 0) {
		fclose(f);
		return FONT_ERROR_FILE_CANT_READ;
	}
	
	uint8_t* data = malloc(size > 0 ? (size_t)size : 1);
	if (!data) {
		fclose(f);
		return FONT_ERROR_OUT_OF_MEMORY;
	}
	
	if (fread(data, 1, (size_t)size, f) != (size_t)size) {
		free(data);
		fclose(f);
		return FONT_ERROR_FILE_CANT_READ;
	}
	
	fclose(f);
	*data_out = data;
	*size_out = (size_t)size;
	return FONT_SUCCESS;
}

static int font_init(uint8_t* data, const size_t size, font_t** result)
{
	if (size < 12) {
		return FONT_ERROR_BAD_SIGNATURE;
	}
	
	size_t directory = 0;
	uint32_t tag = font_read_u32(data);
	
	if (tag == FONT_TAG_COLLECTION) {
		if (size < 16 || font_read_u32(data + 8) == 0) {
			return FONT_ERROR_CORRUPT;
		}
		
		directory = font_read_u32(data + 12);
		if (directory > size - 12) {
			return FONT_ERROR_CORRUPT;
		}
		
		tag = font_read_u32(data + directory);
	}
	
	if (tag == FONT_TAG_OTTO) {
		return FONT_ERROR_UNSUPPORTED;
	}
	
	if (tag != FONT_TAG_TRUETYPE && tag != FONT_TAG_TRUE) {
		return FONT_ERROR_BAD_SIGNATURE;
	}
	
	const uint16_t num_tables = font_read_u16(data + directory + 4);
	if ((size - directory - 12) / 16 < num_tables) {
		return FONT_ERROR_CORRUPT;
	}
	
	table_t head = {}, maxp = {}, hhea = {}, hmtx = {}, loca = {}, glyf = {}, cmap = {}, kern = {};
	
	int status;
	if ((status = font_find_table(data, size, directory, "head", &head)) != FONT_SUCCESS ||
		(status = font_find_table(data, size, directory, "maxp", &maxp)) != FONT_SUCCESS ||
		(status = font_find_table(data, size, directory, "hhea", &hhea)) != FONT_SUCCESS ||
		(status = font_find_table(data, size, directory, "hmtx", &hmtx)) != FONT_SUCCESS ||
		(status = font_find_table(data, size, directory, "loca", &loca)) != FONT_SUCCESS ||
		(status = font_find_table(data, size, directory, "glyf", &glyf)) != FONT_SUCCESS ||
		(status = font_find_table(data, size, directory, "cmap", &cmap)) != FONT_SUCCESS) {
		return status;
	}
	
	status = font_find_table(data, size, directory, "kern", &kern);
	if (status == FONT_ERROR_CORRUPT) {
		return status;
	}
	
	if (head.size < 54 || maxp.size < 6 || hhea.size < 36) {
		return FONT_ERROR_CORRUPT;
	}
	
	const uint32_t magic           = font_read_u32(head.data + 12);
	const uint16_t units_per_em    = font_read_u16(head.data + 18);
	const int16_t  loca_format     = font_read_i16(head.data + 50);
	const uint16_t num_glyphs      = font_read_u16(maxp.data + 4);
	const uint16_t num_hmetrics    = font_read_u16(hhea.data + 34);
	const size_t   loca_entry_size = loca_format == 1 ? 4 : 2;
	
	if (magic != FONT_HEAD_MAGIC || units_per_em < 16 || units_per_em > 16384 || (loca_format != 0 && loca_format != 1)) {
		return FONT_ERROR_CORRUPT;
	}
	
	if (num_glyphs == 0 || num_hmetrics == 0 || num_hmetrics > num_glyphs) {
		return FONT_ERROR_CORRUPT;
	}
	
	if (hmtx.size < (size_t)num_hmetrics * 4 + (size_t)(num_glyphs - num_hmetrics) * 2 ||
		loca.size < ((size_t)num_glyphs + 1) * loca_entry_size) {
		return FONT_ERROR_CORRUPT;
	}
	
	table_t cmap_subtable = {};
	uint16_t cmap_format = 0;
	
	status = font_find_cmap(&cmap, &cmap_subtable, &cmap_format);
	if (status != FONT_SUCCESS) {
		return status;
	}
	
	table_t kern_pairs = {};
	font_find_kern(&kern, &kern_pairs);
	
	font_t* font = malloc(sizeof(font_t));
	if (!font) {
		return FONT_ERROR_OUT_OF_MEMORY;
	}
	
	*font = (font_t) {
		.data         = data,
		.glyf         = glyf,
		.loca         = loca,
		.hmtx         = hmtx,
		.cmap         = cmap_subtable,
		.kern         = kern_pairs,
		.cmap_format  = cmap_format,
		.units_per_em = units_per_em,
		.num_glyphs   = num_glyphs,
		.num_hmetrics = num_hmetrics,
		.ascent       = font_read_i16(hhea.data + 4),
		.descent      = font_read_i16(hhea.data + 6),
		.line_gap     = font_read_i16(hhea.data + 8),
		.long_loca    = loca_format == 1,
	};
	
	*result = font;
	return FONT_SUCCESS;
}

static int font_find_table(const uint8_t* data, const size_t size, const size_t directory, const char* tag, table_t* table)
{
	const uint16_t num_tables = font_read_u16(data + directory + 4);
	
	for (uint16_t i = 0; i < num_tables; i++) {
		const uint8_t* record = data + directory + 12 + (size_t)i * 16;
		if (memcmp(record, tag, 4) != 0) {
			continue;
		}
		
		const uint32_t offset = font_read_u32(record + 8);
		const uint32_t length = font_read_u32(record + 12);
		if (offset > size || length > size - offset) {
			return FONT_ERROR_CORRUPT;
		}
		
		*table = (table_t) { data + offset, length };
		return FONT_SUCCESS;
	}
	
	return FONT_ERROR_MISSING_TABLE;
}

static int font_find_cmap(const table_t* cmap, table_t* subtable, uint16_t* format)
{
	if (cmap->size < 4) {
		return FONT_ERROR_CORRUPT;
	}
	
	const uint16_t num_records = font_read_u16(cmap->data + 2);
	if ((cmap->size - 4) / 8 < num_records) {
		return FONT_ERROR_CORRUPT;
	}
	
	int best_score = 0;
	
	for (uint16_t i = 0; i < num_records; i++) {
		const uint8_t* record = cmap->data + 4 + (size_t)i * 8;
		const uint16_t platform = font_read_u16(record);
		const uint16_t encoding = font_read_u16(record + 2);
		const uint32_t offset   = font_read_u32(record + 4);
		
		const bool unicode_full = (platform == 3 && encoding == 10) || (platform == 0 && (encoding == 4 || encoding == 6));
		const bool unicode_bmp  = (platform == 3 && encoding == 1)  || (platform == 0 && encoding <= 3);
		if ((!unicode_full && !unicode_bmp) || offset > cmap->size || cmap->size - offset < 4) {
			continue;
		}
		
		const uint8_t* data = cmap->data + offset;
		const size_t available = cmap->size - offset;
		const uint16_t subtable_format = font_read_u16(data);
		int score = 0;
		size_t length = 0;
		
		if (subtable_format == 12 && available >= 16) {
			const uint32_t declared = font_read_u32(data + 4);
			const uint32_t groups   = font_read_u32(data + 12);
			if (declared >= 16 && declared <= available && (declared - 16) / 12 >= groups) {
				score = unicode_full ? 4 : 3;
				length = 16 + (size_t)groups * 12;
			}
		}
		else if (subtable_format == 4 && available >= 14) {
			const uint16_t seg_count_x2 = font_read_u16(data + 6);
			if (seg_count_x2 % 2 == 0 && 16 + (size_t)seg_count_x2 * 4 <= available) {
				score = unicode_bmp ? 2 : 1;
				length = available;
			}
		}
		
		if (score > best_score) {
			best_score = score;
			*subtable = (table_t) { data, length };
			*format = subtable_format;
		}
	}
	
	return best_score > 0 ? FONT_SUCCESS : FONT_ERROR_UNSUPPORTED;
}

static void font_find_kern(const table_t* kern, table_t* pairs)
{
	if (!kern->data || kern->size < 4 || font_read_u16(kern->data) != 0) {
		return;
	}
	
	const uint16_t num_subtables = font_read_u16(kern->data + 2);
	size_t pos = 4;
	
	for (uint16_t i = 0; i < num_subtables && kern->size - pos >= 6; i++) {
		const uint16_t length   = font_read_u16(kern->data + pos + 2);
		const uint16_t coverage = font_read_u16(kern->data + pos + 4);
		
		if ((coverage & 0xFF07) == 0x0001 && kern->size - pos >= 14) {
			const uint16_t num_pairs = font_read_u16(kern->data + pos + 6);
			if ((size_t)num_pairs * 6 <= kern->size - pos - 14) {
				*pairs = (table_t) { kern->data + pos + 14, (size_t)num_pairs * 6 };
			}
			return;
		}
		
		if (length < 6 || length > kern->size - pos) {
			return;
		}
		
		pos += length;
	}
}

static uint32_t font_cmap_format4(const table_t* cmap, const uint32_t codepoint)
{
	if (codepoint > 0xFFFF) {
		return 0;
	}
	
	const size_t seg_count = font_read_u16(cmap->data + 6) / 2;
	const size_t end_codes     = 14;
	const size_t start_codes   = end_codes + seg_count * 2 + 2;
	const size_t deltas        = start_codes + seg_count * 2;
	const size_t range_offsets = deltas + seg_count * 2;
	
	size_t lo = 0;
	size_t hi = seg_count;
	
	while (lo < hi) {
		const size_t mid = lo + (hi - lo) / 2;
		if (font_read_u16(cmap->data + end_codes + mid * 2) < codepoint) {
			lo = mid + 1;
		}
		else {
			hi = mid;
		}
	}
	
	if (lo == seg_count) {
		return 0;
	}
	
	const uint16_t start = font_read_u16(cmap->data + start_codes + lo * 2);
	if (codepoint < start) {
		return 0;
	}
	
	const uint16_t delta        = font_read_u16(cmap->data + deltas + lo * 2);
	const uint16_t range_offset = font_read_u16(cmap->data + range_offsets + lo * 2);
	
	if (range_offset == 0) {
		return (codepoint + delta) & 0xFFFF;
	}
	
	const size_t pos = range_offsets + lo * 2 + range_offset + (size_t)(codepoint - start) * 2;
	if (pos > cmap->size - 2) {
		return 0;
	}
	
	const uint16_t glyph = font_read_u16(cmap->data + pos);
	return glyph == 0 ? 0 : (glyph + delta) & 0xFFFF;
}

static uint32_t font_cmap_format12(const table_t* cmap, const uint32_t codepoint)
{
	size_t lo = 0;
	size_t hi = (cmap->size - 16) / 12;
	
	while (lo < hi) {
		const size_t mid = lo + (hi - lo) / 2;
		const uint8_t* group = cmap->data + 16 + mid * 12;
		const uint32_t start = font_read_u32(group);
		const uint32_t end   = font_read_u32(group + 4);
		
		if (codepoint < start) {
			hi = mid;
		}
		else if (codepoint > end) {
			lo = mid + 1;
		}
		else {
			const uint64_t glyph = (uint64_t)font_read_u32(group + 8) + (codepoint - start);
			return glyph <= UINT32_MAX ? (uint32_t)glyph : 0;
		}
	}
	
	return 0;
}

/*
 *   Outline Internal
 */

static int font_glyph_data(const font_t* font, const uint32_t glyph, table_t* data)
{
	size_t start, end;
	
	if (font->long_loca) {
		start = font_read_u32(font->loca.data + (size_t)glyph * 4);
		end   = font_read_u32(font->loca.data + (size_t)glyph * 4 + 4);
	}
	else {
		start = (size_t)font_read_u16(font->loca.data + (size_t)glyph * 2) * 2;
		end   = (size_t)font_read_u16(font->loca.data + (size_t)glyph * 2 + 2) * 2;
	}
	
	if (start > end || end > font->glyf.size) {
		return FONT_ERROR_CORRUPT;
	}
	
	*data = (table_t) { font->glyf.data + start, end - start };
	return FONT_SUCCESS;
}

static bool font_outline_reserve(outline_t* outline, const size_t points, const size_t contours)
{
	size_t needed;
	
	if (ckd_add(&needed, outline->point_count, points)) {
		return false;
	}
	
	if (needed > outline->point_capacity) {
		const size_t capacity = needed > outline->point_capacity * 2 ? needed : outline->point_capacity * 2;
		point_t* grown = realloc(outline->points, capacity * sizeof(point_t));
		if (!grown) {
			return false;
		}
		
		outline->points = grown;
		outline->point_capacity = capacity;
	}
	
	if (ckd_add(&needed, outline->end_count, contours)) {
		return false;
	}
	
	if (needed > outline->end_capacity) {
		const size_t capacity = needed > outline->end_capacity * 2 ? needed : outline->end_capacity * 2;
		size_t* grown = realloc(outline->ends, capacity * sizeof(size_t));
		if (!grown) {
			return false;
		}
		
		outline->ends = grown;
		outline->end_capacity = capacity;
	}
	
	return true;
}

static int font_outline_glyph(const font_t* font, outline_t* outline, const uint32_t glyph, const float transform[6], const int depth)
{
	if (depth > FONT_MAX_COMPOSITE_DEPTH || glyph >= font->num_glyphs) {
		return FONT_ERROR_CORRUPT;
	}
	
	table_t data;
	const int status = font_glyph_data(font, glyph, &data);
	if (status != FONT_SUCCESS || data.size == 0) {
		return status;
	}
	
	if (data.size < 10) {
		return FONT_ERROR_CORRUPT;
	}
	
	const int16_t contours = font_read_i16(data.data);
	return contours >= 0
		? font_outline_simple(outline, &data, contours, transform)
		: font_outline_composite(font, outline, &data, transform, depth);
}

static int font_outline_simple(outline_t* outline, const table_t* data, const int contours, const float transform[6])
{
	if (contours == 0) {
		return FONT_SUCCESS;
	}
	
	const uint8_t* bytes = data->data;
	const size_t size = data->size;
	size_t pos = 10;
	
	if (size - pos < (size_t)contours * 2 + 2) {
		return FONT_ERROR_CORRUPT;
	}
	
	const uint8_t* end_points = bytes + pos;
	size_t num_points = 0;
	
	for (int i = 0; i < contours; i++) {
		const size_t end = (size_t)font_read_u16(end_points + (size_t)i * 2) + 1;
		if (end < num_points) {
			return FONT_ERROR_CORRUPT;
		}
		
		num_points = end;
	}
	
	pos += (size_t)contours * 2;
	const uint16_t instruction_length = font_read_u16(bytes + pos);
	pos += 2;
	
	if (size - pos < instruction_length) {
		return FONT_ERROR_CORRUPT;
	}
	
	pos += instruction_length;
	
	// Contours may be empty, so they are capped separately: otherwise a few points could carry millions of contours.
	if (num_points > FONT_MAX_OUTLINE_POINTS - outline->point_count || (size_t)contours > FONT_MAX_OUTLINE_CONTOURS - outline->end_count) {
		return FONT_ERROR_CORRUPT;
	}
	
	if (!font_outline_reserve(outline, num_points, (size_t)contours)) {
		return FONT_ERROR_OUT_OF_MEMORY;
	}
	
	uint8_t* flags = malloc(num_points);
	if (!flags) {
		return FONT_ERROR_OUT_OF_MEMORY;
	}
	
	int status = FONT_ERROR_CORRUPT;
	
	for (size_t i = 0; i < num_points;) {
		if (pos >= size) {
			goto cleanup;
		}
		
		const uint8_t flag = bytes[pos++];
		size_t repeat = 1;
		
		if (flag & FONT_POINT_REPEAT) {
			if (pos >= size) {
				goto cleanup;
			}
			
			repeat += bytes[pos++];
		}
		
		if (repeat > num_points - i) {
			repeat = num_points - i;
		}
		
		memset(flags + i, flag, repeat);
		i += repeat;
	}
	
	point_t* points = outline->points + outline->point_count;
	
	int32_t x = 0;
	for (size_t i = 0; i < num_points; i++) {
		const uint8_t flag = flags[i];
		
		if (flag & FONT_POINT_X_SHORT) {
			if (pos >= size) {
				goto cleanup;
			}
			
			const int32_t dx = bytes[pos++];
			x += (flag & FONT_POINT_X_SAME) ? dx : -dx;
		}
		else if (!(flag & FONT_POINT_X_SAME)) {
			if (size - pos < 2) {
				goto cleanup;
			}
			
			x += font_read_i16(bytes + pos);
			pos += 2;
		}
		
		points[i].x = (float)x;
	}
	
	int32_t y = 0;
	for (size_t i = 0; i < num_points; i++) {
		const uint8_t flag = flags[i];
		
		if (flag & FONT_POINT_Y_SHORT) {
			if (pos >= size) {
				goto cleanup;
			}
			
			const int32_t dy = bytes[pos++];
			y += (flag & FONT_POINT_Y_SAME) ? dy : -dy;
		}
		else if (!(flag & FONT_POINT_Y_SAME)) {
			if (size - pos < 2) {
				goto cleanup;
			}
			
			y += font_read_i16(bytes + pos);
			pos += 2;
		}
		
		points[i].y = (float)y;
	}
	
	for (size_t i = 0; i < num_points; i++) {
		const float px = points[i].x;
		const float py = points[i].y;
		points[i] = (point_t) {
			.x        = transform[0] * px + transform[2] * py + transform[4],
			.y        = transform[1] * px + transform[3] * py + transform[5],
			.on_curve = (flags[i] & FONT_POINT_ON_CURVE) != 0,
		};
	}
	
	for (int i = 0; i < contours; i++) {
		outline->ends[outline->end_count++] = outline->point_count + font_read_u16(end_points + (size_t)i * 2) + 1;
	}
	
	outline->point_count += num_points;
	status = FONT_SUCCESS;
	
cleanup:
	free(flags);
	return status;
}

static int font_outline_composite(const font_t* font, outline_t* outline, const table_t* data, const float transform[6], const int depth)
{
	const uint8_t* bytes = data->data;
	const size_t size = data->size;
	size_t pos = 10;
	uint16_t flags;
	
	do {
		if (size - pos < 4 || ++outline->components > FONT_MAX_COMPONENTS) {
			return FONT_ERROR_CORRUPT;
		}
		
		flags = font_read_u16(bytes + pos);
		const uint16_t child = font_read_u16(bytes + pos + 2);
		pos += 4;
		
		float dx, dy;
		if (flags & FONT_COMPONENT_ARG_WORDS) {
			if (size - pos < 4) {
				return FONT_ERROR_CORRUPT;
			}
			
			dx = (float)font_read_i16(bytes + pos);
			dy = (float)font_read_i16(bytes + pos + 2);
			pos += 4;
		}
		else {
			if (size - pos < 2) {
				return FONT_ERROR_CORRUPT;
			}
			
			dx = (float)(int8_t)bytes[pos];
			dy = (float)(int8_t)bytes[pos + 1];
			pos += 2;
		}
		
		if (!(flags & FONT_COMPONENT_ARG_XY)) {
			dx = 0.0f;
			dy = 0.0f;
		}
		
		float a = 1.0f, b = 0.0f, c = 0.0f, d = 1.0f;
		
		if (flags & FONT_COMPONENT_SCALE) {
			if (size - pos < 2) {
				return FONT_ERROR_CORRUPT;
			}
			
			a = d = font_read_f2dot14(bytes + pos);
			pos += 2;
		}
		else if (flags & FONT_COMPONENT_XY_SCALE) {
			if (size - pos < 4) {
				return FONT_ERROR_CORRUPT;
			}
			
			a = font_read_f2dot14(bytes + pos);
			d = font_read_f2dot14(bytes + pos + 2);
			pos += 4;
		}
		else if (flags & FONT_COMPONENT_TWO_BY_TWO) {
			if (size - pos < 8) {
				return FONT_ERROR_CORRUPT;
			}
			
			a = font_read_f2dot14(bytes + pos);
			b = font_read_f2dot14(bytes + pos + 2);
			c = font_read_f2dot14(bytes + pos + 4);
			d = font_read_f2dot14(bytes + pos + 6);
			pos += 8;
		}
		
		const float combined[6] = {
			transform[0] * a  + transform[2] * b,
			transform[1] * a  + transform[3] * b,
			transform[0] * c  + transform[2] * d,
			transform[1] * c  + transform[3] * d,
			transform[0] * dx + transform[2] * dy + transform[4],
			transform[1] * dx + transform[3] * dy + transform[5],
		};
		
		const int status = font_outline_glyph(font, outline, child, combined, depth + 1);
		if (status != FONT_SUCCESS) {
			return status;
		}
	} while (flags & FONT_COMPONENT_MORE);
	
	return FONT_SUCCESS;
}

static void font_outline_free(outline_t* outline)
{
	free(outline->points);
	free(outline->ends);
}

/*
 *   Raster Internal
 */

static void font_raster_line(raster_t* raster, float x0, float y0, float x1, float y1)
{
	if (y0 == y1) {
		return;
	}
	
	float direction = 1.0f;
	if (y0 > y1) {
		direction = -1.0f;
		const float tx = x0; x0 = x1; x1 = tx;
		const float ty = y0; y0 = y1; y1 = ty;
	}
	
	const float dxdy  = (x1 - x0) / (y1 - y0);
	const float width = (float)raster->width;
	float x = x0;
	
	if (y0 < 0.0f) {
		x -= y0 * dxdy;
	}
	
	const int row_start = y0 > 0.0f ? (int)y0 : 0;
	const int row_end   = (int)fminf(ceilf(y1), (float)raster->height);
	
	for (int row = row_start; row < row_end; row++) {
		float* cells = raster->cells + (size_t)row * raster->width;
		const float dy     = fminf((float)(row + 1), y1) - fmaxf((float)row, y0);
		const float x_next = x + dxdy * dy;
		const float d      = dy * direction;
		
		const float xa = fminf(fmaxf(fminf(x, x_next), 0.0f), width);
		const float xb = fminf(fmaxf(fmaxf(x, x_next), 0.0f), width);
		const float xa_floor = floorf(xa);
		const float xb_ceil  = ceilf(xb);
		const int   xa_index = (int)xa_floor;
		const int   xb_index = (int)xb_ceil;
		
		if (xb_index <= xa_index + 1) {
			const float xm = 0.5f * (xa + xb) - xa_floor;
			cells[xa_index]     += d - d * xm;
			cells[xa_index + 1] += d * xm;
		}
		else {
			const float s       = 1.0f / (xb - xa);
			const float xa_frac = xa - xa_floor;
			const float xb_frac = xb - xb_ceil + 1.0f;
			const float a0      = 0.5f * s * (1.0f - xa_frac) * (1.0f - xa_frac);
			const float am      = 0.5f * s * xb_frac * xb_frac;
			
			cells[xa_index] += d * a0;
			
			if (xb_index == xa_index + 2) {
				cells[xa_index + 1] += d * (1.0f - a0 - am);
			}
			else {
				const float a1 = s * (1.5f - xa_frac);
				cells[xa_index + 1] += d * (a1 - a0);
				
				for (int column = xa_index + 2; column < xb_index - 1; column++) {
					cells[column] += d * s;
				}
				
				const float a2 = a1 + (float)(xb_index - xa_index - 3) * s;
				cells[xb_index - 1] += d * (1.0f - a2 - am);
			}
			
			cells[xb_index] += d * am;
		}
		
		x = x_next;
	}
}

static void font_raster_quad(raster_t* raster, const float x0, const float y0, const float cx, const float cy, const float x1, const float y1)
{
	const float dev_x = x0 - 2.0f * cx + x1;
	const float dev_y = y0 - 2.0f * cy + y1;
	const float dev_sq = dev_x * dev_x + dev_y * dev_y;
	
	if (dev_sq < 0.333f) {
		font_raster_line(raster, x0, y0, x1, y1);
		return;
	}
	
	const int segments = 1 + (int)floorf(sqrtf(sqrtf(3.0f * dev_sq)));
	float px = x0;
	float py = y0;
	
	for (int i = 1; i <= segments; i++) {
		const float t  = (float)i / (float)segments;
		const float mt = 1.0f - t;
		const float qx = mt * mt * x0 + 2.0f * mt * t * cx + t * t * x1;
		const float qy = mt * mt * y0 + 2.0f * mt * t * cy + t * t * y1;
		font_raster_line(raster, px, py, qx, qy);
		px = qx;
		py = qy;
	}
}

static void font_raster_contour(raster_t* raster, const point_t* points, const size_t count)
{
	if (count < 2) {
		return;
	}
	
	const point_t* first = &points[0];
	const point_t* last  = &points[count - 1];
	point_t start;
	size_t begin, end;
	
	if (first->on_curve) {
		start = *first;
		begin = 1;
		end   = count;
	}
	else if (last->on_curve) {
		start = *last;
		begin = 0;
		end   = count - 1;
	}
	else {
		start = (point_t) { 0.5f * (first->x + last->x), 0.5f * (first->y + last->y), true };
		begin = 0;
		end   = count;
	}
	
	float pen_x = start.x;
	float pen_y = start.y;
	float control_x = 0.0f;
	float control_y = 0.0f;
	bool has_control = false;
	
	for (size_t i = begin; i < end; i++) {
		const point_t* point = &points[i];
		
		if (point->on_curve) {
			if (has_control) {
				font_raster_quad(raster, pen_x, pen_y, control_x, control_y, point->x, point->y);
			}
			else {
				font_raster_line(raster, pen_x, pen_y, point->x, point->y);
			}
			
			pen_x = point->x;
			pen_y = point->y;
			has_control = false;
		}
		else {
			if (has_control) {
				const float mid_x = 0.5f * (control_x + point->x);
				const float mid_y = 0.5f * (control_y + point->y);
				font_raster_quad(raster, pen_x, pen_y, control_x, control_y, mid_x, mid_y);
				pen_x = mid_x;
				pen_y = mid_y;
			}
			
			control_x = point->x;
			control_y = point->y;
			has_control = true;
		}
	}
	
	if (has_control) {
		font_raster_quad(raster, pen_x, pen_y, control_x, control_y, start.x, start.y);
	}
	else {
		font_raster_line(raster, pen_x, pen_y, start.x, start.y);
	}
}

