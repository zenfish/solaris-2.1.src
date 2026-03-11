/* @(#)ck_malloc.c	2.4 - 91/05/15 */

/* ck_malloc.c -- allocate memory; exit if we fail */

#include <stdio.h>
#include <errno.h>
#include "misc.h"

void *malloc();
extern char *sys_errlist[];

void *
ck_malloc( size )
int size;
{
	void *mem;

	mem = malloc( size );

	if( ! mem ) {
		maillib_methods.ml_error (NULL, sys_errlist[ENOMEM]);
	}

	return( mem );
}
