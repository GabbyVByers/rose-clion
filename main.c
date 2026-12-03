
/*
 *   Source [main.c]
 */

#include "rose.h"
#include <stdio.h>

int main(void)
{
	ROSE_Init("My App", 500, 500);

	while (ROSE_WindowIsOpen()) {
		const ROSE_Color color = { .r = 1, .g = 1, .b = 1, .a = 1 };
		ROSE_FrameClear(color);
		ROSE_FrameRender();
	}
	
	ROSE_Quit();
	return 0;
}

