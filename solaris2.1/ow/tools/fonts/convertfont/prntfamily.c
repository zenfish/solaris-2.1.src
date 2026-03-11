#ifndef lint
static char sccsid[] = "@(#)prntfamily.c 23.3 91/02/26 Copyright 1984 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

/*-
	Print information about a font family

	prntfamily.c, Tue Dec  3 15:46:33 1985
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <cscript/cs_common.h>
#include <cscript/cs_psfont.h>

printfamily(f,level)
register struct fontfamily *f; {
    register i;
    register struct cachedfont *ft;
    printf("Family %s in %s\n", f->FamilyName, f->directory);
    if (f->printermatched)
	printf("	Printer matching information available (%s)\n",
	       f->printermatched->name);
    if (level>1) {
	register struct cachedfont *fl = 0;
	for (i = 0; i < FONTTABLESIZE; i++)
	    if ((ft = f->table[i])!=0 && ft != fl)
		printf("%3d: %s\n", i, ft->name), fl = ft;
    }
    if (level>2) {
	for (i = 0; i < FONTHASHSIZE; i++)
	    for (ft = f->hash[i]; ft; ft = ft->next)
		printf("%3d* %s (%d)\n", i, ft->name, ft->hash);
    }
}
