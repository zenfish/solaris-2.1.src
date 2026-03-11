/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */
#ifndef	_SYS_PRIOINHERIT_H
#define	_SYS_PRIOINHERIT_H

#pragma ident	"@(#)prioinherit.h	1.5	92/07/14 SMI"

#include <sys/thread.h>
#include <sys/sleepq.h>


#ifdef __cplusplus
extern "C" {
#endif

#ifdef	_KERNEL

#ifdef __cplusplus
extern "C" {
#endif

#ifdef	__STDC__

extern void	pi_willto(kthread_t *);
extern void	pi_inheritfrom(kthread_t *, turnstile_id_t);
extern void	pi_waive(kthread_t *, turnstile_id_t);
extern void	pi_amend(kthread_t *, turnstile_id_t);
extern void	pi_setinv(kthread_t *, pirec_t *);
extern void	pi_clrinv(kthread_t *, pirec_t *);
extern int	pi_inheritor(kthread_t *, turnstile_id_t);

#else

extern void	pi_willto();
extern void	pi_inheritfrom();
extern void	pi_waive();
extern void	pi_amend();
extern int	pi_inheritor();
extern void	pi_setinv();
extern void	pi_clrinv();

#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_PRIOINHERIT_H */
