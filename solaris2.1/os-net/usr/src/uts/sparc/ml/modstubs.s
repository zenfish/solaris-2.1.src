/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */


#pragma ident  "@(#)modstubs.s 1.32     92/08/28 SMI"

#include <sys/asm_linkage.h>

#if defined(lint)

#ifndef BUILD_STATIC
char stubs_base[1], stubs_end[1];
#endif	/* BUILD_STATIC */

#else	/* lint */

/* WARNING: there is no check for forgetting to write END_MODULE,
 * and if you do, the kernel will most likely crash.  Be careful
 *
 * This file assumes that all of the contributions to the data segment
 * will be contiguous in the output file, even though they are separated
 * by pieces of text.  This is safe for all assemblers I know of now...
 */

/* This file uses ansi preprocessor features:
 *
 * 1. 	#define mac(a) extra_ ## a     -->   mac(x) expands to extra_a
 * The old version of this is
 *      #define mac(a) extra_/.*.*./a
 * but this fails if the argument has spaces "mac ( x )"
 * (Ignore the dots above, I had to put them in to keep this a comment.)
 *
 * 2.   #define mac(a) #a             -->    mac(x) expands to "x"
 * The old version is
 *      #define mac(a) "a"
 *
 * For some reason, the 5.0 preprocessor isn't happy with the above usage.
 * For now, we're not using these ansi features.
 *
 * The reason is that "the 5.0 ANSI preprocessor" is built into the compiler
 * and is a tokenizing preprocessor. This means, when confronted by something
 * other than C token generation rules, strange things occur. In this case,
 * when confronted by an assembly file, it would turn the token ".globl" into
 * two tokens "." and "globl". For this reason, the traditional, non-ANSI
 * prepocessor is used on assembly files.
 *
 * It would be desirable to have a non-tokenizing cpp (accp?) to use for this.
 */

/*
 * This file contains the stubs routines for modules which can be autoloaded.
 * stub_install_common is a small assembly routine in XXX.s that calls
 * the c function install_stub.
 */
#define MODULE(module,namespace) \
	.seg	".data"; \
module/**/_modname: \
	.ascii	"namespace/module" ; \
	.byte	0; \
	.align	4; \
module/**/_modinfo: ; \
	.word module/**/_modname; \
	.word 0		/* storage for modctl pointer */

	/* then stub_info structures follow until a mods_func_adr is 0 */

/* this puts a 0 where the next mods_func_adr would be */
#define END_MODULE(module) .word 0

#define STUB(module, fcnname, retfcn) STUB_COMMON(module, fcnname, \
						mod_hold_stub, retfcn, 0)

/* "weak stub", don't load on account of this call */
#define WSTUB(module, fcnname, retfcn) STUB_COMMON(module, fcnname, \
						retfcn, retfcn, 1)

#define STUB_COMMON(module, fcnname, install_fcn, retfcn, weak) \
	.seg	".text"; \
	.global	fcnname; \
fcnname: \
	save	%sp,-SA(MINFRAME), %sp;	/* new window */ \
	sethi	%hi(fcnname/**/_info), %l5; \
	or	%l5, %lo(fcnname/**/_info), %l5; \
	ld	[%l5+0x10], %l1;	/* weak?? */ \
	cmp	%l1, 0; \
	be,a	1f;			/* not weak */ \
	restore; \
	ld	[%l5+0xc], %l1;		/* yes, installed?? */ \
	ld	[%l5], %l0; \
	cmp	%l1, %l0; \
	bne,a	1f;			/* yes, so do the mod_hold thing */ \
	restore; \
	mov	%l0, %g1; \
	jmpl	%g1, %g0;		/* no, just jump to retfcn */ \
	restore; \
