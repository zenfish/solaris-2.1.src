/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)machdep.c	1.10	92/07/22 SMI" /* From SunOS 4.1.1 */

#include <sys/param.h>
#include <sys/errno.h>
#include <sys/vmmac.h>
#include <sys/openprom.h>	/* probably not needed */
#include <sys/buserr.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/pte.h>
#include <sys/enable.h>
#include <sys/scb.h>
#include <sys/psw.h>
#include <sys/trap.h>
#include <sys/clock.h>
#include <sys/intreg.h>
#include <sys/t_lock.h>
#include <sys/eeprom.h>
#include <sys/asm_linkage.h>
#include <sys/reg.h>
#include <sys/frame.h>
#include "allregs.h"
#include <sys/debug/debug.h>
#include <sys/debug/debugger.h>
#include <sys/bootconf.h>
#include <sys/promif.h>
#include <sys/openprom.h>

extern int errno;

int istrap = 0;
int scbsyncdone = 0;

extern int viking, mxcc;
extern int tsunami;

/*
 * The next group of variables and routines handle the
 * Open Boot Prom devinfo or property information.
 *
 * These machine-dependent quantities are set from the prom properties.
 * For the time being, set these to "large, safe" values.
 * XXX - does this all want to be packaged in a header file?
 * XXX	Yes.
 */
extern short cputype;
extern int vac;
extern int vac_size;
extern int vac_linesize;
extern int segmask;

/*
 * Properties tchotchkes
 */
#define	NEXT			prom_nextnode
#define	CHILD			prom_childnode
#define	GETPROP			prom_getprop
#define	GETPROPLEN		prom_getproplen

extern int getprop();
extern int debug_props;		/* Turn on to enable debugging message */

/*
 * For now hardcoding this stuff in.  Will setup to be taken from the
 * PROM in the future.  Values for Galaxy.
 */
#define	P_COUNTER_ADDR	0xFF1300000	/* Address of first proc register */
#define	P_INTREG_ADDR	0xFF1400000	/* for counters and interrupts */
#define	PROC_PAGES	(MMU_PAGESIZE * 4)	/* Size to map for proc regs */
#define	SYS_OFFSET	0x10000		/* Offset to system registers */

extern u_int cur_cpuid;		/* current cpuid */

#ifdef MP

#define	NCPUS	4
u_int cpu_nodeid[NCPUS];	/* array of nodeids */
#endif MP

lock_t	kadblock = 0;		/* lock used by kadb */

/*
 * Open proms give us romp as a variable
 */
extern union sunromvec *romp;

int fake_bpt;			/* place for a fake breakpoint at startup */
jmp_buf debugregs;		/* context for debugger */
jmp_buf mainregs;		/* context for debuggee */
jmp_buf_ptr curregs;		/* pointer to saved context for each process */
struct allregs regsave; 	/* temp save area--align to double */
struct scb *mon_tbr, *our_tbr;	/* storage for %tbr's */

#ifdef	VAC
int use_vac = 1;		/* variable to patch to use the cache */
#else
#define	use_vac 0
#endif	/* VAC */

int cache_ison = 0;		/* cache is being used */
u_int module_type = -1;		/* type of module being used */

extern char start[], estack[], etext[], edata[], end[];
extern int exit();
extern struct scb *gettbr();

#ifdef PARTIAL_ALIGN
int partial_align;
#endif
/*
 * Definitions for registers in jmp_buf
 */
#define	JB_PC	0
#define	JB_SP	1

#define	CALL(func)	(*(int (*)())((int)(func) - (int)start + (int)real))
#define	RELOC(adr)	((adr) - (char *)start + real)
extern getpgmap(), setpgmap();
void Setpgmap();

/*
 * get_l2_ptr
 *  return the physical address in the current context of the pte
 *  that would map virtual address 'vaddr' for 'size' bytes.
 *  We are only setup to use level-2 (256KB) mappings.
 *
 * XXX - If a level-0 or level-1 mapping already exists then we don't
 * need to do anything.
 */

#define	UPTPE_NULL (union ptpe *)NULL

