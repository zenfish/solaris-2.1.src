/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)archdep.c	1.23	92/08/03 SMI"	/* from SVr4.0 1.83 */
/* Was sparcdep.c - OSAC naming decision */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/vmparam.h>
#include <sys/systm.h>
#include <sys/signal.h>
#include <sys/stack.h>
#include <sys/proc.h>
#include <sys/ucontext.h>
#include <sys/siginfo.h>
#include <sys/cpuvar.h>
#include <sys/asm_linkage.h>
#include <sys/kmem.h>
#include <sys/errno.h>
#include <sys/bootconf.h>

struct setcontexta {
	int flag;
	caddr_t *ucp;
};

extern kmutex_t fpglob_lock;
extern void _fp_write_pfreg();
extern void _fp_read_pfreg();
extern void _fp_write_pfsr();
extern void _fp_read_pfsr();

extern struct bootops *bootops;

extern int fpdispr;

/* ARGSUSED */
setcontext(
	register struct setcontexta *uap,
	rval_t *rvp)
{
	ucontext_t uc;
	struct fq fpu_q[MAXFPQ];	/* to hold floating queue	*/
	fpregset_t *fpp;
	gwindows_t gwin;	/* to hold windows		*/
	int ret;

	/*
	 * In future releases, when the ucontext structure grows,
	 * getcontext should be modified to only return the fields
	 * specified in the uc_flags.
	 * That way, the structure can grow and still be binary
	 * compatible will all .o's which will only have old fields
	 * defined in uc_flags
	 */

	switch (uap->flag) {

	default:
		return (EINVAL);

	case GETCONTEXT:
		savecontext(&uc, curthread->t_hold);
		/*
		 * When using floating point it should not be possible to get
		 * here with a fpu_qcnt other than zero since we go to great
		 * pains to handle all outstanding FP exceptions before any
		 * system call code gets executed. However we clear fpu_q and
		 * fpu_qcnt here before copyout anyway - this will prevent us
		 * interpreting the garbage we give back when FP is not enabled
		 * as valid queue data on later setcontext(2).
		 */
		uc.uc_mcontext.fpregs.fpu_qcnt = 0;
		uc.uc_mcontext.fpregs.fpu_q = (struct fq *) NULL;
		if (copyout((caddr_t)&uc, (caddr_t)uap->ucp,
						sizeof (ucontext_t)))
			return (EFAULT);
		return (0);

	case SETCONTEXT:
		if (uap->ucp == NULL)
			exit(CLD_EXITED, 0);
		/*
		 * Don't copyin filler or floating state unless we need it.
		 * The ucontext_t struct and fields are specified in the ABI.
		 */
		if (copyin((caddr_t)uap->ucp, (caddr_t)&uc,
			sizeof (ucontext_t) - sizeof (uc.uc_filler) -
			sizeof (uc.uc_mcontext.fpregs) -
			sizeof (uc.uc_mcontext.filler))) {
			return (EFAULT);
		}
		fpp = &uc.uc_mcontext.fpregs;
		if (uc.uc_flags & UC_FPU) {
			/*
			 * Need to copyin floating point state
			 */
			if (copyin((caddr_t)
			    &((struct ucontext *)(uap->ucp))->
							uc_mcontext.fpregs,
			    (caddr_t)&uc.uc_mcontext.fpregs,
			    sizeof (uc.uc_mcontext.fpregs)))
				return (EFAULT);
			if (fpp->fpu_q) {  /* if floating queue not empty */
				if (copyin((caddr_t)fpp->fpu_q, (caddr_t)fpu_q,
				    fpp->fpu_qcnt * fpp->fpu_q_entrysize))
					return (EFAULT);
				fpp->fpu_q = fpu_q;
			} else {
				fpp->fpu_qcnt = 0; /* avoid confusion later */
			}
		} else {
			fpp->fpu_qcnt = 0;
		}
		if (uc.uc_mcontext.gwins) {	/* if windows in context */
			register unsigned gwin_size;

			/*
			 * We do the same computation here to determine
			 * how many bytes of gwindows_t to copy in that
			 * is also done in sendsig() to decide how many
			 * bytes to copy out.  We just *know* that wbcnt
			 * is the first element of the structure.
			 */
			if (copyin((caddr_t)uc.uc_mcontext.gwins,
			    (caddr_t)&gwin.wbcnt, sizeof (gwin.wbcnt)))
				return (EFAULT);
			gwin_size = gwin.wbcnt * sizeof (struct rwindow) +
			    SPARC_MAXREGWINDOW * sizeof (int *) + sizeof (int);
			if (gwin_size > sizeof (gwindows_t) ||
			    copyin((caddr_t)uc.uc_mcontext.gwins,
			    (caddr_t)&gwin, gwin_size))
				return (EFAULT);
			uc.uc_mcontext.gwins = &gwin;
		}
		ret = restorecontext(&uc);
		if (ret)
			return (ret);

		/*
		 * On return from system calls, r0 and r1 are overwritten with
		 * r_val1 and r_val2 respectively, so set r_val1 and r_val2 to
		 * r0 and r1 here.
		 */
		rvp->r_val1 = ttolwp(curthread)->lwp_ar0[O0];
		rvp->r_val2 = ttolwp(curthread)->lwp_ar0[O1];

		return (0);
	}
}

