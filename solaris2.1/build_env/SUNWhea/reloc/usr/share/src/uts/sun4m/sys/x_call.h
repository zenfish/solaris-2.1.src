/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef	_SYS_X_CALL_H
#define	_SYS_X_CALL_H

#pragma ident	"@(#)x_call.h	1.13	92/07/14 SMI"

#ifdef	MP

/*
 * For sun4m, we only have two cross call levels:
 * a low priority one which uses a level-1 soft interrupt
 * (printf uses this to print using CPU0), and a high
 * priority one which uses a level-15 soft interrupt
 * (the TLB/VAC consistency code uses this).
 */
#include <sys/xc_levels.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * States of a cross-call session. (stored in xc_state field of the
 * per-CPU area).
 */
#define	XC_DONE		0	/* x-call session done */
#define	XC_HOLD		1	/* spin doing nothing */
#define	XC_SYNC_OP	2	/* perform a synchronous operation */
#define	XC_CALL_OP	3	/* perform a call operation */
#define	XC_WAIT		4	/* capture/release. callee has seen wait */

#ifndef _ASM

typedef	unsigned long cpuset_t;	/* a set of CPUs */

struct	xc_mbox {
	int	(*func)();
	int	arg1;
	int	arg2;
	int	arg3;
	cpuset_t set;
	int	saved_pri;
};

/*
 * Cross-call routines.
 */
#if defined(__STDC__)

extern void	xc_init();
extern void	xc_serv(int);
extern void	xc_call(int, int, int, int, cpuset_t, int (*)());
extern void	xc_sync(int, int, int, int, cpuset_t, int (*)());
extern void	xc_capture_cpus(cpuset_t);
extern void	xc_release_cpus();

#endif	/* __STDC__ */

#endif	/* !_ASM */

#ifdef	__cplusplus
}
#endif

#endif	/* MP */
#endif	/* _SYS_X_CALL_H */
