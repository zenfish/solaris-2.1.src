#ident	"@(#)lwp_create.c	1.2	92/07/14 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/asm_linkage.h>
#include <sys/ucontext.h>
#include "lwp.h"

lwp_id_t
_lwp_create(sp, func, arg, flags)
	caddr_t sp;
	void (*func)();
	int arg;
	int flags;
{
	ucontext_t uc;

	memset((caddr_t)&uc, 0, sizeof (ucontext_t));
	uc.uc_mcontext.gregs[PC] = (int)func;
	uc.uc_mcontext.gregs[nPC] = (int)func + sizeof(int);
	uc.uc_mcontext.gregs[O0] = (int)arg;
	uc.uc_mcontext.gregs[SP] = (int)(sp);
	return (__lwp_create(&uc, flags));
}

lwp_id_t
lwp_create(stk, stksize, func, arg, flags)
	caddr_t stk;
	int stksize;
	void (*func)();
	long arg;
	int flags;
{
	caddr_t sp = (caddr_t)SA((int)stk + stksize);

	return (_lwp_create(sp, func, arg, flags));
}

