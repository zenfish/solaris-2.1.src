/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_RFS_RFCL_SUBR_H
#define	_SYS_RFS_RFCL_SUBR_H

#pragma ident	"@(#)rfcl_subr.h	1.2	90/09/13 SMI"	/* SVr4.0 1.4 */

#include <sys/types.h>
#include <sys/vfs.h>
#include <sys/rf_messg.h>
#include <sys/stream.h>
#include <sys/rf_comm.h>
#include <sys/buf.h>
#include <sys/cred.h>
#include <sys/uio.h>
#include <sys/t_lock.h>

#ifdef	__cplusplus
extern "C" {
#endif

#ifdef __STDC__

extern int	rfcl_op(sndd_t *, cred_t *, int, union rq_arg *, mblk_t **,
		    int);
extern int	rfcl_xac(mblk_t **, size_t, rcvd_t *, int, int, int *);
extern void	rfcl_giftfree(mblk_t *, sndd_t **, cred_t *);
extern int	rf_stime(cred_t *);
extern int	rfcl_findsndd(sndd_t **, cred_t *, mblk_t *, vfs_t *);
extern int	rfcl_readmove(mblk_t **, uio_t *, sndd_t *, int *);
extern int	rfcl_writemove(mblk_t **, rf_rwa_t *, sndd_t *, sndd_t *,
		    int *);
extern void	rfcl_signal(sndd_t *);
extern void	rfcl_sdrele(sndd_t **, cred_t *, int);
extern int	rfcl_copysync(sndd_t *, queue_t *, rf_gift_t *);
extern int	rf_falloc();
extern int	rfcl_strategy(struct buf *, cred_t *);
extern int	rfcl_read_op(sndd_t *, cred_t *, int, union rq_arg *,
		    rf_rwa_t *);
extern int	rfcl_write_op(sndd_t *, cred_t *, int, rf_rwa_t *);
extern int	rfcl_uioclone(uio_t *, rf_rwa_t *, size_t *);
extern void	rfcl_reqsetup(mblk_t *, sndd_t *, cred_t *, int, ulong);

#else

extern int	rfcl_op();
extern int	rfcl_xac();
extern void	rfcl_giftfree();
extern int	rf_stime();
extern int	rfcl_findsndd();
extern int	rfcl_readmove();
extern int	rfcl_writemove();
extern void	rfcl_signal();
extern void	rfcl_sdrele();
extern int	rfcl_copysync();
extern int	rf_falloc();
extern int	rfcl_strategy();
extern int	rfcl_read_op();
extern int	rfcl_write_op();
extern int	rfcl_uioclone();
extern void	rfcl_reqsetup();

#endif	/* __STDC__ */

extern union rq_arg	init_rq_arg;

/*
 * the standard number of times to send a request in the presence of
 * flow control replies
 */
#if !defined(RFCL_MAXTRIES)
#define	RFCL_MAXTRIES	10
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_RFS_RFCL_SUBR_H */
