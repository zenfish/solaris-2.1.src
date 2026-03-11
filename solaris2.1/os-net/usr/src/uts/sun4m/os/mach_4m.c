
#ident  "@(#)mach_4m.c 1.6     92/10/13 SMI"

/*LINTLIBRARY*/

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#include <sys/machparam.h>
#include <sys/module.h>
#include <sys/cpu.h>
#include <sys/param.h>
#include <sys/trap.h>
#include <sys/memerr.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/pte.h>
#include <vm/page.h>
#include <vm/hat.h>
#include <vm/seg.h>
#include <sys/vnode.h>
#include <sys/cmn_err.h>
#include <sys/types.h>
#include <sys/async.h>
#include <sys/intreg.h>

int	report_ce_console = 0;	/* don't print messages on console */

extern void	hat_pagesync();
extern void	hat_pageunload();

extern enum mc_type mc_type;
extern int viking;
extern int mxcc;

extern u_int aflt_ignored;
extern u_int system_fatal;
extern struct async_flt sys_fatal_flt;
extern struct async_flt a_flts[NCPU][MAX_AFLTS];
extern u_int a_head[NCPU];
extern u_int a_tail[NCPU];

extern int pokefault;

#ifdef MP
extern u_int aflt_sync[NCPU];
extern u_int aflt_sync_go;
extern int procset;
#endif MP

extern int ross_hw_workaround2;
extern int ross_hd_bug;

#define	EFER_EE	0x1	/* Enables ECC Checking */
#define	EFER_EI	0x2	/* Enables Interrupt on CEs */
#define	EFAR1_PGNUM 0xFFFFF000	/* masked out 12 bit offset */
#define	EFDR_GENERATE_MODE	0x400
#define	EFAR0_PA	0x0000000F	/* PA<35:32>: physical address */
#define	EFAR0_MID_SHFT	(28)
#define	EFSR_ME		0x00010000	/* multiple errors */
#define	EFAR0_S		0x08000000	/* supervisor access */

/*
 * Memory error handling for sun4m
 */

int
fix_nc_ecc(efsr, efar0, efar1)
	u_int	efsr,	efar0,	efar1;
{
	/* Fix a non-correctable ECC error by "retiring" the page */

	u_int	pagenum;
	struct page    *pp;

	pagenum = (((efar0 & EFAR0_PA) << EFAR0_MID_SHFT) |
				((efar1 & EFAR1_PGNUM) >> 4));

	if (efsr & EFSR_ME) {
		cmn_err(CE_WARN, "Multiple ECC Errors\n");
		return (-1);
	}
	if (efar0 & EFAR0_S) {
		cmn_err(CE_WARN, "ECC error recovery: Supervisor mode\n");
		return (-1);
	}
	pp = page_numtopp(pagenum, SE_EXCL);
	if (pp == (page_t *)NULL) {
		cmn_err(CE_WARN, "Ecc error recovery: no page structure\n");
		return (-1);
	}
	if (pp->p_vnode == 0) {
		cmn_err(CE_WARN, "ECC error recovery: no vnode\n");
		return (-1);
	}

	hat_pagesync(pp, HAT_ZERORM);

	if (PP_ISMOD(pp)) {
		if (hat_kill_procs(pp, pagenum) != 0) {
			return (-1);
		}
	}

	page_giveup(pagenum, pp);
	return (0);
}

page_giveup(pagenum, pp)
	u_int	pagenum;
	struct page    *pp;
{

	hat_pageunload(pp);
	page_destroy(pp, -1);
	cmn_err(CE_WARN, "page %x marked out of service.\n", ptob(pagenum));
}

sun4m_handle_ebe(mmu_fsr, addr, type, rp, rw)
	unsigned type;
	caddr_t addr;
	u_int mmu_fsr;
	struct regs *rp;
	enum seg_rw rw;
{
	extern int pac_parity_chk_dis();

	if (mmu_fsr & MMU_SFSR_FATAL) {
		union ptes upte;
#ifdef VME
		/*
		 * If this trap was caused by a VME device not
		 * completing an interrupt acknowledge cycle,
		 * complain and continue.
		 * NOTE: leaves the destination register of the load
		 * entirely unmodified ...
		 */
		(void) mmu_getpte(addr, &upte);
		if ((type == T_DATA_FAULT) &&
		    (impl_bustype(PTE_PFN(upte.pte_int)) == BT_VME)) {
			printf("VME dropped an INT-ACK cycle\n");
			mmu_print_sfsr(mmu_fsr);
			rp->r_pc = rp->r_npc;
			rp->r_npc = rp->r_npc + 4;
			return (1);
		}
#endif	VME

		/*
		 * If this trap was caused by a MBUS Uncorrectable
		 * error, it's an ECC uncorrectable error on read.
		 * This requires to print out the detailed info (
		 * including the SIMM number) before calling panic
		 */
		if (mmu_fsr & (MMU_SFSR_UC | MMU_SFSR_UD)) {
			caddr_t paddr;
			int parity_err;

			(void) spl7();
			if (cache & CACHE_PAC)
				parity_err = pac_parity_chk_dis(mmu_fsr, 0);
			if (parity_err)
				printf("module parity error:\n");
			else
				printf("fatal system fault:\n");
#ifndef VME
			mmu_getpte(addr, &upte);
#endif
			if (pte_valid(&upte.pte)) {
				paddr = (caddr_t)
					(upte.pte.PhysicalPageNumber <<
					MMU_PAGESHIFT)
					+ ((int) addr & MMU_PAGEOFFSET);
				/*
				 * uncorrectable ecc error on read
				 */
				log_mem_err(mmu_fsr, (u_int) 0, (u_int) paddr);
			} else
				printf("addr %x is not valid\n", addr);
			printf("Control Registers:\n");
			printf("\tsfsr = 0x%x, %s fault ", mmu_fsr,
				(rw == S_WRITE? "write": "read"));
			printf("at vaddr 0x%x\n", addr);
			panic("memory error");
			/* NOTREACHED */
		}
	}
	return (1);
}

