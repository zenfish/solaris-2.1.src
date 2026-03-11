/*	Copyright (C) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sigfpe.c 1.10 92/04/22 SMI"

/*******************************************************************

		PROPRIETARY NOTICE (Combined)

This source code is unpublished proprietary information
constituting, or derived under license from AT&T's UNIX(r) System V.
In addition, portions of such source code were derived from Berkeley
4.3 BSD under license from the Regents of the University of
California.



		Copyright Notice 

Notice of copyright on this source code product does not indicate 
publication.

	(C) 1986,1987,1988,1989  Sun Microsystems, Inc
	(C) 1983,1984,1985,1986,1987,1988,1989  AT&T.
	          All rights reserved.
********************************************************************/ 

/* Swap handler for SIGFPE codes.	 */

#ifdef ELFOBJ

#ifdef __STDC__
#pragma weak sigfpe = __sigfpe
#endif

#include "libm.h"
#include "libm_synonyms.h"
#define	sigbits	__sigbits		/* beta -> beta2 kludge */
#include <errno.h>
#include <signal.h>
#include <math.h>
#include <sys/types.h>
#include <sys/ucontext.h>
#include <sys/siginfo.h>
#include <stdio.h>
#include <stdlib.h>			/* abort */

#define N_IEEE_EXCEPTION 5	/* Number of floating-point exceptions. */

extern sigfpe_handler_type ieee_handlers[N_IEEE_EXCEPTION];
				/*
				 * (defined in ieee_globals.c)
				 *
				 * Array of pointers to functions
				 * to handle SIGFPE's corresponding
				 * to IEEE fp_exceptions.
				 * sigfpe_default means do not generate
				 * SIGFPE.
				 * An invalid address such as sigfpe_abort
				 * will cause abort on that SIGFPE.
				 * Updated by ieee_handler.
				 */
#ifndef	FPE_INTDIV
#define	FPE_INTDIV	1	/* [integer divide by zero] */
#elif	FPE_INTDIV != 1
#error	FPE_INTDIV != 1
#endif
#ifndef	FPE_INTOVF
#define	FPE_INTOVF	2	/* [integer overflow] */
#elif	FPE_INTOVF != 2
#error	FPE_INTOVF != 2
#endif
#ifndef	FPE_FLTDIV
#define	FPE_FLTDIV	3	/* [floating divide by zero] */
#elif	FPE_FLTDIV != 3
#error	FPE_FLTDIV != 3
#endif
#ifndef	FPE_FLTOVF
#define	FPE_FLTOVF	4	/* [floating overflow] */
#elif	FPE_FLTOVF != 4
#error	FPE_FLTOVF != 4
#endif
#ifndef	FPE_FLTUND
#define	FPE_FLTUND	5	/* [floating underflow] */
#elif	FPE_FLTUND != 5
#error	FPE_FLTUND != 5
#endif
#ifndef	FPE_FLTRES
#define	FPE_FLTRES	6	/* [floating inexact result] */
#elif	FPE_FLTRES != 6
#error	FPE_FLTRES != 6
#endif
#ifndef	FPE_FLTINV
#define	FPE_FLTINV	7	/* [floating invalid operation] */
#elif	FPE_FLTINV != 7
#error	FPE_FLTINV != 7
#endif

#undef	FPE_INTDIV_TRAP
#define	FPE_INTDIV_TRAP		FPE_INTDIV
#undef	FPE_INTOVF_TRAP
#define	FPE_INTOVF_TRAP		FPE_INTOVF
#undef	FPE_FLTDIV_TRAP
#define	FPE_FLTDIV_TRAP		FPE_FLTDIV
#undef	FPE_FLTOVF_TRAP
#define	FPE_FLTOVF_TRAP		FPE_FLTOVF
#undef	FPE_FLTUND_TRAP
#define	FPE_FLTUND_TRAP		FPE_FLTUND
#undef	FPE_FLTINEX_TRAP
#define	FPE_FLTINEX_TRAP	FPE_FLTRES
#undef	FPE_FLTNAN_TRAP
#define	FPE_FLTNAN_TRAP		FPE_FLTINV

#define N_SIGFPE_CODE 8

/* Array of SIGFPE codes. */

static sigfpe_code_type sigfpe_codes[N_SIGFPE_CODE] = {
						FPE_INTDIV_TRAP,
						FPE_INTOVF_TRAP,
						FPE_FLTDIV_TRAP,
						FPE_FLTOVF_TRAP,
						FPE_FLTUND_TRAP,
						FPE_FLTINEX_TRAP,
						FPE_FLTNAN_TRAP,
						0};

