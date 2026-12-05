
/*
 *   Source [rose_internal.c]
 */

#define ROSE_DECLARE_GLOBALS
#include "rose_internal.h"

bool ROSE_SetError(const ROSE_ERRNO code)
{
	rose__errno = code;
}

