
/*
 *   Source [rose.c]
 */

#include "rose_internal.h"

bool ROSE_Init(const char* title, const u32 width, const u32 height)
{
	ROSE_CHECK_ALIVE(false);
	
	ROSE_ASSERT(title != nullptr);
	ROSE_ASSERT((width  != 0) && (width  <= INT_MAX));
	ROSE_ASSERT((height != 0) && (height <= INT_MAX));
	
	bool debug_mode = false;
	#ifdef ROSE_DEBUG
	debug_mode = true;
	#endif
	
	SDL_CHECK(SDL_Init(SDL_INIT_VIDEO));
	SDL_CHECK(rose__window = SDL_CreateWindow(title, (int)width, (int)height, 0));
	SDL_CHECK(rose__device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, debug_mode, nullptr));
	SDL_CHECK(SDL_ClaimWindowForGPUDevice(rose__device, rose__window));
	
	rose__init = true;
}

void ROSE_Quit(void)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	SDL_ReleaseWindowFromGPUDevice(rose__device, rose__window);
	SDL_DestroyGPUDevice(rose__device);
	SDL_DestroyWindow(rose__window);
	
	SDL_Quit();
	
	rose__init = false;
	rose__frame = false;
	rose__minimized  = false;
	
	rose__window            = nullptr;
	rose__device            = nullptr;
	rose__command_buffer    = nullptr;
	rose__swapchain_texture = nullptr;
}

void ROSE_WindowVSync(const bool vsync)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(false);
	
	SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
	
	if (!vsync) {
		if (SDL_WindowSupportsGPUPresentMode(rose__device, rose__window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
			mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		} else if (SDL_WindowSupportsGPUPresentMode(rose__device, rose__window, SDL_GPU_PRESENTMODE_MAILBOX)) {
			mode = SDL_GPU_PRESENTMODE_MAILBOX;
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
	SDL_CHECK(SDL_WaitAndAcquireGPUSwapchainTexture(rose__command_buffer, rose__window, &rose__swapchain_texture, nullptr, nullptr));
	
	if (rose__swapchain_texture != nullptr) {
		const SDL_GPUColorTargetInfo target = {
			.texture     = rose__swapchain_texture,
			.clear_color = { color.r, color.g, color.b, color.a },
			.load_op     = SDL_GPU_LOADOP_CLEAR,
			.store_op    = SDL_GPU_STOREOP_STORE,
		};
		
		SDL_GPURenderPass* pass;
		SDL_CHECK(pass = SDL_BeginGPURenderPass(rose__command_buffer, &target, 1, nullptr));
		SDL_EndGPURenderPass(pass);
	}
	
	rose__frame = true;
}

void ROSE_FrameRender(void)
{
	ROSE_CHECK_ALIVE(true);
	ROSE_CHECK_FRAME(true);
	
	SDL_CHECK(SDL_SubmitGPUCommandBuffer(rose__command_buffer));
	rose__command_buffer    = nullptr;
	rose__swapchain_texture = nullptr;
	
	rose__frame = false;
}

void ROSE_SetError(const ROSE_ERRNO code)
{
	rose__errno = code;
}

const char* ROSE_GetError(void)
{
	
}