/* Array of handlers. */

static sigfpe_handler_type sigfpe_handlers[N_SIGFPE_CODE];

static int      _sigfpe_master_enabled;
/* Originally zero, set to 1 by _enable_sigfpe_master. */

#ifndef BADSIG
#define BADSIG		(void (*)())-1
#endif

static void
_default_sigfpe_handler(sig, siginfo, ucontext)
	int             sig;
	siginfo_t      *siginfo;
	ucontext_t     *ucontext;
{
	char           *label, *addr;
	int             code;

#ifdef lint
	sig = sig;
	ucontext = ucontext;
#endif
	code = siginfo->si_code;	        /* which of 5 fp exceptions? */
	addr = siginfo->_data._fault._addr;	/* where did exception occur? */

	switch (code) {
	case FPE_FLTNAN_TRAP:
		label = "invalid operand";
		break;
	case FPE_FLTINEX_TRAP:
		label = "inexact";
		break;
	case FPE_FLTDIV_TRAP:
		label = "division by zero";
		break;
	case FPE_FLTUND_TRAP:
		label = "underflow";
		break;
	case FPE_FLTOVF_TRAP:
		label = "overflow";
		break;
	default:
		break;
	}

#ifdef __STDC__
	(void) fprintf(stderr, 
                  "Floating point exception %x, %s, occurred at address %p.\n", 
		       code, label, (void *)addr);
#else	/* __STDC__ */
	(void) fprintf(stderr, 
                  "Floating point exception %x, %s, occurred at address %x.\n", 
		       code, label, addr);
#endif	/* __STDC__ */
	abort();
}

static void
_sigfpe_master(sig, siginfo, ucontext)
	int             sig;
	siginfo_t	*siginfo;
	ucontext_t	*ucontext;
{
	int             i;
	int		code;
	enum fp_exception_type exception;

	code = siginfo->si_code;
	for (i = 0; (i < N_SIGFPE_CODE) && (code != sigfpe_codes[i]); i++) ;
	/* Find index of handler. */
	if (i >= N_SIGFPE_CODE)
		i = N_SIGFPE_CODE - 1;
	switch ((int) sigfpe_handlers[i]) {
	case ((int) (SIGFPE_DEFAULT)):
		switch (code) {
		case FPE_FLTNAN_TRAP:
			exception = fp_invalid;
			goto ieee;
		case FPE_FLTINEX_TRAP:
			exception = fp_inexact;
			goto ieee;
		case FPE_FLTDIV_TRAP:
			exception = fp_division;
			goto ieee;
		case FPE_FLTUND_TRAP:
			exception = fp_underflow;
			goto ieee;
		case FPE_FLTOVF_TRAP:
			exception = fp_overflow;
			goto ieee;
		default:	/* The common default treatment is to abort. */
			break;
		}
	case ((int) (SIGFPE_ABORT)):
		abort();
		/* NOTREACHED */
	case ((int) (SIGFPE_IGNORE)):
		return;
	default:		/* User-defined not SIGFPE_DEFAULT or
				 * SIGFPE_ABORT. */
		(sigfpe_handlers[i]) (sig, siginfo, ucontext);
		return;
	}
ieee:
	switch ((int) ieee_handlers[(int) exception]) {
	case ((int) (SIGFPE_DEFAULT)):		      /* Error condition. */
	  	_default_sigfpe_handler(sig, siginfo, ucontext);
		return;
	case ((int) (SIGFPE_IGNORE)):	/* Error condition but ignore it. */
		return;
	case ((int) (SIGFPE_ABORT)):
		abort();
	default:
		(ieee_handlers[(int) exception]) (sig, siginfo, ucontext);
		return;
	}
}

int
_enable_sigfpe_master()
{
	/* Enable the sigfpe master handler always.	 */
	struct sigaction  newsigact, oldsigact;

	newsigact.sa_handler = _sigfpe_master;
	newsigact.sa_mask.sigbits[0] = 0;
	newsigact.sa_mask.sigbits[1] = 0;
	newsigact.sa_mask.sigbits[2] = 0;
	newsigact.sa_mask.sigbits[3] = 0;
	newsigact.sa_flags = SA_SIGINFO;	/* enhanced handler */
	_sigfpe_master_enabled = 1;
	return sigaction(SIGFPE, &newsigact, &oldsigact);
}

