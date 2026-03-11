/*
 * Copyright (c) 1986-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)machdep.c	1.32	92/07/14 SMI" /* from SunOS 4.1 */  

#include <sys/types.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/vmmac.h>
#include <sys/buserr.h>
#include <sys/enable.h>
#define	VAC
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/pte.h>
#include <sys/scb.h>
#include <sys/psw.h>
#include <sys/trap.h>
#include <sys/clock.h>
#include <sys/intreg.h>
#include "allregs.h"
#include <sys/debug/debug.h>
#include <sys/debug/debugger.h>
#include <sys/asm_linkage.h>
#include <sys/frame.h>
#include <sys/openprom.h>

extern int errno;
#define	DVMA	0xfff00000

int istrap = 0;
int scbsyncdone = 0;

int ctype;
int pagesize;

int vac_size;			/* number of byte of cache */
int vac_linesize;		/* number of bytes in a cache line */
int vac_pglines;		/* number of cache lines in a page */
int vac_nlines;			/* number of cache lines in cache */

int fake_bpt;			/* place for a fake breakpoint at startup */
jmp_buf debugregs;		/* context for debugger */
jmp_buf mainregs;		/* context for debuggee */
jmp_buf_ptr curregs;		/* pointer to saved context for each process */
int cache_on;			/* cache is being used */
struct allregs regsave;		/* temp save area */

int clock_type;
static int clock_peek = 0;
extern char estack[], etext[];

#ifdef PARTIAL_ALIGN
int partial_align;
#endif

/*
 * Definitions for registers in jmp_buf
 */
#define	JB_PC	0
#define	JB_SP	1

static jmp_buf state;			/* used for temporary games */

/*
 * Startup code after relocation.
 */
startup()
{
	register int i;
	register int pg;
	u_char intreg;
	extern Setpgmap();
	extern char start[], end[], etext[];

#ifndef SAS
	init_mon_clock();
#endif
	/*
	 * Fix up old scb.
	 */
	kadbscbsync();
 	spl13();		/* we can take nmi's now */
	
	/*
	 * Now make text (and dvec) read only,
	 * this also sets a stack redzone
	 */
	for (i = (int)start; i < (int)etext; i += NBPG) {
		pg = Getpgmap(i);
		Setpgmap(i, (pg & ~PG_PROT) | PG_KR);
	}

	ctype = getmachinetype();
	switch (ctype) {
	case SUN4_ARCH:			/* proto 1 */
	case CPU_SUN4_260:
	case CPU_SUN4_110:
	case CPU_SUN4_330:
	case CPU_SUN4_470:
			break;
	default:
		printf("kadb: UNKNOWN MACHINE TYPE (= 0x%x) IN ID PROM\n",
		    ctype);
		printf("kadb: DEFAULTING MACHINE TYPE TO SUN4_260\n");
		ctype = CPU_SUN4_260;
		break;
	}
	if (ctype != CPU_SUN4_110)
		cache_on = getenablereg() &  ENA_CACHE;
        if (cache_on || (ctype == CPU_SUN4_110)) {
		if (ctype != CPU_SUN4_110)
			/* vac_pageflush needs vac_pglines */
			vac_pglines = pagesize / vac_linesize;
        } else
                vac_init();                     /* invalidate entire cache */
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
	extern struct scb *gettbr();

	tbr = gettbr();
	otbr_pg = Getpgmap(tbr);
	Setpgmap(tbr, (otbr_pg & ~PG_PROT) | PG_KW);

	tbr->user_trap[ST_KADB_TRAP] = tcode;
	tbr->user_trap[ST_KADB_BREAKPOINT] = tcode;
	Setpgmap(tbr, otbr_pg);
	if (scbstop) {
		/*
		 * Set things up so that we call the debugger.
		 * Use _setjmp()/_longjmp() with some adjustments
		 * to pull this non-local goto off correctly.
		 */
		scbstop = 0;
#ifdef notdef
		(void) _setjmp(state);
		state[JB_PC] = DVEC-8;			/* new pc value */
		state[JB_SP] = *(int *)state[JB_SP];	/* new sp value */
		_longjmp(state, 1);
		/*NOTREACHED*/
#endif
		asm_trap(ST_KADB_TRAP);
	}
}

/*
 * Set and/or clear the desired clock bits in the interrupt
 * register.  We have to be extremely careful that we do it
 * in such a manner that we don't get ourselves lost.
 *
 * Note that we're using the same virtual addresses the kernel
 * uses to map the devices.  The first time we are called we
 * have just started kadb so we have temporary mappings.  Later
 * we'll be called, but only after the kernel has made its own
 * mappings.  We won't be called in between because we're only
 * called when necessary and if the kernel has changed the state
 * of monitor clock interrupts it would have had to create mappings
 * to do so.
 */
