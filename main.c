#include <stdio.h>

int func(void)
{
	return 67;
}

int main(void)
{
	printf("Hello, World! [%d]\n", func());
	return 0;
}

