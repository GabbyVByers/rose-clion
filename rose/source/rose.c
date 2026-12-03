
/*
 *   Source [rose.c]
 */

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

#define ROSE_CHECK_INIT(expected)                    \
do { if (rose_init != (expected)) {                  \
	fprintf(stderr, "> ROSE CALL ORDER VIOLATED\n"); \
	fprintf(stderr, "> FUNC: %s\n", __func__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)

#define ROSE_CHECK_FRAME(expected)                   \
do { if (rose_frame != (expected)) {                 \
	fprintf(stderr, "> ROSE CALL ORDER VIOLATED\n"); \
	fprintf(stderr, "> FUNC: %s\n", __func__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)

#ifdef ROSE_RELEASE
#define ROSE_ASSERT(expr) ((void)0)
#else
#define ROSE_ASSERT(expr)                            \
do { if (!((expr))) {                                \
	fprintf(stderr, "> ROSE ASSERT VIOLATED\n");     \
	fprintf(stderr, "> EXPR: %s\n", #expr);          \
	fprintf(stderr, "> FUNC: %s\n", __func__);       \
	fprintf(stderr, "> FILE: %s\n", __FILE_NAME__);  \
	fprintf(stderr, "> LINE: %d\n", __LINE__);       \
	exit(EXIT_FAILURE);                              \
}} while (0)
#endif

static bool rose_init  = false;
static bool rose_frame = false;
static bool minimized  = false;

static SDL_Window*           window            = nullptr;
static SDL_GPUDevice*        device            = nullptr;
static SDL_GPUCommandBuffer* command_buffer    = nullptr;
static SDL_GPUTexture*       swapchain_texture = nullptr;

void ROSE_Init(const char* title, const unsigned width, const unsigned height)
{
	ROSE_CHECK_INIT(false);
	
	ROSE_ASSERT(title != nullptr);
	ROSE_ASSERT((width  != 0) && (width  <= INT_MAX));
	ROSE_ASSERT((height != 0) && (height <= INT_MAX));
	
	bool debug_mode = false;
	#ifdef ROSE_DEBUG
	debug_mode = true;
	#endif
	
	SDL_CHECK(SDL_Init(SDL_INIT_VIDEO));
	SDL_CHECK(window = SDL_CreateWindow(title, (int)width, (int)height, 0));
	SDL_CHECK(device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, debug_mode, nullptr));
	SDL_CHECK(SDL_ClaimWindowForGPUDevice(device, window));
	
	rose_init = true;
}

void ROSE_Quit(void)
{
	ROSE_CHECK_INIT(true);
	ROSE_CHECK_FRAME(false);
	
	SDL_ReleaseWindowFromGPUDevice(device, window);
	SDL_DestroyGPUDevice(device);
	SDL_DestroyWindow(window);
	
	SDL_Quit();
	
	rose_init  = false;
	rose_frame = false;
	minimized  = false;
	
	window            = nullptr;
	device            = nullptr;
	command_buffer    = nullptr;
	swapchain_texture = nullptr;
}

void ROSE_WindowVSync(const bool vsync)
{
	ROSE_CHECK_INIT(true);
	ROSE_CHECK_FRAME(false);
	
	SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
	
	if (!vsync) {
		if (SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
			mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		} else if (SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_MAILBOX)) {
			mode = SDL_GPU_PRESENTMODE_MAILBOX;
		}
	}
	
	SDL_CHECK(SDL_SetGPUSwapchainParameters(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode));
}

bool ROSE_WindowMinimized(void)
{
	ROSE_CHECK_INIT(true);
	
	return minimized;
}

bool ROSE_WindowIsOpen(void)
{
	ROSE_CHECK_INIT(true);
	
	bool open = true;
	SDL_Event event;
	
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
			open = false;
		}
	}
	
	minimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
	
	return open;
}

void ROSE_FrameClear(const ROSE_Color color)
{
	ROSE_CHECK_INIT(true);
	ROSE_CHECK_FRAME(false);
	
	if (minimized) {
		SDL_Delay(10);
	}
	
	SDL_CHECK(command_buffer = SDL_AcquireGPUCommandBuffer(device));
	SDL_CHECK(SDL_WaitAndAcquireGPUSwapchainTexture(command_buffer, window, &swapchain_texture, nullptr, nullptr));
	
	if (swapchain_texture != nullptr) {
		const SDL_GPUColorTargetInfo target = {
			.texture     = swapchain_texture,
			.clear_color = { color.r, color.g, color.b, color.a },
			.load_op     = SDL_GPU_LOADOP_CLEAR,
			.store_op    = SDL_GPU_STOREOP_STORE,
		};
		
		SDL_GPURenderPass* pass;
		SDL_CHECK(pass = SDL_BeginGPURenderPass(command_buffer, &target, 1, nullptr));
		SDL_EndGPURenderPass(pass);
	}
	
	rose_frame = true;
}

void ROSE_FrameRender(void)
{
	ROSE_CHECK_INIT(true);
	ROSE_CHECK_FRAME(true);
	
	SDL_CHECK(SDL_SubmitGPUCommandBuffer(command_buffer));
	command_buffer    = nullptr;
	swapchain_texture = nullptr;
	
	rose_frame = false;
}

