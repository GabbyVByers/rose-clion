
/*
 *   Source [rose_image.c]
 */

#include "rose_internal.h"

ROSE_Image* ROSE_ImageCreate(const u32 width, const u32 height)
{
	ROSE_Image* image = calloc(1, sizeof(ROSE_Image));
	
	if (image == nullptr) {
		ROSE_SetError(ROSE_OUT_OF_MEMORY);
		return nullptr;
	}
	
	if ((width != 0) && (height != 0)) {
		const usize count = width * height;
		image->pixels = calloc(count, sizeof(u32));
		
		if (image->pixels == nullptr) {
			ROSE_SetError(ROSE_OUT_OF_MEMORY);
			free(image);
			return nullptr;
		}
	}
	
	
	return image;
}

void ROSE_ImageDestroy(ROSE_Image* image)
{
	if (image == nullptr) {
		return;
	}
	
	if (image->pixels != nullptr) {
		free(image->pixels);
	}
	
	image->width  = 0;
	image->height = 0;
	image->pixels = nullptr;
	
	free(image);
}

ROSE_Image* ROSE_ImageLoadPNG(const char* path)
{
	
}

void ROSE_ImageSavePNG(ROSE_Image* image, const char* path)
{
	
}

void ROSE_ImageGetPixel(ROSE_Image* image, u32 xpos, u32 ypos, ROSE_Color* color)
{
	
}

void ROSE_ImageSetPixel(ROSE_Image* image, u32 xpos, u32 ypos, ROSE_Color color)
{
	
}

void ROSE_ImageFillColor(ROSE_Image* image, ROSE_Color color)
{
	
}

void ROSE_ImageResize(ROSE_Image* image, u32 width, u32 height)
{
	
}

void ROSE_ImageSize(ROSE_Image* image, u32* width, u32* height)
{
	
}

u32* ROSE_ImageCopyPixels(ROSE_Image* image)
{
	
}

