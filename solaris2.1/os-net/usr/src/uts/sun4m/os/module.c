/*
 * Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)module.c	1.13	92/10/14 SMI"

#include <sys/machparam.h>
#include <sys/module.h>
#include <sys/types.h>
#include <sys/cpu.h>

/* Generic pointer to specific routine related to modules */

/*
 * Module_setup is called from locore.s, very early.  It will look
 * at the implementation and version number of the module, and decide
 * which routines to use for modules specific tasks. Note that the
 * relation between impl/vers and the routine to be called is encoded
 * in a table in module_conf.c, which can be distributed in source
 * form if we wish and is intended to make porting to new modules
 * a lot easier -- think about "module drivers".
 */

#ifdef	NOPROM
/* FIXME: should be replaced by cpuinfo */
/* note: autoconf also uses this, a little. */

/*
 * If we don't have a prom (some SAS runs are done
 * like this, before fakeproms are made available
 * for the platform being simulated) we need to figure
 * out what our "module_type" is.
 */
extern int	module_type;

#endif	NOPROM

#ifndef lint
extern int	srmmu_mmu_getcr();
extern int	srmmu_mmu_getctp();
extern int	srmmu_mmu_getctx();
extern int	srmmu_mmu_probe();
extern void	srmmu_mmu_setcr();
extern void	srmmu_mmu_setctp();
extern void	srmmu_mmu_setctxreg();
extern void	srmmu_mmu_flushall();
extern void	srmmu_mmu_flushctx();
extern void	srmmu_mmu_flushrgn();
extern void	srmmu_mmu_flushseg();
extern void	srmmu_mmu_flushpage();
extern void	srmmu_mmu_flushpagectx();
extern void	srmmu_mmu_getsyncflt();
extern void	srmmu_mmu_getasyncflt();
extern void	srmmu_mmu_chk_wdreset();
extern int	srmmu_mmu_ltic();
extern int	sun4m_handle_ebe();
#else
int	srmmu_mmu_getcr(){ return 0; }
int	srmmu_mmu_getctp(){ return 0; }
int	srmmu_mmu_getctx(){ return 0; }
int	srmmu_mmu_probe(){ return 0; }
void	srmmu_mmu_setcr(){}
void	srmmu_mmu_setctp(){}
void	srmmu_mmu_setctxreg(){}
void	srmmu_mmu_flushall(){}
void	srmmu_mmu_flushctx(){}
void	srmmu_mmu_flushrgn(){}
void	srmmu_mmu_flushseg(){}
void	srmmu_mmu_flushpage(){}
void	srmmu_mmu_flushpagectx(){}
void	srmmu_mmu_getsyncflt(){}
void	srmmu_mmu_getasyncflt(){}
void	srmmu_mmu_chk_wdreset(){}
int	srmmu_mmu_ltic(){ return 0; }
int	sun4m_handle_ebe() { return 0; }
#endif

#ifndef	lint
extern void	srmmu_noop();
extern int	srmmu_inoop();
#else
void	srmmu_noop(){}
int	srmmu_inoop(){ return 0; }
#endif

int	(*v_mmu_getcr)() = srmmu_mmu_getcr;
int	(*v_mmu_getctp)() = srmmu_mmu_getctp;
int	(*v_mmu_getctx)() = srmmu_mmu_getctx;
int	(*v_mmu_probe)() = srmmu_mmu_probe;
void	(*v_mmu_setcr)() = srmmu_mmu_setcr;
void	(*v_mmu_setctp)() = srmmu_mmu_setctp;
void	(*v_mmu_setctxreg)() = srmmu_mmu_setctxreg;
void	(*v_mmu_flushall)() = srmmu_mmu_flushall;
void	(*v_mmu_flushctx)() = srmmu_mmu_flushctx;
void	(*v_mmu_flushrgn)() = srmmu_mmu_flushrgn;
void	(*v_mmu_flushseg)() = srmmu_mmu_flushseg;
void	(*v_mmu_flushpage)() = srmmu_mmu_flushpage;
void	(*v_mmu_flushpagectx)() = srmmu_mmu_flushpagectx;
int	(*v_mmu_writepte)() = srmmu_inoop;
int	(*v_mp_mmu_writepte)() = srmmu_inoop;
void	(*v_mmu_writeptp)() = srmmu_noop;
void	(*v_mmu_getsyncflt)() = srmmu_mmu_getsyncflt;
void	(*v_mmu_getasyncflt)() = srmmu_mmu_getasyncflt;
void	(*v_mmu_chk_wdreset)() = srmmu_mmu_chk_wdreset;
int	(*v_mmu_ltic)() = srmmu_mmu_ltic;
int	(*v_mmu_handle_ebe)() = sun4m_handle_ebe;
void	(*v_mmu_log_module_err)() = srmmu_noop;

