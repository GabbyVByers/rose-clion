
/*
 *   Source [rose.c]
 */

#include "rose_internal.h"

void ROSE_Init(const char* title, const unsigned width, const unsigned height)
{
	ROSE_CHECK_ALIVE(false);
	
	ROSE_ASSERT(title != nullptr);
	ROSE_ASSERT(width  != 0 && width  <= INT_MAX);
	ROSE_ASSERT(height != 0 && height <= INT_MAX);
	
	#ifdef ROSE_DEBUG
	constexpr bool debug_mode = true;
	#else
	constexpr bool debug_mode = false;
	#endif
	
	SDL_CHECK(SDL_Init(SDL_INIT_VIDEO));
	SDL_CHECK(rose__window = SDL_CreateWindow(title, (int)width, (int)height, 0));
	SDL_CHECK(rose__device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, debug_mode, nullptr));
	SDL_CHECK(SDL_ClaimWindowForGPUDevice(rose__device, rose__window));
	
	ROSE__PipelinesCreate();
	
	SDL_GPUSamplerCreateInfo sampler_info = {
		.min_filter     = SDL_GPU_FILTER_NEAREST,
		.mag_filter     = SDL_GPU_FILTER_NEAREST,
		.mipmap_mode    = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
		.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
		.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
		.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
	};
	
	SDL_CHECK(rose__nearest_sampler = SDL_CreateGPUSampler(rose__device, &sampler_info));
	
	sampler_info.min_filter = SDL_GPU_FILTER_LINEAR;
	sampler_info.mag_filter = SDL_GPU_FILTER_LINEAR;
	
	SDL_CHECK(rose__linear_sampler = SDL_CreateGPUSampler(rose__device, &sampler_info));
	
	constexpr uint32_t white = 0xFFFFFFFF;
	rose__white_texture = ROSE__TextureCreate(&white, 1, 1);
	
	static constexpr ROSE_Vertex2D quad[ROSE_QUAD_VERTEX_COUNT] = {
		{ .x = 0.0f, .y = 0.0f, .u = 0.0f, .v = 0.0f, .color = { 1.0f, 1.0f, 1.0f, 1.0f } },
		{ .x = 1.0f, .y = 0.0f, .u = 1.0f, .v = 0.0f, .color = { 1.0f, 1.0f, 1.0f, 1.0f } },
		{ .x = 1.0f, .y = 1.0f, .u = 1.0f, .v = 1.0f, .color = { 1.0f, 1.0f, 1.0f, 1.0f } },
		{ .x = 0.0f, .y = 0.0f, .u = 0.0f, .v = 0.0f, .color = { 1.0f, 1.0f, 1.0f, 1.0f } },
		{ .x = 1.0f, .y = 1.0f, .u = 1.0f, .v = 1.0f, .color = { 1.0f, 1.0f, 1.0f, 1.0f } },
		{ .x = 0.0f, .y = 1.0f, .u = 0.0f, .v = 1.0f, .color = { 1.0f, 1.0f, 1.0f, 1.0f } },
	};
	
	rose__quad_buffer = ROSE__VertexBufferCreate(ROSE_QUAD_VERTEX_COUNT);
	ROSE__VertexBufferUpload(rose__quad_buffer, quad, ROSE_QUAD_VERTEX_COUNT);
	
	rose__alive = true;
}

