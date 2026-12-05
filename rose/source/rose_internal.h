
/*
 *   Header [rose_internal.h]
 */

#ifndef ROSE_INTERNAL_HEADER_GUARD
#define ROSE_INTERNAL_HEADER_GUARD

#include "rose.h"

#include "SDL3/SDL.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#ifdef NDEBUG
#ifndef ROSE_RELEASE
#define ROSE_RELEASE
#endif
#else
#ifndef ROSE_DEBUG
#define ROSE_DEBUG
#endif
#endif

#define SDL_CHECK(expr)                              \
do { if (!((expr))) {                                \
	fprintf(stderr, "> SDL CHECK FAILED\n");         \
	fprintf(stderr, "> EXPR: %s\n", #expr);          \
	fprintf(stderr, "> MSSG: %s\n", SDL_GetError()); \
	fprintf(stderr, "> FILE: %s\n", __FILE_NAME__);  \
	fprintf(stderr, "> LINE: %d\n", __LINE__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)

#define ROSE_CHECK_ALIVE(expected)                   \
do { if (rose__init != (expected)) {                \
	fprintf(stderr, "> ROSE CALL ORDER VIOLATED\n"); \
	fprintf(stderr, "> FUNC: %s\n", __func__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)

#define ROSE_CHECK_FRAME(expected)                   \
do { if (rose__frame != (expected)) {                \
	fprintf(stderr, "> ROSE CALL ORDER VIOLATED\n"); \
	fprintf(stderr, "> FUNC: %s\n", __func__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)

#define ROSE_ASSERT(expr)                            \
do { if (!((expr))) {                                \
	fprintf(stderr, "> ROSE ASSERT VIOLATED\n");     \
	fprintf(stderr, "> EXPR: %s\n", #expr);          \
	fprintf(stderr, "> FUNC: %s\n", __func__);       \
	fprintf(stderr, "> FILE: %s\n", __FILE_NAME__);  \
	fprintf(stderr, "> LINE: %d\n", __LINE__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)

#ifdef ROSE_DECLARE_GLOBALS
#define ROSE_GLOBAL(type, name) type name = {};
#else
#define ROSE_GLOBAL(type, name) extern type name;
#endif

ROSE_GLOBAL(bool, rose__init)
ROSE_GLOBAL(bool, rose__frame)
ROSE_GLOBAL(bool, rose__minimized)
ROSE_GLOBAL(ROSE_ERRNO, rose__errno)

ROSE_GLOBAL(SDL_Window*,           rose__window)
ROSE_GLOBAL(SDL_GPUDevice*,        rose__device)
ROSE_GLOBAL(SDL_GPUCommandBuffer*, rose__command_buffer)
ROSE_GLOBAL(SDL_GPUTexture*,       rose__swapchain_texture)

typedef struct ROSE_Image {
	u32  width;
	u32  height;
	u32* pixels;
} ROSE_Image;

#endif /* ROSE_INTERNAL_HEADER_GUARD */