/*
 * FIXME -- this asynchronous fault handling code will have
 * to be modified wherever necessary, so that it runs for 5.0MT.
 * It was originally implemented for 4.1PSMP.
 */
/*
 * a macro used by async() to
 * atomically set system_fatal and
 * log info about the fault,
 * to be printed later when we panic.
 */
#define	SYS_FATAL_FLT(TYPE) \
	if (!atomic_tas(&system_fatal)) { \
		sys_fatal_flt.aflt_type = TYPE; \
		sys_fatal_flt.aflt_subtype = subtype; \
		sys_fatal_flt.aflt_stat = afsr; \
		sys_fatal_flt.aflt_addr0 = afar0; \
		sys_fatal_flt.aflt_addr1 = afar1; \
	}

u_int	report_ce_log	= 0;
u_int	log_ce_error	= 0;

/*
 * FIXME -- any locking mods needed for asynchronous fault handling???
 *  At least, I can think of one right now.  We need to grab all locks
 * before panicing.
 */
/*
 * Asynchronous fault handler.
 * This routine is called to handle a hard level 15 interrupt,
 * which is broadcasted to all CPUs.
 * Since the highest level thread which can obtain the baton
 * lock is level 13, this routine does not have the baton lock.
 * All fatal failures are completely handled by this routine
 * (by panicing).  Since handling non-fatal failures would access
 * data structures which are not consistent at the time of this
 * interrupt, these non-fatal failures are handled later in a
 * soft interrupt at a lower level.
 */

