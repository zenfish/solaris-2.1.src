/*
 * Copyright (c) 1987-1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_MODULE_H
#define	_SYS_MODULE_H

#pragma ident	"@(#)module.h	1.12	92/10/08 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * for all module type IDs,
 * the low 8 bits is the same
 * as the value read from
 * the module control register.
 * the remainder reflects
 */
#define	VIKING		0x0000		/* Viking without ECache */
#define	VIKING_M	0x0100		/* Viking with MXCC */

#define	ROSS604		0x0010		/* Ross 604-64k module */
#define	ROSS605		0x001F		/* Ross 605-64k module (software) */
#define	ROSS605_A2	0x001F		/* Ross 605-64k module	(rev A2) */
#define	ROSS605_A3	0x001E		/* Ross 605-64k module	(rev A3) */
#define	ROSS605_A4	0x001D		/* Ross 605-64k module	(rev A4) */
#define	ROSS605_A8	0x001B		/* Ross 605-64k module	(rev A8) */
#define	ROSS605_D	0x011F		/* Ross 605-128k module */

#define	TSUNAMI		0x0041		/* Tsunami (Sunergy) */
#define	SSPARC		TSUNAMI		/* XXX - remove after editing */
					/*   autoconf.c */



/* mc_type defines */
enum mc_type {MC_MMC, MC_EMC};

/*
 * We can dynamically add or remove support for
 * modules of various sorts by adding them
 * to, or removing them from, this table.
 *
 * The semantics are: VERY VERY early in the
 * execution of the kernel, the module control
 * register (at address zero, ASI four) is read,
 * and this table is scanned. If the bits specified
 * in the mcr_mask entry are set to the value
 * specified in the mcr_chk entry, then the
 * specified setup_func is called.
 */
struct module_linkage {
	int	mcr_mask;
	int	mcr_chk;
	void  (*setup_func)();
};

/*
 * So we can see the "module_info" table
 * where we need it. The table itsself
 * is allocated and filled in the file
 * module_conf.c
 * which is available in binary configurations
 * so "module drivers" may be added.
 */
extern struct module_linkage    module_info[];

/*
 * The following pointers to functions are staticly
 * initialized to an innocuous "safe" value.
 * In general, MMU related things are set up to
 * do the right thing for the SPARC Reference MMU,
 * and VAC related things are pointed at an
 * empty stub somewhere, but this may change
 * without this header file being updated so
 * go check it out.
 *
 * It is the primary job of the "setup_func"
 * for a module to change these vectors wherever
 * necessary to reference the proper service
 * function for the detected module type.
 */
extern int    (*v_mmu_getcr)();
extern int    (*v_mmu_getctp)();
extern int    (*v_mmu_getctx)();
extern int    (*v_mmu_probe)();
extern void   (*v_mmu_setcr)();
extern void   (*v_mmu_setctp)();
extern void   (*v_mmu_setctxreg)();
extern void   (*v_mmu_flushall)();
extern void   (*v_mmu_flushctx)();
extern void   (*v_mmu_flushrgn)();
extern void   (*v_mmu_flushseg)();
extern void   (*v_mmu_flushpage)();
extern void   (*v_mmu_flushpagectx)();
extern int    (*v_mmu_writepte)();
extern void   (*v_mmu_writeptp)();
extern int    (*v_mp_mmu_writepte)();
extern void   (*v_mmu_getsyncflt)();
extern void   (*v_mmu_getasyncflt)();
extern void   (*v_mmu_chk_wdreset)();
extern int    (*v_mmu_ltic)();
extern int    (*v_mmu_handle_ebe)();
extern void   (*v_mmu_log_module_err)();

extern void   (*v_pac_init)();
extern void   (*v_pac_flushall)();
extern int    (*v_pac_parity_chk_dis)();

extern void   (*v_vac_init)();
extern void   (*v_vac_usrflush)();
extern void   (*v_vac_ctxflush)();
extern void   (*v_vac_rgnflush)();
extern void   (*v_vac_segflush)();
extern void   (*v_vac_pageflush)();
extern void   (*v_vac_pagectxflush)();
extern void   (*v_vac_flush)();
extern void   (*v_turn_cache_on)();

extern void   (*v_cache_flushall)();
extern void   (*v_cache_flushctx)();
extern void   (*v_cache_flushrgn)();
extern void   (*v_cache_flushseg)();
extern void   (*v_cache_flushpage)();
extern void   (*v_cache_flushpagectx)();

#ifdef	__cplusplus
}
#endif

#endif /* _SYS_MODULE_H */
