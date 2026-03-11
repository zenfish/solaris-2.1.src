static char     sccsid[] = "@(#)badpage.c 1.3 5/28/92 Copyright 1984 Sun Micro";

#include "brd_dscp.h"

extern int true();

extern char *noop[] ;

BIT_DESCRIPTION badpage[] =
{
	true,	0xff000000,  "\tSyndrome: 0x%x",  noop, 0x0,	QUIT_IF_SUCED,
	true,	0x00ffffff,  "\tAddress of Bad page: 0x%x",noop, 0,	END,
} ;
