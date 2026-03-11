/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)sundep.c	1.43	92/09/24 SMI"	/* from SunOS-5.0 1.1 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/map.h>
#include <sys/mman.h>
#include <sys/vm.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <sys/proc.h>
#include <sys/procfs.h>
#include <sys/buf.h>
#include <sys/kmem.h>
#include <sys/cred.h>

#include <sys/reboot.h>		/* XXX */
#include <sys/uadmin.h>

#include <sys/vnode.h>
#include <sys/vfs.h>
#include <sys/file.h>
#include <sys/callo.h>
#include <sys/msgbuf.h>
#include <sys/session.h>
#include <sys/ucontext.h>

#include <sys/dnlc.h>
#include <sys/var.h>
#include <sys/cmn_err.h>
#include <sys/utsname.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/thread.h>
#include <sys/vtrace.h>
#include <sys/consdev.h>
#include <sys/frame.h>
#include <sys/psw.h>
#include <sys/reg.h>
#include <sys/clock.h>
#include <sys/pte.h>
#include <sys/scb.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/stack.h>
#include <sys/eeprom.h>
#include <sys/memerr.h>

#include <vm/hat.h>
#include <vm/anon.h>
#include <vm/as.h>
#include <vm/page.h>
#include <vm/seg.h>
#include <vm/seg_kmem.h>
#include <vm/seg_map.h>
#include <vm/seg_vn.h>
#include <sys/swap.h>

#include <sys/exec.h>
#include <sys/acct.h>
#include <sys/modctl.h>
#include <sys/tuneable.h>

#include <sys/trap.h>
#include <sys/sunddi.h>
#include <sys/bootconf.h>

/*
 * Kernel setup code, called from startup().
 */
kern_setup1()
{
	proc_t *pp;
	int i;
	extern tune_t tune;
	extern int availrmem;
	extern u_int pages_pp_maximum;

	pp = &p0;

	proc_sched = pp;

	/*
	 * Initialize process 0 data structures
	 */
	pp->p_stat = SRUN;
	pp->p_flag = SLOAD | SSYS | SLOCK | SULOAD;
	pp->p_pri = v.v_maxsyspri - 1;

	pp->p_pidp = &pid0;
	pp->p_pgidp = &pid0;
	pp->p_sessp = &session0;
	pp->p_tlist = &t0;
	pid0.pid_pglink = pp;


	/*
	 * XXX - we asssume that the u-area is zeroed out except for
	 * ttolwp(curthread)->lwp_ar0.
	 */
	u.u_cmask = (mode_t)CMASK;
	mutex_init(&u.u_flock, "u flist lock", MUTEX_DEFAULT, NULL);

	/*
	 * Set up default resource limits.
	 */
	bcopy((caddr_t)rlimits, (caddr_t)u.u_rlimit,
	    sizeof (struct rlimit) * RLIM_NLIMITS);

	thread_init();		/* init thread_free list */
#ifdef LATER
	hrtinit();		/* init hires timer free list */
	itinit();		/* init interval timer free list */
#endif
	pid_init();		/* initialize pid (proc) table */

	/*
	 * Determine pages_pp_maximum, the number of currently available
	 * pages (availrmem) that can't be `locked'. If not set by
	 * the user, we set it to 10% of the currently available memory.
	 * But we also insist that it be greater than tune.t_minarmem;
	 * otherwise a process could lock down a lot of memory, get swapped
	 * out, and never have enough to get swapped back in.
	 */
	if (pages_pp_maximum <= MAX(tune.t_minarmem+100, availrmem/10))
		pages_pp_maximum = MAX(tune.t_minarmem+100, availrmem/10);
}

/*
 * Second stage setup - some startup-like things cannot
 * be done until after the root has been mounted.
 */
int
kern_setup2()
{
	consconfig();
	mod_remove_by_name("consconfig");
	return (0);
}

char *initpath[] = {
	"/sbin/",
	"/single/",
	"/etc/",
	"/bin/",
	"/usr/etc/",
	"/usr/bin/",
	0
};

extern char *initname;	/* in sundep.c */

struct  bootcode {
	char    letter;
	short   bit;
} bootcode[] = {	/* See reboot.h */
	'a',	RB_ASKNAME,
	's',	RB_SINGLE,
	'i',	RB_INITNAME,
	'h',	RB_HALT,
	'b',	RB_NOBOOTRC,
	'd',	RB_DEBUG,
	'w',	RB_WRITABLE,
	'G',    RB_GDB,
	'r',    RB_RECONFIG,
	'c',    RB_CONFIG,
	'v',	RB_VERBOSE,
	0,	0,
};

char kern_bootargs[OBP_MAXDEVNAME];

/*
 * Parse the boot line to determine boot flags .
 */