1: \
	sub	%fp, %sp, %g1;	/* get size of callers stack frame */ \
	neg	%g1; \
	save	%sp, %g1, %sp;	/* create new frame same size */ \
	mov	%g1, %l4; \
	sethi	%hi(stubs_common_code), %g1; \
	or	%g1, %lo(stubs_common_code), %g1; \
	sethi	%hi(fcnname/**/_info), %l5; \
	jmpl	%g1, %g0; \
	or	%l5, %lo(fcnname/**/_info), %l5; \
	.seg ".data"; \
	.align	 4; \
fcnname/**/_info: \
	.word	install_fcn; \
	.word	module/**/_modinfo; \
	.word	fcnname; \
	.word	retfcn; \
	.word   weak

	/*
	 * We jump here with the fcnname_info pointer in l5
	 * and the frame size in %l4.
	 */
stubs_common_code:

	
	mov	%sp, %l0;
	neg	%l4;
	cmp	%l4, 0x40;	/* If stack isn't any bigger than 0x40 */
	ble,a	2f;		/* then don't copy anything */
	mov	%l5, %o0;
	sub	%l4, 0x40, %l4;	/* skip locals and outs */
	add	%l0, 0x40, %l0;
	add	%fp, 0x40, %l1;	/* get original sp before save */
1:
	ldd	[%l1], %l2;
	inc	8, %l1;
	std	%l2, [%l0];
	deccc	8, %l4;
	bg,a	1b;
	inc	8, %l0;
2:
	call	mod_hold_stub;	/* Hold the module */
	mov	%l5, %o0;
	cmp	%o0, 0xffffffff; /* If error then return error (panic?)*/
	bne,a	1f;
	mov	%o0, %l0;
	ld	[%l5+0xc], %i0;
	ret;
	restore;
1:
	ld	[%l5], %g1;
	mov	%i0, %o0;	/* copy over incoming args, if number of */
	mov	%i1, %o1;	/* args is > 6 then we copied them above */
	mov	%i2, %o2;
	mov	%i3, %o3;
	mov	%i4, %o4;
	jmpl	%g1, %o7;	/* jump to the stub function */
	mov	%i5, %o5;
	mov	%o0, %i0;	/* copy any return values */
	mov	%o1, %i1;
	mov	%l5, %o0;
	call	mod_release_stub;	/* release hold on module */
	mov	%l0, %o1;
	ret;			/* return to caller */
	restore;

#ifndef BUILD_STATIC

! this is just a marker for the area of text that contains stubs 
	.seg ".text"
	.global stubs_base
stubs_base:
	nop

/*
 * WARNING WARNING WARNING!!!!!!
 * 
 * On the MODULE macro you MUST NOT use any spaces!!! They are
 * significant to the preprocessor.  With ansi c there is a way around this
 * but for some reason (yet to be investigated) ansi didn't work for other
 * reasons!  
 *
 * When zero is used as the return function, the system will call
 * panic if the stub can't be resolved.
 */

/*
 * Stubs for specfs
 *
 * Since specfs is (a) a core piece of the system (b) not unloadable
 * and (c) force-loaded very early on, these are weak stubs -- this avoids
 * the hold/rele overhead of regular stubs -- see 1095114
 */

#ifndef SPEC_MODULE
	MODULE(specfs,fs);
	WSTUB(specfs, common_specvp,  	nomod_zero);
	WSTUB(specfs, makectty,		nomod_zero);
	WSTUB(specfs, makespecvp,      	nomod_zero);
	WSTUB(specfs, smark,           	nomod_zero);
	WSTUB(specfs, spec_rdchk,      	nomod_einval);
	WSTUB(specfs, spec_segmap,     	nomod_einval);
	WSTUB(specfs, specfind,        	nomod_zero);
	WSTUB(specfs, specvp,          	nomod_zero);
	WSTUB(specfs, stillreferenced, 	nomod_zero);
	WSTUB(specfs, spec_getvnodeops,	nomod_zero);
	END_MODULE(specfs);
#endif