static union ptpe *
get_l2_ptr(caddr_t vaddr)
{
	union ptpe ct, rp, l1;

	ct.ptpe_int = mmu_getctp();
	rp.ptpe_int = ldphys(ct.ptp.PageTablePointer << MMU_STD_PTPSHIFT);

	switch (rp.ptp.EntryType) {

	case MMU_ET_PTE: /* pte in context table */
		return (UPTPE_NULL);

	case MMU_ET_PTP: /* ptp in context table */
		l1.ptpe_int =
			ldphys((rp.ptp.PageTablePointer << MMU_STD_PTPSHIFT) |
			    MMU_L1_INDEX(((u_int)vaddr)) << 2);

		switch (l1.ptp.EntryType) {

		case MMU_ET_PTE: /* pte in level-1 table */
			return (UPTPE_NULL);

		case MMU_ET_PTP: /* ptp in level-1 table */
			return ((union ptpe *)((l1.ptp.PageTablePointer <<
				MMU_STD_PTPSHIFT) |
				MMU_L2_INDEX(((u_int)vaddr)) << 2));
		}
	}

	/*
	 * How did we get here?
	 */
	prom_panic("get_l2_ptr");
	return (UPTPE_NULL);
}

/*
 * Startup code after relocation.
 */
startup()
{
	register int i;
	register int pg;
	u_char intreg;
	register int vaddr, pmeg;
	unsigned nodeid;
	unsigned who;

	mon_tbr = gettbr();

#ifdef MP
	for (i = 0; i < NCPUS; i++)
		cpu_nodeid[i] = -1;

	nodeid = prom_nextnode(0); /* root node */
	for (nodeid = prom_childnode(nodeid); (nodeid != 0) && (nodeid != -1);
	    nodeid = prom_nextnode(nodeid)) {
		if ((prom_getproplen(nodeid, "mid") == sizeof (who)) &&
		    (prom_getprop(nodeid, "mid", (caddr_t)&who) != -1)) {

#if DEBUG
			/* Should be 8 and a */
			printf("mid: %X\n", who);
#endif

			/*
			 * A level 1 mbus module imples that this
			 * is a uni-processor machine and it sends
			 * out "f" as its module id.
			 */
			if (who == 15)
				who = 0; /* level-1 mbus module */
			else
				who &= 3;

			cpu_nodeid[who] = nodeid;
#if DEBUG
			printf("nodeid for CPU: %d -> %X\n", who, nodeid);
#endif
		}
	}

#endif	/* MP */

	/*
	 * Fix up old scb.
	 */
	kadbscbsync();
	spl13();		/* we can take nmi's now */

	mmu_flushall();

	if (viking) {
		if (mxcc)
			printf("Viking/MXCC\n");
		else
			printf("Viking\n");
	} else if (tsunami)
		printf("Tsunami\n");
	else
		printf("Ross\n");

#ifdef	VAC
	if (vac) {
		if (use_vac) {
			vac_init();
			cache_on();
			cache_ison = 1;
			printf("VAC ENABLED\n");
		} else {
			vac = 0;
			printf("VAC DISABLED\n");
		}
	}
#endif	/* VAC */
}

scbsync()
{
	kadbscbsync();
	scbsyncdone = 1;
}

kadbscbsync()
{
	register struct scb *tbr;
	register int otbr_pg;
	extern trapvec tcode;

	tbr = gettbr();
	otbr_pg = getpgmap(tbr);
	Setpgmap(tbr, (otbr_pg & ~PG_PROT) | PG_KW);

	tbr->user_trap[ST_KADB_TRAP] = tcode;
	tbr->user_trap[ST_KADB_BREAKPOINT] = tcode;
	Setpgmap(tbr, otbr_pg);
	if (scbstop) {
		/*
		 * We're running interactively. Trap into the debugger
		 * so the user can look around before continuing.
		 * We use trap ST_KADB_TRAP: "enter debugger"
		 */
		scbstop = 0;
		asm_trap(ST_KADB_TRAP);
	}
}

/*
 * Sys_trap trap handlers.
 */

/*
 * level15 (memory error) interrupt.
 */
level15()
{
	/*
	 * For now, the memory error regs are not mapped into the debugger,
	 * so we just print a message.
	 */
	printf("memory error\n");
}

int *saved_addr;	/* contains saved virtual address */

/*
 * Miscellanous fault error handler
 */
