/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#ifndef _SYS_SYSCONFIG_H
#define	_SYS_SYSCONFIG_H

#pragma ident	"@(#)sysconfig.h	1.10	92/07/14 SMI"	/* SVr4.0 1.5 */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * cmd values for _sysconfig system call.
 * WARNING: This is an undocumented system call,
 * therefore future compatibility can not
 * guaranteed.
 */

#define	 UNUSED			1
#define	_CONFIG_NGROUPS		2	/* # configured supplemental groups */
#define	_CONFIG_CHILD_MAX	3	/* max # of processes per uid session */
#define	_CONFIG_OPEN_FILES	4	/* max # of open files per process */
#define	_CONFIG_POSIX_VER	5	/* POSIX version */
#define	_CONFIG_PAGESIZE	6	/* system page size */
#define	_CONFIG_CLK_TCK		7	/* ticks per second */
#define	_CONFIG_XOPEN_VER	8	/* XOPEN version */

#define	_CONFIG_PROF_TCK	10	/* profiling ticks per second */

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_SYSCONFIG_H */
