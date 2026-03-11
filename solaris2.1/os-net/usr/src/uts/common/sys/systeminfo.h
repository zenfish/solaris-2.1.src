/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_SYSTEMINFO_H
#define	_SYS_SYSTEMINFO_H

#pragma ident	"@(#)systeminfo.h	1.13	92/07/14 SMI"	/* SVr4.0 1.4 */

#ifdef	__cplusplus
extern "C" {
#endif

#ifdef	_KERNEL
extern char architecture[];
extern char hw_serial[];
extern char hw_provider[];
extern char srpc_domain[];
extern char kerb_realm[];
#endif	/* _KERNEL */

/*
 * Commands to sysinfo()
 */

#define	SI_SYSNAME		1	/* return name of operating system */
#define	SI_HOSTNAME		2	/* return name of node */
#define	SI_RELEASE 		3	/* return release of operating system */
#define	SI_VERSION		4	/* return version field of utsname */
#define	SI_MACHINE		5	/* return kind of machine */
#define	SI_ARCHITECTURE		6	/* return instruction set arch */
#define	SI_HW_SERIAL		7	/* return hardware serial number */
#define	SI_HW_PROVIDER		8	/* return hardware manufacturer */
#define	SI_SRPC_DOMAIN		9	/* return secure RPC domain */
/*
 * These commands are unpublished interfaces to sysinfo().
 */
#define	SI_SET_HOSTNAME		258	/* set name of node */
					/*  -unpublished option */
#define	SI_SET_SRPC_DOMAIN	265	/* set secure RPC domain */
					/* -unpublished option */
#define	SI_SET_KERB_REALM	266	/* set kerberos realm */
					/* -unpublished option */
#define	SI_KERB_REALM		267	/* return kerberos realm */
					/* -unpublished option */

#define	DOM_NM_LN		64	/* maximum length of domain name */

#if !defined(_KERNEL)
#if defined(__STDC__)
int sysinfo(int, char *, long);
#else
int sysinfo();
#endif
#endif

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_SYSTEMINFO_H */