/*
 * Save user context.
 */
void
savecontext(
	register ucontext_t *ucp,
	k_sigset_t mask)
{
	register proc_t *p = ttoproc(curthread);
	register klwp_t *lwp = ttolwp(curthread);
	register fpregset_t *fp;
	void getfpregs(klwp_t *, fpregset_t *);
	void getgregs(klwp_t *, gregset_t);

	flush_user_windows();

	ucp->uc_flags = UC_ALL;
	ucp->uc_link = lwp->lwp_oldcontext;

	/*
	 * Save current stack state.
	 */
	if (lwp->lwp_sigaltstack.ss_flags == SS_ONSTACK)
		ucp->uc_stack = lwp->lwp_sigaltstack;
	else {
		ucp->uc_stack.ss_sp = (caddr_t)USRSTACK - p->p_stksize;
		ucp->uc_stack.ss_size = p->p_stksize;
		ucp->uc_stack.ss_flags = 0;
	}

	/*
	 * Save machine context.
	 */
	getgregs(lwp, ucp->uc_mcontext.gregs);
	/*
	 * If we are using the floating point unit, save state
	 */
	if ((ucp->uc_mcontext.fpregs.fpu_en = lwp->lwp_pcb.pcb_fpu.fpu_en) != 0)
		getfpregs(lwp, &ucp->uc_mcontext.fpregs);
	else
		ucp->uc_flags &= ~UC_FPU;
	ucp->uc_mcontext.gwins = (gwindows_t *)NULL;

	/*
	 * Save signal mask.
	 */
	sigktou(&mask, &ucp->uc_sigmask);
}

int
restorecontext(
	ucontext_t *ucp)
{

	register klwp_id_t lwp = ttolwp(curthread);
	register int i;
	label_t ljb;
	void setfpregs(klwp_id_t, fpregset_t *);
	void setgregs(klwp_id_t, gregset_t);
	extern int fpu_exists;

	flush_user_windows();
	if (lwp->lwp_pcb.pcb_xregstat != XREGNONE)
		xregrestore(lwp);

	lwp->lwp_oldcontext = ucp->uc_link;

	if (ucp->uc_flags & UC_STACK) {
		if (ucp->uc_stack.ss_flags == SS_ONSTACK)
			lwp->lwp_sigaltstack = ucp->uc_stack;
		else
			lwp->lwp_sigaltstack.ss_flags &= ~SS_ONSTACK;
	}

	if (ucp->uc_flags & UC_CPU) {
		setgregs(lwp, ucp->uc_mcontext.gregs);
		if (on_fault(&ljb))
			return (EFAULT);
		if (ucp->uc_mcontext.gwins != 0) {
			for (i = 0; i < ucp->uc_mcontext.gwins->wbcnt; i++) {
				mcontext_t *mcp = &ucp->uc_mcontext;

				lwp->lwp_pcb.pcb_spbuf[i] =
					(caddr_t)mcp->gwins->spbuf[i];

				bcopy((caddr_t)(&mcp->gwins->wbuf[i]),
					(caddr_t)(&lwp->lwp_pcb.pcb_wbuf[i]),
					sizeof (struct rwindow));
			}
			lwp->lwp_pcb.pcb_wbcnt = ucp->uc_mcontext.gwins->wbcnt;
		}
		no_fault();
		lwp->lwp_eosys = JUSTRETURN;
	}

	if (ucp->uc_flags & UC_FPU)
		setfpregs(lwp, &ucp->uc_mcontext.fpregs);

	if (ucp->uc_flags & UC_SIGMASK) {
		sigutok(&ucp->uc_sigmask, &curthread->t_hold);
		sigdiffset(&curthread->t_hold, &cantmask);
	}
	return (0);
}