/*
 * Stubs for nfs	XXX should go away with removal of kludge in vnode.c
 */
#ifndef NFS_MODULE
	MODULE(nfs,fs);
	WSTUB(nfs, nfs_getvnodeops,	nomod_zero);
	WSTUB(nfs, nfs_setra,		nomod_zero);
	END_MODULE(nfs);
#endif

/*
 * Stubs for des
 */
#ifndef DES_MODULE
	MODULE(des,misc);
	STUB(des, cbc_crypt, 	 	nomod_zero);
	STUB(des, ecb_crypt, 		nomod_zero);
	STUB(des, _des_crypt,		nomod_zero);
	END_MODULE(des);
#endif

/*
 * Stubs for procfs
 *
 * Since procfs is a core piece of the system, these are weak
 * stubs -- this avoids the hold/rele overhead of regular stubs.
 * procfs has been rendered non-unloadable -- see 1095114
 */
#ifndef PROC_MODULE
	MODULE(procfs,fs);
	WSTUB(procfs, prfree,		nomod_zero);
	WSTUB(procfs, prexit,      	nomod_zero);
	WSTUB(procfs, prlwpexit,	nomod_zero);
	WSTUB(procfs, prinvalidate,	nomod_zero);
	WSTUB(procfs, prnsegs,     	nomod_zero);
	WSTUB(procfs, prgetstatus, 	nomod_zero);
	WSTUB(procfs, prgetpsinfo, 	nomod_zero);
	WSTUB(procfs, prnotify,		nomod_zero);
	WSTUB(procfs, prexecstart,	nomod_zero);
	WSTUB(procfs, prexecend,	nomod_zero);
	END_MODULE(procfs);
#endif

/*
 * Stubs for fifofs
 */
#ifndef FIFO_MODULE
	MODULE(fifofs,fs);
	STUB(fifofs, fifogetid,   	0);
	STUB(fifofs, makepipe,    	0);
	STUB(fifofs, fifo_stropen,	0);
	STUB(fifofs, fifo_rdchk,  	0);
	STUB(fifofs, fifovp,      	0);
	STUB(fifofs, fifo_getinfo,	0);
	STUB(fifofs, fifo_close,	 nomod_minus_one);
	END_MODULE(fifofs);
#endif

/*
 * Stubs for ufs
 *
 * This is needed to support the old quotactl system call.
 * When the old sysent stuff goes away, this will need to be revisited.
 */
#ifndef UFS_MODULE
	MODULE(ufs,fs);
	STUB(ufs, quotactl, nomod_minus_one);
	WSTUB(ufs, ufs_setra, nomod_minus_one);
	END_MODULE(ufs);
#endif

/*
 * Stubs for namefs
 */
#ifndef NAMEFS_MODULE
	MODULE(namefs,fs);
	STUB(namefs, nm_unmountall, 	0);
	END_MODULE(namefs);
#endif

/*
 * Stubs for sysclass
 */
#ifndef SYS_MODULE
	MODULE(sys,sched);
	STUB(sys, sys_getclassfuncs,	0);
	END_MODULE(sys);
#endif

/*
 * Stubs for ts
 */
#ifndef TS_MODULE
	MODULE(TS,sched);
	STUB(TS, ts_donice,		0);
	END_MODULE(TS);
#endif

/*
 * Stubs for ts_dptbl
 */
#ifndef TS_DPTBL_MODULE
	MODULE(TS_DPTBL,sched);
	STUB(TS_DPTBL, ts_getdptbl,		0);
	STUB(TS_DPTBL, ts_getkmdpris,		0);
	STUB(TS_DPTBL, ts_getmaxumdpri,	0);
	END_MODULE(TS_DPTBL);
#endif

/*
 * Stubs for rt_dptbl
 */
#ifndef RT_DPTBL_MODULE
	MODULE(RT_DPTBL,sched);
	STUB(RT_DPTBL, rt_getdptbl,		0);
	END_MODULE(RT_DPTBL);
