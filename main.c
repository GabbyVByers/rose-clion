
/*
 *   Source [main.c]
 */

#include "rose.h"
#include "stdio.h"

int main(void)
{
	ROSE_Init("My App", 500, 500);
	
	while (ROSE_WindowIsOpen()) {
		ROSE_FrameClear(ROSE_COLOR_PURPLE);
		ROSE_FrameRender();
	}
	
	ROSE_Quit();
	return 0;
}

