
/*
 *   Source [rose_internal.c]
 */

#define ROSE_DECLARE_GLOBALS
#include "rose_internal.h"

alignas(4) static constexpr uint8_t vert_code[] = {
	#embed "rose.vert.spv"
};

alignas(4) static constexpr uint8_t frag_code[] = {
	#embed "rose.frag.spv"
};

static constexpr size_t vert_size = sizeof(vert_code);
static constexpr size_t frag_size = sizeof(frag_code);

static SDL_GPUTransferBuffer* transfer_create(uint32_t);
static void                   transfer_write(SDL_GPUTransferBuffer*, const void*, uint32_t, bool);

SDL_GPUTexture* ROSE__TextureCreate(const uint32_t* pixels, const unsigned width, const unsigned height)
{
	ROSE_ASSERT(pixels != nullptr);
	ROSE_ASSERT(width != 0 && height != 0);
	ROSE_ASSERT(height <= UINT32_MAX / sizeof(uint32_t) / width);
	
	const uint32_t size = (uint32_t)((size_t)width * height * sizeof(uint32_t));
	
	const SDL_GPUTextureCreateInfo texture_info = {
		.type                 = SDL_GPU_TEXTURETYPE_2D,
		.format               = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
		.usage                = SDL_GPU_TEXTUREUSAGE_SAMPLER,
		.width                = width,
		.height               = height,
		.layer_count_or_depth = 1,
		.num_levels           = 1,
	};
	
	SDL_GPUTexture* texture;
	SDL_CHECK(texture = SDL_CreateGPUTexture(rose__device, &texture_info));
	
	SDL_GPUTransferBuffer* transfer = transfer_create(size);
	transfer_write(transfer, pixels, size, false);
	
	const SDL_GPUTextureTransferInfo source = {
		.transfer_buffer = transfer,
		.pixels_per_row  = width,
		.rows_per_layer  = height,
	};
	
	const SDL_GPUTextureRegion destination = {
		.texture = texture,
		.w       = width,
		.h       = height,
		.d       = 1,
	};
	
	SDL_GPUCommandBuffer* command_buffer;
	SDL_GPUCopyPass* copy_pass;
	SDL_CHECK(command_buffer = SDL_AcquireGPUCommandBuffer(rose__device));
	SDL_CHECK(copy_pass = SDL_BeginGPUCopyPass(command_buffer));
	SDL_UploadToGPUTexture(copy_pass, &source, &destination, false);
	SDL_EndGPUCopyPass(copy_pass);
	SDL_CHECK(SDL_SubmitGPUCommandBuffer(command_buffer));
	
	SDL_ReleaseGPUTransferBuffer(rose__device, transfer);
	
	return texture;
}

SDL_GPUBuffer* ROSE__VertexBufferCreate(const unsigned capacity)
{
	ROSE_ASSERT(capacity != 0);
	ROSE_ASSERT(capacity <= UINT32_MAX / sizeof(ROSE_Vertex2D));
	
	const SDL_GPUBufferCreateInfo buffer_info = {
		.usage = SDL_GPU_BUFFERUSAGE_VERTEX,
		.size  = (uint32_t)(capacity * sizeof(ROSE_Vertex2D)),
	};
	
	SDL_GPUBuffer* buffer;
	SDL_CHECK(buffer = SDL_CreateGPUBuffer(rose__device, &buffer_info));
	
	return buffer;
}

