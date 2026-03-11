/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)makectxt.c	1.8	92/08/12 SMI"	/* SVr4.0 1.4	*/

#ifdef __STDC__
	#pragma weak makecontext = _makecontext
#endif
#include "synonyms.h"
#include <stdarg.h>
#include <ucontext.h>

void
#ifdef __STDC__
makecontext(ucontext_t *ucp, void (*func)(), int argc, ...)
#else
makecontext(ucp, func, argc, va_alist)
ucontext_t *ucp;
void (*func)();
int argc;
va_dcl
#endif
{

	register greg_t *reg;
	int *sp, *tsp;
	int argno;
	va_list ap;

	reg = ucp->uc_mcontext.gregs;
	reg[REG_PC] = (greg_t)func;
	reg[REG_nPC] = reg[REG_PC] + 0x4;

	sp = (int *)ucp->uc_stack.ss_sp;
	*sp-- = (int)ucp->uc_link;		/* sp-- stack grows down */

#ifdef __STDC__
	va_start(ap, ...);
#else
	va_start(ap, va_alist);
#endif
	argno = 0;
	sp -= argc;		/* Set aside space for arguments */
	tsp = sp;

	/*
	 * Copy the parameters, the first 6 to registers and the stack
	 * the remaining to the stack.
	 */

	while (argno < argc) {
		if (argno < 6)
			*tsp++ =  reg[REG_O0 + argno] = va_arg(ap, int);
		else
			*tsp++ =  va_arg(ap, int);
		argno++;
	}

	sp--;				/* `hidden' param	*/

	sp -= 16;			/* Register save area   */

	ucp->uc_stack.ss_sp = (char *) sp;
	reg[REG_O6] = (int)sp;		/* sp (when done)	*/
	reg[REG_O7] = (int)setcontext;	/* return pc		*/
}
