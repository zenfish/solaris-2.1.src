/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _DLFCN_H
#define	_DLFCN_H

#pragma ident	"@(#)dlfcn.h	1.10	92/07/14 SMI"	/* SVr4.0 1.2	*/

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Declarations used for dynamic linking support routines.
 */

#ifdef __STDC__
extern void *dlopen(const char *, int);
extern void *dlsym(void *, char *);
extern int dlclose(void *);
extern char *dlerror(void);
#else
extern void *dlopen();
extern void *dlsym();
extern int dlclose();
extern char *dlerror();
#endif

/*
 * Internal flags for dlopen.
 */
#define	RTLD_GLOBAL	0x100	/* flag indicating symbols are "global" */

/*
 * Valid values for mode argument to dlopen.
 */
#define	RTLD_LAZY	1	/* lazy function call binding */
#define	RTLD_NOW	2	/* immediate function call binding */


#ifdef	__cplusplus
}
#endif

#endif  /* _DLFCN_H */
