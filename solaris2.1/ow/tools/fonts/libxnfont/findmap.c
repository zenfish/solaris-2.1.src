#pragma ident "@(#)findmap.c	23.3 92/07/14	SMI"

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*-
 *	Find a character name<->code map (encoding)
 *	findmap.c, Fri Jun  2 15:41:41 1989
 */

#include <string.h>
#include <ctype.h>
#include <fontutil/NameMap.h>
#include "fontmaps.h"

struct map_list *
find_map(char *name) {
    char		*src,
			*dst;
    struct map_list	*ret;
    char		 nmbuf[200];
    
    for (src = name, dst = nmbuf; *src;) {
	*dst++ = isupper(*src)
		? tolower(*src++)
		: *src++;
    }
    *dst++ = 0;
    if ((nmbuf[0] == 'r') && (strcmp(nmbuf, "roman") == 0)) {
	(void)strcpy(nmbuf, "latin");
    }
    for (ret = map_list_root; ret; ret = ret->next) {
	if (strcmp(ret->name, nmbuf) == 0) {
	    break;
	}
    }
    return ret;
}
