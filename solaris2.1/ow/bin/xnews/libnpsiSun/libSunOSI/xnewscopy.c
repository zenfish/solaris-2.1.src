#ident "@(#)xnewscopy.c	1.2 92/01/20 SMI"

/*
 * Copyright (c) Sun Microsystems, Inc.
 */

#include <memory.h>
#include <npsiSun/xnewscopy.h>

void
xnewscopy(char* dst, char* src, int n)
{
    if ((src >= dst && src < (dst+n))
            || (dst > src && dst < (src+n)))
        memmove(dst, src, n);
    else
        memcpy(dst, src, n);
}


