/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)vm_rm.c	1.26	92/07/14 SMI"
/*	From:	SVr4.0	"kernel:vm/vm_rm.c	1.9"		*/

/*
 * VM - resource manager
 * As you can see, it needs lots of work
 */

#include "sys/types.h"
#include "sys/t_lock.h"
#include "sys/param.h"
#include "sys/systm.h"
#include "sys/errno.h"
#include "sys/signal.h"
#include "sys/user.h"
#include "sys/proc.h"
#include "sys/cmn_err.h"

#include "vm/hat.h"
#include "vm/as.h"
#include "vm/rm.h"
#include "vm/seg.h"
#include "vm/page.h"

/*
 * This routine is called when we couldn't allocate an anon slot.
 * For now, we simply print out a message and kill of the process
 * who happened to have gotten burned.
 *
 * XXX - swap reservation needs lots of work so this only happens in
 * `nice' places or we need to have a method to allow for recovery.
 */
void
rm_outofanon()
{
	struct proc *p;

	p = ttoproc(curthread);
	cmn_err(CE_WARN,
	    "Sorry, pid %d (%s) was killed due to lack of swap space\n",
	    p->p_pid, u.u_comm);
	/*
	 * To be sure no looping (e.g. in vmsched trying to
	 * swap out) mark process locked in core (as though
	 * done by user) after killing it so no one will try
	 * to swap it out.
	 */
	psignal(p, SIGKILL);
	mutex_enter(&p->p_lock);
	p->p_flag |= SLOCK;
	mutex_exit(&p->p_lock);
	/*NOTREACHED*/
}

void
rm_outofhat()
{

	cmn_err(CE_PANIC, "out of mapping resources");		/* XXX */
	/*NOTREACHED*/
}

/*
 * Yield the size of an address space.
 *
 * The size can only be used as a hint since we cannot guarentee it
 * will stay the same size unless the as->a_lock is held by the caller.
 * We can read the value of as->a_size without holding a lock since
 * it is always read "atomicly".
 */
size_t
rm_assize(as)
	register struct as *as;
{
	if (as != (struct as *)NULL)
		return (as->a_size);
	else
		return (0);
}

/*
 * Yield the memory claim requirement for an address space.
 *
 * This is currently implemented as the number of active hardware
 * translations that have page structures.  Therefore, it can
 * underestimate the traditional resident set size, eg, if the
 * physical page is present and the hardware translation is missing;
 * and it can overestimate the rss, eg, if there are active
 * translations to a frame buffer with page structs.
 * Also, it does not take sharing into account.
 */
size_t
rm_asrss(as)
	register struct as *as;
{
	/*
	 * This field is protected by the hat layer lock.
	 */
	if (as != (struct as *)NULL)
		return (as->a_rss);
	else
		return (0);
}
