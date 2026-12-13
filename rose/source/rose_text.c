
/*
 *   Source [rose_text.c]
 */

#include "rose_internal.h"

#include <math.h>
#include <stdarg.h>

static constexpr unsigned ROSE_TEXT_TAB_WIDTH = 4;
static constexpr uint32_t ROSE_TEXT_NO_GLYPH  = UINT32_MAX;
static constexpr uint32_t ROSE_TEXT_INVALID   = 0xFFFD;

static uint32_t utf8_next(const char**);
static void     text_build(ROSE_Text*, const char*, va_list);

ROSE_Text* ROSE_TextCreate(ROSE_Font* font, const char* format, ...)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	ROSE_ASSERT(font   != nullptr);
	ROSE_ASSERT(format != nullptr);
	
	ROSE_Text* text = malloc(sizeof(ROSE_Text));
	ROSE_ASSERT(text != nullptr);
	
	*text = (ROSE_Text) {
		.font = font,
	};
	
	font->texts++;
	
	va_list args;
	va_start(args, format);
	text_build(text, format, args);
	va_end(args);
	
	rose__text_count++;
	
	return text;
}

void ROSE_TextDestroy(ROSE_Text* text)
{
	ROSE_CHECK_ALIVE(true);
	
	if (text == nullptr) {
		return;
	}
	
	text->font->texts--;
	
	SDL_ReleaseGPUBuffer(rose__device, text->buffer);
	free(text);
	
	rose__text_count--;
}

void ROSE_TextUpdate(ROSE_Text* text, const char* format, ...)
{
	ROSE_CHECK_ALIVE(true);
	
	ROSE_ASSERT(text   != nullptr);
	ROSE_ASSERT(format != nullptr);
	
	va_list args;
	va_start(args, format);
	text_build(text, format, args);
	va_end(args);
}

void ROSE_TextSize(const ROSE_Text* text, unsigned* width, unsigned* height)
{
	ROSE_ASSERT(text != nullptr);
	
	if (width != nullptr) {
		*width = text->width;
	}
	
	if (height != nullptr) {
		*height = text->height;
	}
}

void ROSE_TextDraw(const ROSE_Text* text, const float xpos, const float ypos, const float scale, const ROSE_Color color)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(true);
	
	ROSE_ASSERT(text != nullptr);
	
	if (text->count == 0) {
		return;
	}
	
	const ROSE_DrawUniforms uniforms = {
		.tint    = { color.r, color.g, color.b, color.a },
		.uv_rect = { 0.0f, 0.0f, 1.0f, 1.0f },
		.offset  = { xpos, ypos },
		.scale   = { scale, scale },
	};
	
	ROSE__Draw(text->buffer, text->count, ROSE_TRIANGLES, text->font->atlas.handle, rose__linear_sampler, uniforms);
}

static uint32_t utf8_next(const char** string)
{
	const uint8_t* bytes = (const uint8_t*)*string;
	const uint8_t lead = bytes[0];
	
	unsigned length;
	uint32_t codepoint;
	uint32_t minimum;
	
	if (lead < 0x80) {
		*string += 1;
		return lead;
	}
	else if ((lead & 0xE0) == 0xC0) {
		length    = 2;
		codepoint = lead & 0x1F;
		minimum   = 0x80;
	}
	else if ((lead & 0xF0) == 0xE0) {
		length    = 3;
		codepoint = lead & 0x0F;
		minimum   = 0x800;
	}
	else if ((lead & 0xF8) == 0xF0) {
		length    = 4;
		codepoint = lead & 0x07;
		minimum   = 0x10000;
	}
	else {
		*string += 1;
		return ROSE_TEXT_INVALID;
	}
	
	for (unsigned i = 1; i < length; i++) {
		if ((bytes[i] & 0xC0) != 0x80) {
			*string += i;
			return ROSE_TEXT_INVALID;
		}
		
		codepoint = (codepoint << 6) | (bytes[i] & 0x3F);
	}
	
	*string += length;
	
	if (codepoint < minimum || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
		return ROSE_TEXT_INVALID;
	}
	
	return codepoint;
}

