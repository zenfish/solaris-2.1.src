/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _STDARG_H
#define	_STDARG_H

#pragma ident	"@(#)stdarg.h	1.9	92/07/14 SMI"	/* SVr4.0 1.8	*/

#if defined(__STDC__)

#ifdef	__cplusplus
extern "C" {
#endif

#ifndef _VA_LIST
#define	_VA_LIST
typedef void *va_list;
#endif

#define	va_start(list, name) (void) (list = (va_list) &__builtin_va_alist)
#define	va_arg(list, mode) ((mode *)__builtin_va_arg_incr((mode *)list))[0]
extern void va_end(va_list);
#define	va_end(list) (void)0

#ifdef	__cplusplus
}
#endif

#else	/* __STDC__ */

#include <varargs.h>

#endif	/* __STDC__ */

#endif	/* _STDARG_H */