bootflags()
{
	register char *cp;
	register int i;
	extern struct bootops *bootops;
	extern struct debugvec *dvec;

#if defined(SAS) || defined(MPSAS)
	boothowto = RB_SINGLE | RB_NOBOOTRC;
#else
	if (BOP_GETPROP(bootops, "boot-args", kern_bootargs) != 0) {
		cp = (char *)0;
		boothowto |= RB_ASKNAME;
	} else {
		cp = kern_bootargs;
		while (*cp && *cp != '-')
			cp++;

		if (*cp && *cp++ == '-')
			do {
				for (i = 0; bootcode[i].letter; i++) {
					if (*cp == bootcode[i].letter) {
						boothowto |= bootcode[i].bit;
						break;
					}
				}
				cp++;
			} while (bootcode[i].letter && *cp);
	}

	if (boothowto & RB_INITNAME) {
		/*
		 * XXX	This is a bit broken - shouldn't we
		 *	really be using the initpath[] above?
		 */
		while (*cp && *cp != ' ' && *cp != '\t')
			cp++;
		initname = cp;
	}

	if (boothowto & RB_HALT) {
		prom_printf("kernel halted by -h flag\n");
		prom_enter_mon();
	}

	if (boothowto & RB_GDB) {
		extern int gdbon;
		gdbon = 1;
	}

	/* This should always get done in locore.s */
#ifdef NO_WAY
	/*
	 * The monitor uses user vector 127,
	 * we always have to set this one up.
	 */
	scb.user_trap[ST_MON_BREAKPOINT] = trap_monbpt_tcode;
#endif /* NO_WAY */

	/*
	 * If the boot flags say that the debugger is there,
	 * test and see if it really is by peeking at DVEC.
	 * If is isn't, we turn off the RB_DEBUG flag else
	 * we call the debugger scbsync() routine.
	 */
	if ((boothowto & RB_DEBUG) != 0) {
		if (dvec == NULL || ddi_peeks((dev_info_t *)0,
		    (short *)dvec, (short *)0) != DDI_SUCCESS)
			boothowto &= ~RB_DEBUG;
		else {
			extern trapvec kadb_tcode, trap_kadb_tcode;

			(*dvec->dv_scbsync)();

			/*
			 * Now steal back the traps.
			 * We "know" that kadb steals trap 125 and 126,
			 * and that it uses the same trap code for both.
			 */
			kadb_tcode = scb.user_trap[ST_KADB_TRAP];
			scb.user_trap[ST_KADB_TRAP] = trap_kadb_tcode;
			scb.user_trap[ST_KADB_BREAKPOINT] = trap_kadb_tcode;
		}
	}
#endif SAS
}


/*
 * MP initialization.
 */
void
mp_init()
{
#ifdef	MP
	/*
	 * Start other CPUs, if any, now.
	 */
	start_other_cpus();
#endif	MP
}

char *initname = "/etc/init";

/*
 * Start the initial user process.
 * The program [initname] is invoked with one argument
 * containing the boot flags.
 */
icode()
{
	struct execa {
		char	*fname;
		char	**argp;
		char	**envp;
	} *ap;
	char *ucp, **uap, *arg0, *arg1;
	register proc_t *p = ttoproc(curthread);
	static char pathbuf[128];
	extern char *strcpy();
	int i, error = 0;
	klwp_t *lwp = ttolwp(curthread);
	extern void lwp_rtt();


	/*
	 * Allocate user address space and stack segment
	 */
	p->p_cstime = p->p_stime = p->p_cutime = p->p_utime = 0;
	proc_init = ttoproc(curthread);
	p->p_as = as_alloc();
	(void) as_map(p->p_as, (caddr_t)(USRSTACK - PAGESIZE),
	    PAGESIZE, segvn_create, zfod_argsp);

	/*
	 * Construct the boot flag argument.
	 */
	ucp = (char *)USRSTACK;
	(void) subyte(--ucp, '\0');		/* trailing null byte */

	/*
	 * XXX - should we also handle "-i" ?
	 */
	if (boothowto & RB_SINGLE)
		(void) subyte(--ucp, 's');
	if (boothowto & RB_NOBOOTRC)
		(void) subyte(--ucp, 'b');
	if (boothowto & RB_RECONFIG)
		(void) subyte(--ucp, 'r');
	if (boothowto & RB_VERBOSE)
		(void) subyte(--ucp, 'v');
	(void) subyte(--ucp, '-');		/* leading hyphen */
	arg1 = ucp;

	/*
	 * Build a pathname.
	 */
	(void) strcpy(pathbuf, initname);

	/*
	 * Move out the file name (also arg 0).
	 */
	for (i = 0; pathbuf[i]; i++);		/* size the name */
	for (; i >= 0; i--)
		(void) subyte(--ucp, pathbuf[i]);
	arg0 = ucp;

	/*
	 * Move out the arg pointers.
	 */
	uap = (char **)((int)ucp & ~(NBPW-1));
	(void) suword((int *)--uap, 0);	/* terminator */
	(void) suword((int *)--uap, (int)arg1);
	(void) suword((int *)--uap, (int)arg0);

	/*
	 * Point at the arguments.
	 */
	lwp->lwp_ap = lwp->lwp_arg;
	ap = (struct execa *)lwp->lwp_ap;
	ap->fname = arg0;
	ap->argp = uap;
	ap->envp = 0;

	init_mstate(curthread, LMS_SYSTEM);

	/*
	 * Now let exec do the hard work.
	 */
	if (error = exece(ap, (rval_t *)NULL)) {
		printf("Can't invoke %s, error %d\n", initname, error);
		cmn_err(CE_PANIC, "icode");
	}

	lwp_rtt();
}

/*
 * Load a procedure into a thread.
 */
int
thread_load(t, start, arg, len)
	kthread_id_t t;
	void (*start)();
	caddr_t arg;
	int len;
{
	struct rwindow *rwin;
	caddr_t sp;
	int framesz;
	caddr_t argp;
	void thread_start();
	label_t ljb;

	/*
	 * Push a "c" call frame onto the stack to represent
	 * the caller of "start".
	 */
	sp = t->t_stk - SA(MINFRAME);
	if (len > 0) {
		/*
		 * the object that arg points at is copied into the
		 * caller's frame.
		 */
		framesz = SA(len);
		if (framesz + SA(MINFRAME) > t->t_stksize)
			return (-1);
		sp -= framesz;
		argp = sp + MINFRAME;
		if (on_fault(&ljb)) {
			no_fault();
			return (-1);
		}
		bcopy(arg, argp, len);
		no_fault();
		arg = (void *)argp;
	}
	/*
	 * store arg and len into the frames input register save area.
	 * these are then transfered to the first 2 output registers by
	 * thread_start() in swtch.s.
	 */
	rwin = (struct rwindow *)sp;
	rwin->rw_in[0] = (int)arg;
	rwin->rw_in[1] = len;
	rwin->rw_in[6] = 0;
	rwin->rw_in[7] = (int)start;
	/*
	 * initialize thread to resume at thread_start().
	 */
	t->t_pc = (u_int)thread_start - 8;
	t->t_sp = (u_int)sp;

	return (0);
}