void ROSE__VertexBufferUpload(SDL_GPUBuffer* buffer, const ROSE_Vertex2D* vertices, const unsigned count)
{
	ROSE_ASSERT(buffer   != nullptr);
	ROSE_ASSERT(vertices != nullptr);
	ROSE_ASSERT(count != 0);
	ROSE_ASSERT(count <= UINT32_MAX / sizeof(ROSE_Vertex2D));
	
	const uint32_t size = (uint32_t)(count * sizeof(ROSE_Vertex2D));
	
	// Vertex uploads (such as text updated every frame) share one staging buffer that only grows.
	if (size > rose__upload_capacity) {
		const uint32_t doubled = (rose__upload_capacity <= UINT32_MAX / 2) ? rose__upload_capacity * 2 : UINT32_MAX;
		const uint32_t capacity = (size > doubled) ? size : doubled;
		SDL_ReleaseGPUTransferBuffer(rose__device, rose__upload_buffer);
		rose__upload_buffer = transfer_create(capacity);
		rose__upload_capacity = capacity;
	}
	
	// Cycling gives this write a fresh copy of the staging buffer if an earlier upload is still reading it.
	transfer_write(rose__upload_buffer, vertices, size, true);
	
	const SDL_GPUTransferBufferLocation source = {
		.transfer_buffer = rose__upload_buffer,
	};
	
	const SDL_GPUBufferRegion destination = {
		.buffer = buffer,
		.size   = size,
	};
	
	// Uploading runs on its own command buffer, so it may happen during a frame. Cycling gives the upload a fresh
	// copy of the buffer if it is still in use, so draws already recorded keep the vertices they were recorded with.
	SDL_GPUCommandBuffer* command_buffer;
	SDL_GPUCopyPass* copy_pass;
	SDL_CHECK(command_buffer = SDL_AcquireGPUCommandBuffer(rose__device));
	SDL_CHECK(copy_pass = SDL_BeginGPUCopyPass(command_buffer));
	SDL_UploadToGPUBuffer(copy_pass, &source, &destination, true);
	SDL_EndGPUCopyPass(copy_pass);
	SDL_CHECK(SDL_SubmitGPUCommandBuffer(command_buffer));
}

SDL_GPUShader* ROSE__ShaderCreate(const uint8_t* code, const size_t size, const SDL_GPUShaderStage stage, const uint32_t num_samplers, const uint32_t uniform_count)
{
	const SDL_GPUShaderCreateInfo info = {
		.code_size           = size,
		.code                = code,
		.entrypoint          = "main",
		.format              = SDL_GPU_SHADERFORMAT_SPIRV,
		.stage               = stage,
		.num_samplers        = num_samplers,
		.num_uniform_buffers = uniform_count,
	};
	
	SDL_GPUShader* shader;
	SDL_CHECK(shader = SDL_CreateGPUShader(rose__device, &info));
	
	return shader;
}

void ROSE__PipelinesCreate(void)
{
	static constexpr SDL_GPUPrimitiveType primitive_types[ROSE_PRIMITIVE_COUNT] = {
		[ROSE_TRIANGLES] = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
		[ROSE_LINES]     = SDL_GPU_PRIMITIVETYPE_LINELIST,
		[ROSE_POINTS]    = SDL_GPU_PRIMITIVETYPE_POINTLIST,
	};
	
	SDL_GPUShader* vertex_shader   = ROSE__ShaderCreate(vert_code, vert_size, SDL_GPU_SHADERSTAGE_VERTEX,   0, 1);
	SDL_GPUShader* fragment_shader = ROSE__ShaderCreate(frag_code, frag_size, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0);
	
	const SDL_GPUVertexBufferDescription vertex_buffer = {
		.slot       = 0,
		.pitch      = sizeof(ROSE_Vertex2D),
		.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
	};
	
	const SDL_GPUVertexAttribute vertex_attributes[] = {
		{ .location = 0, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, .offset = offsetof(ROSE_Vertex2D, x)     },
		{ .location = 1, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, .offset = offsetof(ROSE_Vertex2D, u)     },
		{ .location = 2, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, .offset = offsetof(ROSE_Vertex2D, color) },
	};
	
	const SDL_GPUColorTargetDescription color_target = {
		.format      = SDL_GetGPUSwapchainTextureFormat(rose__device, rose__window),
		.blend_state = {
			.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
			.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
			.color_blend_op        = SDL_GPU_BLENDOP_ADD,
			.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
			.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
			.alpha_blend_op        = SDL_GPU_BLENDOP_ADD,
			.enable_blend          = true,
		},
	};
	
	SDL_GPUGraphicsPipelineCreateInfo info = {
		.vertex_shader      = vertex_shader,
		.fragment_shader    = fragment_shader,
		.vertex_input_state = {
			.vertex_buffer_descriptions = &vertex_buffer,
			.num_vertex_buffers         = 1,
			.vertex_attributes          = vertex_attributes,
			.num_vertex_attributes      = SDL_arraysize(vertex_attributes),
		},
		.target_info = {
			.color_target_descriptions = &color_target,
			.num_color_targets         = 1,
		},
	};
	
	for (unsigned i = 0; i < ROSE_PRIMITIVE_COUNT; i++) {
		info.primitive_type = primitive_types[i];
		SDL_CHECK(rose__pipelines[i] = SDL_CreateGPUGraphicsPipeline(rose__device, &info));
	}
	
	SDL_ReleaseGPUShader(rose__device, vertex_shader);
	SDL_ReleaseGPUShader(rose__device, fragment_shader);
}