sun4m_l15_async_fault()
{
	u_int sipr;	/* System Interrupt Pending Register */
	u_int afsr;	/* an Asynchronous Fault Status Register */
	u_int afar0;	/* first Asynchronous Fault Address Reg. */
			/* second Asynchronous Fault Address Reg. */
	u_int afar1 = 0;
	u_int aerr0 = 0;	/* MXCC error register <63:32> */
	u_int aerr1 = 0;	/* MXCC error register <31:0>  */
	int cpuid = 0;
	u_int mid;		/* MID field */
	u_int subtype = 0;	/* module error fault subtype */
	u_int aflt_regs[4];
	int is_watchdog;
	int parity_err;

	/* read the System Interrupt Pending Register */
	sipr = *(u_int *)v_sipr_addr;

#ifdef FIXME
	/*
	 * I think this is bogus. what if the other cpu comes after
	 * sipr has been cleared?
	 */

	/*
	 * If NONE of the interesting bits is set, then someone else
	 * took a watchdog and managed to clear his error. Dive back
	 * into the boot prom, permanently.
	 */
	if ((sipr & SIR_ASYNCFLT) == 0)
		prom_stopcpu(0);
#endif FIXME

#ifdef	MP
	/*
	 * Get the CPU ID.  Note that we can't simply pull this
	 * out of the PERCPU area because, at the time of this
	 * interrupt the wrong PERCPU area may be mapped in, due
	 * to the fact that the system cache consistency code
	 * will change the context temporarly without also updating
	 * the PERCPU mapping.
	 */
	cpuid = getprocessorid();
#endif	MP

	/*
	 * Handle ECC asynchronous faults first, because there is
	 * a minute possibility that this handler could cause
	 * further ECC faults (when storing non-fatal fault info
	 * in memory) before the first ECC fault is handled.
	 */

	/*
	 * Heisenberg's uncertainty principle as applied to
	 * mem I/F asynchronous faults:  Since the vac flush
	 * code that maintains consistency across various CPUs
	 * must be fast, it does not flush write buffers whenever
	 * it changes contexts temporarly.  A side effect is that
	 * it is not possible to tell which context is responsible
	 * for mem I/F faults.  Thus, if we ever wanted to do
	 * something other than panicing for timeout or bus errors,
	 * (for user accesses), we would still be forced to panic
	 * when the m-bus address does not have a page struct
	 * associated with it.
	 */
	if (sipr & SIR_ECCERROR) {
		/* read the ECC Memory Fault Registers */
		memctl_getregs(&afsr, &afar0, &afar1);

#ifdef MP
		/*
		 * The CPU running this code is responsible if
		 * the MID field is 0xF (the case when there is
		 * only one CPU in the system), or if the MID field
		 * corresponds to cpuid.
		 * If the MID field is 0x0, then DVMA was the master,
		 * and cpu 0 is arbitrarly assigned to be
		 * responsible.
		 */
		mid = (afar0 & EFAR0_MID) >> EFAR0_MID_SHFT;
		if ((mid == 15) || ((mid&3) == cpuid)) {
#endif	MP
			/* unlock these registers */
			*(u_int *)EFSR_VADDR = 0;

			/*
			 * Multiple errors, uncorrectable errors,
			 * and timeout errors are fatal to the system.
			 * One could argue that uncorrectable errors
			 * could simply be handled by killing off
			 * all processes which have mappings to the
			 * page affected, but this doesn't make
			 * much sence for ECC.  Besides, that
			 * approach might cause flakey behaviour
			 * when certain essential system daemons
			 * are killed off.
			 */
			if (curthread->t_nofault) {
				;
			} else if ((mc_type == MC_MMC) && (afsr & EFSR_TO)) {
				SYS_FATAL_FLT(AFLT_MEM_IF)
			} else if ((mc_type == MC_EMC) &&
					(afsr & EFSR_SE)) {
				SYS_FATAL_FLT(AFLT_MEM_IF)
			} else if (afsr & EFSR_UE){
				if (afar0 & EFAR0_S) {
					SYS_FATAL_FLT(AFLT_MEM_IF)
				} else {
					handle_aflt(cpuid, AFLT_MEM_IF, afsr,
						    afar0, afar1);
				}
			} else if (afsr & EFSR_CE) {
				handle_aflt(cpuid, AFLT_MEM_IF, afsr,
					    afar0, afar1);
			} else {
				SYS_FATAL_FLT(AFLT_MEM_IF)
			}
#ifdef	MP
		}
#endif	MP
	}

	if (sipr & SIR_M2SWRITE) {

		/* gather MtoS error information */
		afsr = *(u_int *)MTS_AFSR_VADDR;
		afar0 = *(u_int *)MTS_AFAR_VADDR;
#ifdef	MP

		/*
		 * The CPU running this code is responsible if
		 * the MID field is 0xF (the case when there is
		 * only one CPU in the system), or if the MID field
		 * corresponds to cpuid.
		 */
		mid = (afsr & MTSAFSR_MID) >> MTSAFSR_MID_SHFT;
		if ((mid == 0xF) || ((mid & 0x3) == cpuid)) {
#endif	MP
			/* unlock these registers */
			*(u_int *)MTS_AFSR_VADDR = 0;

			if (pokefault == -1) {
				;
			} else if (afsr & MTSAFSR_S) {
				if (afsr & (MTSAFSR_TO | MTSAFSR_BERR))
					handle_aflt(cpuid, AFLT_M_TO_S,
					    afsr, afar0, 0);
				else
					SYS_FATAL_FLT(AFLT_M_TO_S)
			} else if (afsr & MTSAFSR_ME) {
				SYS_FATAL_FLT(AFLT_M_TO_S);
			} else {
				handle_aflt(cpuid, AFLT_M_TO_S, afsr, afar0, 0);
			}
#ifdef	MP
		}
#endif	MP
	}

	if (sipr & SIR_VMEERROR) {
		/* gather VME error information */
		afsr = *(u_int *)VFSR_VADDR;
		afar0 = *(u_int *)VFAR_VADDR;

#ifdef MP
		/*
		 * CPU 0 is arbitrarly chosen to be responsible for
		 * this fault, since we can't tell which module
		 * caused it.  It doesn't make sense to make whoever
		 * holds the baton responsible because the state of
		 * who holds the baton is unstable in this interrupt
		 * thread.
		 */
		if (cpuid == 0) {
#endif	MP

			/* unlock these registers */
			*(u_int *)VFSR_VADDR = 0;

			if (pokefault == -1) {
				;
			} else if (afsr & (VFSR_ME | VFSR_S | VFSR_WB)) {
				SYS_FATAL_FLT(AFLT_S_TO_VME)
			} else {
				handle_aflt(cpuid, AFLT_S_TO_VME, afsr,
					    afar0, afar1);
			}
#ifdef	MP
		}
#endif	MP
	}

	if (sipr & SIR_MODERROR) {

		/*
		 * If the mmu's "watchdog reset" bit is set,
		 * dive back into the prom.
		 */
		if (mmu_chk_wdreset() != 0)
			prom_stopcpu(0);

		/*
		 * read the asynchronous fault registers for all
		 * the MMU/cache modules of this cpu.  note that
		 * this code assumes there is a maximum of two
		 * such modules, because this is a hardware limit
		 * for galaxy.
		 */
		(void) mmu_getasyncflt((u_int *)aflt_regs);

		is_watchdog = 1;

		if (viking) {
			if (mxcc) {

		                /*
				 * a store buffer error (SB; bit 15 of MFSR)
				 * will cause both a trap 0x2b and a broadcast
				 * l15 (module error) interrupt.  The trap
				 * will be taken first, but afterwards there
				 * will be a pending l15 interrupt waiting for
				 * this module. We may have to do something for
				 * SB error here. But right now, we just assume
				 * that trap handler will take care of the SB
				 * error.  ignore SB error for now.
				 */

				/*
				 * We check the AFSR for this module to see
				 * if it has a valid asynchronous fault. The
				 * Async fault information is kept in MXCC
				 * error register
				 */
				if (((afsr = aflt_regs[2]) != -1) &&
					(afsr & MXCC_ERR_EV)) {
					afar0 = aflt_regs[3];
					parity_err = pac_parity_chk_dis(
							aflt_regs[0], afsr);
					if (curthread->t_nofault &&
						!parity_err) {
						;
					} else {
						SYS_FATAL_FLT(AFLT_MODULE)
					}
					is_watchdog = 0;
				}
			} else {

			/*
			 * If there is a viking only module, the async
			 * fault (l15) will occur in the case of watchdog
			 * reset (which has been taken care of) or SB error.
			 * In the case of viking only system, a l15 mod error
			 * will be broadcated for SB error after SB trap
			 * currently, we panic the system when trap occurs
			 * ignore SB case for now.
			 */
				is_watchdog = 0;
			}
		} else { /* ROSS case */

		/*
		 * Check the first (and possibly only) module for
		 * this CPU.  This module has the lowest MID
		 */

			if ((afsr = aflt_regs[0]) & AFSREG_AFV) {
				afar0 = aflt_regs[1];
				subtype = AFLT_LOMID;
				/*
				 * MODULE asynchronous faults are always
				 * fatal, unless we have nofault set,
				 * because we can't tell whether it was
				 * due to a supervisor access or not, and
				 * because even a user access might mean
				 * that the cache consistency/snooping
				 * could have been compromised.
				 */
				if (!curthread->t_nofault) {
					SYS_FATAL_FLT(AFLT_MODULE)
				}
				is_watchdog = 0;
			}

			/*
			 * If there is only one module for this CPU,
			 * mmu_getasyncflt will store a -1 in aflt_regs[2].
			 * If not -1 then we check the AFSR for this second
			 * module to see if it has a valid asynchronous
			 * fault.
			 */
			if (((afsr = aflt_regs[2]) != -1) &&
				(afsr & AFSREG_AFV)) {
				afar0 = aflt_regs[3];
				subtype = AFLT_HIMID;

				/*
				 * MODULE asynchronous faults are
				 * always fatal.
				 */
				if (!curthread->t_nofault) {
					SYS_FATAL_FLT(AFLT_MODULE)
				}
				is_watchdog = 0;
			}
		}

		/*
		 * If we had a "MODERR" bit set, and did not
		 * see our watchdog bit, and did not see any
		 * async fault valid stuff, then assume someone
		 * else got a watchdog. Bletch.
		 */
		if (is_watchdog)
			prom_stopcpu(0);
	}

#ifdef	MP
	/*
	 * Here is where all CPUs synchronize.
	 * The synchronization master is CPU 0.  CPU 0 waits for
	 * each CPU that responded to reset its entry in
	 * aflt_sync, before it sets aflt_sync_go.
	 */
	if (cpuid == 0) {
		register int ps = procset;
		register int i;
		for (i = 1; i < NCPU; i++)
			if (ps & (1<<i))
				while (aflt_sync[i] == 0)
					;
		for (i = 1; i < NCPU; i++) {
			if (ps & (1<<i))
				aflt_sync[i] = 0;
			flush_writebuffers();
		}
	} else {
		aflt_sync[cpuid] = 1;
		flush_writebuffers();
		while (aflt_sync[cpuid])
			;
	}
#endif	MP

	/*
	 * Handle the nofault case by setting aflt_ignored so
	 * that the probe routine knows that something went
	 * wrong.  It is the responsibility of the probe routine
	 * to reset this variable.
	 */
	if (pokefault == -1) {
		pokefault = 1;
		return;
	}

	/*
	 * If system_fatal is set, then CPU 0 takes care of
	 * panicing.  All other CPUs return to the boot prom
	 * for re-start recovery.
	 */
	if (system_fatal) {
		setup_panic("async fault", "");
		afsr = sys_fatal_flt.aflt_stat;
		afar0 = sys_fatal_flt.aflt_addr0;
		afar1 = sys_fatal_flt.aflt_addr1;
		aerr0 = sys_fatal_flt.aflt_err0;
		aerr1 = sys_fatal_flt.aflt_err1;

		cmn_err(CE_CONT, "fatal system fault: sipr=%x\n", sipr);

		switch (sys_fatal_flt.aflt_type) {
		case AFLT_MODULE:
			cmn_err(CE_CONT, "Async Fault from module: ");
			cmn_err(CE_CONT, "%x afar=%x\n", afsr, afar0);
			log_module_err(afsr, afar0);
			break;
		case AFLT_MEM_IF:
			cmn_err(CE_CONT, "Async Fault from memory: ");
			cmn_err(CE_CONT, "afsr=%x afar=%x %x\n",
				afsr, afar0, afar1);
			log_mem_err(afsr, afar0, afar1);
			break;
		case AFLT_M_TO_S:
			cmn_err(CE_CONT, "Async Fault from M-to-S: ");
			cmn_err(CE_CONT, "afsr=%x afar=%x\n",
				afsr, afar0);
			log_mtos_err(afsr, afar0);
			break;
		case AFLT_S_TO_VME:
			cmn_err(CE_CONT, "Async Fault from S-to-VME: ");
			cmn_err(CE_CONT, "afsr=%x afar=%x\n",
				afsr, afar0);
			log_stovme_err(afsr, afar0);
			break;
		default:
			cmn_err(CE_CONT, "Unknown Fault type %d; ");
			cmn_err(CE_CONT, "afsr=%x afar=%x %x\n",
				sys_fatal_flt.aflt_type, afsr,
				afar0, afar1);
			break;
		}
		cmn_err(CE_PANIC, "Fatal Asynchronous Fault\n");

		/* NOTREACHED */
	}
}