/*
 * load a procedure with arguments into a lwp.
 */
int
lwp_load(lwp, stk, stksize, pc, arg, len)
	klwp_id_t lwp;
	caddr_t stk;
	u_int stksize;
	int pc;
	caddr_t arg;
	int len;
{
	label_t ljb;
	caddr_t argp;

	if (len > 0) {
		argp = stk + stksize - SA(len);
		if (on_fault(&ljb)) {
			no_fault();
			return (-1);
		}
		bcopy(arg, argp, len);
		arg = argp;
		no_fault();
	}
	lwp->lwp_ar0[O0] = (int)arg;
	lwp->lwp_ar0[O1] = len;
	lwp->lwp_ar0[SP] = (int)(stk + stksize - SA(MINFRAME + len));
	lwp->lwp_ar0[PC] = pc;
	lwp->lwp_ar0[nPC] = pc + sizeof (int);
	lwp->lwp_ar0[PS] = PSL_USER;
	lwp->lwp_eosys = JUSTRETURN;

	return (0);
}

/*
 * set syscall()'s return values for a lwp.
 */
void
lwp_setrval(lwp, v1, v2)
	klwp_id_t lwp;
	int v1, v2;
{
	lwp->lwp_ar0[PSR] &= ~PSR_C;
	lwp->lwp_ar0[O0] = v1;
	lwp->lwp_ar0[O1] = v2;
}

/*
 * set the initial state of a lwp. this state is loaded
 * into the processor by lwp_start().
 */
void
lwp_setregs(rp, arg, sp)
	struct regs *rp;
	int arg;
	int sp;
{
	bzero((caddr_t)rp, sizeof (struct regs));
	rp->r_pc = ((int *)arg)[0];
	rp->r_npc = rp->r_pc + 4;
	rp->r_o0 = ((int *)arg)[1];
	rp->r_o6 = sp;
	rp->r_psr = PSL_USER;
	ttolwp(curthread)->lwp_eosys = JUSTRETURN;
}

/*
 * Clear registers on exec(2).
 */
setregs()
{
	register u_long entry;
	register struct regs *rp;
	klwp_id_t lwp = ttolwp(curthread);

	entry = (u_long)u.u_exdata.ux_entloc;

	/*
	 * Initialize user registers.
	 */
	rp = (struct regs *)lwp->lwp_ar0;
	rp->r_g1 = rp->r_g2 = rp->r_g3 = rp->r_g4 = rp->r_g5 =
	    rp->r_g6 = rp->r_g7 = rp->r_o0 = rp->r_o1 = rp->r_o2 =
	    rp->r_o3 = rp->r_o4 = rp->r_o5 = rp->r_o7 = 0;
	rp->r_psr = PSL_USER;
	rp->r_pc = entry;
	rp->r_npc = entry + 4;
	lwp->lwp_eosys = JUSTRETURN;

	/*
	 * Throw out old user windows, init window buf.
	 */
	trash_user_windows();

	/*
	 * Here we initialize minimal fpu state.
	 * The rest is done at the first floating
	 * point instruction that a process executes.
	 */
	lwp->lwp_pcb.pcb_fpu.fpu_en = 0;
}

/*
 * Condition variable used while waiting for virtual address
 * to become available in the kernel's address space during exec.
 */
kcondvar_t args_cv;

/*
 * Allocate a chunk of anon memory and initialize the uarg structure
 * to point at it.  This chunk will eventually be remapped to USRSTACK.
 * Size is rounded up to be a multiple of PAGESIZE.
 */
static int
alloc_hunk(as, size, args)
	struct as *as;
	u_int size;
	struct uarg *args;
{
	struct segvn_crargs crargs;
	struct anon_map *amp;
	struct anon **anonp;
	caddr_t base;
	u_int len, anon_size;
	u_int nsize;
	int error;
	u_int mapsize;

	base = (caddr_t)ARGSBASE;	/* start of virtual arg space area */
	len = NCARGS;

	nsize = roundup(size, PAGESIZE);

	/*
	 * Reserve swap space, allocate and intialize the anon_map.
	 *
	 * Note:  anonmap_alloc() is not used as a performance optimization
	 * since it initializes the the various mutexes in the anon_map
	 * structure.  This also assumes that adaptive mutexes are of type
	 * 0 (yuk!).
	 *
	 * Allocate bigger anon map than needed to preload extra stack pages.
	 */
	if (anon_resv(nsize) == 0)
		return (ENOMEM);
	amp = (struct anon_map *)kmem_zalloc(sizeof (*amp), KM_SLEEP);
	mapsize = nsize + ptob(SSIZE);
	anon_size = btop(mapsize) * sizeof (struct anon *);
	anonp = (struct anon **)kmem_zalloc(anon_size, KM_SLEEP);
	amp->refcnt = 1;
	amp->size = mapsize;
	amp->anon = anonp;

