
/*
 *   Source [main.c]
 */

#include "rose.h"
#include "rose/source/rose_arena.c"
#include "stdio.h"

#define ROSE_CHECK(expr)                              \
do { if (!((expr))) {                                 \
	fprintf(stderr, "> ROSE CHECK FAILED\n");         \
	fprintf(stderr, "> EXPR: %s\n", #expr);           \
	fprintf(stderr, "> MSSG: %s\n", ROSE_GetError()); \
	fprintf(stderr, "> FILE: %s\n", __FILE_NAME__);   \
	fprintf(stderr, "> LINE: %d\n", __LINE__);        \
	exit(EXIT_FAILURE);                               \
}} while (0)

int main(void)
{
	ROSE_CHECK(ROSE_Init("My App", 500, 500));
	
	while (ROSE_WindowIsOpen()) {
		
		ROSE_FrameClear(ROSE_COLOR_PURPLE);
		ROSE_FrameRender();
	}
	
	ROSE_Quit();
	return 0;
}