void ROSE_Quit(void)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	ROSE_ASSERT(rose__texture_count == 0);
	ROSE_ASSERT(rose__shape_count   == 0);
	ROSE_ASSERT(rose__sprite_count  == 0);
	ROSE_ASSERT(rose__font_count    == 0);
	ROSE_ASSERT(rose__text_count    == 0);
	
	SDL_CHECK(SDL_WaitForGPUIdle(rose__device));
	SDL_ReleaseGPUTransferBuffer(rose__device, rose__upload_buffer);
	SDL_ReleaseGPUBuffer(rose__device, rose__quad_buffer);
	SDL_ReleaseGPUTexture(rose__device, rose__white_texture);
	SDL_ReleaseGPUSampler(rose__device, rose__nearest_sampler);
	SDL_ReleaseGPUSampler(rose__device, rose__linear_sampler);
	
	for (unsigned i = 0; i < ROSE_PRIMITIVE_COUNT; i++) {
		SDL_ReleaseGPUGraphicsPipeline(rose__device, rose__pipelines[i]);
		rose__pipelines[i] = nullptr;
	}
	
	SDL_ReleaseWindowFromGPUDevice(rose__device, rose__window);
	SDL_DestroyGPUDevice(rose__device);
	SDL_DestroyWindow(rose__window);
	SDL_Quit();
	
	rose__window            = nullptr;
	rose__device            = nullptr;
	rose__command_buffer    = nullptr;
	rose__swapchain_texture = nullptr;
	rose__swapchain_width   = 0;
	rose__swapchain_height  = 0;
	rose__render_pass       = nullptr;
	rose__bound_pipeline    = nullptr;
	rose__nearest_sampler   = nullptr;
	rose__linear_sampler    = nullptr;
	rose__white_texture     = nullptr;
	rose__quad_buffer       = nullptr;
	rose__upload_buffer     = nullptr;
	rose__upload_capacity   = 0;
	rose__minimized         = false;
	rose__alive             = false;
}

void ROSE_WindowVSync(const bool vsync)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
	
	if (!vsync) {
		if (SDL_WindowSupportsGPUPresentMode(rose__device, rose__window, SDL_GPU_PRESENTMODE_MAILBOX)) {
			mode = SDL_GPU_PRESENTMODE_MAILBOX;
		}
		else if (SDL_WindowSupportsGPUPresentMode(rose__device, rose__window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
			mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		}
	}
	
	SDL_CHECK(SDL_SetGPUSwapchainParameters(rose__device, rose__window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode));
}

bool ROSE_WindowMinimized(void)
{
	ROSE_CHECK_ALIVE(true);
	
	return rose__minimized;
}

bool ROSE_WindowIsOpen(void)
{
	ROSE_CHECK_ALIVE(true);
	
	bool open = true;
	SDL_Event event;
	
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
			open = false;
		}
	}
	
	rose__minimized = (SDL_GetWindowFlags(rose__window) & SDL_WINDOW_MINIMIZED) != 0;
	
	return open;
}

void ROSE_FrameClear(const ROSE_Color color)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	if (rose__minimized) {
		SDL_Delay(10);
	}
	
	SDL_CHECK(rose__command_buffer = SDL_AcquireGPUCommandBuffer(rose__device));
	SDL_CHECK(SDL_WaitAndAcquireGPUSwapchainTexture(rose__command_buffer, rose__window, &rose__swapchain_texture, &rose__swapchain_width, &rose__swapchain_height));
	
	if (rose__swapchain_texture != nullptr) {
		const SDL_GPUColorTargetInfo target = {
			.texture     = rose__swapchain_texture,
			.clear_color = { .r = color.r, .g = color.g, .b = color.b, .a = color.a },
			.load_op     = SDL_GPU_LOADOP_CLEAR,
			.store_op    = SDL_GPU_STOREOP_STORE,
		};
		
		SDL_CHECK(rose__render_pass = SDL_BeginGPURenderPass(rose__command_buffer, &target, 1, nullptr));
	}
	
	rose__frame = true;
}

void ROSE_FrameRender(void)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(true);
	
	if (rose__render_pass != nullptr) {
		SDL_EndGPURenderPass(rose__render_pass);
		rose__render_pass    = nullptr;
		rose__bound_pipeline = nullptr;
	}
	
	SDL_CHECK(SDL_SubmitGPUCommandBuffer(rose__command_buffer));
	rose__command_buffer    = nullptr;
	rose__swapchain_texture = nullptr;
	
	rose__frame = false;
}