	TRACE_5 (TR_FAC_VM, TR_ANON_EXEC, "anon exec:%u %u %u %u %x",
	    amp, 0, 0, nsize, 1);

	as_rangelock(as);		/* serialize access to as ranges */

	while (as_gap(as, nsize, &base, &len, AH_LO, NULL)) {
		/*
		 * Need to wait for virtual address space to be freed,
		 * so release hold on "claimgap" and wakeup any other
		 * blocked threads.
		 */
		as_rangewait(as, &args_cv);
	}

	/*
	 * Now setup the arguments for segvn_create and map the segment
	 * into the specified address space.
	 */
	crargs.vp = NULL;
	crargs.offset = mapsize - nsize;
	crargs.cred = NULL;
	crargs.type = MAP_SHARED;
	crargs.maxprot = PROT_ALL;
	crargs.prot = PROT_ALL;
	if (as == &kas) {
		crargs.maxprot &= ~PROT_USER;
		crargs.prot &= ~PROT_USER;
	}
	crargs.amp = amp;
	if (error = as_map(as, base, nsize, segvn_create, (caddr_t)&crargs)) {
		anon_unresv(nsize);
		as_rangeunlock(as);
		kmem_free((caddr_t)amp, sizeof (*amp));
		kmem_free((caddr_t)anonp, anon_size);
		TRACE_5 (TR_FAC_VM, TR_ANON_EXEC, "anon exec:%u %u %u %u %u",
		    amp, 0, 0, nsize, 0);
		return (error);
	}
	as_rangeunlock(as);
	(void) as_fault(as->a_hat, as, base, nsize, F_INVAL, S_WRITE);

	/*
	 * Initialize arg structure.
	 */
	args->as = as;
	args->hunk_base = base;
	args->amp = amp;
	args->hunk_size = nsize;
	return (0);
}

/*
 * Discard a hunk of memory that was allocated by alloc_hunk().
 */
static void
free_hunk(amp, size)
	struct anon_map *amp;
	u_int size;
{
	ASSERT(amp->refcnt == 1);

	anon_free(amp->anon, amp->size);
	anon_unresv(size);
	kmem_free((caddr_t)amp->anon, btop(amp->size) * sizeof (struct anon *));
	kmem_free((caddr_t)amp, sizeof (*amp));
	TRACE_5 (TR_FAC_VM, TR_ANON_EXEC, "anon exec:%u %u %u %u %u",
	    amp, 0, 0, size, 0);
}

/*
 * Map a hunk of memory to another address.
 */
static int
map_hunk(as, amp, addr, size)
	struct as *as;
	struct anon_map *amp;
	caddr_t addr;
	u_int size;
{
	struct segvn_crargs crargs;
	int error;

	crargs.vp = NULL;
	crargs.offset = 0;
	crargs.cred = NULL;
	crargs.type = MAP_PRIVATE;
	crargs.maxprot = PROT_ALL;
	crargs.prot = PROT_ALL;
	crargs.amp = amp;

	/*
	 * Remap anon pages containing the arguments.
	 */
	if (error = as_map(as, addr, size, segvn_create, (caddr_t)&crargs))
		return (error);
	return (0);
}

/*
 * Calculate the amount of space used by *argv[], and *environ[].
 */
static void
exec_argsize(uap, args, idata)
	struct execa *uap;
	struct uarg *args;
	struct intpdata *idata;
{
	char **argvp;
	char **envp;
	caddr_t str;
	int i, j, l;

	argvp = uap->argp;
	envp = uap->envp;

	i = 0;
	l = 0;
	/*
	 * Calculate size of the program interpreting the file
	 * referenced by argv[0].
	 */
	if (idata && idata->intp_name) {
		argvp++;	/* ignore argv[0] */
		l += strlen(idata->intp_name);
		if (idata->intp_arg) {
			l += strlen(idata->intp_arg);
			i++;
		}
		if (args->fname != NULL)
			l += strlen(args->fname);
		else
			l += strlen(uap->fname);
		i += 2;
	}

	/*
	 * Calculate the size of "argvp".
	 */
	while ((str = *argvp++) != NULL) {
		l += strlen(str);
		i++;
	}

	/*
	 * Calculate the size of "envp".
	 */
	j = 0;
	if (envp) {
		while ((str = *envp++) != NULL) {
			l += strlen(str);
			j++;
		}
	}
	args->na = i + j;
	args->ne = j;

	/*
	 * "na" is the number of argv[] and environ[] pointers while
	 * "ne" is the just the number of environ[] pointers.  "nc" is
	 * the number of characters in argv[] and environ[] strings.
	 *
	 * "i + j" is the number of bytes used to terminate the strings
	 * since they are not included by strlen.
	 */
	l = l + (i + j);
	l = (l + NBPW - 1) & ~(NBPW - 1);
	args->nc = l;
}

/*
 * Move exec arguments and environment variables to the new user's
 * stack.
 *
 * NOTE:  If a -1 is returned as an error, it implies that the old
 * address space is either partially or completely destroyed and
 * it is the callers responsiblity to send a SIGKILL to the process.
 */
int
exec_args(uap, args, idata)
	struct execa *uap;
	struct uarg *args;
	struct intpdata *idata;
{
	u_int error;
	label_t ljb;
	u_int size;
	int hunk_allocated = 0;

	if (uap->argp == NULL)
		return (0);

	if (on_fault(&ljb)) {
		/*
		 * Free hunk, if allocated.
		 * XXX - Will this work?
		 */
		if (hunk_allocated) {
			(void) as_unmap(args->as, args->hunk_base,
			    args->hunk_size);
		}
		no_fault();
		return (EFAULT);
	}