extern int noprintf;

/*
 * This routine is called by autovectoring a soft level 12
 * interrupt, which was sent by handle_aflt to process a
 * non-fatal asynchronous fault.
 */
process_aflt()
{
	u_int tail;
	register proc_t *pp = ttoproc(curthread);
	u_int afsr;
	u_int afar0;
	u_int afar1;
	u_int cpuid = curthread->t_cpu->cpu_id;
	int ce = 0;

	/*
	 * While there are asynchronous faults which have
	 * accumulated, process them.
	 * There shouldn't be a problem with the race condition
	 * where this loop has just encountered the exit
	 * condition where a_head == a_tail, but before process_aflt
	 * returns it is interrupted by a level 15 interrupt
	 * which stores another asynchronous fault to process.
	 * In this (rare) case, we will just take another level 13
	 * interrupt after returning from the current one.
	 */
	while (a_head[cpuid] != a_tail[cpuid]) {
		/*
		 * Point to the next asynchronous fault to process.
		 */
		tail = ++(a_tail[cpuid]) % MAX_AFLTS;
		a_tail[cpuid] = tail;

		afsr = a_flts[cpuid][tail].aflt_stat;
		afar0 = a_flts[cpuid][tail].aflt_addr0;
		afar1 = a_flts[cpuid][tail].aflt_addr1;

		/*
		 * Process according to the type of write buffer
		 * fault.
		 */
		switch (a_flts[cpuid][tail].aflt_type) {

		case	AFLT_MEM_IF:
			/* only correctable are non-fatal */
			if (afsr & EFSR_CE) {
				ce = 1;
				if (report_ce_log || report_ce_console)
					log_ce_error = 1;
			}
			log_mem_err(afsr, afar0, afar1);
			if (afsr & EFSR_UE){
				if (fix_nc_ecc(afsr, afar0, afar1) == -1) {
					cmn_err(CE_CONT, "AFSR = 0x%x, ");
					cmn_err(CE_CONT, "AFAR0 = 0x%x, ");
					cmn_err(CE_CONT, "AFAR1 = 0x%x\n",
						afsr, afar0, afar1);
					cmn_err(CE_PANIC, "Asynchronous fault");
				}
			}
			/*
			 * XXX - A future enhancement may be to
			 * "retire" pages which have memory which
			 * is going bad.  This could be done by
			 * defining a new I/F in vm_page.c which
			 * puts a page on a "retired" list.
			 * Some design issues to ressolve:
			 * 1. How do pages remain retired across
			 * boots?
			 * 2. Can we do anything about pages which
			 * don't have a corresponding page struct?
			 * - probably too much work.
			 * 3. What criteria do we use to decide to
			 * retire a page?  Any page which gets a
			 * correctable ECC error?  Any page which
			 * results in another ECC error when tested?
			 * 4. What limit on number of pages that
			 * can be retired?  System configurable?
			 */
			break;
		case	AFLT_M_TO_S:
			cmn_err(CE_WARN, "M-to-S Asynchronous fault due to ");
			cmn_err(CE_CONT, "user write - non-fatal\n");
			log_mtos_err(afsr, afar0);
			/*
			 * We want to kill off the process that
			 * performed the write that caused this
			 * asynchronous fault.  Since all asynchronous
			 * faults are handled here before we switch
			 * processes, we know which process is
			 * responsible.  The case where the cache
			 * flush code causes write buffers to fill
			 * (and async. fault later occurrs in the
			 * orig. context) is not a problem, because
			 * only the AFLT_MEM_IF case is affected
			 * since only main memory is cached in sun4m
			 */
			psignal(pp, SIGBUS);
			break;
		case	AFLT_S_TO_VME:
			/*
			 * There's not much we can do in this case,
			 * since we can't even tell which CPU issued
			 * the write which caused the asynchronous
			 * fault.
			 */
			cmn_err(CE_WARN, "VME Asynchronous fault due to user ");
			cmn_err(CE_CONT, "write - non-fatal\n");
			log_stovme_err(afsr, afar0);
			break;

		default:
			/*
			 * Since these are supposed to be non-fatal
			 * asynchronous faults, just ignore any
			 * bogus ones.
			 */
			break;
		}
		/*
		 * Nitty-Gritty details can be obtained from the
		 * asynchronous faults registers, and may be useful
		 * by an "expert."
		 */
		if (ce && (!report_ce_console))
			noprintf = 1;
		cmn_err(CE_WARN, "AFSR = 0x%x, AFAR0 = 0x%x, AFAR1 = 0x%x\n",
			afsr, afar0, afar1);
		if (noprintf)
			noprintf = 0;
		ce = 0;
		log_ce_error = 0;
	}
	return (1);
}

