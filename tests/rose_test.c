
/*
 *   Source [rose_test.c]
 */

#include "rose_internal.h"

#include <math.h>

#define TEST_EXPECT(expr)                                                          \
do { if (!((expr))) {                                                              \
	failures++;                                                                    \
	fprintf(stderr, "> TEST FAILED\n> EXPR: %s\n> LINE: %d\n", #expr, __LINE__);   \
}} while (0)

static constexpr char TEST_FONT_SANS[]  = "C:/Windows/Fonts/arial.ttf";
static constexpr char TEST_FONT_MONO[]  = "C:/Windows/Fonts/consola.ttf";
static constexpr char TEST_FONT_SERIF[] = "C:/Windows/Fonts/georgia.ttf";

static unsigned             failures;
static SDL_GPUTexture*      offscreen_target;
static SDL_GPUTextureFormat offscreen_format;
static uint32_t             offscreen_width;
static uint32_t             offscreen_height;

static void      test_images(void);
static void      test_render(void);
static void      test_text(void);
static void      test_frames(void);
static void      test_failure(const char*);
static void      offscreen_begin(uint32_t, uint32_t, ROSE_Color);
static uint32_t* offscreen_end(void);
static uint32_t  pixel_at(const uint32_t*, unsigned, unsigned);
static double    ink(const uint32_t*, int, int, int, int);

// With no arguments, runs every test and returns nonzero if any failed.
// With an argument, runs one misuse that rose must catch: it prints a description and exits with failure.
int main(const int argc, char** argv)
{
	if (argc > 1) {
		test_failure(argv[1]);
		fprintf(stderr, "> MISUSE NOT CAUGHT: %s\n", argv[1]);
		return EXIT_SUCCESS;
	}
	
	test_images();
	
	// The second round checks that rose can be initialized again after quitting.
	for (int round = 0; round < 2; round++) {
		ROSE_Init("rose test", 320, 240);
		
		test_render();
		test_text();
		test_frames();
		
		ROSE_Quit();
	}
	
	if (failures != 0) {
		fprintf(stderr, "> %u TEST(S) FAILED\n", failures);
		return EXIT_FAILURE;
	}
	
	fprintf(stderr, "> ALL TESTS PASSED\n");
	return EXIT_SUCCESS;
}

static void test_images(void)
{
	ROSE_Image* image = ROSE_ImageCreate(3, 2);
	ROSE_Color color = ROSE_ImageGetPixel(image, 2, 1);
	TEST_EXPECT(color.r == 1.0f && color.g == 1.0f && color.b == 1.0f && color.a == 1.0f);
	
	ROSE_ImageFillColor(image, ROSE_COLOR_RGBA(10, 20, 30, 40));
	color = ROSE_ImageGetPixel(image, 0, 0);
	TEST_EXPECT(lroundf(color.r * 255.0f) == 10 && lroundf(color.g * 255.0f) == 20);
	TEST_EXPECT(lroundf(color.b * 255.0f) == 30 && lroundf(color.a * 255.0f) == 40);
	
	// Out of range and NaN channels are clamped.
	ROSE_ImageSetPixel(image, 1, 1, (ROSE_Color) { .r = -5.0f, .g = 7.0f, .b = NAN, .a = 0.5f });
	uint32_t* pixels = ROSE_ImageCopyPixels(image);
	TEST_EXPECT(pixels[(1 * 3) + 1] == 0x8000FF00);
	free(pixels);
	
	// Every byte value survives a round trip through a color.
	for (unsigned value = 0; value < 256; value++) {
		ROSE_ImageSetPixel(image, 0, 0, ROSE_COLOR_RGBA(value, value, value, value));
		ROSE_ImageSetPixel(image, 0, 0, ROSE_ImageGetPixel(image, 0, 0));
		pixels = ROSE_ImageCopyPixels(image);
		TEST_EXPECT(pixels[0] == value * 0x01010101u);
		free(pixels);
	}
	
	// Growing keeps the old pixels and fills the new area with white.
	ROSE_ImageFillColor(image, ROSE_COLOR_RED);
	ROSE_ImageResize(image, 5, 4);
	unsigned width;
	unsigned height;
	ROSE_ImageSize(image, &width, &height);
	TEST_EXPECT(width == 5 && height == 4);
	pixels = ROSE_ImageCopyPixels(image);
	TEST_EXPECT(pixels[0] == 0xFF0000FF && pixels[(1 * 5) + 2] == 0xFF0000FF);
	TEST_EXPECT(pixels[(2 * 5) + 1] == 0xFFFFFFFF && pixels[(1 * 5) + 3] == 0xFFFFFFFF);
	free(pixels);
	
	// An image may be resized to zero area and back.
	ROSE_ImageResize(image, 4, 0);
	TEST_EXPECT(ROSE_ImageCopyPixels(image) == nullptr);
	ROSE_ImageResize(image, 2, 2);
	pixels = ROSE_ImageCopyPixels(image);
	TEST_EXPECT(pixels != nullptr && pixels[3] == 0xFFFFFFFF);
	free(pixels);
	
	ROSE_ImageSetPixel(image, 1, 0, ROSE_COLOR_RGBA(1, 2, 3, 4));
	ROSE_ImageSavePNG(image, "rose_test.png");
	ROSE_Image* loaded = ROSE_ImageLoadPNG("rose_test.png");
	ROSE_ImageSize(loaded, &width, &height);
	TEST_EXPECT(width == 2 && height == 2);
	uint32_t* saved_pixels  = ROSE_ImageCopyPixels(image);
	uint32_t* loaded_pixels = ROSE_ImageCopyPixels(loaded);
	TEST_EXPECT(memcmp(saved_pixels, loaded_pixels, 4 * sizeof(uint32_t)) == 0);
	free(saved_pixels);
	free(loaded_pixels);
	
	ROSE_ImageDestroy(loaded);
	ROSE_ImageDestroy(image);
	ROSE_ImageDestroy(nullptr);
	
	ROSE_Image* empty = ROSE_ImageCreate(0, 0);
	ROSE_ImageResize(empty, 3, 3);
	ROSE_ImageDestroy(empty);
}

static void test_render(void)
{
	const ROSE_Vertex2D triangle[3] = {
		{ .x = 0.0f,  .y = 0.0f,  .color = ROSE_COLOR_GREEN },
		{ .x = 16.0f, .y = 0.0f,  .color = ROSE_COLOR_GREEN },
		{ .x = 0.0f,  .y = 32.0f, .color = ROSE_COLOR_GREEN },
	};
	
	const ROSE_Vertex2D point[1] = {
		{ .x = 50.5f, .y = 50.5f, .color = ROSE_COLOR_WHITE },
	};
	
	ROSE_Shape* triangle_shape = ROSE_ShapeCreate(triangle, 3);
	ROSE_Shape* point_shape    = ROSE_ShapeCreate(point, 1);
	
	// Left half red, right half blue.
	ROSE_Image* image = ROSE_ImageCreate(4, 2);
	for (unsigned y = 0; y < 2; y++) {
		for (unsigned x = 0; x < 4; x++) {
			ROSE_ImageSetPixel(image, x, y, (x < 2) ? ROSE_COLOR_RED : ROSE_COLOR_BLUE);
		}
	}
	
	ROSE_Texture* sheet = ROSE_TextureCreate(image);
	ROSE_ImageDestroy(image);
	TEST_EXPECT(sheet->width == 4 && sheet->height == 2);
	
	ROSE_Sprite* full = ROSE_SpriteCreate(sheet);
	ROSE_Sprite* half = ROSE_SpriteCreate(sheet);
	ROSE_SpriteRegion(half, 2, 0, 2, 2);
	TEST_EXPECT(full->texture == sheet && half->texture == sheet);
	TEST_EXPECT(rose__texture_count == 1 && rose__sprite_count == 2 && rose__shape_count == 2);
	
	offscreen_begin(64, 64, ROSE_COLOR_BLACK);
	ROSE_ShapeDraw(triangle_shape, 0.0f, 0.0f, 2.0f, ROSE_COLOR_WHITE, nullptr, ROSE_TRIANGLES);
	ROSE_ShapeDraw(point_shape, 0.0f, 0.0f, 1.0f, ROSE_COLOR_RED, nullptr, ROSE_POINTS);
	TEST_EXPECT(rose__bound_pipeline == rose__pipelines[ROSE_POINTS]);
	ROSE_SpriteDraw(half, 40.0f, 0.0f, 4.0f, ROSE_COLOR_WHITE);
	ROSE_SpriteDraw(full, 40.0f, 20.0f, 2.0f, ROSE_COLOR_WHITE);
	TEST_EXPECT(rose__bound_pipeline == rose__pipelines[ROSE_TRIANGLES]);
	uint32_t* pixels = offscreen_end();
	
	// The triangle is scaled to (0, 0), (32, 0), (0, 64), with y pointing down.
	TEST_EXPECT(pixel_at(pixels, 2, 2)   == 0xFF00FF00);
	TEST_EXPECT(pixel_at(pixels, 20, 4)  == 0xFF00FF00);
	TEST_EXPECT(pixel_at(pixels, 20, 60) == 0xFF000000);
	TEST_EXPECT(pixel_at(pixels, 36, 2)  == 0xFF000000);
	
	// The point covers one pixel, tinted from white to red.
	TEST_EXPECT(pixel_at(pixels, 50, 50) == 0xFF0000FF);
	TEST_EXPECT(pixel_at(pixels, 51, 51) == 0xFF000000);
	
	// The half sprite is 8x8 and blue only; the full sprite is 8x4, red then blue.
	TEST_EXPECT(pixel_at(pixels, 41, 1)  == 0xFFFF0000);
	TEST_EXPECT(pixel_at(pixels, 47, 7)  == 0xFFFF0000);
	TEST_EXPECT(pixel_at(pixels, 48, 4)  == 0xFF000000);
	TEST_EXPECT(pixel_at(pixels, 44, 8)  == 0xFF000000);
	TEST_EXPECT(pixel_at(pixels, 41, 21) == 0xFF0000FF);
	TEST_EXPECT(pixel_at(pixels, 46, 23) == 0xFFFF0000);
	TEST_EXPECT(pixel_at(pixels, 44, 24) == 0xFF000000);
	free(pixels);
	
	// Destroying one sprite leaves the shared texture for the other.
	ROSE_SpriteDestroy(full);
	offscreen_begin(64, 64, ROSE_COLOR_BLACK);
	ROSE_SpriteDraw(half, 0.0f, 0.0f, 1.0f, ROSE_COLOR_WHITE);
	pixels = offscreen_end();
	TEST_EXPECT(pixel_at(pixels, 1, 1) == 0xFFFF0000);
	free(pixels);
	
	ROSE_ShapeDestroy(triangle_shape);
	ROSE_ShapeDestroy(point_shape);
	ROSE_ShapeDestroy(nullptr);
	ROSE_SpriteDestroy(half);
	ROSE_SpriteDestroy(nullptr);
	ROSE_TextureDestroy(sheet);
	ROSE_TextureDestroy(nullptr);
	TEST_EXPECT(rose__texture_count == 0 && rose__sprite_count == 0 && rose__shape_count == 0);
}

static void test_text(void)
{
	ROSE_Font* font = ROSE_FontCreate(TEST_FONT_SANS, 32);
	TEST_EXPECT(font->atlas.width <= 1024 && font->atlas.height <= 1024);
	
	unsigned width;
	unsigned height;
	ROSE_Text* text = ROSE_TextCreate(font, "%s", "");
	ROSE_TextSize(text, &width, &height);
	TEST_EXPECT(width == 0 && height == (unsigned)(font->ascent + font->descent) && text->count == 0);
	
	ROSE_TextUpdate(text, "A\nB\nC");
	ROSE_TextSize(text, nullptr, &height);
	TEST_EXPECT(height == (unsigned)(font->ascent + font->descent + (2 * font->line_height)));
	TEST_EXPECT(text->count == 3 * ROSE_QUAD_VERTEX_COUNT);
	
	// Kerning pulls 'A' and 'V' together.
	unsigned width_a;
	unsigned width_v;
	unsigned width_av;
	ROSE_TextUpdate(text, "A");
	ROSE_TextSize(text, &width_a, nullptr);
	ROSE_TextUpdate(text, "V");
	ROSE_TextSize(text, &width_v, nullptr);
	ROSE_TextUpdate(text, "AV");
	ROSE_TextSize(text, &width_av, nullptr);
	TEST_EXPECT(width_av < width_a + width_v);
	
	// 'é' is baked, U+2192 is drawn missing, and each invalid byte becomes one missing glyph. Spaces have no quad.
	ROSE_TextUpdate(text, "caf\xC3\xA9 \xE2\x86\x92 \xFF\xFE bad");
	TEST_EXPECT(text->count == 10 * ROSE_QUAD_VERTEX_COUNT);
	
	const unsigned capacity = text->capacity;
	ROSE_TextUpdate(text, "short %d", 1);
	TEST_EXPECT(text->capacity == capacity);
	
	// An update between two draws in one frame must not change the first draw.
	ROSE_TextUpdate(text, "MMMM");
	offscreen_begin(200, 100, ROSE_COLOR_WHITE);
	ROSE_TextDraw(text, 0.0f, 0.0f, 1.0f, ROSE_COLOR_BLACK);
	ROSE_TextUpdate(text, ".");
	ROSE_TextDraw(text, 0.0f, 50.0f, 1.0f, ROSE_COLOR_BLACK);
	uint32_t* pixels = offscreen_end();
	const double ink_m   = ink(pixels, 0, 0, 200, 40);
	const double ink_dot = ink(pixels, 0, 50, 200, 100);
	TEST_EXPECT(ink_m > 300.0 && ink_dot > 5.0 && ink_dot < 40.0);
	free(pixels);
	
	// At scale 1 the ink stays inside the text's box, and at scale 2 it covers four times the area.
	ROSE_TextUpdate(text, "Rose gjpqy");
	ROSE_TextSize(text, &width, &height);
	offscreen_begin(400, 200, ROSE_COLOR_WHITE);
	ROSE_TextDraw(text, 20.0f, 20.0f, 1.0f, ROSE_COLOR_BLACK);
	ROSE_TextDraw(text, 20.0f, 80.0f, 2.0f, ROSE_COLOR_BLACK);
	pixels = offscreen_end();
	const double ink_inside = ink(pixels, 20, 20, 20 + (int)width, 20 + (int)height);
	const double ink_small  = ink(pixels, 0, 0, 400, 78);
	const double ink_large  = ink(pixels, 0, 78, 400, 200);
	TEST_EXPECT(fabs(ink_inside - ink_small) < 0.5);
	TEST_EXPECT(fabs((ink_large / ink_small) - 4.0) < 0.4);
	free(pixels);
	ROSE_TextDestroy(text);
	
	// Written for inspection by eye.
	ROSE_Font* mono  = ROSE_FontCreate(TEST_FONT_MONO, 16);
	ROSE_Font* serif = ROSE_FontCreate(TEST_FONT_SERIF, 24);
	ROSE_Text* first  = ROSE_TextCreate(font, "Hello, Rose! AVATAR Wavy gjpqy \xC3\xA9\xC3\xB1\xC3\xBC\xC3\x85\xC3\xA7\xC3\x9F \xC2\xBD \xE2\x86\x92");
	ROSE_Text* second = ROSE_TextCreate(mono, "frame %05d  fps %.2f\nline two\ttabbed\n[missing: \xE2\x82\xAC\xE2\x9C\x93]", 1234, 59.94);
	ROSE_Text* third  = ROSE_TextCreate(serif, "Georgia at scale 1, 1.5 and 3");
	TEST_EXPECT(rose__font_count == 3 && rose__text_count == 3);
	offscreen_begin(900, 420, ROSE_COLOR_WHITE);
	ROSE_TextDraw(first, 10.0f, 10.0f, 1.0f, ROSE_COLOR_BLACK);
	ROSE_TextDraw(first, 10.5f, 55.25f, 1.0f, ROSE_COLOR_RGBA(200, 0, 60, 255));
	ROSE_TextDraw(second, 10.0f, 105.0f, 1.0f, ROSE_COLOR_RGBA(0, 90, 0, 255));
	ROSE_TextDraw(third, 10.0f, 175.0f, 1.0f, ROSE_COLOR_BLUE);
	ROSE_TextDraw(third, 10.0f, 210.0f, 1.5f, ROSE_COLOR_BLUE);
	ROSE_TextDraw(third, 10.0f, 260.0f, 3.0f, ROSE_COLOR_RGBA(0, 0, 255, 128));
	pixels = offscreen_end();
	TEST_EXPECT(png_encode("rose_test_text.png", pixels, offscreen_width, offscreen_height) == PNG_SUCCESS);
	free(pixels);
	
	ROSE_TextDestroy(first);
	ROSE_TextDestroy(second);
	ROSE_TextDestroy(third);
	ROSE_TextDestroy(nullptr);
	ROSE_FontDestroy(mono);
	ROSE_FontDestroy(serif);
	ROSE_FontDestroy(font);
	ROSE_FontDestroy(nullptr);
	TEST_EXPECT(rose__font_count == 0 && rose__text_count == 0);
}

static void test_frames(void)
{
	const ROSE_Vertex2D line[2] = {
		{ .x = 10.0f,  .y = 10.0f, .color = ROSE_COLOR_WHITE },
		{ .x = 100.0f, .y = 50.0f, .color = ROSE_COLOR_WHITE },
	};
	
	ROSE_Image* image = ROSE_ImageCreate(16, 8);
	ROSE_Texture* doomed = ROSE_TextureCreate(image);
	ROSE_Texture* texture = ROSE_TextureCreate(image);
	ROSE_ImageDestroy(image);
	
	ROSE_Shape* shape = ROSE_ShapeCreate(line, 2);
	ROSE_Sprite* sprite = ROSE_SpriteCreate(texture);
	ROSE_Font* font = ROSE_FontCreate(TEST_FONT_SANS, 16);
	ROSE_Text* text = ROSE_TextCreate(font, "frame 0");
	
	// Real frames through the swapchain, updating text every frame and destroying a texture mid-frame.
	ROSE_WindowVSync(false);
	for (unsigned frame = 0; frame < 30 && ROSE_WindowIsOpen(); frame++) {
		ROSE_FrameClear(ROSE_COLOR_PURPLE);
		ROSE_ShapeDraw(shape, 0.0f, 0.0f, 1.0f, ROSE_COLOR_YELLOW, doomed, ROSE_LINES);
		ROSE_SpriteDraw(sprite, 50.0f, 50.0f, 3.0f, ROSE_COLOR_CYAN);
		ROSE_TextUpdate(text, "frame %u", frame);
		ROSE_TextDraw(text, 10.0f, 200.0f, 1.0f, ROSE_COLOR_WHITE);
		
		if (frame == 10) {
			ROSE_TextureDestroy(doomed);
			doomed = nullptr;
		}
		
		ROSE_FrameRender();
	}
	ROSE_WindowVSync(true);
	
	ROSE_TextDestroy(text);
	ROSE_FontDestroy(font);
	ROSE_SpriteDestroy(sprite);
	ROSE_ShapeDestroy(shape);
	ROSE_TextureDestroy(texture);
}

static void test_failure(const char* name)
{
	if (strcmp(name, "png_missing") == 0) {
		ROSE_ImageLoadPNG("rose_test_missing.png");
	}
	else if (strcmp(name, "font_missing") == 0) {
		ROSE_Init("rose test", 64, 64);
		ROSE_FontCreate("rose_test_missing.ttf", 16);
	}
	else if (strcmp(name, "font_in_use") == 0) {
		ROSE_Init("rose test", 64, 64);
		ROSE_Font* font = ROSE_FontCreate(TEST_FONT_SANS, 16);
		ROSE_TextCreate(font, "text");
		ROSE_FontDestroy(font);
	}
	else if (strcmp(name, "quit_leak") == 0) {
		ROSE_Init("rose test", 64, 64);
		ROSE_Image* image = ROSE_ImageCreate(1, 1);
		ROSE_TextureCreate(image);
		ROSE_ImageDestroy(image);
		ROSE_Quit();
	}
	else if (strcmp(name, "draw_outside_frame") == 0) {
		ROSE_Init("rose test", 64, 64);
		const ROSE_Vertex2D point[1] = {};
		ROSE_ShapeDraw(ROSE_ShapeCreate(point, 1), 0.0f, 0.0f, 1.0f, ROSE_COLOR_WHITE, nullptr, ROSE_POINTS);
	}
}

// Begins a pretend frame that draws into an offscreen texture of the swapchain's format.
static void offscreen_begin(const uint32_t width, const uint32_t height, const ROSE_Color clear)
{
	offscreen_width  = width;
	offscreen_height = height;
	offscreen_format = SDL_GetGPUSwapchainTextureFormat(rose__device, rose__window);
	
	const SDL_GPUTextureCreateInfo texture_info = {
		.type                 = SDL_GPU_TEXTURETYPE_2D,
		.format               = offscreen_format,
		.usage                = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
		.width                = width,
		.height               = height,
		.layer_count_or_depth = 1,
		.num_levels           = 1,
	};
	
	SDL_CHECK(offscreen_target = SDL_CreateGPUTexture(rose__device, &texture_info));
	
	const SDL_GPUColorTargetInfo target_info = {
		.texture     = offscreen_target,
		.clear_color = { clear.r, clear.g, clear.b, clear.a },
		.load_op     = SDL_GPU_LOADOP_CLEAR,
		.store_op    = SDL_GPU_STOREOP_STORE,
	};
	
	SDL_CHECK(rose__command_buffer = SDL_AcquireGPUCommandBuffer(rose__device));
	SDL_CHECK(rose__render_pass = SDL_BeginGPURenderPass(rose__command_buffer, &target_info, 1, nullptr));
	rose__swapchain_width  = width;
	rose__swapchain_height = height;
	rose__frame            = true;
}

// Ends the pretend frame and returns its pixels as '0xAABBGGRR' with full alpha. Caller frees them.
static uint32_t* offscreen_end(void)
{
	rose__frame = false;
	SDL_EndGPURenderPass(rose__render_pass);
	rose__render_pass    = nullptr;
	rose__bound_pipeline = nullptr;
	
	const uint32_t count = offscreen_width * offscreen_height;
	
	const SDL_GPUTransferBufferCreateInfo transfer_info = {
		.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD,
		.size  = count * 4,
	};
	
	SDL_GPUTransferBuffer* transfer;
	SDL_CHECK(transfer = SDL_CreateGPUTransferBuffer(rose__device, &transfer_info));
	
	const SDL_GPUTextureRegion source = {
		.texture = offscreen_target,
		.w       = offscreen_width,
		.h       = offscreen_height,
		.d       = 1,
	};
	
	const SDL_GPUTextureTransferInfo destination = {
		.transfer_buffer = transfer,
	};
	
	SDL_GPUCopyPass* copy_pass;
	SDL_CHECK(copy_pass = SDL_BeginGPUCopyPass(rose__command_buffer));
	SDL_DownloadFromGPUTexture(copy_pass, &source, &destination);
	SDL_EndGPUCopyPass(copy_pass);
	
	SDL_GPUFence* fence;
	SDL_CHECK(fence = SDL_SubmitGPUCommandBufferAndAcquireFence(rose__command_buffer));
	rose__command_buffer = nullptr;
	SDL_CHECK(SDL_WaitForGPUFences(rose__device, true, &fence, 1));
	SDL_ReleaseGPUFence(rose__device, fence);
	
	const uint8_t* bytes;
	SDL_CHECK(bytes = SDL_MapGPUTransferBuffer(rose__device, transfer, false));
	
	uint32_t* pixels = malloc(count * sizeof(uint32_t));
	ROSE_ASSERT(pixels != nullptr);
	
	const bool bgra = (offscreen_format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);
	for (size_t i = 0; i < count; i++) {
		const uint32_t r = bytes[(i * 4) + (bgra ? 2 : 0)];
		const uint32_t g = bytes[(i * 4) + 1];
		const uint32_t b = bytes[(i * 4) + (bgra ? 0 : 2)];
		pixels[i] = 0xFF000000 | (b << 16) | (g << 8) | r;
	}
	
	SDL_UnmapGPUTransferBuffer(rose__device, transfer);
	SDL_ReleaseGPUTransferBuffer(rose__device, transfer);
	SDL_ReleaseGPUTexture(rose__device, offscreen_target);
	offscreen_target = nullptr;
	
	return pixels;
}

static uint32_t pixel_at(const uint32_t* pixels, const unsigned x, const unsigned y)
{
	return pixels[((size_t)y * offscreen_width) + x];
}

// Darkness on a white background, summed over a rectangle and measured in pixels.
static double ink(const uint32_t* pixels, const int x0, const int y0, const int x1, const int y1)
{
	double sum = 0.0;
	
	for (int y = y0; y < y1; y++) {
		for (int x = x0; x < x1; x++) {
			if (x >= 0 && y >= 0 && x < (int)offscreen_width && y < (int)offscreen_height) {
				sum += (double)(255 - (pixel_at(pixels, (unsigned)x, (unsigned)y) & 0xFF)) / 255.0;
			}
		}
	}
	
	return sum;
}