int
_test_sigfpe_master()
{
	/*
	 * Enable the sigfpe master handler if it's never been enabled
	 * before. 
	 */

	if (_sigfpe_master_enabled == 0)
		return _enable_sigfpe_master();
	else
		return _sigfpe_master_enabled;
}

sigfpe_handler_type
sigfpe(code, hdl)
	sigfpe_code_type code;
	sigfpe_handler_type hdl;
{
	sigfpe_handler_type oldhdl;
	int             i;

	(void)_test_sigfpe_master();
	for (i = 0; (i < N_SIGFPE_CODE) && (code != sigfpe_codes[i]); i++) ;
	/* Find index of handler. */
	if (i >= N_SIGFPE_CODE) {
		errno = EINVAL;
		return (sigfpe_handler_type) BADSIG;/* Not 0 or SIGFPE code */
	}
	oldhdl = sigfpe_handlers[i];
	sigfpe_handlers[i] = hdl;
	return oldhdl;
}

#else

#include <errno.h>
#include <signal.h>
#include <floatingpoint.h>
#include <stdio.h>

#define N_IEEE_EXCEPTION 5	/* Number of floating-point exceptions. */

extern sigfpe_handler_type ieee_handlers[N_IEEE_EXCEPTION];
				/*
				 * (defined in ieee_globals.c)
				 *
				 * Array of pointers to functions
				 * to handle SIGFPE's corresponding
				 * to IEEE fp_exceptions.
				 * sigfpe_default means do not generate
				 * SIGFPE.
				 * An invalid address such as sigfpe_abort
				 * will cause abort on that SIGFPE.
				 * Updated by ieee_handler.
				 */

#ifndef FPE_INTDIV_TRAP
#define     FPE_INTDIV_TRAP     0x14	/* integer divide by zero */
#endif
#ifndef FPE_CHKINST_TRAP
#define     FPE_CHKINST_TRAP    0x18	/* CHK [CHK2] instruction */
#endif
#ifndef FPE_TRAPV_TRAP
#define     FPE_TRAPV_TRAP      0x1c	/* TRAPV [cpTRAPcc TRAPcc] instr */
#endif
#ifndef FPE_FLTBSUN_TRAP
#define     FPE_FLTBSUN_TRAP    0xc0	/* [branch or set on unordered cond] */
#endif
#ifndef FPE_FLTINEX_TRAP
#define     FPE_FLTINEX_TRAP    0xc4	/* [floating inexact result] */
#endif
#ifndef FPE_FLTDIV_TRAP
#define     FPE_FLTDIV_TRAP     0xc8	/* [floating divide by zero] */
#endif
#ifndef FPE_FLTUND_TRAP
#define     FPE_FLTUND_TRAP     0xcc	/* [floating underflow] */
#endif
#ifndef FPE_FLTOPERR_TRAP
#define     FPE_FLTOPERR_TRAP   0xd0	/* [floating operand error] */
#endif
#ifndef FPE_FLTOVF_TRAP
#define     FPE_FLTOVF_TRAP     0xd4	/* [floating overflow] */
#endif
#ifndef FPE_FLTNAN_TRAP
#define     FPE_FLTNAN_TRAP     0xd8	/* [floating Not-A-Number] */
#endif
#ifndef FPE_FPA_ENABLE
#define     FPE_FPA_ENABLE      0x400	/* [FPA not enabled] */
#endif
#ifndef FPE_FPA_ERROR
#define     FPE_FPA_ERROR       0x404	/* [FPA arithmetic exception] */
#endif

#define N_SIGFPE_CODE 13

/* Array of SIGFPE codes. */

static sigfpe_code_type sigfpe_codes[N_SIGFPE_CODE] = {
						       FPE_INTDIV_TRAP,
						       FPE_CHKINST_TRAP,
						       FPE_TRAPV_TRAP,
						       FPE_FLTBSUN_TRAP,
						       FPE_FLTINEX_TRAP,
						       FPE_FLTDIV_TRAP,
						       FPE_FLTUND_TRAP,
						       FPE_FLTOPERR_TRAP,
						       FPE_FLTOVF_TRAP,
						       FPE_FLTNAN_TRAP,
						       FPE_FPA_ENABLE,
						       FPE_FPA_ERROR,
						       0};

/* Array of handlers. */

static sigfpe_handler_type sigfpe_handlers[N_SIGFPE_CODE];

static int      _sigfpe_master_enabled;
/* Originally zero, set to 1 by _enable_sigfpe_master. */

