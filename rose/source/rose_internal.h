
/*
 *   Header [rose_internal.h]
 */

#ifndef ROSE_INTERNAL_HEADER_GUARD
#define ROSE_INTERNAL_HEADER_GUARD

#include "rose.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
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
do { if (rose__alive != (expected)) {                \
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

ROSE_GLOBAL(bool, rose__alive)
ROSE_GLOBAL(bool, rose__frame)
ROSE_GLOBAL(bool, rose__minimized)

ROSE_GLOBAL(SDL_Window*,           rose__window)
ROSE_GLOBAL(SDL_GPUDevice*,        rose__device)
ROSE_GLOBAL(SDL_GPUCommandBuffer*, rose__command_buffer)
ROSE_GLOBAL(SDL_GPUTexture*,       rose__swapchain_texture)
ROSE_GLOBAL(uint32_t,              rose__swapchain_width)
ROSE_GLOBAL(uint32_t,              rose__swapchain_height)
ROSE_GLOBAL(SDL_GPURenderPass*,    rose__render_pass)

static constexpr unsigned ROSE_PRIMITIVE_COUNT  = ROSE_POINTS + 1;
static constexpr unsigned ROSE_QUAD_VERTEX_COUNT = 6;

ROSE_GLOBAL(SDL_GPUGraphicsPipeline*, rose__pipelines[ROSE_PRIMITIVE_COUNT])
ROSE_GLOBAL(SDL_GPUGraphicsPipeline*, rose__bound_pipeline)
ROSE_GLOBAL(SDL_GPUSampler*,          rose__sampler)
ROSE_GLOBAL(SDL_GPUTexture*,          rose__white_texture)
ROSE_GLOBAL(SDL_GPUBuffer*,           rose__quad_buffer)

typedef struct ROSE_DrawUniforms {
	float tint[4];
	float uv_rect[4];
	float screen[2];
	float offset[2];
	float scale[2];
	float padding[2];
} ROSE_DrawUniforms;

typedef struct ROSE_Image {
	unsigned  width;
	unsigned  height;
	uint32_t* pixels;
} ROSE_Image;

typedef struct ROSE_Texture {
	SDL_GPUTexture* handle;
	unsigned        width;
	unsigned        height;
} ROSE_Texture;

typedef struct ROSE_Shape {
	SDL_GPUBuffer* buffer;
	unsigned       count;
} ROSE_Shape;

typedef struct ROSE_Sprite {
	ROSE_Texture* texture;
	unsigned      xpos;
	unsigned      ypos;
	unsigned      width;
	unsigned      height;
} ROSE_Sprite;

SDL_GPUTexture* ROSE__TextureCreate(const uint32_t* pixels, unsigned width, unsigned height);
SDL_GPUBuffer*  ROSE__VertexBufferCreate(const ROSE_Vertex2D* vertices, unsigned count);
SDL_GPUShader*  ROSE__ShaderCreate(const uint8_t* code, size_t size, SDL_GPUShaderStage stage, uint32_t num_samplers, uint32_t uniform_count);
void            ROSE__PipelinesCreate(void);
void            ROSE__PipelineBind(ROSE_Primitive primitive);
unsigned        ROSE__PrimitiveVertexCount(ROSE_Primitive primitive);
void            ROSE__Draw(SDL_GPUBuffer* buffer, unsigned count, ROSE_Primitive primitive, SDL_GPUTexture* texture, ROSE_DrawUniforms uniforms);

#endif /* ROSE_INTERNAL_HEADER_GUARD */

