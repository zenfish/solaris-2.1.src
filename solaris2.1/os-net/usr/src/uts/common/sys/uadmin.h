/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_UADMIN_H
#define	_SYS_UADMIN_H

#pragma ident	"@(#)uadmin.h	1.11	92/07/14 SMI"	/* SVr4.0 11.7 */

#ifdef	__cplusplus
extern "C" {
#endif

#define	A_REBOOT	1
#define	A_SHUTDOWN	2
#define	A_REMOUNT	4
#define	A_SWAPCTL	16
/*			17-21	   reserved for obsolete interface */

#define	AD_HALT		0	/* halt the processor */
#define	AD_BOOT		1	/* multi-user reboot of /unix */
#define	AD_IBOOT	2	/* multi-user reboot, ask for name of file */
#define	AD_SBOOT	3	/* single-user reboot of /unix */
#define	AD_SIBOOT	4	/* single-user reboot, ask for name of file */
#define	AD_PANIC	5	/* multi-user reboot of /unix after crash */
				/* dump */

#if defined(__STDC__) && !defined(_KERNEL)
int uadmin(int, int, int);
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_UADMIN_H */
