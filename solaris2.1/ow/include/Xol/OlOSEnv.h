#ifndef	_XOL_OLOSENV_H
#define	_XOL_OLOSENV_H

#pragma	ident  "@(#)OlOSEnv.h	1.8    92/01/20 include/Xol SMI"    /* OLIT	*/

/*
 *        Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                    All rights reserved.
 *          Notice of copyright on this source code 
 *          product does not indicate publication. 
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
 * the U.S. Government is subject to restrictions as set forth 
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
 * and FAR 52.227-19 (c) (June 1987).
 *
 *    Sun Microsystems, Inc., 2550 Garcia Avenue,
 *    Mountain View, California 94043.
 *
 */

/************************************************************************
 *
 *	Adapt to the environment du jour:
 *		System-V/Solaris 2.0, or
 *		BSD/Solaris 1.0, with ANSI C variants
 *
 * This is a private header file used only to compile the OLIT library, 
 * libXol.  It is not used by client programs.
 *
 ************************************************************************/


#ifdef	__cplusplus
extern "C" {
#endif


#ifdef	SYSV
	#include <string.h>
#else	/* non-System V */

	#ifdef	sun	/* SunOS 4.x has str*() and many mem*() */
		/* 
		 * Must insure that only feature found in the system
		 * header string.h and memory.h are used, and none of
		 * those found in the unbundled ANSI C Compiler versions
		 * of string.h.  This is to allow K&R support of client
		 * programs.
		 */
		#include <string.h>
	#else	/* non-SunOS non-System V */
		#include <strings.h>
	#endif	/* sun */
	
	/* 
	 * The following mapping must be done after the conditional
	 * inclusion, above.
	 */

	/* Declaration and/or prototype not provided by system headers */
	extern void	bcopy(char *src, char *dst, int len);

	#define	memmove(dst, src, len)	\
			bcopy((char*)(src), (char*)(dst), (int)(len))
		/* 
		 * Will fail if return value of memmove is used.
		 * Defeats type checking.
		 */

#endif	/* SYSV */


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_OLOSENV_H */
