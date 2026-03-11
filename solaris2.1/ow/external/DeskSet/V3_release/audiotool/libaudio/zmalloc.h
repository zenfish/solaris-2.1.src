/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_ZMALLOC_H
#define	_MULTIMEDIA_ZMALLOC_H

#ident	"@(#)zmalloc.h	1.2	91/06/28 SMI"

#include <c_varieties.h>

EXTERN_FUNCTION( void* zmalloc, (size_t size) );
EXTERN_FUNCTION( void zfree, (void *) );

#endif /* !_MULTIMEDIA_ZMALLOC_H */