	exec_argsize(uap, args, idata);
	if (args->nc + args->na > NCARGS) {
		no_fault();
		return (E2BIG);
	}

	size = SA(args->nc + (args->na + 4) * NBPW) + args->auxsize;

	/*
	 * Allocate one chunk of anon memory that'll hold
	 * argv[], environ[], and their strings in the kernel's
	 * address space.
	 */
	error = alloc_hunk(&kas, size + sizeof (struct rwindow), args);
	if (error == 0) {
		hunk_allocated = 1;
		error = fastbuildstack(uap, args, idata, size);
		if (error)
			error = -1;
	}
	no_fault();
	return (error);
}

/*
 * Copy the user arguments into a temporary area in the old user's
 * address space before invalidating the remaining segments.
 *
 * 			User Stack
 *	argvp_end ---->	-----------------	-  HIGH ADDRS ----
 *			|	NULL	|	|		|
 *			-----------------	|		|
 *			|		|	|		|
 * 			|   		|	|		|
 *			|    ARGUMENT	|	|		|
 *			|    STRINGS	|	|		|
 *			|		|	strbuflen	|
 *  			|		|	|		|
 *  			|		|	|		|
 *  			|		|	|		|
 * 			|		|	|		|
 * 			|		|	|		|
 *			----------------- <----- strp		|
 *			|    AUX	|			size
 *			|    VECTOR	|			|
 *			-----------------			|
 *			|    NULL	|    ^			|
 *			-----------------    |			|
 *			|		|-----			|
 *	env[] -------->	-----------------			|
 *			|    NULL	|	^		|
 *			-----------------	|		|
 *			|		|--------   ^		|
 *			-----------------	    |		|
 *			|		|------------		|
 *	argv[] ------->	-----------------			|
 *			|    argc	|			|
 *	argvp -------->	-----------------			--
 *			| struct rwindow|
 *			-----------------	   LOW ADDRS
 *
 */
static int
fastbuildstack(uap, args, idata, size)
	struct execa *uap;
	struct uarg *args;
	struct intpdata *idata;
	u_int size;
{
	u_int *argvp;
	u_int argvp_end, usrsp, len;
	u_int strp, ostrp;
	caddr_t ps_strp, addr;
	int ps_len, argc, ne;
	int strbuflen, error;
	struct as *as;
	struct anon_map *amp;
	u_int args_size;
	proc_t *pp = ttoproc(curthread);
	klwp_id_t lwp = ttolwp(curthread);
	struct user *up = PTOU(pp);
	u_int mapsize;

#ifdef sparc
	/*
	 * Make sure user register windows are empty before
	 * attempting to make a new stack.
	 */
	flush_user_windows();
#endif

	argc = args->na - args->ne;
	argvp_end = (u_int)(args->hunk_base + args->hunk_size);
	strbuflen = args->nc + NBPW;
	strp = argvp_end - strbuflen;

	argvp = (u_int *)(argvp_end - size);
	usrsp = (u_int)USRSTACK - strbuflen;

	*argvp++ = argc;
	ps_strp = (caddr_t)strp;	/* remember for u_psargs */
	ostrp = strp;

	/*
	 * Copy interpreter's name and argument to argv[0] and argv[1].
	 */
	if (idata && idata->intp_name) {
		(void) knstrcpy((caddr_t)strp, idata->intp_name, &len);
		uap->argp++;			/* ignore argv[0] */
		*argvp++ = usrsp;
		strp += len;
		usrsp += len;

		/* argv[1] or argv[2] */
		if (idata->intp_arg) {
			(void) knstrcpy((caddr_t)strp, idata->intp_arg, &len);
			*argvp++ = usrsp;
			strp += len;
			usrsp += len;
			argc--;
		}
		if (args->fname != NULL)
			(void) knstrcpy((caddr_t)strp, args->fname, &len);
		else
			(void) unstrcpy((caddr_t)strp, uap->fname, &len);
		*argvp++ = usrsp;
		strp += len;
		usrsp += len;
		argc -= 2;
	}

	/*
	 * Copy exec arguments to stack.
	 */
	while (argc-- > 0) {
		(void) unstrcpy((caddr_t)strp, *uap->argp++, &len);
		*argvp++ = usrsp;
		strp += len;
		usrsp += len;
	}
	*argvp++ = 0;		/* NULL terminate argv pointers */

	/*
	 * Copy arguments to u.u_psargs.
	 */
	ps_len = min((caddr_t)strp - ps_strp, PSARGSZ);
	(void) bzero(up->u_psargs, PSARGSZ);
	if (ps_len > 0) {
		(void) bcopy(ps_strp, up->u_psargs, ps_len);
		ps_strp = &up->u_psargs[--ps_len];
		*ps_strp = '\0';		/* NULL terminate the string */
		while (--ps_strp >= up->u_psargs) {
			if (*ps_strp == '\0')
				*ps_strp = ' ';
		}
	}

	/*
	 * Copy environ variables to stack.
	 */
	ne = args->ne;
	while (ne-- > 0) {
		(void) unstrcpy((caddr_t)strp, *uap->envp++, &len);
		*argvp++ = usrsp;
		strp += len;
		usrsp += len;
	}
	*argvp++ = 0;		/* NULL terminate env pointers */

	/*
	 * Determine the location of the "aux" vector.
	 */
	args->stackend = (caddr_t)(USRSTACK - (argvp_end - (u_int)argvp));
	if (ostrp - (u_int)argvp < args->auxsize) {
		cmn_err(CE_PANIC,
		    "fastbuildstack: arg strings may be overwritten");
	}

#ifdef  C2_AUDIT
	if (audit_active)
		audit_exec(USRSTACK, argvp_end, size, args->na, args->ne);
#endif

	/*
	 * At this point, we are committed to the new image!
	 * Release virtual memory resource of old process, and
	 * initialize the virtual memory of the new process.
	 */
	relvm(pp);
	pp->p_brkbase = NULL;
	pp->p_brksize = 0;
	pp->p_stksize = 0;

	lwp->lwp_pcb.pcb_xregstat = XREGNONE;
	lwp->lwp_ar0[SP] = (u_int)USRSTACK - (size + sizeof (struct rwindow));

	/*
	 * Allocate an address space and setup its context.
	 */
	as = pp->p_as = as_alloc();
	(void) hat_setup(as, HAT_ALLOC);

	amp = args->amp;
	args_size = args->hunk_size;
	mapsize = amp->size;


	/*
	 * Now unmap the segment which contains the arguments.  This
	 * will only free up the segment since the anon_map reference
	 * count is 2.
	 *
	 * NOTE:  The segment has to be unmapped before mapping in the
	 * stack in order to prevent overlapping segments if both are
	 * in the same address space.
	 */
	ASSERT(amp->refcnt == 2);

	error = as_unmap(args->as, args->hunk_base, args_size);
	as_rangebroadcast(args->as, &args_cv);

	ASSERT(amp->refcnt == 1);

	/*
	 * Map args into the user's stack.
	 */
	if (error == 0) {
		addr = (caddr_t)USRSTACK - mapsize;
		error = map_hunk(as, amp, addr, mapsize);
		pp->p_stksize = mapsize;
	}

	/*
	 * Now, discard anon map and its associated structures.
	 */
	free_hunk(amp, args_size);

	/*
	 * Ensure that stack pages have writable translations by
	 * forcing a minor fault.
	 */
	if (error == 0) {
		(void) as_fault(as->a_hat, as, addr, mapsize,
		    F_INVAL, S_WRITE);
	}
	return (error);
}

