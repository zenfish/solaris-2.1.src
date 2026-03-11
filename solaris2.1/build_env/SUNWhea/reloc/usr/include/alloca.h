/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef	_ALLOCA_H
#define	_ALLOCA_H

#pragma ident	"@(#)alloca.h	1.4	92/07/14 SMI"	/* SVr4.0 1.1	*/
/* alloca.h	1.4	88/08/19 SMI	*/

#ifdef __cplusplus
extern "C" {
#endif

#define	alloca(x)	__builtin_alloca(x)

#ifdef __cplusplus
}
#endif

#endif	/* _ALLOCA_H */