set_clk_mode(on, off)
	u_char on, off;
{
	register u_char intreg, dummy;
	register int s;

#ifndef SAS
	/*
	 * make sure that we are only playing w/ 
	 * clock interrupt register bits
	 */
	on &= (IR_ENA_CLK14 | IR_ENA_CLK10);
	off &= (IR_ENA_CLK14 | IR_ENA_CLK10);

	s = splhi();
	/*
	 * Get a copy of current interrupt register,
	 * turning off any undesired bits (aka `off')
	 */
	intreg = *INTREG & ~(off | IR_ENA_INT);
	*INTREG &= ~IR_ENA_INT;

	/*
	 * Next we turns off the CLK10 and CLK14 bits to clear
	 * the flip-flops, then we disable clock interrupts.
	 * Now we can read the clock's interrupt register
	 * to clear any pending signals there.
	 */
	*INTREG &= ~(IR_ENA_CLK14 | IR_ENA_CLK10);
	if (clock_type == INTERSIL7170) {
		CLOCK0->clk_cmd = (CLK_CMD_NORMAL & ~CLK_CMD_INTRENA);
		dummy = CLOCK0->clk_intrreg;		/* clear clock */
	} else {
		dummy = COUNTER->limit10;
		dummy = COUNTER->limit14;
	}
#ifdef lint
	dummy = dummy;
#endif

	/*
	 * Now we set all the desired bits
	 * in the interrupt register, then
	 * we turn the clock back on and
	 * finally we can enable all interrupts.
	 */
	*INTREG |= (intreg | on);			/* enable flip-flops */
	if (clock_type == INTERSIL7170) {
		CLOCK0->clk_cmd = CLK_CMD_NORMAL;	/* enable clock intr */
	}
	*INTREG |= IR_ENA_INT;				/* enable interrupts */
	(void)splx(s);
#endif !SAS
}

/*
 * Sys_trap trap handlers.
 */

/*
 * level15 (memory error) interrupt.
 */
level15(trap, trappc, trapnpc)
	int trap;
	int trappc;
	int trapnpc;
{
	/*
	 * For now, the memory error regs are not mapped into the debugger,
	 * so we just print a message.
	 */
#if 0
	printf("memory error 0x%X, addr 0x%X\n", get_mem_err(), get_mem_addr());        printf("Trap num %d, pc = 0x%x, npc = 0x%x\n", trap, trappc, trapnpc);

#endif
	printf("memory error\n");
}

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

	/*
	 * Assume that nofault won't be non-NULL if we're not in kadb.
	 * ondebug_stack won't be true early on, and it's possible to
	 * get an innocuous data fault looking for kernel symbols then.
	 */
	if (trap == T_DATA_FAULT && nofault) {
		jmp_buf_ptr sav = nofault;

		nofault = NULL;
		_longjmp(sav, 1);
		/*NOTREACHED*/
	}


	if (!clock_peek)
		traceback(getsp());

	/*
	 * If we are on the debugger stack and
	 * abort_jmp is set, do a longjmp to it.
	 */
	if (abort_jmp && ondebug_stack) {
		printf("abort jump\n");
		_longjmp(abort_jmp, 1);
		/*NOTREACHED*/
	}

	if (clock_peek) { /* we were peeking for clock type */
		jmp_buf_ptr sav = nofault;

		nofault = NULL;
		_longjmp(sav, 1);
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

	 printf("fault and call cmd %x %x %x %x\n",
		 trap,getsp(),trappc,trapnpc);
	 cmd();	/* error not resolved, ether debugger */
}
long trap_window[25];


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
	printf("Begin internal kadb traceback... sp = %x\n", sp);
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
	printf("End internal kadb traceback...\n");
}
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
	int pg = 0, i;
	
	pg = Getpgmap((int)addr);
	if ((pg & PG_V) == 0) {
	        if (debugging > 2)
	                printf("poketext: invalid page map %X at %X\n",
	                    pg, addr);
	        goto err;
	}
	if ((pg & PGT_MASK) != PGT_OBMEM) {
	        if (debugging > 2)
	                printf("poketext: incorrect page type %X at %X\n",
	                    pg, addr);
	        goto err;
	}

	if ((ctype != CPU_SUN4_110) && !(pg & PG_NC)) {
	        vac_pageflush((caddr_t)addr);
	        if (btop(addr + sizeof (int) - 1) != btop(addr))
	                vac_pageflush((caddr_t)(addr + sizeof (int) - 1));
	}

	if ((pg & PG_PROT) == PG_KR)
	        Setpgmap(addr, (pg & ~PG_PROT) | PG_KW);
	else if ((pg & PG_PROT) == PG_URKR)
	        Setpgmap(addr, (pg & ~PG_PROT) | PG_UW);
	/* otherwise it is already writeable */
	*addr = val;            /* should be prepared to catch a fault here? */
	/*
	 * Reset to page map to previous entry,
	 * but mark as modified
	 */
	if ((ctype != CPU_SUN4_110) && !(pg & PG_NC)) {
	        vac_pageflush((caddr_t)addr);
	        if (btop(addr + sizeof (int) - 1) != btop(addr))
	                vac_pageflush((caddr_t)(addr + sizeof (int) - 1));
	}
	Setpgmap(addr, pg | PG_M);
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
	extern void _exit();

	if (curregs != 0) {
		printf("bad call to spawn\n");
		_exit(1);
	}
	if (!_setjmp(mainregs)) {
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
		((struct rwindow *)sp)->rw_rtn = (int)_exit - 8;
		((struct rwindow *)sp)->rw_fp = (int)fp;
		/*
		 * Setup new return window with routine return value.
		 */
		fp = sp;
		sp -= WINDOWSIZE;
		((struct rwindow *)sp)->rw_rtn = (int)routine - 8;
		((struct rwindow *)sp)->rw_fp = (int)fp;
		/* copy entire jump buffer to debugregs */
		bcopy((caddr_t)mainregs, (caddr_t)debugregs, sizeof(jmp_buf));
		debugregs[JB_SP] = (int)sp;	/* set sp */
		curregs = debugregs;
		regsave.r_npc = (int)&fake_bpt;
		_longjmp(debugregs, 1);/* jump to new context */
		/*NOTREACHED*/
	}
}

