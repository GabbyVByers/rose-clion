
/*
 *   Header [font.h]
 */

#ifndef FONT_TRUETYPE_HEADER_GUARD
#define FONT_TRUETYPE_HEADER_GUARD

/***************** Light-Weight Zero-Dependency TrueType Font Rasterizer (C23) *****************
 *
 * Functions returning 'int' return zero on success.
 * A nonzero return code may be passed to 'font_error()' to receive an error description.
 * On failure, outputs are left unmodified.
 *
 * Supports TrueType outlines ('glyf'), including composite glyphs, from '.ttf' files and the first font of '.ttc' collections.
 * CFF-flavored OpenType fonts ('.otf' files beginning with 'OTTO') are not supported.
 * Characters are mapped to glyphs through a Unicode 'cmap' subtable (format 4 or 12).
 * Kerning is read from the legacy 'kern' table only ('GPOS' kerning is ignored).
 * Glyphs are rendered without hinting.
 *
 * Metrics are given in font units. Multiply them by 'font_scale()' to convert to pixels.
 * 'font_scale()' returns the factor that makes the distance from ascent to descent 'pixel_height' pixels.
 * In font units, y points up from the baseline. In rendered bitmaps, y points down.
 * Metric outputs may be 'nullptr' if they are not needed.
 *
 * 'font_glyph_index()' returns 0 (the font's "missing glyph") for characters the font does not contain.
 *
 * 'font_glyph_render()' produces an 8-bit coverage bitmap (0 = empty, 255 = fully covered).
 * Position (0, 0) is the bitmap's top-left corner, and indexing is done using '(y * width) + x'.
 * Placing the bitmap's top-left corner at '(pen_x + xoff, baseline_y + yoff)' positions the glyph correctly.
 * Glyphs without an outline (such as a space) produce a zero-size bitmap whose 'pixels' is 'nullptr'.
 * Caller is responsible for freeing 'pixels' (using 'free()') and fonts (using 'font_free()').
 *
 */

#include <stddef.h>
#include <stdint.h>

enum {
	FONT_SUCCESS = 0,
	FONT_ERROR_OUT_OF_MEMORY,
	FONT_ERROR_INVALID_ARGUMENTS,
	FONT_ERROR_FILE_CANT_OPEN,
	FONT_ERROR_FILE_CANT_READ,
	FONT_ERROR_BAD_SIGNATURE,
	FONT_ERROR_UNSUPPORTED,
	FONT_ERROR_MISSING_TABLE,
	FONT_ERROR_CORRUPT,
	FONT_ERROR_TOO_LARGE,
};

typedef struct font_t font_t;

typedef struct bitmap_t {
	uint8_t* pixels;
	uint32_t width;
	uint32_t height;
	int32_t  xoff;
	int32_t  yoff;
} bitmap_t;

int  font_load(const char* path, font_t** font);
int  font_load_memory(const void* data, size_t size, font_t** font);
void font_free(font_t* font);

const char* font_error(int status);
float       font_scale(const font_t* font, float pixel_height);
void        font_vmetrics(const font_t* font, int* ascent, int* descent, int* line_gap);
uint32_t    font_glyph_index(const font_t* font, uint32_t codepoint);
void        font_glyph_hmetrics(const font_t* font, uint32_t glyph, int* advance, int* left_bearing);
int         font_glyph_kerning(const font_t* font, uint32_t left, uint32_t right);
int         font_glyph_render(const font_t* font, uint32_t glyph, float scale, bitmap_t* bitmap);

#endif /* FONT_TRUETYPE_HEADER_GUARD */