static void text_build(ROSE_Text* text, const char* format, va_list args)
{
	va_list measure;
	va_copy(measure, args);
	const int length = vsnprintf(nullptr, 0, format, measure);
	va_end(measure);
	
	ROSE_ASSERT(length >= 0);
	ROSE_ASSERT((unsigned)length <= UINT32_MAX / sizeof(ROSE_Vertex2D) / ROSE_QUAD_VERTEX_COUNT);
	
	char* string = malloc((size_t)length + 1);
	ROSE_ASSERT(string != nullptr);
	vsnprintf(string, (size_t)length + 1, format, args);
	
	const size_t max_vertices = (size_t)length * ROSE_QUAD_VERTEX_COUNT;
	ROSE_Vertex2D* vertices = malloc((max_vertices != 0 ? max_vertices : 1) * sizeof(ROSE_Vertex2D));
	ROSE_ASSERT(vertices != nullptr);
	
	const ROSE_Font* font = text->font;
	const float atlas_width  = (float)font->atlas.width;
	const float atlas_height = (float)font->atlas.height;
	
	unsigned count = 0;
	unsigned lines = 1;
	float pen_x = 0.0f;
	float max_x = 0.0f;
	int baseline = font->ascent;
	uint32_t previous = ROSE_TEXT_NO_GLYPH;
	
	for (const char* cursor = string; *cursor != '\0';) {
		const uint32_t codepoint = utf8_next(&cursor);
		
		if (codepoint == '\n') {
			max_x = fmaxf(max_x, pen_x);
			pen_x = 0.0f;
			baseline += font->line_height;
			lines++;
			previous = ROSE_TEXT_NO_GLYPH;
			continue;
		}
		
		if (codepoint == '\t') {
			pen_x += (float)ROSE_TEXT_TAB_WIDTH * font->glyphs[' '].advance;
			previous = ROSE_TEXT_NO_GLYPH;
			continue;
		}
		
		if (codepoint == '\r') {
			continue;
		}
		
		const ROSE_Glyph* glyph = (codepoint < ROSE_FONT_GLYPH_COUNT) ? &font->glyphs[codepoint] : &font->missing;
		
		if (previous != ROSE_TEXT_NO_GLYPH) {
			pen_x += (float)font_glyph_kerning(font->face, previous, glyph->index) * font->scale;
		}
		
		if (glyph->width != 0) {
			const float x0 = roundf(pen_x) + (float)glyph->xoff;
			const float y0 = (float)(baseline + glyph->yoff);
			const float x1 = x0 + (float)glyph->width;
			const float y1 = y0 + (float)glyph->height;
			const float u0 = (float)glyph->x / atlas_width;
			const float v0 = (float)glyph->y / atlas_height;
			const float u1 = (float)(glyph->x + glyph->width)  / atlas_width;
			const float v1 = (float)(glyph->y + glyph->height) / atlas_height;
			
			const ROSE_Vertex2D quad[ROSE_QUAD_VERTEX_COUNT] = {
				{ .x = x0, .y = y0, .u = u0, .v = v0, .color = ROSE_COLOR_WHITE },
				{ .x = x1, .y = y0, .u = u1, .v = v0, .color = ROSE_COLOR_WHITE },
				{ .x = x1, .y = y1, .u = u1, .v = v1, .color = ROSE_COLOR_WHITE },
				{ .x = x0, .y = y0, .u = u0, .v = v0, .color = ROSE_COLOR_WHITE },
				{ .x = x1, .y = y1, .u = u1, .v = v1, .color = ROSE_COLOR_WHITE },
				{ .x = x0, .y = y1, .u = u0, .v = v1, .color = ROSE_COLOR_WHITE },
			};
			
			memcpy(vertices + count, quad, sizeof(quad));
			count += ROSE_QUAD_VERTEX_COUNT;
		}
		
		pen_x += glyph->advance;
		previous = glyph->index;
	}
	
	max_x = fmaxf(max_x, pen_x);
	
	if (count > text->capacity) {
		const unsigned capacity = (count > text->capacity * 2) ? count : text->capacity * 2;
		SDL_ReleaseGPUBuffer(rose__device, text->buffer);
		text->buffer = ROSE__VertexBufferCreate(capacity);
		text->capacity = capacity;
	}
	
	if (count != 0) {
		ROSE__VertexBufferUpload(text->buffer, vertices, count);
	}
	
	text->count  = count;
	text->width  = (unsigned)ceilf(max_x);
	text->height = (unsigned)(font->ascent + font->descent + (int)(lines - 1) * font->line_height);
	
	free(vertices);
	free(string);
}

