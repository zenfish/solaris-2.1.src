/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_DISP_H
#define	_SYS_DISP_H

#pragma ident	"@(#)disp.h	1.16	92/08/28 SMI"	/* SVr4.0 1.11	*/

#include <sys/priocntl.h>
#include <sys/cpuvar.h>
#include <sys/thread.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * The following is the format of a dispatcher queue entry.
 */
typedef struct dispq {
	kthread_id_t	dq_first;	/* first thread on queue or NULL */
	kthread_id_t	dq_last;	/* last thread on queue or NULL */
	int		dq_sruncnt;	/* number of loaded, runnable */
					/*    threads on queue */
} dispq_t;


#ifdef _KERNEL

/*
 * Global scheduling variables.
 *	- See sys/cpuvar.h for CPU-local variables.
 */
extern int	npwakecnt;	/* count of non-preemptive wakeups */
extern int	maxrunpri;	/* priority of highest priority active queue */
extern int	nrunnable;	/* number of runnable threads */
extern int	nswapped;	/* number of swapped threads on runq */


/*
 * Public scheduling functions.
 */
#if defined(__STDC__)

extern boolean_t	dispdeq(kthread_id_t);
extern int	getcid(char *clname, id_t *cidp);
extern int	parmsin(pcparms_t *parmsp, kthread_id_t reqtp,
		    kthread_id_t targtp);
extern int	parmsout(pcparms_t *parmsp, kthread_id_t targtp);
extern int	parmsset(pcparms_t *parmsp, kthread_id_t targtp);
extern void	dispinit();
extern void	getglobpri(pcparms_t *parmsp, pri_t *globprip);
extern void	parmsget(kthread_id_t tp, pcparms_t *parmsp);
extern void	preempt(void);
extern void	setbackdq(kthread_id_t);
extern void	setfrontdq(kthread_id_t);
extern void	swtch(void);
extern void	dq_sruninc(pri_t pri);
extern void	dq_srundec(pri_t pri);
extern void	cpu_choose(kthread_id_t);
extern void	cpu_rechoose(kthread_id_t);
extern void	cpu_surrender(kthread_id_t);
extern void	kpreempt(int);

#else

extern boolean_t	dispdeq();
extern int	getcid(), parmsin(), parmsout(), parmsset();
extern void	dispinit(), getglobpri(), parmsget(), preempt();
extern void	setbackdq(), setfrontdq(), swtch(), dq_sruninc(), dq_srundec();
extern void	cpu_choose(), cpu_rechoose(), cpu_surrender(), kpreempt();

#endif	/* __STDC__ */

#define	kpreempt_disable()	(curthread->t_preempt++)
#define	kpreempt_enable()				\
	{						\
		if (--curthread->t_preempt == 0 &&	\
		    CPU->cpu_kprunrun)			\
			kpreempt(0);			\
	}

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_DISP_H */