/*
 * This routine is called by autovectoring a soft level 12
 * interrupt, which was sent by handle_aflt to process a
 * non-fatal asynchronous fault.
 */

/*
 * async() calls this routine to store info. for a particular
 * non-fatal asynchronous fault in this CPU's queue of
 * asynchronous faults to be handled, and to invoke a level-12
 * interrupt thread to process this fault.
 */
handle_aflt(cpu_id, type, afsr, afar0, afar1)
	u_int cpu_id;	/* CPU responsible for this fault */
	u_int type;	/* type of asynchronous fault */
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register 0 */
	u_int afar1;	/* Asynchronous Fault Address Register 1 */
{
	u_int head;

	/*
	 * Increment the head of the circular queue of fault
	 * structures by 1 (modulo MAX_AFLTS).
	 */
	head = ++(a_head[cpu_id]) % MAX_AFLTS;
	a_head[cpu_id] = head;
	if (head == a_tail[cpu_id])
		cmn_err(CE_PANIC, "Overflow of asynchronous faults.");
		/* NOTREACHED */

	/*
	 * Store the asynchronous fault information supplied.
	 */
	a_flts[cpu_id][head].aflt_type = type;
	a_flts[cpu_id][head].aflt_stat = afsr;
	a_flts[cpu_id][head].aflt_addr0 = afar0;
	a_flts[cpu_id][head].aflt_addr1 = afar1;

	/*
	 * Send a soft directed interrupt at level AFLT_HANDLER_LEVEL
	 * to onesself to process this non-fatal asynchronous
	 * fault.
	 */
	send_dirint(cpu_id, AFLT_HANDLER_LEVEL);
}