/*
 * Set floating-point registers.
 */
void
setfpregs(
	register klwp_id_t lwp,
	register fpregset_t *fp)
{

	register struct pcb *pcb;
	register fpregset_t *pfp;
	extern int fpu_exists;
	void fp_runq();

	pcb = &lwp->lwp_pcb;
	pfp = &pcb->pcb_fpu;

	if (fp->fpu_en) {
		if (!(pfp->fpu_en) && fpu_exists) {
			/*
			 * He's not currently using the FPU but wants to in his
			 * new context - arrange for this on return to userland.
			 */
			lwp->lwp_ar0[PSR] |= PSR_EF;
		}

		/*
		 * Load up a user's floating point context.
		 */
		if (fp->fpu_qcnt > MAXFPQ) 	/* plug security holes */
			fp->fpu_qcnt = MAXFPQ;

		fp->fpu_q_entrysize = sizeof (struct fq);
		kcopy((caddr_t)fp, (caddr_t)pfp, sizeof (struct fpu));
		pfp->fpu_q = pcb->pcb_fpu_q;
		if (fp->fpu_qcnt)
			kcopy((caddr_t)fp->fpu_q, (caddr_t)pfp->fpu_q,
				fp->fpu_qcnt * fp->fpu_q_entrysize);
		/* FSR ignores these bits on load, so they can not be set */
		pfp->fpu_fsr &= ~(FSR_QNE|FSR_FTT);

		/*
		 * If not the current process then resume() will handle it
		 */
		if ((lwp != ttolwp(curthread)) && (CPU->cpu_fpu != pfp)) {
			/* force resume to reload fp regs */
			CPU->cpu_fpu = NULL;
			return;
		}

		/*
		 * Load up FPU with new floating point context.
		 */
		if (fpu_exists) {
			register unsigned int i;

			kpreempt_disable();

			if (fpdispr && ((getpsr() & PSR_EF) != PSR_EF))
				prom_printf("setfpregs with fp disabled!\n");

			fp_load(fp);
#ifdef old
			for (i = 0; i < 32; i++)
				_fp_write_pfreg(&fp->fpu_fr.fpu_regs[i], i);
			_fp_write_pfsr(&fp->fpu_fsr);
#endif old
			kpreempt_enable();

			/*
			 * If the context being loaded up includes a
			 * floating queue, we need to simulate those
			 * instructions (since we can't reload the fpu)
			 * and pass the process any appropriate signals
			 */
			if (fp->fpu_qcnt)
				fp_runq(lwp->lwp_ar0);
		}
	} else {
		if (pfp->fpu_en) {
			/*
			 * Currently the process has floating point enabled.
			 * Disable floating point in the user's pcb and turn
			 * off FPU use in user PSR.
			 */
			pfp->fpu_en = 0;
			if (fpu_exists)
				lwp->lwp_ar0[PSR] &= ~PSR_EF;
		}
	}
}

/*
 * Get floating-point registers.  The u-block is mapped in here (not by
 * the caller).
 */
void
getfpregs(
	register klwp_id_t lwp,
	register fpregset_t *fp)
{
	register fpregset_t *pfp;
	register int i;
	extern int fpu_exists;

	pfp = &lwp->lwp_pcb.pcb_fpu;
	kpreempt_disable();
	if ((fp->fpu_en = pfp->fpu_en) != 0) {
		/*
		 * If we have an fpu and the current thread owns the fp
		 * context, flush fp registers into the pcb.
		 */
		if (fpu_exists && curthread->t_cpu->cpu_fpu == pfp) {

			if (fpdispr && ((getpsr() & PSR_EF) != PSR_EF))
				prom_printf("getfpregs with fp disabled!\n");

			fp_fksave(pfp);

#ifdef old
			for (i = 0; i < 32; i++)
				_fp_read_pfreg(&pfp->fpu_fr.fpu_regs[i], i);
			_fp_read_pfsr(&pfp->fpu_fsr);
#endif old

		}
		kcopy((caddr_t)pfp, (caddr_t)fp, sizeof (struct fpu));
	}
	kpreempt_enable();
}

/*
 * Return the general registers
 */
void
getgregs(lwp, rp)
	register klwp_id_t lwp;
	register gregset_t rp;
{
	register greg_t *reg;

	reg = (greg_t *)lwp->lwp_ar0;
	bcopy((caddr_t)reg, (caddr_t)rp, sizeof (gregset_t));
}