fault(trap, trappc, trapnpc)
	register int trap;
	register int trappc;
	register int trapnpc;
{
	register int ondebug_stack;
	register u_int *pc;
	register u_int realpc;

	ondebug_stack = (getsp() > (int)etext && getsp() < (int)estack);
	if (trap == T_DATA_FAULT && nofault && ondebug_stack) {
		jmp_buf_ptr sav = nofault;

		nofault = NULL;
		_longjmp(sav, 1);
		/*NOTREACHED*/
	}

	traceback(getsp());
	/*
	 * If we are on the debugger stack and
	 * abort_jmp is set, do a longjmp to it.
	 */
	if (abort_jmp && ondebug_stack) {
		printf("abort jump: trap %x sp %x pc %x npc %x addr %x\n",
			trap, getsp(), trappc, trapnpc, saved_addr);
		printf("etext %x estack %x edata %x nofault %x\n",
			etext, estack, edata, nofault);
		_longjmp(abort_jmp, 1);
		/*NOTREACHED*/
	}

	/*
	 * Ok, the user faulted while not in the
	 * debugger. Enter the main cmd loop
	 * so that the user can look around...
	 */
	/*
	 * There is a problem here since we really need to tell cmd()
	 * the current registers.  We would like to call cmd() in locore
	 * but the interface is not really set up to handle this (yet?)
	 */

	printf("fault and calling cmd: trap %x sp %x pc %x npc %x\n",
	    trap, getsp(), trappc, trapnpc);
	cmd();	/* error not resolved, enter debugger */
}
long trap_window[25];

static jmp_buf_ptr saved_jb;
static jmp_buf jb;
extern int debugging;


/*
 * Peekc is so named to avoid a naming conflict
 * with adb which has a variable named peekc
 */
int
Peekc(addr)
	char *addr;
{
	u_char val;

	saved_jb = nofault;
	nofault = jb;
	errno = 0;
	if (!_setjmp(jb)) {
		val = *addr;
		/* if we get here, it worked */
		nofault = saved_jb;
		return ((int)val);
	}
	/* a fault occured */
	nofault = saved_jb;
	errno = EFAULT;
	return (-1);
}

short
peek(addr)
	short *addr;
{
	short val;

	saved_jb = nofault;
	nofault = jb;
	errno = 0;
	if (!_setjmp(jb)) {
		val = *addr;
		/* if we get here, it worked */
		nofault = saved_jb;
		return (val);
	}
	/* a fault occured */
	nofault = saved_jb;
	errno = EFAULT;
	return (-1);
}
long
peekl(addr)
	long *addr;
{
	long val;

	saved_jb = nofault;
	nofault = jb;
	errno = 0;
	if (!_setjmp(jb)) {
		val = *addr;
		/* if we get here, it worked */
		nofault = saved_jb;
		return (val);
	}
	/* a fault occured */
	nofault = saved_jb;
	errno = EFAULT;
	return (-1);
}

int
pokec(addr, val)
	char *addr;
	char val;
{

	saved_jb = nofault;
	nofault = jb;
	errno = 0;
	if (!_setjmp(jb)) {
		*addr = val;
		/* if we get here, it worked */
		nofault = saved_jb;
		return (0);
	}
	/* a fault occured */
	nofault = saved_jb;
	errno = EFAULT;
	return (-1);
}

int
pokel(addr, val)
	long *addr;
	long val;
{

	saved_jb = nofault;
	nofault = jb;
	errno = 0;
	if (!_setjmp(jb)) {
		*addr = val;
		/* if we get here, it worked */
		nofault = saved_jb;
		return (0);
	}
	/* a fault occured */
	nofault = saved_jb;
	errno = EFAULT;
	return (-1);
}

poketext(addr, val)
	int *addr;
	int val;
{
	int pg = 0;
	int sp;

	sp = getsp();
	saved_addr = addr;

	pg = getpgmap((int)addr);
	if (PTE_ETYPE(pg) != MMU_ET_PTE) {
		if (debugging > 2)
			printf("poketext: invalid page map %X at %X\n",
			    pg, addr);
		goto err;
	}
#ifndef sun4m
	/* XXX - is this necessary? (I guess so to help catch faults) */
	if ((pg & PGT_MASK) != PGT_OBMEM) {
		if (debugging > 2)
			printf("poketext: incorrect page type %X at %X\n",
			    pg, addr);
		goto err;
	}
#endif

	vac_pageflush(addr);
	if (btop(addr + sizeof (int) - 1) != btop(addr))
		vac_pageflush(addr + sizeof (int) - 1);

	if ((pg & PG_PROT) == PG_KR)
		Setpgmap(addr, (pg & ~PG_PROT) | PG_KW);
	else if ((pg & PG_PROT) == PG_URKR)
		Setpgmap(addr, (pg & ~PG_PROT) | PG_UW);
	/* otherwise it is already writeable */

#ifdef DEBUG
	/* XXX - Debugging info */
	if (addr == 0) {
		printf("poketext: addr: %X val: %X sp: %X\n", addr, val, sp);
		printf("poketext: saved_addr: %X\n", saved_addr);
		_exit();
	}
#endif

	*addr = val;		/* should be prepared to catch a fault here? */
	iflush(addr);		/* flush i-cache */

	/*
	 * Reset to page map to previous entry,
	 * but mark as modified
	 */
	vac_pageflush(addr);
	if (btop(addr + sizeof (int) - 1) != btop(addr))
		vac_pageflush(addr + sizeof (int) - 1);

	/* XXX - why not referenced also? */
	Setpgmap(addr, pg | PTE_MOD(1));
	mmu_flushall();
	errno = 0;
	return (0);

err:
	errno = EFAULT;
	return (-1);
}

