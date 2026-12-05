
/*
 *   Source [rose_image.c]
 */

#include "rose_internal.h"
#include "png.h"

ROSE_Image* ROSE_ImageCreate(const unsigned width, const unsigned height)
{
	ROSE_Image* image = calloc(1, sizeof(ROSE_Image));
	
	uint32_t* pixels = nullptr;
	const size_t count = width * height;
	
	if (count != 0) {
		pixels = malloc(count * sizeof(uint32_t));
		memset(pixels, 0xFF, count * sizeof(uint32_t));
	}
	
	*image = (ROSE_Image) {
		.width  = width,
		.height = height,
		.pixels = pixels,
	};
	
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
	ROSE_ASSERT(path != nullptr);
	
	ROSE_Image* image = calloc(1, sizeof(ROSE_Image));
	
	uint32_t  width  = {};
	uint32_t  height = {};
	uint32_t* pixels = nullptr;
	
	ROSE_ASSERT(png_decode(path, &pixels, &width, &height) == PNG_SUCCESS);
	
	*image = (ROSE_Image) {
		.width  = width,
		.height = height,
		.pixels = pixels,
	};
	
	return image;
}

void ROSE_ImageSavePNG(const ROSE_Image* image, const char* path)
{
	ROSE_ASSERT(image != nullptr);
	ROSE_ASSERT(path  != nullptr);
	
	const unsigned width  = image->width;
	const unsigned height = image->height;
	uint32_t* pixels      = image->pixels;
	
	ROSE_ASSERT(png_encode(path, pixels, width, height) == PNG_SUCCESS);
}

ROSE_Color ROSE_ImageGetPixel(const ROSE_Image* image, const unsigned xpos, const unsigned ypos)
{
	ROSE_ASSERT(image != nullptr);
	
	ROSE_ASSERT(xpos < image->width);
	ROSE_ASSERT(ypos < image->height);
	
	const size_t index = (ypos * image->width) + xpos;
	const uint32_t pixel = image->pixels[index];
	
	const float r = (float)(uint8_t) pixel       / 255.0f;
	const float g = (float)(uint8_t)(pixel >>  8) / 255.0f;
	const float b = (float)(uint8_t)(pixel >> 16) / 255.0f;
	const float a = (float)(uint8_t)(pixel >> 24) / 255.0f;
	
	return (ROSE_Color) {
		.r = r,
		.g = g,
		.b = b,
		.a = a,
	};
}

void ROSE_ImageSetPixel(const ROSE_Image* image, const unsigned xpos, const unsigned ypos, const ROSE_Color color)
{
	ROSE_ASSERT(image != nullptr);
	
	ROSE_ASSERT(xpos < image->width);
	ROSE_ASSERT(ypos < image->height);
	
	const uint8_t r = (uint8_t)(color.r * 255.0f);
	const uint8_t g = (uint8_t)(color.g * 255.0f);
	const uint8_t b = (uint8_t)(color.b * 255.0f);
	const uint8_t a = (uint8_t)(color.a * 255.0f);
	
	const uint32_t pixel =
		 (uint32_t)r        |
		((uint32_t)g <<  8) |
		((uint32_t)b << 16) |
		((uint32_t)a << 24);
	
	const size_t index = ypos * image->width + xpos;
	image->pixels[index] = pixel;
}

void ROSE_ImageFillColor(const ROSE_Image* image, const ROSE_Color color)
{
	ROSE_ASSERT(image != nullptr);
	
	const uint8_t r = (uint8_t)(color.r * 255.0f);
	const uint8_t g = (uint8_t)(color.g * 255.0f);
	const uint8_t b = (uint8_t)(color.b * 255.0f);
	const uint8_t a = (uint8_t)(color.a * 255.0f);
	
	const uint32_t pixel =
		((uint32_t)r)       |
		((uint32_t)g <<  8) |
		((uint32_t)b << 16) |
		((uint32_t)a << 24);
	
	for (unsigned y = 0; y < image->height; y++) {
		for (unsigned x = 0; x < image->width; x++) {
			const size_t i = (y * image->width) + x;
			image->pixels[i] = pixel;
		}
	}
}

void ROSE_ImageResize(ROSE_Image* image, const unsigned width, const unsigned height)
{
	ROSE_ASSERT(image != nullptr);
	
	const size_t count = width * height;
	uint32_t* pixels = nullptr;
	
	if (count != 0) {
		pixels = malloc(count * sizeof(uint32_t));
		memset(pixels, 255, count * sizeof(uint32_t));
	}
	
	const bool copy =
		(pixels != nullptr) &&
		(image->pixels != nullptr);
	
	if (copy) {
		const unsigned copy_width  = (width < image->width)   ? width  : image->width;
		const unsigned copy_height = (height < image->height) ? height : image->height;
		
		for (unsigned y = 0; y < copy_height; y++) {
			const size_t src_index = y * image->width;
			const size_t dst_index = y * width;
			const size_t copy_size = copy_width * sizeof(uint32_t);
			memcpy(pixels + dst_index, image->pixels + src_index, copy_size);
		}
	}
	
	if (image->pixels != nullptr) {
		free(image->pixels);
	}
	
	*image = (ROSE_Image) {
		.width  = width,
		.height = height,
		.pixels = pixels,
	};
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