log_module_err(afsr, afar0)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register */
{
	if (afsr & MMU_AFSR_BE)
		cmn_err(CE_WARN, "\tM-Bus Bus Error\n");
	if (afsr & MMU_AFSR_TO)
		cmn_err(CE_WARN, "\tM-Bus Timeout Error\n");
	if (afsr & MMU_AFSR_UC)
		cmn_err(CE_WARN, "\tM-Bus Uncorrectable Error\n");
	if (afsr & MMU_AFSR_AFV)
		cmn_err(CE_WARN, "\tPhysical Address = (space %x) %x\n",
		    (afsr&MMU_AFSR_AFA)>>MMU_AFSR_AFA_SHIFT, afar0);
}

char *nameof_siz[] = {
	"byte", "short", "word", "double", "quad", "line", "[siz=6?]",
	"[siz=7?]",
};

char *nameof_ssiz[] = {
	"word", "byte", "short", "[ssiz=3?]", "quad", "line", "[ssiz=6?]",
	"double",
};

log_mtos_err(afsr, afar0)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register */
{
	if (afsr & MTSAFSR_ME)
		cmn_err(CE_WARN, "\tMultiple Errors\n");
	if (afsr & MTSAFSR_S)
		cmn_err(CE_WARN, "\tError during Supv mode cycle\n");
	else
		cmn_err(CE_WARN, "\tError during User mode cycle\n");
	if (afsr & MTSAFSR_LE)
		cmn_err(CE_WARN, "\tLate Error\n");
	if (afsr & MTSAFSR_TO)
		cmn_err(CE_WARN, "\tTimeout Error\n");
	if (afsr & MTSAFSR_BERR)
		cmn_err(CE_WARN, "\tBus Error\n");
	cmn_err(CE_WARN, "\tRequested transaction: %s at (space %x) %x\n",
	    nameof_siz[(afsr & MTSAFSR_SIZ) >> MTSAFSR_SIZ_SHFT],
	    afsr & MTSAFSR_PA, afar0);
	cmn_err(CE_WARN, "\tSpecific cycle: %s xfer at %x:%x\n",
	    nameof_ssiz[(afsr & MTSAFSR_SSIZ) >> MTSAFSR_SSIZ_SHFT],
	    afsr & MTSAFSR_PA,
	    ((afar0 & ~0x1F) | ((afsr & MTSAFSR_SA) >> MTSAFSR_SA_SHFT)));
}

log_stovme_err(afsr, afar0)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register */
{
	if (afsr & VFSR_TO) {
		cmn_err(CE_WARN, "\tVME address %x Timed Out\n", afar0);
	} else
	if (afsr & VFSR_BERR) {
		cmn_err(CE_WARN, "\tVME address %x received a BERR.\n", afar0);
	} else
	if (afsr & VFSR_WB) {
		cmn_err(CE_WARN, "\tIO Cache Write-Back Error at ");
		cmn_err(CE_CONT, "address %x\n", afar0);
	} else
		cmn_err(CE_WARN, "\tStrange S-to-VME error at %x\n", afar0);
}

/*
 * This table used to determine which bit(s) is(are) bad when an ECC
 * error occurrs.  The array is indexed by the 8-bit syndrome which
 * comes from the ECC Memory Fault Status Register.  The entries
 * of this array have the following semantics:
 *
 *	00-63	The number of the bad bit, when only one bit is bad.
 *	64	ECC bit C0 is bad.
 *	65	ECC bit C1 is bad.
 *	66	ECC bit C2 is bad.
 *	67	ECC bit C3 is bad.
 *	68	ECC bit C4 is bad.
 *	69	ECC bit C5 is bad.
 *	70	ECC bit C6 is bad.
 *	71	ECC bit C7 is bad.
 *	72	Two bits are bad.
 *	73	Three bits are bad.
 *	74	Four bits are bad.
 *	75	More than Four bits are bad.
 *	76	NO bits are bad.
 * Based on "Galaxy Memory Subsystem SPECIFICATION" rev 0.6, pg. 28.
 */