scopy(from, to, count)
	register char *from;
	register char *to;
	register int count;
{
	register int val;

	for (; count > 0; count--) {
		if ((val = Peekc(from++)) == -1)
			goto err;
		if (pokec(to++, val) == -1)
			goto err;
	}
	return (0);
err:
	errno = EFAULT;
	return (-1);
}

/*
 * Setup a new context to run at routine using stack whose
 * top (end) is at sp.  Assumes that the current context
 * is to be initialized for mainregs and new context is
 * to be set up in debugregs.
 */
spawn(sp, routine)
	char *sp;
	func_t routine;
{
	char *fp;
	int res;

	if (curregs != 0) {
		printf("bad call to spawn\n");
		exit(1);
	}
	if ((res = _setjmp(mainregs)) == 0) {
		/*
		 * Setup top (null) window.
		 */
		sp -= WINDOWSIZE;
		((struct rwindow *)sp)->rw_rtn = 0;
		((struct rwindow *)sp)->rw_fp = 0;
		/*
		 * Setup window for routine with return to exit.
		 */
		fp = sp;
		sp -= WINDOWSIZE;
		((struct rwindow *)sp)->rw_rtn = (int)exit - 8;
		((struct rwindow *)sp)->rw_fp = (int)fp;
		/*
		 * Setup new return window with routine return value.
		 */
		fp = sp;
		sp -= WINDOWSIZE;
		((struct rwindow *)sp)->rw_rtn = (int)routine - 8;
		((struct rwindow *)sp)->rw_fp = (int)fp;
		/* copy entire jump buffer to debugregs */
		bcopy((caddr_t)mainregs, (caddr_t)debugregs, sizeof (jmp_buf));
		debugregs[JB_SP] = (int)sp;	/* set sp */
		curregs = debugregs;
		regsave.r_npc = (int)&fake_bpt;
		_longjmp(debugregs, 1);		/* jump to new context */
		/*NOTREACHED*/
	}
}

doswitch()
{
	int res;

	if ((res = _setjmp(curregs)) == 0) {
		/*
		 * Switch curregs to other descriptor
		 */
		if (curregs == mainregs) {
			curregs = debugregs;
		} else /* curregs == debugregs */ {
			curregs = mainregs;
		}
		_longjmp(curregs, 1);
		/*NOTREACHED*/
	}
	/*
	 * else continue on in new context
	 */
}

/*
 * Main interpreter command loop.
 */
cmd()
{
	int resetclk = 0;
	u_char intreg;
	int addr, t;
	int i;
	u_char interreg;
	int s;

	dorun = 0;
	i = 0;

	/*
	 * See if the sp says that we are already on the debugger stack
	 */
	reg = (struct regs *)&regsave;
	addr = getsp();
	if (addr > (int)etext && addr < (int)estack) {
		printf("Already in debugger!\n");
		return;
	}

	do {
		doswitch();
		if (dorun == 0)
			printf("cmd: nothing to do\n");
	} while (dorun == 0);
	/* we don't need to splx since we are returning to the caller */
	/* and will reset his/her state */
}

/*
 * Call into the monitor (hopefully)
 */
montrap()
{
	our_tbr = gettbr();
#ifdef debug
	printf("montrap: our_tbr = 0x%x, mon_tbr = 0x%x\n", our_tbr, mon_tbr);
#endif
	settbr(mon_tbr);
	(void) prom_enter_mon();
	settbr(our_tbr);
}

/*
 * Set the pte (level-3) for address v using the software pte given.
 * Setpgmap() automatically turns off the `cacheable' bit
 * for all mappings between DEBUGSTART and DEBUGEND.
 */
void
Setpgmap(v, pte)
	caddr_t v;
	u_int pte;
{
	setpgmap(v, pte);
}

