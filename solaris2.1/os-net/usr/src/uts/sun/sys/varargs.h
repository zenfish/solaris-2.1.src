/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* Merges definitions from ICL version 5.5 (stdarg.h 6.1)	*/

#ifndef	_SYS_VARARGS_H
#define	_SYS_VARARGS_H

#pragma ident	"@(#)varargs.h	1.14	92/07/14 SMI"	/* UCB 4.1 83/05/03 */

#ifdef	__cplusplus
extern "C" {
#endif

#if defined(__STDC__)

#ifndef	_VA_LIST
#define	_VA_LIST
typedef void *va_list;
#endif

#define	va_start(list, name) (void) (list = (va_list) &__builtin_va_alist)
#define	va_arg(list, mode) ((mode *)__builtin_va_arg_incr((mode *)list))[0]
extern void va_end(va_list);
#define	va_end(list) (void)0

#else	/* ! __STDC__ */

typedef char *va_list;
#define	va_alist __builtin_va_alist
#define	va_dcl int va_alist;
#define	va_start(list) list = (char *) &va_alist
#define	va_end(list)
#ifdef	__BUILTIN_VA_ARG_INCR
#define	va_arg(list, mode) ((mode*)__builtin_va_arg_incr((mode *)list))[0]
#else
#define	va_arg(list, mode) ((mode *)(list += sizeof (mode)))[-1]
#endif

#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_VARARGS_H */
