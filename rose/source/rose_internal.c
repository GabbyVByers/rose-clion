
/*
 *   Source [rose_internal.c]
 */

#define ROSE_DECLARE_GLOBALS
#include "rose_internal.h"

alignas(4) static constexpr uint8_t rose__vert_code[] = {
	#embed "rose.vert.spv"
};

alignas(4) static constexpr uint8_t rose__frag_code[] = {
	#embed "rose.frag.spv"
};

static constexpr size_t rose__vert_size = sizeof(rose__vert_code);
static constexpr size_t rose__frag_size = sizeof(rose__frag_code);

SDL_GPUTexture* rose__texture_create(const uint32_t* pixels, const unsigned width, const unsigned height)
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
	
	const SDL_GPUTransferBufferCreateInfo transfer_info = {
		.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
		.size  = size,
	};
	
	SDL_GPUTransferBuffer* transfer;
	SDL_CHECK(transfer = SDL_CreateGPUTransferBuffer(rose__device, &transfer_info));
	
	void* mapped;
	SDL_CHECK(mapped = SDL_MapGPUTransferBuffer(rose__device, transfer, false));
	memcpy(mapped, pixels, size);
	SDL_UnmapGPUTransferBuffer(rose__device, transfer);
	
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

SDL_GPUShader* rose__shader_create(const uint8_t* code, const size_t size, const SDL_GPUShaderStage stage, const uint32_t num_samplers, const uint32_t num_uniform_buffers)
{
	const SDL_GPUShaderCreateInfo info = {
		.code_size           = size,
		.code                = code,
		.entrypoint          = "main",
		.format              = SDL_GPU_SHADERFORMAT_SPIRV,
		.stage               = stage,
		.num_samplers        = num_samplers,
		.num_uniform_buffers = num_uniform_buffers,
	};
	
	SDL_GPUShader* shader;
	SDL_CHECK(shader = SDL_CreateGPUShader(rose__device, &info));
	
	return shader;
}

void rose__pipelines_create(void)
{
	static constexpr SDL_GPUPrimitiveType primitive_types[ROSE_PRIMITIVE_COUNT] = {
		[ROSE_TRIANGLES] = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
		[ROSE_LINES]     = SDL_GPU_PRIMITIVETYPE_LINELIST,
		[ROSE_POINTS]    = SDL_GPU_PRIMITIVETYPE_POINTLIST,
	};
	
	SDL_GPUShader* vertex_shader   = rose__shader_create(rose__vert_code,   rose__vert_size,   SDL_GPU_SHADERSTAGE_VERTEX,   0, 1);
	SDL_GPUShader* fragment_shader = rose__shader_create(rose__frag_code, rose__frag_size, SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0);
	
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

void rose__pipeline_bind(const ROSE_Primitive primitive)
{
	ROSE_ASSERT((unsigned)primitive < ROSE_PRIMITIVE_COUNT);
	ROSE_ASSERT(rose__render_pass != nullptr);
	
	SDL_GPUGraphicsPipeline* pipeline = rose__pipelines[primitive];
	
	if (pipeline != rose__bound_pipeline) {
		SDL_BindGPUGraphicsPipeline(rose__render_pass, pipeline);
		rose__bound_pipeline = pipeline;
	}
}

unsigned rose__primitive_vertex_count(const ROSE_Primitive primitive)
{
	static constexpr unsigned vertex_counts[ROSE_PRIMITIVE_COUNT] = {
		[ROSE_TRIANGLES] = 3,
		[ROSE_LINES]     = 2,
		[ROSE_POINTS]    = 1,
	};
	
	ROSE_ASSERT((unsigned)primitive < ROSE_PRIMITIVE_COUNT);
	
	return vertex_counts[primitive];
}