void	(*v_pac_init)() = srmmu_noop;
void	(*v_pac_flushall)() = srmmu_noop;
int	(*v_pac_parity_chk_dis)() = srmmu_inoop;

void	(*v_vac_init)() = srmmu_noop;
void	(*v_vac_usrflush)() = srmmu_noop;
void	(*v_vac_ctxflush)() = srmmu_noop;
void	(*v_vac_rgnflush)() = srmmu_noop;
void	(*v_vac_segflush)() = srmmu_noop;
void	(*v_vac_pageflush)() = srmmu_noop;
void	(*v_vac_pagectxflush)() = srmmu_noop;
void	(*v_vac_flush)() = srmmu_noop;
void	(*v_turn_cache_on)() = srmmu_noop;

/*
 * Vectors for flushing both TLB and VAC.  Default to the
 * generic SRMMU routines for flushing just the TLB.
 */
void	(*v_cache_flushall)() = srmmu_mmu_flushall;
void	(*v_cache_flushctx)() = srmmu_mmu_flushctx;
void	(*v_cache_flushrgn)() = srmmu_mmu_flushrgn;
void	(*v_cache_flushseg)() = srmmu_mmu_flushseg;
void	(*v_cache_flushpage)() = srmmu_mmu_flushpage;
void	(*v_cache_flushpagectx)() = srmmu_mmu_flushpagectx;

void
module_setup(mcr)
	int	mcr;
{
	extern int module_info_size;
	int	i = module_info_size;
	struct module_linkage *p = module_info;

#ifdef	NOPROM
	register int    mt = mcr >> 24;

/*
 * Collapse 604-f into 604.
 */
	if (mt == ROSS604f)
		mt = ROSS604;

/*
 * Collapse the various revisions of Ross 605 into one number.
 */
	if ((mt == ROSS605_A3) || (mt == ROSS605_A4))
		mt = ROSS605;

	module_type = mt;
#endif	NOPROM

#ifdef	lint
	v_mmu_getcr = v_mmu_getcr;
	v_mmu_getctp = v_mmu_getctp;
	v_mmu_getctx = v_mmu_getctx;
	v_mmu_probe = v_mmu_probe;
	v_mmu_setcr = v_mmu_setcr;
	v_mmu_setctp = v_mmu_setctp;
	v_mmu_setctx = v_mmu_setctx;
	v_mmu_flushall = v_mmu_flushall;
	v_mmu_flushctx = v_mmu_flushctx;
	v_mmu_flushrgn = v_mmu_flushrgn;
	v_mmu_flushseg = v_mmu_flushseg;
	v_mmu_flushpage = v_mmu_flushpage;
	v_mmu_flushpagectx = v_mmu_flushpagectx;
	v_mmu_getsyncflt = v_mmu_getsyncflt;
	v_mmu_getasyncflt = v_mmu_getasyncflt;
	v_mmu_chk_wdreset = v_mmu_chk_wdreset;
	v_mmu_ltic = v_mmu_ltic;
	v_mmu_handle_ebe = v_mmu_handle_ebe;
	v_mmu_log_module_err = v_mmu_log_module_err;

	v_pac_init = v_pac_init;
	v_pac_flushall = v_pac_flushall;
	v_pac_parity_chk_dis = v_pac_parity_chk_dis;

	v_vac_init = v_vac_init;
	v_vac_usrflush = v_vac_usrflush;
	v_vac_ctxflush = v_vac_ctxflush;
	v_vac_rgnflush = v_vac_rgnflush;
	v_vac_segflush = v_vac_segflush;
	v_vac_pageflush = v_vac_pageflush;
	v_vac_pagectxflush = v_vac_pagectxflush;
	v_vac_flush = v_vac_flush;
	v_turn_cache_on = v_turn_cache_on;

	v_cache_flushall = v_cache_flushall;
	v_cache_flushctx = v_cache_flushctx;
	v_cache_flushrgn = v_cache_flushrgn;
	v_cache_flushseg = v_cache_flushseg;
	v_cache_flushpage = v_cache_flushpage;
	v_cache_flushpagectx = v_cache_flushpagectx;
#endif	/* lint */

	while (i-->0) {
		if ((mcr & p->mcr_mask) == p->mcr_chk)
			(*(p->setup_func))(mcr);
		++p;
	}
}
