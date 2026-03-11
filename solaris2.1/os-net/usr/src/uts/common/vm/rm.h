/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *	(c) 1986,1987,1988,1989,1990  Sun Microsystems, Inc
 *	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#ifndef	_VM_RM_H
#define	_VM_RM_H

#pragma ident	"@(#)rm.h	1.21	92/07/14 SMI"
/*	From:	SVr4.0	"kernel:vm/rm.h	1.8"			*/

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * VM - Resource Management.
 */

#if defined(__STDC__)

extern void	rm_outofanon(void);
extern void	rm_outofhat(void);
extern size_t	rm_asrss(struct as *);
extern size_t	rm_assize(struct as *);

#else

extern void	rm_outofanon();
extern void	rm_outofhat();
extern size_t	rm_asrss(/* as */);
extern size_t	rm_assize(/* as */);

#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_RM_H */
