#include <stdio.h>

static int func(void) // func
{
	return 67;
}

int main(void)
{
	printf("Hello, World! [%d]\n", func());
	return 0;
}

