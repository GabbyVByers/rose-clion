
/*
 *   Source [rose_shape.c]
 */

#include "rose_internal.h"

ROSE_Shape* ROSE_ShapeCreate(const ROSE_Vertex2D* vertices, const unsigned count)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	ROSE_ASSERT(vertices != nullptr);
	ROSE_ASSERT(count != 0);
	
	ROSE_Shape* shape = malloc(sizeof(ROSE_Shape));
	ROSE_ASSERT(shape != nullptr);
	
	*shape = (ROSE_Shape) {
		.buffer = ROSE__VertexBufferCreate(count),
		.count  = count,
	};
	
	ROSE__VertexBufferUpload(shape->buffer, vertices, count);
	
	rose__shape_count++;
	
	return shape;
}

void ROSE_ShapeDestroy(ROSE_Shape* shape)
{
	ROSE_CHECK_ALIVE(true);
	
	if (shape == nullptr) {
		return;
	}
	
	SDL_ReleaseGPUBuffer(rose__device, shape->buffer);
	free(shape);
	
	rose__shape_count--;
}

void ROSE_ShapeDraw(const ROSE_Shape* shape, const float xpos, const float ypos, const float scale, const ROSE_Color color, const ROSE_Texture* texture, const ROSE_Primitive primitive)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(true);
	
	ROSE_ASSERT(shape != nullptr);
	
	const ROSE_DrawUniforms uniforms = {
		.tint    = { color.r, color.g, color.b, color.a },
		.uv_rect = { 0.0f, 0.0f, 1.0f, 1.0f },
		.offset  = { xpos, ypos },
		.scale   = { scale, scale },
	};
	
	SDL_GPUTexture* handle = (texture != nullptr) ? texture->handle : rose__white_texture;
	
	ROSE__Draw(shape->buffer, shape->count, primitive, handle, rose__nearest_sampler, uniforms);
}