#endif

/*
 * Stubs for kb
 */
#ifndef KB_MODULE
	MODULE(kb,strmod);
	STUB(kb, strsetwithdecimal,	0);
	END_MODULE(kb);
#endif

/*
 * Stubs for swapgeneric
 */
#ifndef SWAPGENERIC_MODULE
	MODULE(swapgeneric,misc);
	STUB(swapgeneric, rootconf,     0);
	STUB(swapgeneric, getfstype,    0);
	STUB(swapgeneric, dumpinit,     0);
	STUB(swapgeneric, swapconf,     0);
	STUB(swapgeneric, getswapdev,   0);
	STUB(swapgeneric, getrootdev,   0);
	STUB(swapgeneric, getfsname,    0);
	STUB(swapgeneric, loadrootmodules, 0);
	STUB(swapgeneric, getlastfrompath, 0);
	END_MODULE(swapgeneric);
#endif

/*
 * stubs for strplumb...
 */
#ifndef STRPLUMB_MODULE
	MODULE(strplumb,misc);
	STUB(strplumb, strplumb,     0);
	STUB(strplumb, strplumb_get_driver_list, 0);
	END_MODULE(strplump);
#endif

/*
 * Stubs for console configuration module
 */
#ifndef CONSCONFIG_MODULE
	MODULE(consconfig,misc);
	STUB(consconfig, consconfig,     0);
	END_MODULE(consconfig);
#endif

/*
 * Stubs for zs (uart) module
 */
#ifndef ZS_MODULE
	MODULE(zs,drv);
	STUB(zs, zsgetspeed,		0);
	END_MODULE(zs);
#endif

/* 
 * Stubs for accounting.
 */
#ifndef SYSACCT_MODULE
	MODULE(sysacct,sys);
	WSTUB(sysacct, acct,  		nomod_zero);
	END_MODULE(sysacct);
#endif

/*
 * Stubs for ipc routines.
 */
#ifndef IPC_MODULE
	MODULE(ipc,misc);
	STUB(ipc, ipcaccess,		nomod_minus_one);
	STUB(ipc, ipcget,		nomod_minus_one);
	END_MODULE(ipc);
#endif

/*
 * Stubs for ipcsemaphore routines. sem.c
 */
#ifndef IPCSEM_MODULE
	MODULE(semsys,sys);
	WSTUB(semsys, semexit,		nomod_zero);
	END_MODULE(semsys);
#endif

/*
 * Stubs for ipcshmem routines. shm.c
 */
#ifndef IPCSHM_MODULE
	MODULE(shmsys,sys);
	WSTUB(shmsys, shmexit,		nomod_zero);
	WSTUB(shmsys, shmfork,		nomod_zero);
	END_MODULE(ipcshm);
#endif

/*
 * Stubs for timod
 */
#ifndef TIMOD_MODULE
	MODULE(timod,strmod);
	STUB(timod, ti_doname,		nomod_minus_one);
	END_MODULE(timod)
#endif


/*
 * Stubs for rfs
 */
#ifndef RFS_MODULE
	MODULE(rfs,fs);
	WSTUB(rfs, rf_clock,		nomod_zero);
	WSTUB(rfs, rf_vp_preSVR4,	nomod_minus_one);
	WSTUB(rfs, vtord,		nomod_zero);
	WSTUB(rfs, rf_stime,		nomod_zero);
	WSTUB(rfs, rf_ustat,		nomod_einval);
	WSTUB(rfs, rfc_disable_msg,	nomod_zero);
	END_MODULE(rfs)
#endif


/*
 * Stubs for the remote kernel debugger.
 */
#ifndef DSTUB4C_MODULE
	MODULE(dstub4c,misc);
	STUB(dstub4c,  _db_install,	nomod_zero);
	WSTUB(dstub4c, _db_poll,	nomod_zero);
	WSTUB(dstub4c, _db_scan_pkt,	nomod_zero);
	END_MODULE(dstub4c);
