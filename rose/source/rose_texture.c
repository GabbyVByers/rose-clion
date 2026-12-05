
/*
 *   Source [rose_texture.c]
 */

#include "rose_internal.h"

ROSE_Texture* ROSE_TextureCreate(const ROSE_Image* image)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	ROSE_ASSERT(image != nullptr);
	ROSE_ASSERT(image->pixels != nullptr);
	
	ROSE_Texture* texture = malloc(sizeof(ROSE_Texture));
	ROSE_ASSERT(texture != nullptr);
	
	*texture = (ROSE_Texture) {
		.handle = ROSE__TextureCreate(image->pixels, image->width, image->height),
		.width  = image->width,
		.height = image->height,
	};
	
	rose__texture_count++;
	
	return texture;
}

void ROSE_TextureDestroy(ROSE_Texture* texture)
{
	ROSE_CHECK_ALIVE(true);
	
	if (texture == nullptr) {
		return;
	}
	
	SDL_ReleaseGPUTexture(rose__device, texture->handle);
	free(texture);
	
	rose__texture_count--;
}