traceback(sp)
	caddr_t sp;
{
	register u_int tospage;
	register struct frame *fp;
	static int done = 0;

#ifdef PARTIAL_ALIGN
	if (partial_align? ((int)sp & 0x3): ((int)sp & 0x7)) {
#else
	if ((int)sp & (STACK_ALIGN-1)) {
#endif PARTIAL_ALIGN
		printf("traceback: misaligned sp = %x\n", sp);
		return;
	}
	flush_windows();
	tospage = (u_int)btoc(sp);
	fp = (struct frame *)sp;
	printf("Begin traceback... sp = %x\n", sp);
	while (btoc((u_int)fp) == tospage) {
		if (fp == fp->fr_savfp) {
			printf("FP loop at %x", fp);
			break;
		}
		printf("Called from %x, fp=%x, args=%x %x %x %x %x %x\n",
		    fp->fr_savpc, fp->fr_savfp,
		    fp->fr_arg[0], fp->fr_arg[1], fp->fr_arg[2],
		    fp->fr_arg[3], fp->fr_arg[4], fp->fr_arg[5]);
#ifdef notdef
		printf("\tl0-l7: %x, %x, %x, %x, %x, %x, %x, %x\n",
		    fp->fr_local[0], fp->fr_local[1],
		    fp->fr_local[2], fp->fr_local[3],
		    fp->fr_local[4], fp->fr_local[5],
		    fp->fr_local[6], fp->fr_local[7]);
#endif
		fp = fp->fr_savfp;
		if (fp == 0)
			break;
	}
	printf("End traceback...\n");
}

our_die_routine(retaddr)
	register caddr_t retaddr;
{
#ifdef NOTYET
	(*romp->op2_chain)(0, 0, retaddr+8);
	/* NOTREACHED */
#endif
}

/*
 * setpgmap:
 *  set the pte that maps virtual address `v' to `pte'.
 *  for success `v' must be mapped by a level-3 pte
 *  XXX - fix this so that we can look at monitors pages.
 */
setpgmap(v, pte)
caddr_t v;
u_int pte;
{
	union ptpe *l2ptr;
	union ptpe l2ptpe;
	union ptes *l3ptr;
	union ptes l3ptes;

	l2ptr = get_l2_ptr(v);
	l2ptpe.ptpe_int = ldphys(l2ptr);
	l3ptr = ((union ptes *)(l2ptpe.ptp.PageTablePointer <<
		MMU_STD_PTPSHIFT)) + MMU_L3_INDEX((u_int)v);
	l3ptes.pte_int = ldphys((u_int *)l3ptr);


	stphys((u_int *)l3ptr, pte);

	/* Flush the TLB after fiddling with PTE */
	mmu_flushpage(v);

	return (0);
}

/*
 * getpgmap:
 *  return the pte that maps virtual address `v'.
 *  for success `v' must be mapped by a level-3 pte
 */
getpgmap(v)
caddr_t v;
{
	union ptpe *l2ptr;
	union ptpe l2ptpe;
	union ptes *l3ptr;
	union ptes l3ptes;

	l2ptr = get_l2_ptr(v);
	l2ptpe.ptpe_int = ldphys(l2ptr);
	l3ptr = ((union ptes *)(l2ptpe.ptp.PageTablePointer <<
		    MMU_STD_PTPSHIFT)) + MMU_L3_INDEX((u_int)v);
	l3ptes.pte_int = ldphys((u_int *)l3ptr);

	return (l3ptes.pte_int);
}

/*
 * XXX	This is badly broken- see bugid 1075606
 *
 *	The point is that V2/V3 PROMs are not constrained
 *	to this range of virtual addresses.
 */

/* A utility used for stepping by adb_ptrace() */

int
in_prom(u_int addr)
{
	return ((addr >= (unsigned)SUNMON_START) &&
		(addr <= (unsigned)SUNMON_END));
}

#ifdef MP

void
idle_other_cpus()
{
	int i;

	if (cur_cpuid >= NCPUS)
		printf("cur_cpuid: %d is bogus\n", cur_cpuid);

#if 0
	for (i = 0; i < NCPUS; i++) {
		if (i != cur_cpuid && cpu_nodeid[i] != -1)
			prom_idlecpu(cpu_nodeid[i]);
	}
#endif
}

void
resume_other_cpus()
{
	int i;

	if (cur_cpuid >= NCPUS)
		printf("cur_cpuid: %d is bogus\n", cur_cpuid);

#if 0
	for (i = 0; i < NCPUS; i++) {
		if (i != cur_cpuid && cpu_nodeid[i] != -1)
			prom_resumecpu(cpu_nodeid[i]);
	}
#endif
}
#endif MP
