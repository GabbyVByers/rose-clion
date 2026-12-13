
/*
 *   Source [rose_sprite.c]
 */

#include "rose_internal.h"

ROSE_Sprite* ROSE_SpriteCreate(const ROSE_Texture* texture)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	ROSE_ASSERT(texture != nullptr);
	
	ROSE_Sprite* sprite = malloc(sizeof(ROSE_Sprite));
	ROSE_ASSERT(sprite != nullptr);
	
	*sprite = (ROSE_Sprite) {
		.texture = texture,
		.xpos    = 0,
		.ypos    = 0,
		.width   = texture->width,
		.height  = texture->height,
	};
	
	rose__sprite_count++;
	
	return sprite;
}

void ROSE_SpriteDestroy(ROSE_Sprite* sprite)
{
	ROSE_CHECK_ALIVE(true);
	
	if (sprite == nullptr) {
		return;
	}
	
	free(sprite);
	
	rose__sprite_count--;
}

void ROSE_SpriteRegion(ROSE_Sprite* sprite, const unsigned xpos, const unsigned ypos, const unsigned width, const unsigned height)
{
	ROSE_ASSERT(sprite != nullptr);
	
	ROSE_ASSERT(width  != 0 && width  <= sprite->texture->width);
	ROSE_ASSERT(height != 0 && height <= sprite->texture->height);
	ROSE_ASSERT(xpos <= sprite->texture->width  - width);
	ROSE_ASSERT(ypos <= sprite->texture->height - height);
	
	sprite->xpos   = xpos;
	sprite->ypos   = ypos;
	sprite->width  = width;
	sprite->height = height;
}

void ROSE_SpriteDraw(const ROSE_Sprite* sprite, const float xpos, const float ypos, const float scale, const ROSE_Color color)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(true);
	
	ROSE_ASSERT(sprite != nullptr);
	
	const float texture_width  = (float)sprite->texture->width;
	const float texture_height = (float)sprite->texture->height;
	
	const ROSE_DrawUniforms uniforms = {
		.tint    = { color.r, color.g, color.b, color.a },
		.uv_rect = {
			(float)sprite->xpos   / texture_width,
			(float)sprite->ypos   / texture_height,
			(float)sprite->width  / texture_width,
			(float)sprite->height / texture_height,
		},
		.offset  = { xpos, ypos },
		.scale   = { (float)sprite->width * scale, (float)sprite->height * scale },
	};
	
	ROSE__Draw(rose__quad_buffer, ROSE_QUAD_VERTEX_COUNT, ROSE_TRIANGLES, sprite->texture->handle, rose__nearest_sampler, uniforms);
}