#endif

/*
 * Stubs for dma routines. dmaga.c
 * (These are only needed for cross-checks, not autoloading)
 */
#ifndef DMA_MODULE
	MODULE(dma,drv);
	WSTUB(dma, dma_alloc,		nomod_zero); /* (DMAGA *)0 */
	WSTUB(dma, dma_free,		nomod_zero); /* (DMAGA *)0 */
	END_MODULE(dma);
#endif /* notdef */

/*
 * Stubs for sunwindow routines.
 */
#ifndef WIN_MODULE
	MODULE(win,drv);
	WSTUB(win, mem_rop,			nomod_zero);
	WSTUB(win, mem_putcolormap,		nomod_zero);
	WSTUB(win, mem_putattributes,		nomod_zero);
	END_MODULE(win);
#endif

#if 0
/*
 * SCSI stubs
 */
#ifndef	SCSI_MODULE
	MODULE(scsi,misc);
	STUB(scsi,	scsi_slave,		nomod_minus_one); /* fix me! */
	STUB(scsi,	scsi_ifgetcap,		nomod_minus_one);
	STUB(scsi,	scsi_ifsetcap,		nomod_minus_one);
	STUB(scsi,	scsi_abort,		nomod_zero);
	STUB(scsi,	scsi_reset,		nomod_zero);
	STUB(scsi,	scsi_resalloc,		nomod_zero);
	STUB(scsi,	scsi_pktalloc,		nomod_zero);
	STUB(scsi,	scsi_dmaget,		nomod_zero);
	STUB(scsi,	scsi_dmafree,		nomod_zero);
	STUB(scsi,	scsi_resfree,		nomod_zero);
	STUB(scsi,	scsi_std_pktalloc,	nomod_zero);
	STUB(scsi,	scsi_std_pktfree,	nomod_zero);
	STUB(scsi,	scsi_std_dmaget,	nomod_zero);
	STUB(scsi,	scsi_std_dmafree,	nomod_zero);
	STUB(scsi,	scsi_poll,		nomod_zero);
	STUB(scsi,	makecom_g0,		nomod_zero);
	STUB(scsi,	makecom_g0_s,		nomod_zero);
	STUB(scsi,	makecom_g1,		nomod_zero);
	STUB(scsi,	makecom_g5,		nomod_zero);
	STUB(scsi,	get_pktiopb,		nomod_zero);
	STUB(scsi,	free_pktiopb,		nomod_zero);
	STUB(scsi,	scsi_dname,		nomod_zero);
	STUB(scsi,	scsi_rname,		nomod_zero);
	STUB(scsi,	scsi_mname,		nomod_zero);
	STUB(scsi,	scsi_cname,		nomod_zero);
	STUB(scsi,	scsi_transport,		nomod_minus_one);
	END_MODULE(scsi);
#endif
#endif

/*
 * Stubs for auditing.
 */
