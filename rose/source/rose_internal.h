
/*
 *   Header [rose_internal.h]
 */

#ifndef ROSE_INTERNAL_HEADER_GUARD
#define ROSE_INTERNAL_HEADER_GUARD

#include "rose.h"
#include "png.h"
#include "font.h"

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

#define PNG_CHECK(expr)                                                    \
do { const int check_status = (expr); if (check_status != PNG_SUCCESS) {   \
	fprintf(stderr, "> PNG CHECK FAILED\n");                               \
	fprintf(stderr, "> EXPR: %s\n", #expr);                                \
	fprintf(stderr, "> MSSG: %s\n", png_error(check_status));              \
	fprintf(stderr, "> FILE: %s\n", __FILE_NAME__);                        \
	fprintf(stderr, "> LINE: %d\n", __LINE__);                             \
	exit(EXIT_FAILURE);                                                    \
}} while (0)

#define FONT_CHECK(expr)                                                   \
do { const int check_status = (expr); if (check_status != FONT_SUCCESS) {  \
	fprintf(stderr, "> FONT CHECK FAILED\n");                              \
	fprintf(stderr, "> EXPR: %s\n", #expr);                                \
	fprintf(stderr, "> MSSG: %s\n", font_error(check_status));             \
	fprintf(stderr, "> FILE: %s\n", __FILE_NAME__);                        \
	fprintf(stderr, "> LINE: %d\n", __LINE__);                             \
	exit(EXIT_FAILURE);                                                    \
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
ROSE_GLOBAL(SDL_GPUSampler*,          rose__nearest_sampler)
ROSE_GLOBAL(SDL_GPUSampler*,          rose__linear_sampler)
ROSE_GLOBAL(SDL_GPUTexture*,          rose__white_texture)
ROSE_GLOBAL(SDL_GPUBuffer*,           rose__quad_buffer)
ROSE_GLOBAL(SDL_GPUTransferBuffer*,   rose__upload_buffer)
ROSE_GLOBAL(uint32_t,                 rose__upload_capacity)

ROSE_GLOBAL(unsigned, rose__texture_count)
ROSE_GLOBAL(unsigned, rose__shape_count)
ROSE_GLOBAL(unsigned, rose__sprite_count)
ROSE_GLOBAL(unsigned, rose__font_count)
ROSE_GLOBAL(unsigned, rose__text_count)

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
	const ROSE_Texture* texture;
	unsigned            xpos;
	unsigned            ypos;
	unsigned            width;
	unsigned            height;
} ROSE_Sprite;

static constexpr unsigned ROSE_FONT_GLYPH_COUNT = 256;

typedef struct ROSE_Glyph {
	unsigned x;
	unsigned y;
	unsigned width;
	unsigned height;
	int      xoff;
	int      yoff;
	float    advance;
	uint32_t index;
} ROSE_Glyph;

typedef struct ROSE_Font {
	font_t*      face;
	ROSE_Texture atlas;
	ROSE_Glyph   glyphs[ROSE_FONT_GLYPH_COUNT];
	ROSE_Glyph   missing;
	float        scale;
	int          ascent;
	int          descent;
	int          line_height;
	unsigned     texts;
} ROSE_Font;

typedef struct ROSE_Text {
	ROSE_Font*     font;
	SDL_GPUBuffer* buffer;
	unsigned       capacity;
	unsigned       count;
	unsigned       width;
	unsigned       height;
} ROSE_Text;

SDL_GPUTexture* ROSE__TextureCreate(const uint32_t* pixels, unsigned width, unsigned height);
SDL_GPUBuffer*  ROSE__VertexBufferCreate(unsigned capacity);
void            ROSE__VertexBufferUpload(SDL_GPUBuffer* buffer, const ROSE_Vertex2D* vertices, unsigned count);
SDL_GPUShader*  ROSE__ShaderCreate(const uint8_t* code, size_t size, SDL_GPUShaderStage stage, uint32_t num_samplers, uint32_t uniform_count);
void            ROSE__PipelinesCreate(void);
void            ROSE__PipelineBind(ROSE_Primitive primitive);
unsigned        ROSE__PrimitiveVertexCount(ROSE_Primitive primitive);
void            ROSE__Draw(SDL_GPUBuffer* buffer, unsigned count, ROSE_Primitive primitive, SDL_GPUTexture* texture, SDL_GPUSampler* sampler, ROSE_DrawUniforms uniforms);

#endif /* ROSE_INTERNAL_HEADER_GUARD */

