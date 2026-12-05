
/*
 *   Header [rose.h]
 */

#ifndef ROSE_ROSE_HEADER_GUARD
#define ROSE_ROSE_HEADER_GUARD

#include <stdint.h>

typedef struct ROSE_Color {
	float r, g, b, a;
} ROSE_Color;

typedef struct ROSE_Vertex2D {
	float x, y;
	float u, v;
	ROSE_Color color;
} ROSE_Vertex2D;

#define ROSE_COLOR_RGBA(R, G, B, A) \
((ROSE_Color) {                     \
.r = (((float)(R)) / 255.0f),       \
.g = (((float)(G)) / 255.0f),       \
.b = (((float)(B)) / 255.0f),       \
.a = (((float)(A)) / 255.0f), })

#define ROSE_COLOR_WHITE  ROSE_COLOR_RGBA(255, 255, 255, 255)
#define ROSE_COLOR_BLACK  ROSE_COLOR_RGBA(  0,   0,   0, 255)
#define ROSE_COLOR_RED    ROSE_COLOR_RGBA(255,   0,   0, 255)
#define ROSE_COLOR_GREEN  ROSE_COLOR_RGBA(  0, 255,   0, 255)
#define ROSE_COLOR_BLUE   ROSE_COLOR_RGBA(  0,   0, 255, 255)
#define ROSE_COLOR_CYAN   ROSE_COLOR_RGBA(  0, 255, 255, 255)
#define ROSE_COLOR_PURPLE ROSE_COLOR_RGBA(255,   0, 255, 255)
#define ROSE_COLOR_YELLOW ROSE_COLOR_RGBA(255, 255,   0, 255)
#define ROSE_COLOR_TRANS  ROSE_COLOR_RGBA(255, 255, 255,   0)

#define ROSE_KILOBYTES(x) (((size_t)x) << 10)
#define ROSE_MEGABYTES(x) (((size_t)x) << 20)
#define ROSE_GIGABYTES(x) (((size_t)x) << 30)

typedef struct ROSE_Allocator {
	void* context;
	void* (*allocate)(void* context, size_t count);
	void  (*free)(void* context, void* memeory);
} ROSE_Allocator;

typedef        void*        ROSE_Arena;
typedef struct ROSE_App     ROSE_App;
typedef struct ROSE_Image   ROSE_Image;
typedef struct ROSE_Texture ROSE_Texture;
typedef struct ROSE_Shape   ROSE_Shape;
typedef struct ROSE_Sprite  ROSE_Sprite;
typedef struct ROSE_Font    ROSE_Font;
typedef struct ROSE_Text    ROSE_Text;

[[nodiscard]]  ROSE_Arena    ROSE_ArenaCreate(size_t capacity);
               void          ROSE_ArenaDestroy(ROSE_Arena* arena);

[[nodiscard]]  ROSE_App*     ROSE_AppCreate(const char* title, unsigned width, unsigned height, ROSE_Allocator* allocator);
               void          ROSE_AppDestroy(ROSE_App* app);

[[nodiscard]]  bool          ROSE_WindowVSync(bool vsync);
               void          ROSE_WindowMinimized(void);
               void          ROSE_WindowIsOpen(void);
[[nodiscard]]  bool          ROSE_FrameClear(ROSE_Color color);
[[nodiscard]]  bool          ROSE_FrameRender(void);

               void          ROSE_SetError(const char* format, ...);
[[nodiscard]]  const char*   ROSE_GetError(void);


[[nodiscard]]  ROSE_Image*   ROSE_ImageCreate(unsigned width, unsigned height);
               void          ROSE_ImageDestroy(ROSE_Image* image);
[[nodiscard]]  ROSE_Image*   ROSE_ImageLoadPNG(const char* path);
               void          ROSE_ImageSavePNG(ROSE_Image* image, const char* path);
               void          ROSE_ImageGetPixel(ROSE_Image* image, unsigned xpos, unsigned ypos, ROSE_Color* color);
               void          ROSE_ImageSetPixel(ROSE_Image* image, unsigned xpos, unsigned ypos, ROSE_Color color);
               void          ROSE_ImageFillColor(ROSE_Image* image, ROSE_Color color);
               void          ROSE_ImageResize(ROSE_Image* image, unsigned width, unsigned height);
               void          ROSE_ImageSize(ROSE_Image* image, unsigned* width, unsigned* height);
[[nodiscard]]  uint32_t*     ROSE_ImageCopyPixels(ROSE_Image* image);

[[nodiscard]]  ROSE_Texture* ROSE_TextureCreate(ROSE_Image* image);
               void          ROSE_TextureDestroy(ROSE_Texture* texture);

[[nodiscard]]  ROSE_Shape*   ROSE_ShapeCreate(ROSE_Vertex2D* vertices, unsigned count);
               void          ROSE_ShapeDestroy(ROSE_Shape* shape);
               void          ROSE_ShapeDraw(ROSE_Shape* shape, float xpos, float ypos, float scale, ROSE_Color color, ROSE_Texture* texture);

[[nodiscard]]  ROSE_Sprite*  ROSE_SpriteCreate(ROSE_Image* image);
               void          ROSE_SpriteDestroy(ROSE_Sprite* sprite);
               void          ROSE_SpriteRegion(ROSE_Sprite* sprite, unsigned xpos, unsigned ypos, unsigned width, unsigned height);
               void          ROSE_SpriteDraw(ROSE_Sprite* sprite, float xpos, float ypos, float scale, ROSE_Color color);

[[nodiscard]]  ROSE_Font*    ROSE_FontCreate(const char* path);
               void          ROSE_FontDestroy(ROSE_Font* font);

[[nodiscard]]  ROSE_Text*    ROSE_TextCreate(const char* format, ...);
               void          ROSE_TextDestroy(ROSE_Text* text);
               void          ROSE_TextUpdate(const char* format, ...);
               void          ROSE_TextDraw(ROSE_Text* text);

#endif /* ROSE_ROSE_HEADER_GUARD */

