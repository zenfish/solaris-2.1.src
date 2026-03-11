/*
 * Copyright (c) 1987-1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)ptms_conf.c	1.7	92/07/14 SMI"

/*
 * Pseudo-terminal driver.
 *
 * Configuration dependent variables
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/termios.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/kmem.h>
#include <sys/ptms.h>

#ifndef	NPTY
#define	NPTY	48		/* crude XXX */
#endif

int	pt_cnt = NPTY;

struct	pt_ttys *ptms_tty;

/*
 * Allocate space for data structures at runtime.
 */
ptms_initspace()
{
	ptms_tty = (struct pt_ttys *)
	    kmem_zalloc(pt_cnt * sizeof (struct pt_ttys), KM_SLEEP);
}