/*
 * Set general registers.
 */
void
setgregs(lwp, rp)
	register klwp_id_t lwp;
	register gregset_t rp;
{
	register greg_t *reg;

	/*
	 * pc and npc must be word aligned on sparc.
	 * We silently make it so to avoid a watchdog reset.
	 */
	rp[PC] &= ~03;
	rp[nPC] &= ~03;

	reg = (greg_t *) lwp->lwp_ar0;
	/*
	 * Only the condition-codes of the PSR can be modified.
	 */
	rp[PS] = (reg[PS] & ~PSL_USERMASK) | (rp[PS] & PSL_USERMASK);

	bcopy((caddr_t)rp, (caddr_t)reg, sizeof (gregset_t));
}

/*
 * For things that depend on register state being on the stack,
 * copy any register windows that get saved into the window buffer
 * (in the pcb) onto the stack.  This normally gets fixed up
 * before returning to a user program.  Callers of this routine
 * require this to happen immediately because a later kernel
 * operation depends on window state (like instruction simulation).
 */
flush_user_windows_to_stack()
{
	register int j, k;
	register char *sp;
	register struct pcb *pcb = &curthread->t_lwp->lwp_pcb;

	flush_user_windows();
	j = pcb->pcb_wbcnt;
	while (j > 0) {
		sp = pcb->pcb_spbuf[--j];
		if (((int)sp & (STACK_ALIGN - 1)) ||
		    copyout((caddr_t)&pcb->pcb_wbuf[j],
					sp, sizeof (struct rwindow))) {
			/* failed to copy out window, don't do anything */
		} else {
			/* succeded; move other windows down */
			pcb->pcb_wbcnt--;
			for (k = j; k < pcb->pcb_wbcnt; k++) {
				pcb->pcb_spbuf[k] = pcb->pcb_spbuf[k+1];
				bcopy((caddr_t)&pcb->pcb_wbuf[k+1],
					(caddr_t)&pcb->pcb_wbuf[k],
					sizeof (struct rwindow));
			}
		}
	}
}

/*
 * Allocator for routines which need memory before kmem_init has
 * finished.   Storage returned must be freed via startup_free().
 *
 * Assumes single-threaded, which is right until Km_ready is on (at least).
 *
 * This was put here for mutex statistics, and isn't very space efficient.
 * Do not overuse this.
 */
extern caddr_t startup_alloc_vaddr;
extern caddr_t startup_alloc_size;

void *
startup_alloc(size_t size, void ** header)
{
	caddr_t	p, q;

	ASSERT(size < MMU_PAGESIZE);
	ASSERT(!Km_ready);
	ASSERT(size > 0);

	/*
	 * Make sure size is at least big enough for a double.
	 * This also guarantees double-word alignment.
	 * MUTEX_PTR_ALIGN is bigger than a double and a power of 2.
	 */
	size = (size + MUTEX_PTR_ALIGN - 1) & ~(MUTEX_PTR_ALIGN - 1);

	if (*header == NULL) {
		/*
		 * nothing free, grab a page from the boot and put pieces
		 * on the free list.  This works best when size is small.
		 */
		p = (caddr_t)BOP_ALLOC(bootops,
			startup_alloc_vaddr, MMU_PAGESIZE, BO_NO_ALIGN);
		startup_alloc_vaddr = p + MMU_PAGESIZE;
		startup_alloc_size += MMU_PAGESIZE;
		q = p + MMU_PAGESIZE;
		for (; p + size < q; p = p + size) {
			* (void **)p = *header; /* add p to free list */
			*header = (void *)p;
		}
	}

	p = (caddr_t) *header;
	*header = (void *)*(caddr_t *)p;
	bzero(p, size);
	return ((void *)p);
}

void
startup_free(void *p, size_t size, void **header)
{
	* (void **)p = *header;
	*header = p;
}

struct lwp_setprivatea {
	void *bp;
};

/*
 * Setup the LWP's "thread specific data".
 */
/* ARGSUSED */
int
lwp_setprivate(uap, rvp)
	struct lwp_setprivatea *uap;
	rval_t *rvp;
{
	klwp_t *lwp = ttolwp(curthread);

	lwp->lwp_ar0[G7] = (int)uap->bp;
	return (0);
}

/*
 * Get the LWP's "thread specific data".
 */
/* ARGSUSED */
int
lwp_getprivate(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	klwp_t *lwp = ttolwp(curthread);

	rvp->r_val1 = lwp->lwp_ar0[G7];
	return (0);
}
