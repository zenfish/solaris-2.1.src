/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)main.c	1.38	92/09/23 SMI"	/* from SVr4.0 1.31 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/pcb.h>
#include <sys/systm.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/proc.h>
#include <sys/time.h>
#include <sys/file.h>
#include <sys/priocntl.h>
#include <sys/procset.h>
#include <sys/var.h>
#include <sys/debug.h>
#include <sys/conf.h>
#include <sys/bootconf.h>
#include <sys/utsname.h>
#include <sys/cmn_err.h>
#include <sys/vmparam.h>
#include <sys/modctl.h>

#include <vm/as.h>
#include <vm/seg_vn.h>

/* well known processes */
proc_t *proc_sched;		/* memory scheduler */
proc_t *proc_init;		/* init */
proc_t *proc_pageout;		/* pageout daemon */
proc_t *proc_fsflush;		/* fsflush daemon */

int	physmem;	/* Physical memory size in clicks.	*/
int	maxmem;		/* Maximum available memory in clicks.	*/
int	freemem;	/* Current available memory in clicks.	*/
vnode_t	*rootdir;
long	dudebug;
int 	nodevflag = D_OLD; /* If an old driver, devsw flag entry points here */
int	audit_active;

extern pri_t maxclsyspri;
extern pri_t minclsyspri;

/*
 * Machine-independent initialization code
 * Called from cold start routine as
 * soon as a stack and segmentation
 * have been established.
 * Functions:
 *	clear and free user core
 *	turn on clock
 *	hand craft 0th process
 *	call all initialization routines
 *	fork	- process 0 to schedule
 *		- process 1 execute bootstrap
 *		- process 2 to page out
 *	create system threads
 */

int gdbon;

#ifdef REDCHECK
int	checkredzone = 0;
#endif /* REDCHECK */

main()
{
	register int	(**initptr)();
	int error = 0;
	extern int	sched();
	extern int	pageout();
	extern int	callout_thread();
	extern int	fsflush();
	extern void	mod_uninstall_daemon();
	extern int	kmem_freepool();
	extern void	icode();
	extern void	cleanup();
	extern int	(*io_init[])();
	extern int	(*init_tbl[])();
	extern int	(*io_start[])();
	extern id_t	syscid, initcid;
	extern int	swaploaded;
	extern int	netboot;
	extern int	strplumb(void);

	startup();
	clkstart();
	/*
	 *  vfs_mountroot() will call xxattach() of many drivers.  Thus,
	 *  all DDI services must be available before that time.  Since
	 *  timeout() is a DDI service, we create the callout daemon now.
	 */
	if (thread_create(NULL, NULL, (void (*)())callout_thread,
	    0, 0, &p0, TS_RUN,  maxclsyspri) == NULL) {
		panic("main: unable to create callout thread");
	}

	/*
	 * Initialize file descriptor info in uarea.
	 * NB:  getf() in fio.c expects u.u_nofiles >= NFPCHUNK
	 * NB: falloc() gets called by l_strplumb() when auto pushing
	 * modules. Thus this initialization must be done early in the game.
	 */
	u.u_nofiles = NFPCHUNK;

	/*
	 * Call all system initialization functions.
	 */
	for (initptr = &init_tbl[0]; *initptr; initptr++)
		(**initptr)();

	ttolwp(curthread)->lwp_error = 0; /* XXX kludge for SCSI driver */

	vfs_mountroot();		/* Mount the root file system */

        /*
	 * XXX because the cleanup thread isn't set up yet, we don't
	 * want to do read ahead until it is.  Otherwise we will
	 * deadlock because the read ahead pages will never be downgraded
	 * from exclusive locks because pvn_read_done will never be called.
	 * Since the cleanup process is not running yet, kobj_load_module will
	 * wait forever for the page to be unlocked.
	 */
	ufs_setra(0);
	nfs_setra(0);

	for (initptr = &io_init[0]; *initptr; initptr++)
		(**initptr)();
	for (initptr = &io_start[0]; *initptr; initptr++)
		(**initptr)();

	/* Initialize swap system */
	swapconf();
	if (swapfile.bo_vp != NULL) {
		if (swapadd(swapfile.bo_vp, swplo, swapfile.bo_size,
			    swapfile.bo_name) != 0)
			cmn_err(CE_PANIC, "main - swapadd failed");
	} else {
		cmn_err(CE_PANIC, "main - swapconf failed");
	}

	post_startup();
	swaploaded = 1;

        /*
	 * Initial C2 audit system
	 */
#ifdef C2_AUDIT
	audit_init();	/* C2 hook */
#endif

	/*
	 * Plumb the protocol modules and drivers only if we are not
	 * networked booted, in this case we already did it in rootconf().
	 */
	if (netboot == 0)
		strplumb();

	u.u_start = hrestime.tv_sec;
	ttoproc(curthread)->p_mstart = gethrtime();
	init_mstate(curthread, LMS_SYSTEM);

	/*
	 * Perform setup functions that can only be done after root
	 * and swap have been set up.
	 */

	if (kern_setup2())
		cmn_err(CE_PANIC, "main - kern_setup2 failed");

	/*
	 * Set the scan rate and other parameters of the paging subsystem.
	 */
	setupclock();
	schedpaging();

	/*
	 * Make init process; enter scheduling loop with system process.
	 */

	/* create init process */
	if (newproc((void (*)())icode, initcid, 59)) {
		panic("main: unable to fork init.");
	}

	/* create pageout daemon */
	if (newproc((void (*)())pageout, syscid, maxclsyspri - 1)) {
		panic("main: unable to fork pageout()");
	}

	/* create fsflush daemon */
	if (newproc((void (*)())fsflush, syscid, minclsyspri)) {
		panic("main: unable to fork fsflush()");
	}

	/*
	 * Create system threads (threads are associated with p0)
	 */

	/* create cleanup daemon */
	if (thread_create(NULL, PAGESIZE, (void (*)())cleanup,
	    0, 0, &p0, TS_RUN,  maxclsyspri - 2) == NULL) {
		panic("main: unable to create cleanup thread");
	}

	/* create kma daemon */
	if (thread_create(NULL, PAGESIZE, (void (*)())kmem_freepool,
	    0, 0, &p0, TS_RUN,  minclsyspri) == NULL) {
		panic("main: unable to create kmem_freepool thread");
	}

	/* create module uninstall daemon */
	if ((thread_create(NULL, PAGESIZE, (void (*)())mod_uninstall_daemon,
	    0, 0, &p0, TS_RUN,  minclsyspri)) == NULL) {
		panic("main: unable to create module uninstall thread");
	}
	ufs_setra(1);		/* read ahead ok now */
	nfs_setra(1);		/* read ahead ok now */
#ifdef ASYNCIO
	/* XXX */
	if (aio_config() && aiodmn_spawn() != 0) {
		aiodaemon();
		cmn_err(CE_PANIC, "main: return from aiodaemon()");
		/* NOTREACHED */
	}
#endif ASYNCIO


	pid_setmin();

	/*
	 * Perform MP initialization, if any.
	 */
	mp_init();

	bcopy("sched", u.u_psargs, 6);
	bcopy("sched", u.u_comm, 5);
#ifdef REDCHECK
	checkredzone = 1;
#endif /* REDCHECK */
	sched();
	/* NOTREACHED */
}