doswitch()
{

	if (!_setjmp(curregs)) {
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

	/*
	 * See if the sp says that we are already on the debugger stack
	 */
	reg = (struct regs *)&regsave;
	addr = getsp();
	if (addr > (int)etext && addr < (int)estack) {
		printf("Already in debugger!\n");
		return;
	}
	if (ctype == CPU_SUN4_260)
		cache_on = getenablereg() &  ENA_CACHE;

	/*
	 * Set up for monitor's input routines to work.  This
	 * requires that we call the monitor's nmi handler on level14
	 * clock interrupts and that interrupts and level14 clock
	 * interrupt are enabled.
	 */
	if ((*INTREG & (IR_ENA_INT | IR_ENA_CLK14)) !=
	    (IR_ENA_INT | IR_ENA_CLK14)) {
		resetclk = 1;
		interreg = *INTREG;
		set_clk_mode(IR_ENA_CLK14, 0);
	}
	s = spl13();

	do {
		doswitch();

		if (dorun == 0)
			printf("cmd: nothing to do\n");
	} while (dorun == 0);

        if (resetclk) {
		set_clk_mode(0, IR_ENA_CLK14);
		*INTREG = interreg;
	}
	/* we don't need to splx since we are returning to the caller */
	/* and will reset his/her state */
}

/* A utility used for stepping by adb_ptrace() */

int
in_prom(uint addr)
{
	return ((addr >= (unsigned)SUNMON_START) &&
		(addr <= (unsigned)SUNMON_END));
}

void
vac_init()
{
	vac_nlines = vac_size / vac_linesize;
	vac_pglines = pagesize / vac_linesize;
	vac_tagsinit();
}

/*
 * Set the pme for address v using the software pte given.
 * Setpgmap() automatically turns on the ``no cache'' bit
 * for all mappings between 'start' and 'start + DEBUGSIZE.'
 */
Setpgmap(caddr_t v, int pte)
{
	extern char start[];

	if (v >= (caddr_t)start && v <= (caddr_t)((u_int)start + DEBUGSIZE))
		pte |= PG_NC;
	setpgmap(v, pte);
}

/*
 * Return an available physical page number
 */
int
getapage()
{
	extern int lastpg;

	return (--lastpg);
}

#ifndef SAS
/*
 * init_mon_clock starts the monitor clock.  We map in the clocks and
 * the interrupt register so we can call set_clk_mode() and then we
 * restore the clock mappings.  This is ok because set_clk_mode() won't
 * get called again until after the kernel has mapped the devices itself
 * (see the comment at set_clk_mode())  We keep the intreg mapping
 * around because cmd() could be checking the interrupt register before
 * the kernel maps it.  It doesn't matter if we use the invalid page map
 * group because the kernel will remap the intreg early in the life of
 * the kernel and before kadb can get control back from the kernel.
 */
init_mon_clock()
{
	unsigned long clock0_pte, counter_pte;

	/*
	 * save the current ptes
	 */
	clock0_pte = Getpgmap((caddr_t)CLOCK0_ADDR);
	counter_pte = Getpgmap((caddr_t)COUNTER_ADDR);

	/*
	 * Map in the Intersil clock, the Mostek clock,
	 * and the interrupt register, respectively.
	 * These are used by set_clk_mode().
	 */
	Setpgmap((caddr_t)CLOCK0_ADDR,
	    PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_CLOCK_ADDR));
	Setpgmap((caddr_t)COUNTER_ADDR,
	    PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_COUNTER_ADDR));
	Setpgmap((caddr_t)INTREG_ADDR,
	    PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_INTREG_ADDR));

	/*
	 * figure out what type of clock we have
	 */
	clock_peek = 1;
	if (Peekc((char *)&CLOCK0->clk_hsec) != -1)
		clock_type = INTERSIL7170;
	else
		clock_type = MOSTEK48T02;
	clock_peek = 0;

	/*
	 * Enable level-14 clock interrupts so the monitor
	 * can poll for console i/o.
	 */
	set_clk_mode(IR_ENA_CLK14, 0);

	/*
	 * replace the old mappings
	 */
	Setpgmap((caddr_t)CLOCK0_ADDR, clock0_pte);
	Setpgmap((caddr_t)COUNTER_ADDR, counter_pte);
}
#endif
