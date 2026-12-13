
/*
 *   Source [rose_font.c]
 */

#include "rose_internal.h"

#include <math.h>

static constexpr unsigned ROSE_FONT_SLOT_MISSING = ROSE_FONT_GLYPH_COUNT;
static constexpr unsigned ROSE_FONT_SLOT_COUNT   = ROSE_FONT_GLYPH_COUNT + 1;
static constexpr unsigned ROSE_FONT_PADDING      = 1;
static constexpr unsigned ROSE_FONT_MAX_ATLAS    = 8192;

static bool codepoint_baked(unsigned);

ROSE_Font* ROSE_FontCreate(const char* path, const unsigned size)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	ROSE_ASSERT(path != nullptr);
	ROSE_ASSERT(size != 0);
	
	font_t* face = nullptr;
	FONT_CHECK(font_load(path, &face));
	
	const float scale = font_scale(face, (float)size);
	
	// Render every baked character, plus the font's missing glyph for everything else.
	bitmap_t bitmaps[ROSE_FONT_SLOT_COUNT] = {};
	uint32_t indices[ROSE_FONT_SLOT_COUNT] = {};
	
	for (unsigned slot = 0; slot < ROSE_FONT_SLOT_COUNT; slot++) {
		if (slot != ROSE_FONT_SLOT_MISSING && !codepoint_baked(slot)) {
			continue;
		}
		
		indices[slot] = (slot == ROSE_FONT_SLOT_MISSING) ? 0 : font_glyph_index(face, slot);
		FONT_CHECK(font_glyph_render(face, indices[slot], scale, &bitmaps[slot]));
	}
	
	// Pack the glyphs into rows, tallest first, with transparent padding so filtering never reaches a neighbour.
	unsigned order[ROSE_FONT_SLOT_COUNT];
	unsigned order_count = 0;
	size_t area = 0;
	unsigned atlas_width = 64;
	
	for (unsigned slot = 0; slot < ROSE_FONT_SLOT_COUNT; slot++) {
		const bitmap_t* bitmap = &bitmaps[slot];
		if (bitmap->pixels == nullptr) {
			continue;
		}
		
		unsigned i = order_count++;
		while (i > 0 && bitmaps[order[i - 1]].height < bitmap->height) {
			order[i] = order[i - 1];
			i--;
		}
		
		order[i] = slot;
		area += (size_t)(bitmap->width + ROSE_FONT_PADDING) * (bitmap->height + ROSE_FONT_PADDING);
		
		while (atlas_width < bitmap->width + 2 * ROSE_FONT_PADDING) {
			atlas_width *= 2;
		}
	}
	
	while ((size_t)atlas_width * atlas_width < area) {
		atlas_width *= 2;
	}
	
	unsigned positions[ROSE_FONT_SLOT_COUNT][2] = {};
	unsigned x = ROSE_FONT_PADDING;
	unsigned y = ROSE_FONT_PADDING;
	unsigned row_height = 0;
	
	for (unsigned i = 0; i < order_count; i++) {
		const bitmap_t* bitmap = &bitmaps[order[i]];
		
		if (x + bitmap->width + ROSE_FONT_PADDING > atlas_width) {
			x = ROSE_FONT_PADDING;
			y += row_height + ROSE_FONT_PADDING;
			row_height = 0;
		}
		
		positions[order[i]][0] = x;
		positions[order[i]][1] = y;
		x += bitmap->width + ROSE_FONT_PADDING;
		row_height = (bitmap->height > row_height) ? bitmap->height : row_height;
	}
	
	const unsigned atlas_height = y + row_height + ROSE_FONT_PADDING;
	
	ROSE_ASSERT(atlas_width  <= ROSE_FONT_MAX_ATLAS);
	ROSE_ASSERT(atlas_height <= ROSE_FONT_MAX_ATLAS);
	
	// Every texel is white and only alpha varies, so linear filtering never blends in a dark fringe.
	const size_t atlas_count = (size_t)atlas_width * atlas_height;
	uint32_t* pixels = malloc(atlas_count * sizeof(uint32_t));
	ROSE_ASSERT(pixels != nullptr);
	
	for (size_t i = 0; i < atlas_count; i++) {
		pixels[i] = 0x00FFFFFF;
	}
	
	ROSE_Font* font = malloc(sizeof(ROSE_Font));
	ROSE_ASSERT(font != nullptr);
	
	int ascent, descent, line_gap;
	font_vmetrics(face, &ascent, &descent, &line_gap);
	
	*font = (ROSE_Font) {
		.face        = face,
		.scale       = scale,
		.ascent      = (int)lroundf((float)ascent * scale),
		.descent     = (int)lroundf((float)-descent * scale),
		.line_height = (int)lroundf((float)(ascent - descent + line_gap) * scale),
		.texts       = 0,
	};
	
	for (unsigned slot = 0; slot < ROSE_FONT_SLOT_COUNT; slot++) {
		if (slot != ROSE_FONT_SLOT_MISSING && !codepoint_baked(slot)) {
			continue;
		}
		
		const bitmap_t* bitmap = &bitmaps[slot];
		const unsigned glyph_x = positions[slot][0];
		const unsigned glyph_y = positions[slot][1];
		
		for (unsigned row = 0; row < bitmap->height; row++) {
			for (unsigned column = 0; column < bitmap->width; column++) {
				const uint32_t coverage = bitmap->pixels[(size_t)row * bitmap->width + column];
				pixels[(size_t)(glyph_y + row) * atlas_width + glyph_x + column] = 0x00FFFFFF | (coverage << 24);
			}
		}
		
		int advance;
		font_glyph_hmetrics(face, indices[slot], &advance, nullptr);
		
		const ROSE_Glyph glyph = {
			.x       = glyph_x,
			.y       = glyph_y,
			.width   = bitmap->width,
			.height  = bitmap->height,
			.xoff    = bitmap->xoff,
			.yoff    = bitmap->yoff,
			.advance = (float)advance * scale,
			.index   = indices[slot],
		};
		
		if (slot == ROSE_FONT_SLOT_MISSING) {
			font->missing = glyph;
		}
		else {
			font->glyphs[slot] = glyph;
		}
		
		free(bitmap->pixels);
	}
	
	for (unsigned codepoint = 0; codepoint < ROSE_FONT_GLYPH_COUNT; codepoint++) {
		if (!codepoint_baked(codepoint)) {
			font->glyphs[codepoint] = font->missing;
		}
	}
	
	font->atlas = (ROSE_Texture) {
		.handle = ROSE__TextureCreate(pixels, atlas_width, atlas_height),
		.width  = atlas_width,
		.height = atlas_height,
	};
	
	free(pixels);
	
	rose__font_count++;
	
	return font;
}

void ROSE_FontDestroy(ROSE_Font* font)
{
	ROSE_CHECK_ALIVE(true);
	
	if (font == nullptr) {
		return;
	}
	
	ROSE_ASSERT(font->texts == 0);
	
	SDL_ReleaseGPUTexture(rose__device, font->atlas.handle);
	font_free(font->face);
	free(font);
	
	rose__font_count--;
}

static bool codepoint_baked(const unsigned codepoint)
{
	return (codepoint >= 32 && codepoint <= 126) || (codepoint >= 160 && codepoint <= 255);
}
