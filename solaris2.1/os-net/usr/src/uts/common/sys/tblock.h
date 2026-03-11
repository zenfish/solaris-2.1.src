#ifndef	_SYS_TBLOCK_H
#define	_SYS_TBLOCK_H

#pragma ident	"@(#)tblock.h	1.4	92/07/14 SMI"

#include <sys/thread.h>

#ifdef	_KERNEL

#ifdef	__cplusplus
extern "C" {
#endif

#ifdef	__STDC__
extern void t_block_sig(caddr_t, turnstile_id_t *, syncobj_t);
extern void t_block(caddr_t, turnstile_id_t *, syncobj_t);
extern kthread_t *t_release(turnstile_id_t *, qobj_t);
extern void t_release_all(turnstile_id_t *, qobj_t);
extern int t_waitqempty(turnstile_id_t, qobj_t);
#else
extern void t_block_sig();
extern void t_block();
extern kthread_t *t_release();
extern void t_release_all();
extern int t_waitqempty();
#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _KERNEL */

#endif	/* _SYS_TBLOCK_H */
