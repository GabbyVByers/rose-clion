/*
 *   Source [main.c]
 */

#include "rose.h"

static constexpr unsigned WINDOW_WIDTH  = 500;
static constexpr unsigned WINDOW_HEIGHT = 500;

int main(void)
{
	ROSE_Init("My App", WINDOW_WIDTH, WINDOW_HEIGHT);
	
	ROSE_Font* title_font = ROSE_FontCreate("C:/Windows/Fonts/georgia.ttf", 64);
	ROSE_Font* body_font  = ROSE_FontCreate("C:/Windows/Fonts/arial.ttf", 20);
	
	ROSE_Text* title   = ROSE_TextCreate(title_font, "Rose");
	ROSE_Text* body    = ROSE_TextCreate(body_font, "Kerning: AVATAR, Wavy, To\nLatin-1: café, naïve, Ångström, ½\nScaled text below:");
	ROSE_Text* scaled  = ROSE_TextCreate(body_font, "scale 1.5");
	ROSE_Text* counter = ROSE_TextCreate(body_font, "frame 0");
	
	unsigned title_width;
	ROSE_TextSize(title, &title_width, nullptr);
	
	const float title_x = (float)(WINDOW_WIDTH - title_width) / 2.0f;
	unsigned frame = 0;
	
	while (ROSE_WindowIsOpen()) {
		ROSE_FrameClear(ROSE_COLOR_PURPLE);
		
		ROSE_TextUpdate(counter, "frame %u", frame++);
		
		ROSE_TextDraw(title, title_x + 3.0f, 43.0f, 1.0f, ROSE_COLOR_RGBA(0, 0, 0, 96));
		ROSE_TextDraw(title, title_x, 40.0f, 1.0f, ROSE_COLOR_WHITE);
		ROSE_TextDraw(body, 30.0f, 170.0f, 1.0f, ROSE_COLOR_YELLOW);
		ROSE_TextDraw(scaled, 30.0f, 260.0f, 1.5f, ROSE_COLOR_CYAN);
		ROSE_TextDraw(counter, 30.0f, (float)WINDOW_HEIGHT - 40.0f, 1.0f, ROSE_COLOR_WHITE);
		
		ROSE_FrameRender();
	}
	
	ROSE_TextDestroy(counter);
	ROSE_TextDestroy(scaled);
	ROSE_TextDestroy(body);
	ROSE_TextDestroy(title);
	ROSE_FontDestroy(body_font);
	ROSE_FontDestroy(title_font);
	
	ROSE_Quit();
	return 0;
}