/*
 * Construct the execution environment for the user's signal
 * handler and arrange for control to be given to it on return
 * to userland.  The library code now calls setcontext() to
 * clean up after the signal handler, so sigret() is no longer
 * needed.
 */
int
sendsig(sig, sip, hdlr)
	int sig;
	k_siginfo_t *sip;
	register void (*hdlr)();
{
	int minstacksz;		/* min stack required to catch signal */
	int newstack = 0;	/* if true, switching to altstack */
	label_t ljb;
	register int *sp;
	register int *regs;
	proc_t *p = curproc;
	klwp_t *lwp = ttolwp(curthread);
	int gwin_size = 0;
	int fpq_size = 0;
	struct sigframe {
		struct frame frwin;
		ucontext_t uc;
	};
	siginfo_t *sip_addr;
	register struct sigframe *fp;
	fpregset_t *fpp;

	/*
	 * Make sure the current last user window has been flushed to
	 * the stack save area before we change the sp.
	 * Restore register window if a debugger modified it.
	 */
	flush_user_windows_to_stack();
	if (lwp->lwp_pcb.pcb_xregstat != XREGNONE)
		xregrestore(lwp);

	regs = lwp->lwp_ar0;

	minstacksz = sizeof (struct sigframe);

	if (sip != NULL)
		minstacksz += sizeof (siginfo_t);

	/*
	 * These two fields are pointed to by ABI structures and may
	 * be of arbitrary length. Size them now so we know how big
	 * the signal frame has to be.
	 */
	fpp = &lwp->lwp_pcb.pcb_fpu;
	if (fpp->fpu_en) {
		fpq_size = fpp->fpu_q_entrysize * fpp->fpu_qcnt;
		minstacksz += fpq_size;
	}

	if (lwp->lwp_pcb.pcb_wbcnt != 0) {
		gwin_size = (lwp->lwp_pcb.pcb_wbcnt * sizeof (struct rwindow))
		    + SPARC_MAXREGWINDOW * sizeof (int *) + sizeof (int);
		minstacksz += gwin_size;
	}

	/*
	 * Figure out whether we will be handling this signal on
	 * an alternate stack specified by the user. Then allocate
	 * and validate the stack requirements for the signal handler
	 * context. on_fault will catch any faults.
	 */
	newstack = (sigismember(&u.u_sigonstack, sig) &&
	    !(lwp->lwp_sigaltstack.ss_flags & (SS_ONSTACK|SS_DISABLE)));

	if (newstack != 0) {
		fp = (struct sigframe *)(SA((int)lwp->lwp_sigaltstack.ss_sp) +
		    SA((int)lwp->lwp_sigaltstack.ss_size) - STACK_ALIGN -
			SA(minstacksz));
	} else {
		fp = (struct sigframe *)((caddr_t) regs[SP] - SA(minstacksz));
#if 0
		if ((caddr_t)fp < (caddr_t)USRSTACK &&
		    (caddr_t)fp >= (caddr_t)USRSTACK -
					u.u_rlimit[RLIMIT_STACK].rlim_cur &&
		    !grow((int *)fp))
			return (0);
#endif
	}
	sp = (int *)((int)fp + sizeof (struct sigframe));

	/*
	 * Make sure process hasn't trashed its stack.
	 */
	if (((int)fp & (STACK_ALIGN - 1)) != 0 ||
	    (caddr_t)fp >= (caddr_t)KERNELBASE ||
	    (caddr_t)fp + SA(minstacksz) >= (caddr_t)KERNELBASE) {
#ifdef DEBUG
		printf("sendsig: bad signal stack pid=%d, sig=%d\n",
		    curproc->p_pid, sig);
		printf("sigsp = 0x%x, action = 0x%x, upc = 0x%x\n",
		    fp, hdlr, regs[PC]);

		if (((int)fp & (STACK_ALIGN - 1)) != 0)
		    printf("bad stack alignment\n");
		else
		    printf("fp above KERNELBASE\n");
#endif
		return (0);
	}

	if (on_fault(&ljb))
		goto badstack;

	savecontext(&fp->uc, lwp->lwp_sigoldmask);
	if (sip != NULL) {
		bzero((caddr_t)sp, sizeof (siginfo_t));
		if (kcopy((caddr_t)sip, (caddr_t)sp, sizeof (*sip)))
			goto badstack;
		sip_addr = (siginfo_t *) sp;
		sp = (int *)((int)sp + sizeof (siginfo_t));

		if (sig == SIGPROF &&
		    curthread->t_rprof != NULL &&
		    curthread->t_rprof->rp_anystate) {
			/*
			 * We stand on our head to deal with
			 * the real time profiling signal.
			 * Fill in the stuff that doesn't fit
			 * in a normal k_siginfo structure.
			 */
			register int i = sip->si_nsysarg;
			while (--i >= 0)
				sip_addr->si_sysarg[i] = lwp->lwp_arg[i];
			bcopy((caddr_t)curthread->t_rprof->rp_state,
			    (caddr_t)sip_addr->si_mstate,
			    sizeof (curthread->t_rprof->rp_state));
		}
	} else
		sip_addr = (siginfo_t *) NULL;

	/*
	 * When flush_user_windows() can't save all the windows to
	 * the stack, it puts them in the u-area pcb.
	 */
	if (gwin_size != 0) {
		register gwindows_t *gwp = (gwindows_t *) sp;
		register int i;
		fp->uc.uc_mcontext.gwins = gwp;
		gwp->wbcnt = lwp->lwp_pcb.pcb_wbcnt;
		for (i = 0; i < lwp->lwp_pcb.pcb_wbcnt; i++) {
			gwp->spbuf[i] = (int *) lwp->lwp_pcb.pcb_spbuf[i];
			if (kcopy((caddr_t)&lwp->lwp_pcb.pcb_wbuf[i],
			    (caddr_t)&(gwp->wbuf[i]), sizeof (struct rwindow)))
				goto badstack;
		}
		sp = (int *)((int)sp + gwin_size);
	} else
		fp->uc.uc_mcontext.gwins = (gwindows_t *) NULL;

	if (fpq_size != 0) {
		register struct fq *fqp = (struct fq *) sp;
		fp->uc.uc_mcontext.fpregs.fpu_q = fqp;
		if (kcopy((caddr_t)lwp->lwp_pcb.pcb_fpu_q, (caddr_t) fqp,
		    fpp->fpu_qcnt * fpp->fpu_q_entrysize))
			goto badstack;
		/*
		 * forget the fp queue so that the signal handler can run
		 * without being harrassed--it will do a setcontext that will
		 * re-establish the queue if there still is one
		 *
		 * NOTE: fp_runq() relies on the qcnt field being zeroed here
		 *	to terminate its processing of the queue after signal
		 *	delivery.
		 */
		lwp->lwp_pcb.pcb_fpu.fpu_qcnt = 0;
		sp = (int *)((int) sp + fpq_size);

		/* Also, syscall needs to know about this */
		lwp->lwp_pcb.pcb_flags |= FP_TRAPPED;

	} else {
		fp->uc.uc_mcontext.fpregs.fpu_q = (struct fq *) NULL;
		fp->uc.uc_mcontext.fpregs.fpu_qcnt = 0;
	}


	/*
	 * Since we flushed the user's windows and we are changing his
	 * stack pointer, the window that the user will return to will
	 * be restored from the save area in the frame we are setting up.
	 * We copy in save area for old stack pointer so that debuggers
	 * can do a proper stack backtrace from the signal handler.
	 */
	if (lwp->lwp_pcb.pcb_wbcnt == 0) {
		if (kcopy((caddr_t)regs[SP], (caddr_t)&fp->frwin,
		    sizeof (struct rwindow)))
			goto badstack;
	}

	lwp->lwp_oldcontext = &fp->uc;

	if (newstack != 0)
		lwp->lwp_sigaltstack.ss_flags |= SS_ONSTACK;

	no_fault();
	lwp->lwp_pcb.pcb_wbcnt = 0;		/* let user go on */

	/*
	 * Set up user registers for execution of signal handler.
	 */
	regs[SP] = (greg_t) fp;
	regs[PC] = (greg_t) hdlr;
	regs[nPC] = (greg_t) hdlr + 4;
	regs[O0] = sig;
	regs[O1] = (greg_t) sip_addr;
	regs[O2] = (greg_t) &fp->uc;
	lwp->lwp_eosys = JUSTRETURN;

	return (1);

badstack:
	no_fault();
#ifdef DEBUG
	printf("sendsig: bad signal stack pid=%d, sig=%d\n",
	    curproc->p_pid, sig);
	printf("on fault, sigsp = 0x%x, action = 0x%x, upc = 0x%x\n",
	    fp, hdlr, regs[PC]);
#endif
	return (0);
}