static void
_default_sigfpe_handler(sig, code, scp, addr)
     int	sig;
     sigfpe_code_type code;
     struct sigcontext *scp;
     char *addr;
{
  char *label;
  switch (code) {
	case FPE_FLTBSUN_TRAP:
	case FPE_FLTOPERR_TRAP:
	case FPE_FLTNAN_TRAP:
    		label = "invalid operand"; break;
	case FPE_FLTINEX_TRAP:
		label = "inexact"; break;
	case FPE_FLTDIV_TRAP:
		label = "division by zero"; break;
	case FPE_FLTUND_TRAP:
		label = "underflow"; break;
	case FPE_FLTOVF_TRAP:
		label = "overflow"; break;
	default:
		break;
	      }

#ifdef __STDC__
  (void) fprintf(stderr,
	"Floating point exception %x, %s, occurred at address %p \n",
	code, label, (void *)addr);
#else	/* __STDC__ */
  (void) fprintf(stderr,
	"Floating point exception %x, %s, occurred at address %x \n",
	code, label, addr);
#endif	/* __STDC__ */
  abort();
}

     

static void
_sigfpe_master(sig, code, scp, addr)
	int             sig;
	sigfpe_code_type code;
	struct sigcontext *scp;
	char *addr;
{
	int             i;
	enum fp_exception_type exception;

	for (i = 0; (i < N_SIGFPE_CODE) && (code != sigfpe_codes[i]); i++);
	/* Find index of handler. */
	if (i >= N_SIGFPE_CODE)
		i = N_SIGFPE_CODE - 1;
	switch ((int)sigfpe_handlers[i]) {
	case (int) SIGFPE_DEFAULT:
		switch (code) {
		case FPE_FLTBSUN_TRAP:
		case FPE_FLTOPERR_TRAP:
		case FPE_FLTNAN_TRAP:
			exception = fp_invalid;
			goto ieee;
		case FPE_FLTINEX_TRAP:
			exception = fp_inexact;
			goto ieee;
		case FPE_FLTDIV_TRAP:
			exception = fp_division;
			goto ieee;
		case FPE_FLTUND_TRAP:
			exception = fp_underflow;
			goto ieee;
		case FPE_FLTOVF_TRAP:
			exception = fp_overflow;
			goto ieee;
		default:	/* The common default treatment is to abort. */
			break;
		}
	case (int) SIGFPE_ABORT:
		abort();
	case (int) SIGFPE_IGNORE:
		return;
	default:		/* User-defined not SIGFPE_DEFAULT or
				 * SIGFPE_ABORT. */
		(sigfpe_handlers[i]) (sig, code, scp, addr);
		return;
	}
ieee:
	switch ((int)ieee_handlers[(int) exception]) {
	case (int) SIGFPE_DEFAULT:	/* Error condition */
	  _default_sigfpe_handler(sig,code,scp,addr);
	  return;
	case (int) SIGFPE_IGNORE:	/* Error condition but ignore it. */
		return;
	case (int) SIGFPE_ABORT:
		abort();
	default:
		(ieee_handlers[(int) exception]) (sig, code, scp, addr);
		return;
	}
}

int
_enable_sigfpe_master()
{
	/* Enable the sigfpe master handler always.	 */
	struct sigvec   newsigvec, oldsigvec;

	newsigvec.sv_handler = _sigfpe_master;
	newsigvec.sv_mask = 0;
	newsigvec.sv_onstack = 0;
	_sigfpe_master_enabled = 1;
	return sigvec(SIGFPE, &newsigvec, &oldsigvec);
}

int
_test_sigfpe_master()
{
	/*
	 * Enable the sigfpe master handler if it's never been enabled
	 * before. 
	 */

	if (_sigfpe_master_enabled == 0)
		return _enable_sigfpe_master();
	else
		return _sigfpe_master_enabled;
}

sigfpe_handler_type
sigfpe(code, hdl)
	sigfpe_code_type code;
	sigfpe_handler_type hdl;
{
	sigfpe_handler_type oldhdl;
	int             i;

	(void)_test_sigfpe_master();
	for (i = 0; (i < N_SIGFPE_CODE) && (code != sigfpe_codes[i]); i++);
	/* Find index of handler. */
	if (i >= N_SIGFPE_CODE) {
		errno = EINVAL;
		return (sigfpe_handler_type) BADSIG;/* Not 0 or SIGFPE code */
	}
	oldhdl = sigfpe_handlers[i];
	sigfpe_handlers[i] = hdl;
	return oldhdl;
}

#endif ELFOBJ
