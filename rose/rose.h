
/*
 *   Header [rose.h]
 */

#ifndef ROSE_ROSE_HEADER_GUARD
#define ROSE_ROSE_HEADER_GUARD

typedef struct ROSE_Color {
	float r, g, b, a;
} ROSE_Color;

typedef struct ROSE_Image ROSE_Image;

void ROSE_Init(const char* title, unsigned width, unsigned height);
void ROSE_Quit(void);

void ROSE_WindowVSync(bool vsync);
bool ROSE_WindowMinimized(void);
bool ROSE_WindowIsOpen(void);

void ROSE_FrameClear(ROSE_Color color);
void ROSE_FrameRender(void);

#endif /* ROSE_ROSE_HEADER_GUARD */