/*
 * Initialize the microstate level and the
 * associated accounting information for an LWP.
 */
void
init_mstate(t, init_state)
	register kthread_t *t;
	register int init_state;
{
	register struct mstate *ms;
	register klwp_t *lwp;
	hrtime_t curtime;

	ASSERT(init_state != LMS_WAIT_CPU);

	if ((lwp = ttolwp(t)) != NULL) {
		ms = &lwp->lwp_mstate;
		curtime = gethrtime();
		ms->ms_prev = LMS_SYSTEM;
		ms->ms_start = curtime;
		ms->ms_term = 0;
		ms->ms_state_start = curtime;
		t->t_mstate = init_state;
		t->t_waitrq = 0;
		bzero((caddr_t)&ms->ms_acct[0], sizeof (ms->ms_acct));
	}
}

/*
 * Change the microstate level for the LWP and update the
 * associated accounting information.  Return the previous
 * LWP state.
 */
int
new_mstate(t, new_state)
	register kthread_t *t;
	register int new_state;
{
	register struct mstate *ms;
	register unsigned state;
	register hrtime_t *mstimep;
	register klwp_t *lwp;
	register int rval;
	hrtime_t curtime;

	ASSERT(new_state != LMS_WAIT_CPU);

	if ((lwp = ttolwp(t)) == NULL)
		rval = LMS_SYSTEM;
	else {
		ms = &lwp->lwp_mstate;
		switch (state = t->t_mstate) {
		case LMS_TFAULT:
		case LMS_DFAULT:
		case LMS_KFAULT:
		case LMS_USER_LOCK:
			mstimep = &ms->ms_acct[LMS_SYSTEM];
			break;
		default:
			mstimep = &ms->ms_acct[state];
			break;
		}
		curtime = gethrtime();
		*mstimep += curtime - ms->ms_state_start;
		/*
		 * Remember the previous running microstate.
		 */
		if (state != LMS_SLEEP && state != LMS_STOPPED)
			ms->ms_prev = state;
		t->t_mstate = new_state;
		ms->ms_state_start = curtime;
		rval = ms->ms_prev;
	}

	return (rval);
}