void ROSE__PipelineBind(const ROSE_Primitive primitive)
{
	ROSE_ASSERT((unsigned)primitive < ROSE_PRIMITIVE_COUNT);
	ROSE_ASSERT(rose__render_pass != nullptr);
	
	SDL_GPUGraphicsPipeline* pipeline = rose__pipelines[primitive];
	
	if (pipeline != rose__bound_pipeline) {
		SDL_BindGPUGraphicsPipeline(rose__render_pass, pipeline);
		rose__bound_pipeline = pipeline;
	}
}

unsigned ROSE__PrimitiveVertexCount(const ROSE_Primitive primitive)
{
	static constexpr unsigned vertex_counts[ROSE_PRIMITIVE_COUNT] = {
		[ROSE_TRIANGLES] = 3,
		[ROSE_LINES]     = 2,
		[ROSE_POINTS]    = 1,
	};
	
	ROSE_ASSERT((unsigned)primitive < ROSE_PRIMITIVE_COUNT);
	
	return vertex_counts[primitive];
}

void ROSE__Draw(SDL_GPUBuffer* buffer, const unsigned count, const ROSE_Primitive primitive, SDL_GPUTexture* texture, SDL_GPUSampler* sampler, ROSE_DrawUniforms uniforms)
{
	ROSE_ASSERT(buffer  != nullptr);
	ROSE_ASSERT(texture != nullptr);
	ROSE_ASSERT(sampler != nullptr);
	ROSE_ASSERT(count % ROSE__PrimitiveVertexCount(primitive) == 0);
	
	if (rose__render_pass == nullptr) {
		return;
	}
	
	uniforms.screen[0] = (float)rose__swapchain_width;
	uniforms.screen[1] = (float)rose__swapchain_height;
	
	const SDL_GPUBufferBinding buffer_binding = {
		.buffer = buffer,
	};
	
	const SDL_GPUTextureSamplerBinding sampler_binding = {
		.texture = texture,
		.sampler = sampler,
	};
	
	ROSE__PipelineBind(primitive);
	SDL_BindGPUVertexBuffers(rose__render_pass, 0, &buffer_binding, 1);
	SDL_BindGPUFragmentSamplers(rose__render_pass, 0, &sampler_binding, 1);
	SDL_PushGPUVertexUniformData(rose__command_buffer, 0, &uniforms, sizeof(uniforms));
	SDL_DrawGPUPrimitives(rose__render_pass, count, 1, 0, 0);
}

static SDL_GPUTransferBuffer* transfer_create(const uint32_t size)
{
	const SDL_GPUTransferBufferCreateInfo transfer_info = {
		.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
		.size  = size,
	};
	
	SDL_GPUTransferBuffer* transfer;
	SDL_CHECK(transfer = SDL_CreateGPUTransferBuffer(rose__device, &transfer_info));
	
	return transfer;
}

static void transfer_write(SDL_GPUTransferBuffer* transfer, const void* data, const uint32_t size, const bool cycle)
{
	void* mapped;
	SDL_CHECK(mapped = SDL_MapGPUTransferBuffer(rose__device, transfer, cycle));
	memcpy(mapped, data, size);
	SDL_UnmapGPUTransferBuffer(rose__device, transfer);
}

