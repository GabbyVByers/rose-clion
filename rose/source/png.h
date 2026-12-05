
/*
 *   Header [png.h]
 */

#ifndef PNG_DECODER_ENCODER_HEADER_GUARD
#define PNG_DECODER_ENCODER_HEADER_GUARD

/***************** Light-Weight Zero-Dependency PNG Decoder & Encoder (C23) *****************
 * 
 * Both 'png_decode()' and 'png_encode()' return zero on success.
 * A nonzero return code may be passed to 'png_error()' to receive an error description.
 * On failure, outputs are left unmodified.
 * 
 * Decoder only supports 8-bit non-interlaced RGB or RGBA images.
 * Caller is responsible for freeing memory allocated in the returned image (using 'free()').
 * Encoder writes an image as 8-bit RGBA, overwriting any existing file at 'path'.
 * 
 * Position (0, 0) is the image's top-left corner.
 * Images are stored in memory such that indexing is done using '(y * width) + x'.
 * Each pixel is an unsigned 32 bit integer in the form '0xAABBGGRR'.
 * 
 */

#include <stdint.h>

enum {
	PNG_SUCCESS = 0,
	PNG_ERROR_OUT_OF_MEMORY,
	PNG_ERROR_INVALID_ARGUMENTS,
	PNG_ERROR_FILE_CANT_OPEN,
	PNG_ERROR_FILE_CANT_READ,
	PNG_ERROR_BAD_SIGNATURE,
	PNG_ERROR_UNSUPPORTED,
	PNG_ERROR_TOO_LARGE,
	PNG_ERROR_CORRUPT,
	PNG_ERROR_BAD_CRC,
	PNG_ERROR_BAD_ADLER,
	PNG_ERROR_FILE_CANT_WRITE,
	PNG_ERROR_ZERO_DIMENSIONS,
};

[[nodiscard]] int png_decode(const char* path, uint32_t** pixels, uint32_t* width, uint32_t* height);
[[nodiscard]] int png_encode(const char* path, const uint32_t* pixels, uint32_t width, uint32_t height);
[[nodiscard]] const char* png_error(int status);

#endif /* PNG_DECODER_ENCODER_HEADER_GUARD */