/*
 * Restore the LWP microstate to the previous runnable state.
 * Called from disp() with the newly selected lwp.
 */
void
restore_mstate(t)
	register kthread_t *t;
{
	register struct mstate *ms;
	register hrtime_t *mstimep;
	register klwp_t *lwp;
	register int state;
	hrtime_t curtime;
	hrtime_t waitrq;

	if ((lwp = ttolwp(t)) != NULL) {
		ms = &lwp->lwp_mstate;
		switch (state = t->t_mstate) {
		case LMS_SLEEP:
			/*
			 * Update the timer for the current sleep state.
			 */
			switch (state = ms->ms_prev) {
			case LMS_TFAULT:
			case LMS_DFAULT:
			case LMS_KFAULT:
			case LMS_USER_LOCK:
				mstimep = &ms->ms_acct[state];
				break;
			default:
				mstimep = &ms->ms_acct[LMS_SLEEP];
				break;
			}
			/*
			 * Return to the previous run state.
			 */
			t->t_mstate = state;
			break;
		case LMS_STOPPED:
			mstimep = &ms->ms_acct[LMS_STOPPED];
			/*
			 * Return to the previous run state.
			 */
			t->t_mstate = ms->ms_prev;
			break;
		case LMS_TFAULT:
		case LMS_DFAULT:
		case LMS_KFAULT:
		case LMS_USER_LOCK:
			mstimep = &ms->ms_acct[LMS_SYSTEM];
			break;
		default:
			mstimep = &ms->ms_acct[state];
			break;
		}
		waitrq = t->t_waitrq;	/* hopefully atomic */
		t->t_waitrq = 0;
		ASSERT(waitrq != 0);
		*mstimep += waitrq - ms->ms_state_start;
		/*
		 * Update the WAIT_CPU timer.
		 */
		curtime = gethrtime();
		ms->ms_acct[LMS_WAIT_CPU] += curtime - waitrq;
		ms->ms_state_start = curtime;
	}
}

/*
 * Copy lwp microstate accounting and resource usage information
 * to the process.  (lwp is terminating)
 */
void
term_mstate(t)
	register kthread_t *t;
{
	register struct mstate *ms;
	register proc_t *p;
	register klwp_t *lwp;
	register int i;

	if ((lwp = ttolwp(t)) != NULL && (p = ttoproc(t)) != NULL) {
		ASSERT(MUTEX_HELD(&p->p_lock));
		(void) new_mstate(t, LMS_STOPPED);
		ms = &lwp->lwp_mstate;
		ms->ms_term = ms->ms_state_start;
		p->p_mlreal += ms->ms_term - ms->ms_start;
		for (i = 0; i < NMSTATES; i++)
			p->p_acct[i] += ms->ms_acct[i];
		bzero((caddr_t)&ms->ms_acct[0], sizeof (ms->ms_acct));
		p->p_ru.minflt   += lwp->lwp_ru.minflt;
		p->p_ru.majflt   += lwp->lwp_ru.majflt;
		p->p_ru.nswap    += lwp->lwp_ru.nswap;
		p->p_ru.inblock  += lwp->lwp_ru.inblock;
		p->p_ru.oublock  += lwp->lwp_ru.oublock;
		p->p_ru.msgsnd   += lwp->lwp_ru.msgsnd;
		p->p_ru.msgrcv   += lwp->lwp_ru.msgrcv;
		p->p_ru.nsignals += lwp->lwp_ru.nsignals;
		p->p_ru.nvcsw    += lwp->lwp_ru.nvcsw;
		p->p_ru.nivcsw   += lwp->lwp_ru.nivcsw;
		p->p_ru.sysc	 += lwp->lwp_ru.sysc;
		p->p_ru.ioch	 += lwp->lwp_ru.ioch;
		bzero((caddr_t)&lwp->lwp_ru, sizeof (lwp->lwp_ru));
		p->p_defunct++;
	}
}
