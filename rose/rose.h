
/*
 *   Header [rose.h]
 */

#ifndef ROSE_ROSE_HEADER_GUARD
#define ROSE_ROSE_HEADER_GUARD

#include <stdint.h>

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

typedef struct ROSE_Color {
	float r, g, b, a;
} ROSE_Color;

typedef struct ROSE_Vertex2D {
	float x, y;
	float u, v;
	ROSE_Color color;
} ROSE_Vertex2D;

typedef enum ROSE_Primitive {
	ROSE_TRIANGLES,
	ROSE_LINES,
	ROSE_POINTS,
} ROSE_Primitive;

typedef struct ROSE_Image   ROSE_Image;
typedef struct ROSE_Texture ROSE_Texture;
typedef struct ROSE_Shape   ROSE_Shape;
typedef struct ROSE_Sprite  ROSE_Sprite;
typedef struct ROSE_Font    ROSE_Font;
typedef struct ROSE_Text    ROSE_Text;

void ROSE_Init(const char* title, unsigned width, unsigned height);
void ROSE_Quit(void);

void ROSE_WindowVSync(bool vsync);
bool ROSE_WindowMinimized(void);
bool ROSE_WindowIsOpen(void);
void ROSE_FrameClear(ROSE_Color color);
void ROSE_FrameRender(void);

ROSE_Image*   ROSE_ImageCreate(unsigned width, unsigned height);
void          ROSE_ImageDestroy(ROSE_Image* image);
ROSE_Image*   ROSE_ImageLoadPNG(const char* path);
void          ROSE_ImageSavePNG(const ROSE_Image* image, const char* path);
ROSE_Color    ROSE_ImageGetPixel(const ROSE_Image* image, unsigned xpos, unsigned ypos);
void          ROSE_ImageSetPixel(ROSE_Image* image, unsigned xpos, unsigned ypos, ROSE_Color color);
void          ROSE_ImageFillColor(ROSE_Image* image, ROSE_Color color);
void          ROSE_ImageResize(ROSE_Image* image, unsigned width, unsigned height);
void          ROSE_ImageSize(const ROSE_Image* image, unsigned* width, unsigned* height);
uint32_t*     ROSE_ImageCopyPixels(const ROSE_Image* image);

ROSE_Texture* ROSE_TextureCreate(const ROSE_Image* image);
void          ROSE_TextureDestroy(ROSE_Texture* texture);

ROSE_Shape*   ROSE_ShapeCreate(const ROSE_Vertex2D* vertices, unsigned count);
void          ROSE_ShapeDestroy(ROSE_Shape* shape);
void          ROSE_ShapeDraw(const ROSE_Shape* shape, float xpos, float ypos, float scale, ROSE_Color color, const ROSE_Texture* texture, ROSE_Primitive primitive);

ROSE_Sprite*  ROSE_SpriteCreate(const ROSE_Texture* texture);
void          ROSE_SpriteDestroy(ROSE_Sprite* sprite);
void          ROSE_SpriteRegion(ROSE_Sprite* sprite, unsigned xpos, unsigned ypos, unsigned width, unsigned height);
void          ROSE_SpriteDraw(const ROSE_Sprite* sprite, float xpos, float ypos, float scale, ROSE_Color color);

ROSE_Font*    ROSE_FontCreate(const char* path, unsigned size);
void          ROSE_FontDestroy(ROSE_Font* font);

ROSE_Text*    ROSE_TextCreate(ROSE_Font* font, const char* format, ...);
void          ROSE_TextDestroy(ROSE_Text* text);
void          ROSE_TextUpdate(ROSE_Text* text, const char* format, ...);
void          ROSE_TextSize(const ROSE_Text* text, unsigned* width, unsigned* height);
void          ROSE_TextDraw(const ROSE_Text* text, float xpos, float ypos, float scale, ROSE_Color color);

#endif /* ROSE_ROSE_HEADER_GUARD */