char ecc_syndrome_tab[] =
{
76, 64, 65, 72, 66, 72, 72, 73, 67, 72, 72, 73, 72, 73, 73, 74,
68, 72, 72, 32, 72, 57, 75, 72, 72, 37, 49, 72, 40, 72, 72, 44,
69, 72, 72, 33, 72, 61,	 4, 72, 72, 75, 53, 72, 45, 72, 72, 41,
72,  0,	 1, 72, 10, 72, 72, 75, 15, 72, 72, 75, 72, 73, 73, 72,
70, 72, 72, 42, 72, 59, 39, 72, 72, 75, 51, 72, 34, 72, 72, 46,
72, 25, 29, 72, 27, 74, 72, 75, 31, 72, 74, 75, 72, 75, 75, 72,
72, 75, 36, 72,	 7, 72, 72, 54, 75, 72, 72, 62, 72, 48, 56, 72,
73, 72, 72, 75, 72, 75, 22, 72, 72, 18, 75, 72, 73, 72, 72, 75,
71, 72, 72, 47, 72, 63, 75, 72, 72,  6, 55, 72, 35, 72, 72, 43,
72,  5, 75, 72, 75, 72, 72, 50, 38, 72, 72, 58, 72, 52, 60, 72,
72, 17, 21, 72, 19, 74, 72, 75, 23, 72, 74, 75, 72, 75, 75, 72,
73, 72, 72, 75, 72, 75, 30, 72, 72, 26, 75, 72, 73, 72, 72, 75,
72,  8, 13, 72,	 2, 72, 72, 73,	 3, 72, 72, 73, 72, 75, 75, 72,
73, 72, 72, 73, 72, 75, 16, 72, 72, 20, 75, 72, 75, 72, 72, 75,
73, 72, 72, 73, 72, 75, 24, 72, 72, 28, 75, 72, 75, 72, 72, 75,
74, 12,	 9, 72, 14, 72, 72, 75, 11, 72, 72, 75, 72, 75, 75, 74,
};

#define	MAX_CE_ERROR	255
u_int	max_ce_err = MAX_CE_ERROR;

struct  ce_info {
	char    name[8];
	u_int   cnt;
};

#define	MAX_SIMM	256
struct  ce_info mem_ce_simm[MAX_SIMM];

log_ce_mem_err(afsr, afar0, afar1, get_unum)
	u_int afsr;	/* ECC Memory Fault Status Register */
	u_int afar0;	/* ECC Memory Fault Address Register 0 */
	u_int afar1;	/* ECC Memory Fault Address Register 1 */
	char *(*get_unum) ();
{
	int i, size, block, offset;
	u_int aligned_afar1;
	char *unum;

	u_int syn_code; /* Code from ecc_syndrome_tab */

	/*
	 * Use the 8-bit syndrome in the EFSR to index
	 * ecc_syndrome_tab to get code indicating which bit(s)
	 * is(are) bad.
	 */
	syn_code = ecc_syndrome_tab[((afsr & EFSR_SYND) >> EFSR_SYND_SHFT)];

	/*
	 * The EFAR contains the address of an 8-byte group. For 16 and 32
	 * bytes brust, the address is the start of the brust group. So
	 * added the proper offset according to the info given in the
	 * EFSR and the syndrome table.
	 */
	offset = 0;
	/*
	 * Which of the 8 byte group during 16 bytes and 32 bytes
	 * transfer
	 */
	block = (afsr & EFSR_DW) >> 4;

	size = (afar0 & EFAR0_SIZ) >> 8;
	switch (size){
		case 4:
		case 5:   offset = block*8;
			break;
		default:  offset = 0; break;
	}

	/*
	 * For some reason, the EFAR sometimes contains a non-8 byte aligned
	 * address. We should ignore the lowest 3 bits
	 */
	aligned_afar1 = afar1 & 0xFFFFFFF8;

	if (syn_code < 72) {
	/*
	 * Syn_code contains the bit no. of the group that is bad.
	 */
		if (syn_code < 64)
			offset = offset + (7 - syn_code/8);
		else offset = offset + (7 - syn_code%8);

		if ((unum = (*get_unum)(aligned_afar1 + (u_int) offset,
			afar0 & EFAR0_PA)) == (char *)0)
			cmn_err(CE_WARN, "simm decode function failed\n");
	} else {
		for (i = 0; i < 8; i++){
			if ((unum = (*get_unum)(aligned_afar1 + offset +
				(u_int) i, afar0 & EFAR0_PA)) == (char *)0)
				cmn_err(CE_WARN, "simm decode func failed\n");
		}
	}
	for (i = 0; i < MAX_SIMM; i++) {
		if (mem_ce_simm[i].name[0] == NULL) {
			(void) strcpy(mem_ce_simm[i].name, unum);
			mem_ce_simm[i].cnt++;
			break;
		} else if (!strcmp(unum, mem_ce_simm[i].name)) {
			if (++mem_ce_simm[i].cnt > max_ce_err) {
				cmn_err(CE_WARN, "Multiple Softerrors: ");
				cmn_err(CE_CONT, "Seen %x Corrected Softerrors",
					mem_ce_simm[i].cnt);
				cmn_err(CE_CONT, " from SIMM %s\n", unum);
				cmn_err(CE_CONT, "\tConsider replacing ");
				cmn_err(CE_CONT, "the SIMM.\n");
				mem_ce_simm[i].cnt = 0;
				log_ce_error = 1;
			}
			break;
		}
	}
	if (i >= MAX_SIMM)
		cmn_err(CE_WARN, "Softerror: mem_ce_simm[] out of space.\n");
	if (log_ce_error) {
		cmn_err(CE_WARN, "Softerror: ECC Memory Error Corrected.\n");
		if (syn_code < 72)
			cmn_err(CE_CONT, "\tCorrected SIMM at: %s ", unum);
		else
			cmn_err(CE_CONT, "\tPossible Corrected SIMM at: %s ",
				unum);
		cmn_err(CE_CONT, "\toffset is %d", offset);
		if (syn_code < 64)
			cmn_err(CE_CONT, "\tBit %2d was corrected", syn_code);
		else if (syn_code < 72)
			cmn_err(CE_CONT, "\tECC Bit %2d was corrected",
				syn_code - 64);
		else{
		    switch (syn_code) {
			case 72:
				cmn_err(CE_CONT, "\tTwo bits were corrected");
				break;
			case 73:
				cmn_err(CE_CONT, "\tThree bits were corrected");
				break;
			case 74:
				cmn_err(CE_CONT, "\tFour bits were corrected");
				break;
			case 75:
				cmn_err(CE_CONT, "\tMore than Four bits ");
				cmn_err(CE_CONT, "were corrected");
				break;
			default:
				break;
		    }
		}
	}
}