#ifndef C2AUDIT_MODULE
	MODULE(c2audit,sys);
	STUB(c2audit,  audit_init,		nomod_zero);
	WSTUB(c2audit, audit_free,		nomod_zero);
	WSTUB(c2audit, audit_start, 		nomod_zero);
	WSTUB(c2audit, audit_finish,		nomod_zero);
	WSTUB(c2audit, audit_suser,		nomod_zero);
	WSTUB(c2audit, audit_newproc,		nomod_zero);
	WSTUB(c2audit, audit_pfree,		nomod_zero);
	WSTUB(c2audit, audit_thread_free,	nomod_zero);
	WSTUB(c2audit, audit_thread_create,	nomod_zero);
	WSTUB(c2audit, audit_falloc,		nomod_zero);
	WSTUB(c2audit, audit_unfalloc,		nomod_zero);
	WSTUB(c2audit, audit_closef,		nomod_zero);
	WSTUB(c2audit, audit_copen,		nomod_zero);
	WSTUB(c2audit, audit_core_start,	nomod_zero);
	WSTUB(c2audit, audit_core_finish,	nomod_zero);
	WSTUB(c2audit, audit_stropen,		nomod_zero);
	WSTUB(c2audit, audit_strclose,		nomod_zero);
	WSTUB(c2audit, audit_strioctl,		nomod_zero);
	WSTUB(c2audit, audit_strputmsg,		nomod_zero);
	WSTUB(c2audit, audit_c2_revoke,		nomod_zero);
	WSTUB(c2audit, audit_savepath,		nomod_zero);
	WSTUB(c2audit, audit_anchorpath,	nomod_zero);
	WSTUB(c2audit, audit_addcomponent,	nomod_zero);
	WSTUB(c2audit, audit_exit,		nomod_zero);
	WSTUB(c2audit, audit_exec,		nomod_zero);
	WSTUB(c2audit, audit_symlink,		nomod_zero);
	WSTUB(c2audit, audit_vncreate_start,	nomod_zero);
	WSTUB(c2audit, audit_vncreate_finish,	nomod_zero);
	WSTUB(c2audit, audit_enterprom,		nomod_zero);
	WSTUB(c2audit, audit_exitprom,		nomod_zero);
	WSTUB(c2audit, audit_chdirec,		nomod_zero);
	WSTUB(c2audit, audit_getf,		nomod_zero);
	WSTUB(c2audit, audit_setf,		nomod_zero);
	END_MODULE(c2audit);
#endif

#ifndef SVARP_MODULE
	MODULE(svarp,drv);
	STUB(svarp, arpresolve, 0);
	STUB(svarp, arpioctl, 0);
	STUB(svarp, arpinit, 0);
	END_MODULE(arp);
#endif

#ifndef APP_MODULE
	MODULE(app,drv);
	STUB(app, appwput, 0);
	END_MODULE(app);
#endif

#ifndef TCO_MODULE
	MODULE(tco,drv);
	STUB(tco, tcoinit, 0);
	END_MODULE(tco);
#endif

#ifndef TCOO_MODULE
	MODULE(tcoo,drv);
	STUB(tcoo, tcooinit, 0);
	END_MODULE(tcoo);
#endif

#ifndef SVIP_MODULE
	MODULE(svip,drv);
	STUB(svip, ipinit, 0);
	STUB(svip, ipregister, 0);
	STUB(svip, ip_srcroute, 0);
	STUB(svip, ip_stripoptions, 0);
	END_MODULE(svip);
#endif

#ifndef TCL_MODULE
	MODULE(tcl,drv);
	STUB(tcl, tclinit, 0);
	END_MODULE(tcl);
#endif

#ifndef SVICMP_MODULE
	MODULE(svicmp,drv);
	STUB(svicmp, icmp_error, 0);
	STUB(svicmp, iptime, 0);
	STUB(svicmp, icmpinit, 0);
	END_MODULE(svicmp);
#endif

#ifndef SAD_MODULE
	MODULE(sad,drv);
	STUB(sad, sadinit, 0);
	END_MODULE(sad);
#endif

#ifndef WC_MODULE
	MODULE(wc,drv);
	STUB(wc, wcvnget, 0);
	STUB(wc, wcvnrele, 0);
	END_MODULE(wc);
#endif

#ifndef IWSCN_MODULE
	MODULE(iwscn,drv);
	STUB(iwscn, srredirecteevp_lookup, 0);
	STUB(iwscn, srredirecteevp_rele, 0);
	STUB(iwscn, srpop, 0);
	END_MODULE(iwscn);
#endif

! this is just a marker for the area of text that contains stubs 
	.seg ".text"
	.global stubs_end
stubs_end:
	nop

#endif	/* BUILD_STATIC */

#endif	/* lint */
