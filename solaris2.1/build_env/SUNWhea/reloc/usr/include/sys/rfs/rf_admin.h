/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_RFS_RF_ADMIN_H
#define	_SYS_RFS_RF_ADMIN_H

#pragma ident	"@(#)rf_admin.h	1.11"

#include <sys/t_lock.h>
#include <sys/stream.h>
#include <sys/rf_comm.h>
#include <sys/rf_adv.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * declarations of RFS internal administrative interfaces.
 */

/* rf_recovery opcodes */
#define	REC_DISCONN	1	/* circuit gone */
#define	REC_KILL	2	/* exit */
#define	REC_FUMOUNT	3	/* forced unmount */
#define	REC_MSG		4

/* rf_recovery_flag values */
#define	RFRECDISCON	0x01
#define	RFRECFUMOUNT	0x02
/*
 * rf_daemon_flag values */
#define	RFDSERVE	0x01
#define	RFDKILL		0x04
#define	RFDASYNC	0x08

/* This is the structure passed to the user daemon */
#define	ULINESIZ	120	/* want a 128-char buffer */
struct u_d_msg {
	int opcode;
	int count;
	char res_name[ULINESIZ];
};

/*
 * Structure that may be registered for rf_daemon processing via the
 * rfa_workenq operation.  rf_daemon always processes its work queue
 * by dequeuing a structure, then calling rfaw_func with the structure
 * address.
 *
 * The user is reponsible for ALL cleanup, including structure disposal.
 *
 * Passed by reference to rfa_workenq.
 *
 * NOTE: rfaw_func may be called with RFS in intermediate state,
 * because the work queue is cleaned up when RFS is started and stopped.
 */
typedef struct rfa_work {
	ls_elt_t	rfaw_elt;
	void		(*rfaw_func)();
	caddr_t		rfaw_farg;
} rfa_work_t;


#ifdef __STDC__
extern int	rfa_workenq(rfa_work_t *);

extern void	rf_signal_serve(long, sr_mount_t *);
extern void	rf_checkq(rcvd_t *, long);
extern void	rf_daemon();
extern void	rfd_stray(mblk_t *);	/* Handle stray messages. */
#else
extern int	rfa_workenq();

extern void	rf_signal_serve();
extern void	rf_checkq();
extern void	rf_daemon();
extern void	rfd_stray();	/* Handle stray messages. */
#endif	/* __STDC__ */


extern int		rf_recovery_flag;
extern struct rcvd	*rf_daemon_rd;
extern int		rf_daemon_flag;

/*
 * protect rfc_info, rfcl_fsinfo, rfsr_fsinfo and rf_srv_info
 *
 * For performance reason, rf_info_lock is not being used. If accuracy
 * of these values become critical for the utility sar, rf_info_lock
 * should be used to protect these data.
 */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_RFS_RF_ADMIN_H */
