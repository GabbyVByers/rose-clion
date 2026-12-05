
/*
 *   Source [rose_image.c]
 */

#include "rose_internal.h"

ROSE_Image* ROSE_ImageCreate(const unsigned width, const unsigned height)
{
	ROSE_Image* image = calloc(1, sizeof(ROSE_Image));
	
	uint32_t* pixels = nullptr;
	const size_t count = width * height;
	
	if (count != 0) {
		pixels = malloc(count * sizeof(uint32_t));
		memset(pixels, 0xFF, count * sizeof(uint32_t));
	}
	
	image->width  = width;
	image->height = height;
	image->pixels = pixels;
	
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
	
	free(image);
}

ROSE_Image* ROSE_ImageLoadPNG(const char* path)
{
	return nullptr;
}

void ROSE_ImageSavePNG(ROSE_Image* image, const char* path)
{
	
}

void ROSE_ImageGetPixel(ROSE_Image* image, unsigned xpos, unsigned ypos, ROSE_Color* color)
{
	
}

void ROSE_ImageSetPixel(ROSE_Image* image, unsigned xpos, unsigned ypos, ROSE_Color color)
{
	
}

void ROSE_ImageFillColor(ROSE_Image* image, ROSE_Color color)
{
	uint8_t r = (uint8_t)(color.r * 255.5f);
	uint8_t g = (uint8_t)(color.g * 255.5f);
	uint8_t b = (uint8_t)(color.b * 255.5f);
	uint8_t a = (uint8_t)(color.a * 255.5f);

	uInt32 pixel =
		((uInt32)r)       |
		((uInt32)g <<  8) |
		((uInt32)b << 16) |
		((uInt32)a << 24);

	for (uInt32 y = 0; y < image->height; y++) {
		for (uInt32 x = 0; x < image->width; x++) {
			uInt32 i = (y * image->width) + x;
			image->pixels[i] = pixel;
		}
	}
}

void ROSE_ImageResize(ROSE_Image* image, unsigned width, unsigned height)
{
	ROSE_ASSERT(image != nullptr);
	
}

void ROSE_ImageSize(const ROSE_Image* image, unsigned* width, unsigned* height)
{
	ROSE_ASSERT(image != nullptr);
	
	if (width  != nullptr) *width  = image->width;
	if (height != nullptr) *height = image->height;
}

uint32_t* ROSE_ImageCopyPixels(const ROSE_Image* image)
{
	ROSE_ASSERT(image != nullptr);
	
	const size_t count = image->width * image->height;
	
	if (count == 0) {
		return nullptr;
	}
	
	uint32_t* pixels = malloc(count * sizeof(uint32_t));
	memcpy(pixels, image->pixels, count * sizeof(uint32_t));
	
	return pixels;
}