log_ue_mem_err(afar0, afar1, get_unum)
	u_int afar0;    /* ECC Memory Fault Address Register 0 */
	u_int afar1;    /* ECC Memory Fault Address Register 1 */
	char *(*get_unum) ();
{
	char *unum;

	if ((unum = (*get_unum)(afar1, afar0 & EFAR0_PA)) == (char *)0)
		cmn_err(CE_WARN, "simm decode function failed\n");
	else
		cmn_err(CE_WARN, "Uncorrected SIMM at: %s\n", unum);
}

log_mem_err(afsr, afar0, afar1)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register 0 */
	u_int afar1;	/* Asynchronous Fault Address Register 1 */
{
	char *(*get_unum) ();


	/*
	 * don't printf any corrected ecc info on the console
	 * only log to the log file.
	 * report_ce_console is default to 0
	 * print on the console when report_ce_console is set
	 * this variable can be set to true if you want the information
	 * printed on the console as well as in the log file.
	 */
	if ((afsr & EFSR_CE) && log_ce_error) {
		if (report_ce_console)
			noprintf = 0;
		else
			noprintf = 1;
	}
	if ((mc_type == MC_MMC) && (afsr & EFSR_TO)) {
		cmn_err(CE_WARN, "\tTimeout on Write access to ");
		cmn_err(CE_CONT, "expansion memory.\n");
	}
	if ((mc_type == MC_EMC) && (afsr & EFSR_SE)) {
		cmn_err(CE_WARN, "\tMisreferences Slot Error.\n");
	}
	if (afsr & EFSR_UE) {
		/*
		 * uncorrectable ecc on partial write, or on read
		 */
		cmn_err(CE_WARN, "\tUncorrectable ECC Memory Error.\n");
	}


	(void) prom_getprop(prom_nextnode(0), "get-unum", (caddr_t)&get_unum);
	if (get_unum == (char *(*)())0)
		cmn_err(CE_WARN, "no simm decode function available\n");

	else if (afsr & EFSR_CE)
		log_ce_mem_err(afsr, afar0, afar1, get_unum);
	else if (afsr & EFSR_UE)
		log_ue_mem_err(afar0, afar1, get_unum);

	if (!(afsr & EFSR_CE) || (log_ce_error))
		cmn_err(CE_CONT, "\tPhysical Address = (ASI:0x%x)0x%x\n",
			afar0 & EFAR0_PA, afar1);

	if (noprintf)
		noprintf = 0;
}

log_async_err(afsr, afar)
	u_int afsr;
	u_int afar;
{
	/* XXX - change defines */
	if (afsr & MTSAFSR_LE)
		cmn_err(CE_WARN, "\tLate Error\n");
	if (afsr & MTSAFSR_BERR)
		cmn_err(CE_WARN, "\tBus Error\n");
	if (afsr & MTSAFSR_TO)
		cmn_err(CE_WARN, "\tTimeout\n");
	if (afsr & AFSREG_PERR)
		cmn_err(CE_WARN, "\tParity Error=%x\n", afsr & AFSREG_PERR);

	cmn_err(CE_WARN, "\tpa=%x\n", afar);
}

/*
 * Send a directed interrupt of specified level to a cpu.
 */

send_dirint(cpuix, int_level)
int	cpuix;			/* cpu to be interrupted */
int	int_level;		/* interrupt level */
{

	/*
	 * This is here to force the module write buffer to be flushed
	 * when the read access is done to the non-cacheable data
	 * Workwround for Ross hardware bug. Check for ross_hw_workaround2
	 * determines that this workaround is needed for Ross modules only.
	 */

	if (ross_hw_workaround2) {
		v_interrupt_addr[cpuix]->set_pend =
			1 << (int_level + IR_SOFT_SHIFT);
		ross_hd_bug = v_interrupt_addr[cpuix]->pend;
	} else {
		v_interrupt_addr[cpuix]->set_pend =
			1 << (int_level + IR_SOFT_SHIFT);
	}
}

/*
 * Clear a directed interrupt of specified level on a cpu.
 */

clr_dirint(cpuix, int_level)
int	cpuix;			/* cpu to be interrupted */
int	int_level;		/* interrupt level */
{
	v_interrupt_addr[cpuix]->clr_pend = 1 << (int_level + IR_SOFT_SHIFT);
}

int
sun4m_impl_bustype(u_int pfn)
{
	register int bt;

	switch (PTE_BUSTYPE(pfn)) {

	case 0:
		if (mc_type == MC_EMC) {
			if (pfn < 0x20000)
				bt = BT_OBMEM;
			else
				bt = BT_OBIO;
		} else
			bt = BT_OBMEM;
		break;

	case 0xa:
	case 0xb:
	case 0xc:
	case 0xd:
		bt = BT_VME;
		break;

	case 0xe:
		bt = BT_SBUS;
		break;

	case 0x8:
	case 0x9:
	case 0xf:
		bt = BT_OBIO;
		break;

	default:
		bt = BT_UNKNOWN;
		break;
	}
	return (bt);
}
