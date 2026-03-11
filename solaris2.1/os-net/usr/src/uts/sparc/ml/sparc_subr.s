/*
 * Copyright (c) 1990-1922, by Sun Microsystems, Inc.
 */

#ident	"@(#)sparc_subr.s	1.28	92/08/06 SMI"

/*
 * General assembly language routines.
 * It is the intent of this file to contain routines that are
 * independent of the specific kernel architecture, and those that are
 * common across kernel architectures.
 * As architectures diverge, and implementations of specific
 * architecture-dependent routines change, the routines should be moved
 * from this file into the respective ../`arch -k`/subr.s file.
 * For example, this file used to contain getidprom(), but the sun4c & sun4e
 * getidprom() diverged from the sun4 getidprom() so getidprom() was
 * moved.
 */

#if defined(lint)
#include <sys/types.h>
#include <sys/reg.h>
#define	SUNDDI_IMPL		/* prevent spltty -> i_ddi_spltty etc. */
#include <sys/sunddi.h>
#endif	/* lint */

#include <sys/asm_linkage.h>
#include <sys/machparam.h>	/* To get SYSBASE and PAGESIZE */
#include <sys/psw.h>
#include <sys/mmu.h>
#include <sys/machthread.h>
#include <sys/clock.h>

#if defined(sun4) || defined(sun4c) || defined(sun4m) || defined(sun4e)
#include <sys/enable.h>
#endif /* sun4 | sun4c | sun4m | sun4e */

#if !defined(lint)
#include "assym.s"

	.seg	".text"
	.align	4

/*
 * Macro to raise processor priority level.
 * Avoid dropping processor priority if already at high level.
 * Also avoid going below CPU->cpu_base_spl, which could've just been set by
 * a higher-level interrupt thread that just blocked.
 */
#if 1	/* XXX - use simple routine until macro debugged */
#define	RAISE(level) \
	b	splr; \
	mov	((level) << PSR_PIL_BIT), %o0
#else	/* XXX */
#define	RAISE(level) \
	mov	%psr, %o0; \
	or	%o0, PSR_PIL, %g1; \
	mov	%g1, %psr;	/* prevent changes to CPU or CPU_BASE_SPL */ \
	and	%o0, PSR_PIL, %g1; /* previous PIL (may already be too low) */ \
	cmp	%g1, ((level) << PSR_PIL_BIT); \
	andn	%o0, PSR_PIL, %o2; /* clean PSR */ \
	bl,a	1f; \
	mov	((level) << PSR_PIL_BIT), %g1; /* delay - set new pri */ \
1:\
	ld	[THREAD_REG + T_CPU], %o1; \
	ld	[%o1 + CPU_BASE_SPL], %o1; \
	cmp	%o1, %g1;	/* check against base */ \
	bg,a	1f;		/* branch if base pri is better */ \
	or	%o2, %o1, %o1;	/* delay - set base priority */ \
	or	%o2, %g1, %o1;	/* set desired priority */ \
1:\
	mov	%o1, %psr;	/* delay - set base priority */ \
	nop; \
	retl; \
	nop;
#endif /* XXX */
/*
 * Macro to set the priority to a specified level.
 * Avoid dropping the priority below CPU->cpu_base_spl.
 */
#if 1	/* XXX - use routine until macro debugged */
#define SETPRI(level) \
	b	splx; \
	mov	((level) << PSR_PIL_BIT), %o0
#else	/* XXX */
#define SETPRI(level) \
	mov	%psr, %o0; \
	or	%o0, PSR_PIL, %g1; \
	mov	%g1, %psr;	/* protect T_CPU and CPU_BASE_SPL */ \
	andn	%o0, PSR_PIL, %g1; \
	ld	[THREAD_REG + T_CPU], %o1; \
	ld	[%o1 + CPU_BASE_SPL], %o1; \
	cmp	%o1, ((level) << PSR_PIL_BIT); \
	bl,a	1f; \
	or	%g1, ((level) << PSR_PIL_BIT), %g1; \
	or	%g1, %o1, %g1; \
1:\
	mov	%g1, %psr; \
	nop; \
	retl; \
	nop;
#endif	/* XXX */

#endif	/* lint */

	/*
	 * Berkley 4.3 introduced symbolically named interrupt levels
	 * as a way deal with priority in a machine independent fashion.
	 * Numbered priorities are machine specific, and should be
	 * discouraged where possible.
	 *
	 * Note, for the machine specific priorities there are
	 * examples listed for devices that use a particular priority.
	 * It should not be construed that all devices of that
	 * type should be at that priority.  It is currently were
	 * the current devices fit into the priority scheme based
	 * upon time criticalness.
	 *
	 * The underlying assumption of these assignments is that
	 * SPARC IPL 10 is the highest level from which a device
	 * routine can call wakeup.  Devices that interrupt from higher
	 * levels are restricted in what they can do.  If they need
	 * kernels services they should schedule a routine at a lower
	 * level (via software interrupt) to do the required
	 * processing.
	 *
	 * Examples of this higher usage:
	 *	Level	Usage
	 *	15	Asynchronous memory exceptions (Non-maskable)
	 *	14	Profiling clock (and PROM uart polling clock)
	 *	13	Audio device (on sun4c)
	 *	12	Serial ports
	 *	11	Floppy controller (on sun4c)
	 *
	 * The serial ports request lower level processing on level 6.
	 * Audio and floppy request lower level processing on level 4.
	 *
	 * Also, almost all splN routines (where N is a number or a
	 * mnemonic) will do a RAISE(), on the assumption that they are
	 * never used to lower our priority.
	 * The exceptions are:
	 *	spl8()		Because you can't be above 15 to begin with!
	 *	splzs()		Because this is used at boot time to lower our
	 *			priority, to allow the PROM to poll the uart.
	 *	spl0()		Used to lower priority to 0.
	 *	splsoftclock()	Used by hardclock to lower priority.
	 */

#if defined(lint)

int spl8(void)		{ return (0); }
int splaudio(void)	{ return (0); }
int spl7(void)		{ return (0); }
int splzs(void)		{ return (0); }
int splhigh(void)	{ return (0); }
int splhi(void)		{ return (0); }
int splclock(void)	{ return (0); }
int spltty(void)	{ return (0); }
int splbio(void)	{ return (0); }
int spl6(void)		{ return (0); }
int spl5(void)		{ return (0); }
int spl4(void)		{ return (0); }
int splimp(void)	{ return (0); }
int spl3(void)		{ return (0); }
int spl2(void)		{ return (0); }
int spl1(void)		{ return (0); }
int splnet(void)	{ return (0); }
int splsoftclock(void)	{ return (0); }
int spl0(void)		{ return (0); }

#else	/* lint */

	/* locks out all interrupts, including memory errors */
	ENTRY(spl8)
	SETPRI(15)
	SET_SIZE(spl8)

	/* just below the level that profiling runs */
	ALTENTRY(splaudio)	/* Just sun4c for now */
	ENTRY(spl7)
	RAISE(13)
	SET_SIZE(spl7)
	SET_SIZE(splaudio)

	/* sun specific - highest priority onboard serial i/o zs ports */
	ALTENTRY(splzs)	
	SETPRI(12)	/* Can't be a RAISE, as it's used to lower us */
	SET_SIZE(splzs)

	/*
	 * should lock out clocks and all interrupts,
	 * as you can see, there are exceptions
	 */
	ALTENTRY(splhigh)
	ALTENTRY(splhi)

	/* the standard clock interrupt priority */
	ALTENTRY(splclock)

	/* highest priority for any tty handling */
	ALTENTRY(spltty)

	/* highest priority required for protection of buffered io system */
	ALTENTRY(splbio)

	/* machine specific */ 
	ENTRY2(spl6,spl5)
	RAISE(10)
	SET_SIZE(splhigh)
	SET_SIZE(splhi)
	SET_SIZE(splclock)
	SET_SIZE(spltty)
	SET_SIZE(splbio)
	SET_SIZE(spl5)
	SET_SIZE(spl6)

	/*
	 * machine specific 
	 * for sun, some frame buffers must be at this priority
	 */
	ENTRY(spl4)
	RAISE(8)
	SET_SIZE(spl4)

	/* highest level that any network device will use */
	ALTENTRY(splimp)	

	/*
	 * machine specific 
	 * for sun, devices with limited buffering: tapes, ethernet
	 */
	ENTRY(spl3)
	RAISE(6)
	SET_SIZE(splimp)
	SET_SIZE(spl3)

	/*
	 * machine specific - not as time critical as above
	 * for sun, disks
	 */
	ENTRY(spl2)
	RAISE(4)
	SET_SIZE(spl2)

	ENTRY(spl1)
	RAISE(2)
	SET_SIZE(spl1)

	/* highest level that any protocol handler will run */
	ENTRY(splnet)
	RAISE(1)
	SET_SIZE(splnet)

	/* softcall priority */
	/* used by hardclock to LOWER priority */
	ENTRY(splsoftclock)
	SETPRI(1)
	SET_SIZE(splsoftclock)

	/* allow all interrupts */
	ENTRY(spl0)
	SETPRI(0)
	SET_SIZE(spl0)

#endif	/* lint */

/*
 * splx - set PIL back to that indicated by the old %PSR passed as an argument,
 * or to the CPU's base priority, whichever is higher.
 * sys_rtt (in locore.s) relies on this not to use %g1 or %g2.
 */

#if defined(lint)

/* ARGSUSED */
int
splx(int level)
{ return (0); }

#else	/* lint */

	ENTRY(splx)
	and	%o0, PSR_PIL, %o2	! mask off argument
	mov	%psr, %o0		! get old PSR and return value
	or	%o0, PSR_PIL, %o3	! spl high to protect CPU_BASE_SPL
	mov	%o3, %psr
	nop; nop;			! psr delay
	andn	%o0, PSR_PIL, %o3	! psr delay - clear PIL from old PSR
	ld	[THREAD_REG + T_CPU], %o1	! get base priority level
	ld	[%o1 + CPU_BASE_SPL], %o1
	cmp	%o1, %o2
	bl,a	1f
	or	%o3, %o2, %o3		! base priority is less, use new pri
	or	%o3, %o1, %o3		! setup to use base priority
1:
	mov	%o3, %psr
	nop;nop;nop
	retl
	nop
	SET_SIZE(splx)

#endif	/* level */

/*
 * splr()
 *
 * splr is like splx but will only raise the priority and never drop it
 * Be careful not to set priority lower than CPU->cpu_base_pri,
 * even though it seems we're raising the priority, it could be set higher
 * at any time by an interrupt routine, so we must block interrupts and
 * look at CPU->cpu_base_pri.
 *
 */

#if defined(lint)

/* ARGSUSED */
int
splr(int level)
{ return (0); }

#else	/* lint */

/*
 * splr(psr_pri_field)
 * splr is like splx but will only raise the priority and never drop it
 */
	ENTRY(splr)
	and	%o0, PSR_PIL, %o3	! mask proposed new value
	mov	%psr, %o1		! find current priority
	and	%o1, PSR_PIL, %o2
	cmp	%o2, %o3		! if cur pri < new pri, set new pri
	bg,a	1f			! psr was higher than new value
	mov	%o2, %o3		! delay - move chosen value to %o3
1:
	andn	%o1, PSR_PIL, %g1	! generate new psr value
	or	%o1, PSR_PIL, %o2	! mask interrupts to freeze cpu_base_pri
	mov	%o2, %psr
	nop; nop; nop			! PSR delay
	ld	[THREAD_REG + T_CPU], %o2
	ld	[%o2 + CPU_BASE_SPL], %o2
	cmp	%o2, %o3
	bg,a	1f			! branch if base priority greater
	or	%g1, %o2, %g1		! delay - use base priority
	or	%g1, %o3, %g1
1:	
	mov	%g1, %psr		! set new pri
	nop				! psr delay
	retl
	mov	%o1, %o0		! return value (old psr)
	SET_SIZE(splr)

#endif	/* lint */

/*
 * on_fault()
 * Catch lofault faults. Like setjmp except it returns one
 * if code following causes uncorrectable fault. Turned off
 * by calling no_fault().
 */

#if defined(lint)

/* ARGSUSED */
int
on_fault(label_t *ljb)
{ return (0); }

#else	/* lint */

	ENTRY(on_fault)
	st      %o0, [THREAD_REG + T_ONFAULT]
	set	catch_fault, %o1
	b	setjmp			! let setjmp do the rest
	st	%o1, [THREAD_REG + T_LOFAULT]	! put catch_fault in u.u_lofault

catch_fault:
	save	%sp, -WINDOWSIZE, %sp	! goto next window so that we can rtn
	ld      [THREAD_REG + T_ONFAULT], %o0
	b	longjmp			! let longjmp do the rest
	clr	[THREAD_REG + T_LOFAULT]	! turn off lofault
	SET_SIZE(on_fault)

#endif	/* lint */

/*
 * no_fault()
 * turn off fault catching.
 */

#if defined(lint)

void
no_fault(void)
{}

#else	/* lint */

	ENTRY(no_fault)
	clr      [THREAD_REG + T_ONFAULT]
	retl
	clr	[THREAD_REG + T_LOFAULT]	! turn off lofault
	SET_SIZE(no_fault)

#endif	/* lint */

/*
 * Setjmp and longjmp implement non-local gotos using state vectors
 * type label_t.
 *
 * setjmp(lp)
 * label_t *lp;
 */

#if defined(lint)

/* ARGSUSED */
int
setjmp(label_t *lp)
{ return (0); }

#else	/* lint */

	ENTRY(setjmp)
	st	%o7, [%o0 + L_PC]	! save return address
	st	%sp, [%o0 + L_SP]	! save stack ptr
	retl
	clr	%o0			! return 0
	SET_SIZE(setjmp)

#endif	/* lint */

/*
 * longjmp(lp)
 * label_t *lp;
 */

#if defined(lint)

/* ARGSUSED */
void
longjmp(label_t *lp)
{}

#else	/* lint */

	ENTRY(longjmp)
	!
        ! The following save is required so that an extra register
        ! window is flushed.  Flush_windows flushes nwindows-2
        ! register windows.  If setjmp and longjmp are called from
        ! within the same window, that window will not get pushed
        ! out onto the stack without the extra save below.  Tail call
        ! optimization can lead to callers of longjmp executing
        ! from a window that could be the same as the setjmp,
        ! thus the need for the following save.
        !
	save    %sp, -SA(MINFRAME), %sp
	call	flush_windows		! flush all but this window
	nop
	ld	[%i0 + L_PC], %i7	! restore return addr
	ld	[%i0 + L_SP], %fp	! restore sp for dest on foreign stack
	ret				! return 1
	restore	%g0, 1, %o0		! takes underflow, switches stacks
	SET_SIZE(longjmp)

#endif	/* lint */

/*
 * Enable and disable DVMA.
 */

#if defined(lint)

#if defined(sun4c) || defined(sun4) || defined(sun4e)
void
enable_dvma(void)
{}
#endif /* sun4c || sun4 || sun4e */

/* ARGSUSED */
void
on_enablereg(u_char bit)
{}

#else	/* lint */

#if defined(sun4c) || defined(sun4) || defined(sun4e)
	ENTRY(enable_dvma)
	mov	ENA_SDVMA, %o0		! enable system DVMA
#endif /* sun4c || sun4 || sun4e */

	! fall through to on_enablereg

#if defined(sun4c) || defined(sun4) || defined(sun4m) || defined(sun4e)
/*
 * Turn on a bit in the system enable register.
 * on_enablereg((u_char)bit)
 */
	ENTRY(on_enablereg)
	mov	%psr, %o3
	or	%o3, PSR_PIL, %g1	! spl hi to lock enable reg update
	mov	%g1, %psr
	nop; nop;			! psr delay
	set	ENABLEREG, %o2		! address of real version in hardware
	lduba	[%o2]ASI_CTL, %g1
	bset	%o0, %g1		! turn on bit
	stba	%g1, [%o2]ASI_CTL	! write out new enable register
	b	splx			! restore psr (or base priority)
	mov	%o3, %o0
	SET_SIZE(on_enablereg)
#endif /* sun4c || sun4 || sun4m || sun4e */

#if defined(sun4c) || defined(sun4) || defined(sun4e)
	SET_SIZE(enable_dvma)
#endif /* sun4c || sun4 || sun4e */

#endif	/* lint */



#if defined(lint)

#if defined(sun4c) || defined(sun4) || defined(sun4e)
void
disable_dvma(void)
{}
#endif /* sun4c || sun4 || sun4e */

/* ARGSUSED */
void
off_enablereg(u_char bit)
{}

#else	/* lint */

#if defined(sun4c) || defined(sun4) || defined(sun4e)
	ENTRY(disable_dvma)
	mov	ENA_SDVMA, %o0		! disable system DVMA
#endif /* sun4c || sun4 || sun4e */

	! fall through to off_enablereg
#if defined(sun4c) || defined(sun4) || defined(sun4m) || defined(sun4e)
/*
 * Turn off a bit in the system enable register.
 * off_enablereg((u_char)bit)
 */
	ENTRY(off_enablereg)
	mov	%psr, %o3
	or	%o3, PSR_PIL, %g1	! spl hi to lock enable reg update
	mov	%g1, %psr
	nop; nop;			! psr delay
	set	ENABLEREG, %o2		! address of real version in hardware
	lduba	[%o2]ASI_CTL, %g1
	bclr	%o0, %g1		! turn off bit
	stba	%g1, [%o2]ASI_CTL	! write out new enable register
	b	splx			! restore psr (or base priority)
	mov	%o3, %o0
	SET_SIZE(off_enablereg)
#endif /* sun4c || sun4 || sun4m || sun4e */

#if defined(sun4c) || defined(sun4) || defined(sun4e)
	SET_SIZE(disable_dvma)
#endif /* sun4c || sun4 || sun4e */

#endif	/* lint */

/*
 * usec_delay(n)
 *	int n;
 * delay for n microseconds.  numbers <= 0 delay 1 usec
 *
 * the inner loop counts for current sun4s, initialized in startup():
 * inner loop is 2 cycles, the outer loop adds 3 more cycles.
 * Cpudelay*cycletime(ns)*2 + cycletime(ns)*3 >= 1000
 *
 * model	cycletime(ns)	Cpudelay
 * 110		66		7
 * 260		60		7
 * 330		40		11
 * 460		30		16
 */

#if defined(lint)

/* ARGSUSED */
void
drv_usecwait(int n)
{}

/* ARGSUSED */
void
usec_delay(int n)
{}

#else	/* lint */

	ALTENTRY(drv_usecwait)
	ENTRY(usec_delay)
	sethi	%hi(Cpudelay), %o5
	ld	[%o5 + %lo(Cpudelay)], %o4 ! microsecond countdown counter
	orcc	%o4, 0, %o3		! set cc bits to nz
	
1:	bnz	1b			! microsecond countdown loop
	subcc	%o3, 1, %o3		! 2 instructions in loop

	subcc	%o0, 1, %o0		! now, for each microsecond...
	bg	1b			! go n times through above loop
	orcc    %o4, 0, %o3
	retl
	nop
	SET_SIZE(usec_delay)
	SET_SIZE(drv_usecwait)

#endif	/* lint */

 /*
  * safely call a C procedure from kadb.
  * save pc and npc in "save_pc" and "save_npc"
  * set a breakpoint on "lastchance", set pc
  * to "sfsx", npc to "sfsx+4", and continue.  at the
  * breakpoint, reset the pc to the routine
  * you are calling, and stuff any arguments
  * needed.  after calling your routine
  * you should resume execution where you
  * left off, with your registers intact.
  */

#ifdef NEVER

#if !defined(lint)

/*	.global save_pc, save_npc */
	.global sfsx, lastchance, onreturn, trace_print
/*	.reserve save_pc, 4, ".data", 4		! save pc */
/*	.reserve save_npc, 2, ".data", 4	! save pc */
sfsx:
	save	%sp, -WINDOWSIZE, %sp	! save ins and locals
	save	%sp, -WINDOWSIZE, %sp	! save ins and locals
	mov	%g0,%o0
	mov	%g0,%o1
	mov	%g0,%o2
	mov	%g0,%o3
	mov	%g0,%o4
	mov	%g0,%o5
	set	trace_print,%o7
lastchance:
	jmpl	%o7, %o7
	nop
onreturn:
!	set	save_pc, %o7
!	ld	[%o7], %pc
!	set	save_npc, %o7
!	ld	[%o7], %npc
	restore	
	restore

#endif	/* lint */

#endif	/* NEVER */

/*
 * movtuc(length, from, to, table)
 *
 * VAX movtuc instruction (sort of).
 */

#if defined(lint)

/* ARGSUSED */
int
movtuc(size_t length, u_char *from, u_char *to, u_char table[])
{ return (0); }

#else	/* lint */

	ENTRY(movtuc)
	tst     %o0
	ble     2f                      ! check length
	clr     %o4
 
	ldub    [%o1 + %o4], %g1        ! get next byte in string
0:
	ldub    [%o3 + %g1], %g1        ! get corresponding table entry
	tst     %g1                     ! escape char?
	bnz     1f
	stb     %g1, [%o2 + %o4]        ! delay slot, store it
 
	retl                            ! return (bytes moved)
	mov     %o4, %o0
1:
	inc     %o4                     ! increment index
	cmp     %o4, %o0                ! index < length ?
	bl,a    0b
	ldub    [%o1 + %o4], %g1        ! delay slot, get next byte in string
2:
	retl                            ! return (bytes moved)
	mov     %o4, %o0
	SET_SIZE(movtuc)
 
#endif	/* lint */

/*
 * scanc(length, string, table, mask)
 *
 * VAX scanc instruction.
 */

#if defined(lint)

/* ARGSUSED */
int
scanc(size_t length, u_char *string, u_char table[], u_char mask)
{ return (0); }

#else	/* lint */
	ENTRY(scanc)
	tst	%o0
	ble	1f			! check length
	clr	%o4
0:
	ldub	[%o1 + %o4], %g1	! get next byte in string
	cmp	%o4, %o0		! interlock slot, index < length ?
	ldub	[%o2 + %g1], %g1	! get corresponding table entry
	bge	1f			! interlock slot
	btst	%o3, %g1		! apply the mask
	bz,a	0b
	inc	%o4			! delay slot, increment index
1:
	retl				! return(length - index)
	sub	%o0, %o4, %o0
	SET_SIZE(scanc)

#endif	/* lint */

/*
 * if a() calls b() calls caller(),
 * caller() returns return address in a().
 */

#if defined(lint)

caddr_t
caller(void)
{ return (0); }

#else	/* lint */

	ENTRY(caller)
	retl
	mov	%i7, %o0
	SET_SIZE(caller)

#endif	/* lint */

/*
 * if a() calls callee(), callee() returns the
 * return address in a();
 */

#if defined(lint)

caddr_t
callee(void)
{ return (0); }

#else	/* lint */

	ENTRY(callee)
	retl
	mov	%o7, %o0
	SET_SIZE(callee)

#endif	/* lint */

/*
 * if a() calls b() calls c() calls caller(),
 * caller() returns return address in a().
 */

#if defined(lint)

caddr_t
caller2(void)
{ return (0); }

#else	/* lint */

	ENTRY(caller2)
	save	%sp, -SA(WINDOWSIZE), %sp
	call	flush_windows
	nop
	ld	[%fp + (8+6)*4], %o0	! load our caller's (c's) fp
	ld	[%o0 + (8+7)*4], %i0	! load HIS caller's (b's) return address
	ret
	restore

#endif	/* lint */

/*
 * Get system enable register.
 */
#if defined(lint)

u_char
get_enablereg(void)
{ return (0); }

#else	/* lint */

#if defined(sun4c) || defined(sun4) || defined(sun4m) || defined(sun4e)
	ENTRY(get_enablereg)
	save	%sp, -SA(WINDOWSIZE), %sp	! save ins and locals
	mov	%psr, %o3
	or	%o3, PSR_PIL, %g1	! spl hi to lock enable reg update
	mov	%g1, %psr
	nop; nop;			! psr delay
	set	ENABLEREG, %o2		! address of real version in hardware
	lduba	[%o2]ASI_CTL, %g1
	call	splx			! restore psr (or base priority)
	mov	%o3, %o0
	mov	%g1, %i0		! Return system enable register
	ret
	restore
	SET_SIZE(get_enablereg)
#endif /* sun4c || sun4 || sun4m || sun4e */

#endif	/* lint */

/*
 * Get Window Invalid Mask
 */

#if defined(lint)

greg_t
getwim(void)
{ return (0); }

#else	/* lint */

        ENTRY(getwim)
        retl
        mov     %wim, %o0
	SET_SIZE(getwim)

#endif	/* lint */

/* 
 * return the current stack pointer
 */

#if defined(lint)

greg_t
getsp(void)
{ return (0); }

#else	/* lint */

	ENTRY(getsp)
	retl
	mov	%sp, %o0
	SET_SIZE(getsp)

#endif	/* lint */

/* 
 * return the current frame pointer
 */

#if defined(lint)

greg_t
getfp(void)
{ return (0); }

#else	/* lint */

	ENTRY(getfp)
	retl
	mov	%fp, %o0
	SET_SIZE(getfp)

#endif	/* lint */

/*
 * Get vector base register
 */      

#if defined(lint)

greg_t
gettbr(void)
{ return (0); }

greg_t
getvbr(void)
{ return (0); }

#else	/* lint */

	ENTRY2(gettbr,getvbr)
	retl
	mov     %tbr, %o0
	SET_SIZE(gettbr)
	SET_SIZE(getvbr)
 
#endif	/* lint */

/*
 * Get processor state register
 */

#if defined(lint)

greg_t
getpsr(void)
{ return (0); }

#else	/* lint */

	ENTRY(getpsr)
	retl
	mov     %psr, %o0
	SET_SIZE(getpsr)

#endif	/* lint */

/*
 * Get current processor interrupt level
 */

#if defined(lint)

greg_t
getpil(void)
{ return (0); }

#else	/* lint */

	ENTRY(getpil)
	mov	%psr, %o0
	and	%o0, PSR_PIL, %o0
	retl
	srl	%o0, PSR_PIL_BIT, %o0
	SET_SIZE(getpil)

#endif	/* lint */

/*
 * _insque(entryp, predp)
 *
 * Insert entryp after predp in a doubly linked list.
 */

#if defined(lint)

/* ARGSUSED */
void
_insque(caddr_t entryp, caddr_t predp)
{}

#else	/* lint */

	ENTRY(_insque)
	ld      [%o1], %g1              ! predp->forw
	st      %o1, [%o0 + 4]          ! entryp->back = predp
	st      %g1, [%o0]              ! entryp->forw =  predp->forw
	st      %o0, [%o1]              ! predp->forw = entryp
	retl
	st      %o0, [%g1 + 4]          ! predp->forw->back = entryp
	SET_SIZE(_insque)
 
#endif	/* lint */

/*
 * _remque(entryp)
 *       
 * Remove entryp from a doubly linked list
 */

#if defined(lint)

/* ARGSUSED */
void
_remque(caddr_t entryp)
{}

#else	/* lint */

	ENTRY(_remque)
	ld      [%o0], %g1              ! entryp->forw
	ld      [%o0 + 4], %g2          ! entryp->back
	st      %g1, [%g2]              ! entryp->back->forw = entryp->forw
	retl
	st      %g2, [%g1 + 4]          ! entryp->forw->back = entryp->back
	SET_SIZE(_remque)

#endif	/* lint */

/*
 * strlen(str)
 *
 * Returns the number of
 * non-NULL bytes in string argument.
 *
 * XXX -  why is this here, rather than the traditional file?
 *	  why does it have local labels which don't start with a `.'?
 */

#if defined(lint)

/* ARGSUSED */
size_t
strlen(const char *str)
{ return (0); }

#else	/* lint */

	ENTRY(strlen)
	mov	%o0, %o1
	andcc	%o1, 3, %o3		! is src word aligned
	bz	$nowalgnd
	clr	%o0			! length of non-zero bytes
	cmp	%o3, 2			! is src half-word aligned
	be	$s2algn
	cmp	%o3, 3			! src is byte aligned
	ldub	[%o1], %o3		! move 1 or 3 bytes to align it
	inc	1, %o1			! in either case, safe to do a byte
	be	$s3algn
	tst	%o3
$s1algn:
	bnz,a	$s2algn			! now go align dest
	inc	1, %o0
	b,a	$done

$s2algn:
	lduh	[%o1], %o3		! know src is half-byte aligned
	inc	2, %o1
	srl	%o3, 8, %o4
	tst	%o4			! is the first byte zero
	bnz,a	1f
	inc	%o0
	b,a	$done
1:	andcc	%o3, 0xff, %o3		! is the second byte zero
	bnz,a	$nowalgnd
	inc	%o0
	b,a	$done
$s3algn:
	bnz,a	$nowalgnd
	inc	1, %o0
	b,a	$done

$nowalgnd:
	! use trick to check if any read bytes of a word are zero
	! the following two constants will generate "byte carries"
	! and check if any bit in a byte is set, if all characters
	! are 7bits (unsigned) this allways works, otherwise
	! there is a specil case that rarely happens, see below

	set	0x7efefeff, %o3
	set	0x81010100, %o4

3:	ld	[%o1], %o2		! main loop
	inc	4, %o1
	add	%o2, %o3, %o5		! generate byte-carries
	xor	%o5, %o2, %o5		! see if orignal bits set
	and	%o5, %o4, %o5
	cmp	%o5, %o4		! if ==,  no zero bytes
	be,a	3b
	inc	4, %o0

	! check for the zero byte and increment the count appropriately
	! some information (the carry bit) is lost if bit 31
	! was set (very rare), if this is the rare condition,
	! return to the main loop again

	sethi	%hi(0xff000000), %o5	! mask used to test for terminator
	andcc	%o2, %o5, %g0		! check if first byte was zero
	bnz	1f
	srl	%o5, 8, %o5
$done:	
	retl
	nop
1:	andcc	%o2, %o5, %g0		! check if second byte was zero
	bnz	1f
	srl	%o5, 8, %o5
$done1:	
	retl
	inc	%o0
1:	andcc 	%o2, %o5, %g0		! check if third byte was zero
	bnz	1f
	andcc	%o2, 0xff, %g0		! check if last byte is zero
$done2:	
	retl
	inc	2, %o0
1:	bnz,a	3b
	inc	4, %o0			! count of bytes
$done3:	
	retl
	inc	3, %o0
	SET_SIZE(strlen)

#endif	/* lint */

/*
 * unstrcpy(s1, s2, len)
 *
 * Copy string s2 to s1.  s1 must be large enough and len contains the
 * number of bytes copied.  s1 is returned to the caller.
 *
 * This routine copies a string s2 from a user address space to string
 * s2 in the kernel address space.
 *
 * knstrcpy(s1, s2, len)
 *
 * This routine copies a string s2 in the kernel address space to string
 * s2 which is also in the kernel address space.
 *
 * NOTE:  unstrcpy() and knstrcpy() are identical on SUN machines since
 *	  user virtual address can be accessed from the kernel context
 *	  (i.e., we don't have to switch contexts in order to access user
 *	  virtual addresses).
 *
 *	  If this not the case on other implementations or architectures,
 *	  unstrcpy() will have to be appropriately enhanced (ala, copyin()).
 *
 * XXX so why is the third parameter *len?
 *	  why is this in this file, rather than the traditional?
 *	  why does it have local labels which don't start with a `.'?
 */

#if defined(lint)

/* ARGSUSED */
char *
unstrcpy(char *s1, const char *s2, size_t *len)
{ return ((char *)0); }

/* ARGSUSED */
char *
knstrcpy(char *s1, const char *s2, size_t *len)
{ return ((char *)0); }

#else	/* lint */

#define	DEST	%i0
#define	SRC	%i1
#define LEN	%i2
#define DESTSV	%i5
#define ADDMSK	%l0
#define	ANDMSK	%l1
#define	MSKB0	%l2
#define	MSKB1	%l3
#define	MSKB2	%l4
#define SL	%o0
#define	SR	%o1
#define	MSKB3	0xff

	ENTRY(unstrcpy)
	ALTENTRY(knstrcpy)
	save	%sp, -SA(WINDOWSIZE), %sp	! get a new window
	clr	%l6
	clr	%l7
	andcc	SRC, 3, %i3		! is src word aligned
	bz	.aldest
	mov	DEST, DESTSV		! save return value
	cmp	%i3, 2			! is src half-word aligned
	be	.s2algn
	cmp	%i3, 3			! src is byte aligned
	ldub	[SRC], %i3		! move 1 or 3 bytes to align it
	inc	1, SRC
	stb	%i3, [DEST]		! move a byte to align src
	be	.s3algn
	tst	%i3
.s1algn:
	bnz	.s2algn			! now go align dest
	inc	1, DEST
	b,a	.done
.s2algn:
	lduh	[SRC], %i3		! know src is 2 byte alinged
	inc	2, SRC
	srl	%i3, 8, %i4
	tst	%i4
	stb	%i4, [DEST]
	bnz,a	1f
	stb	%i3, [DEST + 1]
	inc	1, %l6
	b,a	.done
1:	andcc	%i3, MSKB3, %i3
	bnz	.aldest
	inc	2, DEST
	b,a	.done
.s3algn:
	bnz	.aldest
	inc	1, DEST
	b,a	.done

.aldest:
	set	0x7efefeff, ADDMSK	! masks to test for terminating null
	set	0x81010100, ANDMSK
	sethi	%hi(0xff000000), MSKB0
	sethi	%hi(0x00ff0000), MSKB1

	! source address is now aligned
	andcc	DEST, 3, %i3		! is destination word aligned?
	bz	.w4str
	srl	MSKB1, 8, MSKB2		! generate 0x0000ff00 mask
	cmp	%i3, 2			! is destination halfword aligned?
	be	.w2str
	cmp	%i3, 3			! worst case, dest is byte alinged
.w1str:
	ld	[SRC], %i3		! read a word
	inc	4, SRC			! point to next one
	be	.w3str
	andcc	%i3, MSKB0, %g0		! check if first byte was zero
	bnz	1f
	andcc	%i3, MSKB1, %g0		! check if second byte was zero
	b,a	.done1
1:	bnz	1f
	andcc	%i3, MSKB2, %g0		! check if third byte was zero
	b,a	.w1done2
1:	bnz	1f
	andcc	%i3, MSKB3, %g0		! check if last byte is zero
	b,a	.w1done3
1:	bz	.w1done4
	srl	%i3, 24, %o3		! move three bytes to align dest
	stb	%o3, [DEST]
	srl	%i3, 8, %o3
	sth	%o3, [DEST + 1]
	inc	3, DEST			! destination now aligned
	mov	%i3, %o3
	mov	24, SL
	b	8f			! inner loop same for w1str and w3str
	mov	8, SR			! shift amounts are different

2:	inc	4, DEST
8:	andcc	%l7, MSKB3, %g0		! check if exit flag is set
	bnz	3f
	sll	%o3, SL, %o2		! save remaining byte
	ld	[SRC], %o3		! read a word
	inc	4, SRC			! point to next one
3:	srl	%o3, SR, %i3
	add	%o3, ADDMSK, %l5	! check for a zero byte
	xor	%l5, %o3, %l5
	and	%l5, ANDMSK, %l5
	cmp	%l5, ANDMSK
	be,a	4f			! if no zero byte in word,don't set flag
	nop
	inc	1, %l7			! Set exit flag
4:
	add	%i3, ADDMSK, %l5	! check for a zero byte
	xor	%l5, %i3, %l5
	and	%l5, ANDMSK, %l5
	cmp	%l5, ANDMSK
	be,a	2b			! if no zero byte in word, loop
	st	%i3, [DEST]

	or	%i3, %o2, %i3
	andcc	%i3, MSKB0, %g0		! check if first byte was zero
	bnz	1f
	andcc	%i3, MSKB1, %g0		! check if second byte was zero
	b,a	.done1
1:	bnz	1f
	andcc	%i3, MSKB2, %g0		! check if third byte was zero
	b,a	.w1done2
1:	bnz	1f
	andcc	%i3, MSKB3, %g0		! check if last byte is zero
	b,a	.w1done3
1:	st	%i3, [DEST]		! it is safe to write the word now
	bnz	8b			! if not zero, go read another word
	inc	4, DEST			! else finished
	b,a	.done

.w1done4:
	stb	%i3, [DEST + 3]
	inc	1, %l6
.w1done3:
	srl	%i3, 8, %o3
	stb	%o3, [DEST + 2]
	inc	1, %l6
.w1done2:
	srl	%i3, 24, %o3
	stb	%o3, [DEST]
	srl	%i3, 16, %o3
	inc	2, %l6
	b	.done
	stb	%o3, [DEST + 1]

.w3str:
	bnz	1f
	andcc	%i3, MSKB1, %g0		! check if second byte was zero
	b,a	.done1
1:	bnz	1f
	andcc	%i3, MSKB2, %g0		! check if third byte was zero
	b,a	.w1done2
1:	bnz	1f
	andcc	%i3, MSKB3, %g0		! check if last byte is zero
	b,a	.w1done3
1:	bz	.w1done4
	srl	%i3, 24, %o3
	stb	%o3, [DEST]
	inc	1, DEST
	mov	%i3, %o3
	mov	8, SL
	b	8b			! inner loop same for w1str and w3str
	mov	24, SR			! shift amounts are different

.w2done4:
	srl	%i3, 16, %o3
	sth	%o3, [DEST]
	inc	4, %l6
	b	.done
	sth	%i3, [DEST + 2]

.w2str:
	ld	[SRC], %i3		! read a word
	inc	4, SRC			! point to next one
	andcc	%i3, MSKB0, %g0		! check if first byte was zero
	bnz	1f
	andcc	%i3, MSKB1, %g0		! check if second byte was zero
	b,a	.done1
1:	bz	.done2

	srl	%i3, 16, %o3
	sth	%o3, [DEST]
	inc	2, DEST
	b	9f
	mov	%i3, %o3

2:	inc	4, DEST
9:	sll	%o3, 16, %i3		! save rest
	andcc	%i3, MSKB0, %g0		! check if first byte was zero
	bnz	1f
	andcc	%i3, MSKB1, %g0		! check if second byte was zero
	b,a	.done1
1:	bnz,a	1f
	ld	[SRC], %o3		! read a word
	b,a	.done2
1:	inc	4, SRC			! point to next one
	srl	%o3, 16, %o2
	or	%o2, %i3, %i3

	add	%i3, ADDMSK, %l5	! check for a zero byte
	xor	%l5, %i3, %l5
	and	%l5, ANDMSK, %l5
	cmp	%l5, ANDMSK
	be,a	2b			! if no zero byte in word, loop
	st	%i3, [DEST]

	andcc	%i3, MSKB2, %g0		! check if third byte was zero
	bnz	1f
	andcc	%i3, MSKB3, %g0		! check if last byte is zero
	b,a	.done3
1:	st	%i3, [DEST]		! it is safe to write the word now
	bnz	9b			! if not zero, go read another word
	inc	4, DEST			! else fall through
	b,a	.done

2:	inc	4, DEST
.w4str:
	ld	[SRC], %i3		! read a word
	inc	4, %i1			! point to next one

	add	%i3, ADDMSK, %l5	! check for a zero byte
	xor	%l5, %i3, %l5
	and	%l5, ANDMSK, %l5
	cmp	%l5, ANDMSK
	be,a	2b			! if no zero byte in word, loop
	st	%i3, [DEST]

	andcc	%i3, MSKB0, %g0		! check if first byte was zero
	bnz	1f
	andcc	%i3, MSKB1, %g0		! check if second byte was zero
	b,a	.done1
1:	bnz	1f
	andcc	%i3, MSKB2, %g0		! check if third byte was zero
	b,a	.done2
1:	bnz	1f
	andcc	%i3, MSKB3, %g0		! check if last byte is zero
	b,a	.done3
1:	st	%i3, [DEST]		! it is safe to write the word now
	bnz	.w4str			! if not zero, go read another word
	inc	4, DEST			! else fall through

.done:
	sub	DEST, DESTSV, %l0
	add	%l0, %l6, %l0
	st	%l0, [LEN]
	ret			! last byte of word was the terminating zero
	restore	DESTSV, %g0, %o0

.done1:
	stb	%g0, [DEST]	! first byte of word was the terminating zero
	sub	DEST, DESTSV, %l0
	inc	1, %l6
	add	%l0, %l6, %l0
	st	%l0, [LEN]
	ret
	restore	DESTSV, %g0, %o0

.done2:
	srl	%i3, 16, %i4	! second byte of word was the terminating zero
	sth	%i4, [DEST]
	sub	DEST, DESTSV, %l0
	inc	2, %l6
	add	%l0, %l6, %l0
	st	%l0, [LEN]
	ret
	restore	DESTSV, %g0, %o0

.done3:
	srl	%i3, 16, %i4	! third byte of word was the terminating zero
	sth	%i4, [DEST]
	stb	%g0, [DEST + 2]
	sub	DEST, DESTSV, %l0
	inc	3, %l6
	add	%l0, %l6, %l0
	st	%l0, [LEN]
	ret
	restore	DESTSV, %g0, %o0
	SET_SIZE(unstrcpy)
	SET_SIZE(knstrcpy)

#endif	/* lint */

#if defined(sun4) || defined(sun4c) || defined(sun4m) || defined(sun4e)
#include <sys/intreg.h>

#if defined(sun4) || defined(sun4c) || defined(sun4e)
/*
 * Turn on or off bits in the interrupt register.
 * We must lock out interrupts, since we don't have an atomic or/and to mem.
 * set_intreg(bit, value)
 *	int bit;		bit mask in interrupt reg
 *	int flag;		0 = off, otherwise on
 */

#if defined(lint)

/* ARGSUSED */
void
set_intreg(int bit, int flag)
{}

#else	/* lint */

	ENTRY(set_intreg)
	mov	%psr, %g2
	or	%g2, PSR_PIL, %g1	! spl hi to protect intreg update
	mov	%g1, %psr
	nop;				! psr delay
	set	INTREG_ADDR, %o2	! interrupt register address
	ldub	[%o2], %g1		! read interrupt register
	tst	%o1
	bnz,a	1f
	bset	%o0, %g1		! on
	bclr	%o0, %g1		! off
1:
	stb	%g1, [%o2]		! request a level 1 interrupt
	b	splx			! splx and return
	mov	%g2, %o0		! delay - arg to splx
	SET_SIZE(set_intreg)

#endif	/* lint */

#endif /* sun4 || sun4c || sun4e */

/*
 * return non-zero if an interrupt is being serviced,
 * otherwise return 0.
 */

#if defined(lint)

int
servicing_interrupt(void)
{ return (0); }

#else	/* lint */

	ENTRY(servicing_interrupt)
	ld	[THREAD_REG + T_FLAGS], %o0
	ld	[THREAD_REG + T_CPU], %o1
	ld	[%o1 + CPU_ON_INTR], %o2	! load 'on interrupt stack' flag
	and	%o0, T_INTR_THREAD, %o0	! mask interrupt thread flag
	retl
	or	%o0, %o2, %o0		! delay - interrupt thread or on intr 
	SET_SIZE(servicing_interrupt)

#endif	/* lint */

/*
 * void setsoftint(u_int pri)
 */

#if defined(lint)

/* ARGSUSED */
void
setsoftint(u_int pri)
{}

#else	/* lint */

	ENTRY(setsoftint)
	mov	1, %o1
	cmp	%o0, 4
	be,a	set_intreg
	set	IR_SOFT_INT4, %o0	! too big for mov in sun4m
	cmp	%o0, 6
	be,a	set_intreg
	set	IR_SOFT_INT6, %o0	! too big for mov in sun4m
	retl				! wrong values- just return
	nop    			! following "mov 1,%o1" ok in delay slot
	SET_SIZE(setsoftint)

#endif	/* lint */

/*
 * Turn on a software interrupt (H/W level 1).
 */

#if defined(lint)

void
siron(void)
{}

#else	/* lint */

	ENTRY(siron)
	mov	1, %o1
	b	set_intreg
	set	IR_SOFT_INT1, %o0	! too big for mov in sun4m
	SET_SIZE(siron)

#endif	/* lint */
#endif /* sun4 || sun4c || sun4m || sun4e */

#if	defined(lint)

/* ARGSUSED */
int
ddi_ctlops(dev_info_t *d, dev_info_t *r, ddi_ctl_enum_t op, void *a, void *v)
{
	return (DDI_SUCCESS);
}

#else	/* lint */

	!
	! DDI spine wrapper routines- here so as to not have
	! to buy register windows (which can cost!)
	!
#define	Failure	0xffffffff

	ENTRY(ddi_ctlops)
	tst	%o0		! dip != 0?
	be	2f		! nope
	tst	%o1		! rdip != 0?
	be	2f		! nope
	ld	[%o0], %o0	! dip = (dev_info_t *) DEVI(dip)->devi_parent;
	tst	%o0
	be	2f
	nop
1:	ld	[%o0 + DEVI_DEV_OPS ], %g1	! dip->dev_ops
	sethi	%hi(ddi_ctlops), %g2	! high portion ctlops; ld interlock
	ld	[%g1 + DEVI_BUS_OPS ], %g1	! dip->dev_ops->devo_bus_ops
	add	%g2, %lo(ddi_ctlops), %g2	! low portion....
	ld	[%g1 + OPS_CTL ], %g1	! dip->dev_ops->devo_bus_ops->bus_ctl
	cmp	%g1, %g2	! is the entry ddi_dma_mctl?
	beq,a	1b		! it's ddi_ctlops again
	ld	[%o0], %o0	! get another parent
	jmpl	%g1, %g0	! bop off to new routine
	nop			! as if we had never been here
2:	sethi	%hi(Failure), %o0
	retl
	or	%g0, %lo(Failure), %o0
	SET_SIZE(ddi_ctlops)

#endif	/* lint */

#if	defined(lint)

/* ARGSUSED */
int
ddi_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareqp, ddi_dma_handle_t *handlep)
{
	return (DDI_SUCCESS);
}

#else	/* lint */

	ENTRY(ddi_dma_map)
	ld	[%o0], %o0	! dip = (dev_info_t *) DEVI(dip)->devi_parent;
1:	ld	[%o0 + DEVI_DEV_OPS ], %g1	! dip->dev_ops
	sethi	%hi(ddi_dma_map), %g2	! high portion map; ld interlock
	ld	[%g1 + DEVI_BUS_OPS ], %g1	! dip->dev_ops->devo_bus_ops
	add	%g2, %lo(ddi_dma_map), %g2	! low portion....
	ld	[%g1 + OPS_MAP ], %g1 ! dip->dev_ops->devo_bus_ops->bus_dma_map
	cmp	%g1, %g2	! is the entry ddi_dma_map?
	beq,a	1b		! it's ddi_dma_map again
	ld	[%o0], %o0	! get another parent
	jmpl	%g1, %g0	! bop off to new routine
	nop			! as if we had never been here
	SET_SIZE(ddi_dma_map)

#endif	/* lint */

#if	defined(lint)

/* ARGSUSED */
int
ddi_dma_mctl(register dev_info_t *dip, dev_info_t *rdip,
    ddi_dma_handle_t handle, enum ddi_dma_ctlops request,
    off_t *offp, u_int *lenp, caddr_t *objp, u_int flags)
{
	return (DDI_SUCCESS);
}

#else	/* lint */

	ENTRY(ddi_dma_mctl)
	ld	[%o0], %o0	! dip = (dev_info_t *) DEVI(dip)->devi_parent;
1:	ld	[%o0 + DEVI_DEV_OPS ], %g1	! dip->dev_ops
	sethi	%hi(ddi_dma_mctl), %g2	! high portion mctl; ld interlock
	ld	[%g1 + DEVI_BUS_OPS ], %g1	! dip->dev_ops->devo_bus_ops
	add	%g2, %lo(ddi_dma_mctl), %g2	! low portion....
	ld	[%g1 + OPS_MCTL ], %g1 ! dip->dev_ops->devo_bus_ops->bus_dma_ctl
	cmp	%g1, %g2	! is the entry ddi_dma_mctl?
	beq,a	1b		! it's ddi_dma_mctl again
	ld	[%o0], %o0	! get another parent
	jmpl	%g1, %g0	! bop off to new routine
	nop			! as if we had never been here
	SET_SIZE(ddi_dma_mctl)
#endif

#if	defined(sun4) || defined(sun4c) || defined(sun4m) || defined(sun4e)
/*
 * Provide a C callable interface to the trap that reads the hi-res timer.
 * Returns 64-bit nanosecond timestamp in %o0 and %o1.
 */

#if defined(lint)

hrtime_t
gethrtime(void)
{
	return ((hrtime_t)0);
}

#else	/* lint */

	ENTRY_NP(gethrtime)
	ta	ST_GETHRTIME
	retl
	nop
	SET_SIZE(gethrtime)

/*
 * Fast trap to return a timestamp, uses trap window, leaves traps
 * disabled.  Returns a 64-bit nanosecond timestamp in %i0 and %i1.
 */
	ENTRY_NP(get_timestamp)
	GET_HRTIME(%i0, %i1, %l3, %l4)		! get time into %i0, %i1
	jmp	%l2
	rett	%l2+4
	SET_SIZE(get_timestamp)

/*
 * Fast trap to return lwp virtual time, uses trap window, leaves traps
 * disabled.  Returns a 64-bit number in %i0 and %i1, which is the number
 * of nanoseconds consumed.
 */
	ENTRY_NP(get_virtime)
	GET_HRTIME(%i0, %i1, %l3, %l4)		! get time into %i0, %i1
	CPU_ADDR(%l3, %l4)			! CPU struct ptr to %l3
	ld	[%l3 + CPU_THREAD], %l3		! thread pointer to %l3
	ld	[%l3 + T_LWP], %l4		! lwp pointer to %l4

	/*
	 * Subtract start time of current microstate from time
	 * of day (i0,i1) to get increment for lwp virtual time.
	 */
	ldd	[%l4 + LWP_STATE_START], %l6	! ms_state_start
	subcc	%i1, %l7, %i1
	subx	%i0, %l6, %i0

	/*
	 * Add current value of ms_acct[LMS_USER]
	 */
	ldd	[%l4 + LWP_ACCT_USER], %l6	! ms_acct[LMS_USER]
	addcc	%i1, %l7, %i1
	addx	%i0, %l6, %i0

	jmp	%l2
	rett	%l2+4
	SET_SIZE(get_virtime)

#endif	/* lint */

/*
 * long long add and subtract routines, callable from C.
 * Provided to manipulate hrtime_t values.
 * result may point to the same storage as either a or b.
 */

#if defined(lint)

/* result = a + b; */
/* ARGSUSED */
void
hrtadd(hrtime_t *result, hrtime_t *a, hrtime_t *b)
{}

#else	/* lint */

	.type hrtadd, #function
	.global hrtadd
hrtadd:
	ldd	[%o1], %g2
	ldd	[%o2], %o4
	addcc	%g3, %o5, %g3
	addx	%g2, %o4, %g2
	retl
	std	%g2, [%o0]
	SET_SIZE(hrtadd)

#endif	/* lint */

#if defined(lint)

/* result = a - b; */
/* ARGSUSED */
void
hrtsub(hrtime_t *result, hrtime_t *a, hrtime_t *b)
{}

#else	/* lint */

	.type hrtsub, #function
	.global hrtsub
hrtsub:
	ldd	[%o1], %g2
	ldd	[%o2], %o4
	subcc	%g3, %o5, %g3
	subx	%g2, %o4, %g2
	retl
	std	%g2, [%o0]
	SET_SIZE(hrtsub)

#endif	/* lint */

#if defined(lint)

/* result = 0; */
/* ARGSUSED */
void
hrtzero(hrtime_t *result)
{}

#else	/* lint */

	.type hrtzero, #function
	.global hrtzero
hrtzero:
	st	%g0, [%o0]
	retl
	st	%g0, [%o0 + 4]
	SET_SIZE(hrtzero)

#endif	/* lint */

#if defined(lint)

/* return a == 0; */
/* ARGSUSED */
int
hrtiszero(hrtime_t *a)
{ return (0); }

#else	/* lint */

	.type hrtiszero, #function
	.global hrtiszero
hrtiszero:
	ldd	[%o0], %o2
	tst	%o2
	bne,a	1f
	mov	0, %o0
	tst	%o3
	bne,a	1f
	mov	0, %o0
	mov	1, %o0
1:
	retl
	nop
	SET_SIZE(hrtiszero)

#endif	/* lint */

#if defined(lint)

/*
 * if (a - b > 0) return (1);
 * else if (a - b < 0) return (-1);
 * else return (0);
 */
/* ARGSUSED */
int
hrtcmp(hrtime_t *a, hrtime_t *b)
{ return (0); }

#else	/* lint */

	.type	hrtcmp, #function
	.global	hrtcmp
hrtcmp:
	ldd	[%o0], %o2
	ldd	[%o1], %o4
	cmp	%o2, %o4	!check MSW first
	bgt,a	1f
	mov	1, %o0
	blt,a	1f
	mov	-1, %o0
	cmp	%o3, %o5	!MSW is eq, check LSW
	bgtu,a	1f
	mov	1, %o0
	bltu,a	1f
	mov	-1, %o0
	mov	0, %o0
1:
	retl
	nop
	SET_SIZE(hrtcmp)

#endif	/* lint */
#endif	/* defined(sun4) || defined(sun4c) || defined(sun4m) || defined(sun4e) */

#ifdef	TRACE

/*
 * Provide a C callable interface to the tracing traps.
 */

#if defined(lint)

/* ARGSUSED */
void trace_0(u_long)
{}
/* ARGSUSED */
void trace_1(u_long, u_long)
{}
/* ARGSUSED */
void trace_2(u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_3(u_long, u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_4(u_long, u_long, u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_5(u_long, u_long, u_long, u_long, u_long, u_long)
{}
/* ARGSUSED */
void trace_write_buffer(u_long *, u_long)
{}

#else	/* lint */

	ENTRY_NP(trace_0)
	ta	ST_TRACE_0; retl; nop;
	SET_SIZE(trace_0)

	ENTRY_NP(trace_1)
	ta	ST_TRACE_1; retl; nop;
	SET_SIZE(trace_1)

	ENTRY_NP(trace_2)
	ta	ST_TRACE_2; retl; nop;
	SET_SIZE(trace_2)

	ENTRY_NP(trace_3)
	ta	ST_TRACE_3; retl; nop;
	SET_SIZE(trace_3)

	ENTRY_NP(trace_4)
	ta	ST_TRACE_4; retl; nop;
	SET_SIZE(trace_4)

	ENTRY_NP(trace_5)
	ta	ST_TRACE_5; retl; nop;
	SET_SIZE(trace_5)

	ENTRY_NP(trace_write_buffer)
	ta	ST_TRACE_WRITE_BUFFER; retl; nop;
	SET_SIZE(trace_write_buffer)

/*
 * Fast traps to dump trace records.  Each uses only the trap window,
 * and leaves traps disabled.  They're all very similar, so we use
 * macros to generate the code -- see sparc/sys/asm_linkage.h.
 * All trace traps are entered with %i0 = FTT2HEAD (fac, tag, event_info).
 */

	ENTRY_NP(trace_trap_0)
	CPU_ADDR(%l3, %l4);
	TRACE_DUMP_0(%i0, %l3, %l4, %l5, %l6);
	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_0)

	ENTRY_NP(trace_trap_1)
	CPU_ADDR(%l3, %l4);
	TRACE_DUMP_1(%i0, %i1, %l3, %l4, %l5, %l6);
	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_1)

	ENTRY_NP(trace_trap_2)
	CPU_ADDR(%l3, %l4);
	TRACE_DUMP_2(%i0, %i1, %i2, %l3, %l4, %l5, %l6);
	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_2)

	ENTRY_NP(trace_trap_3)
	CPU_ADDR(%l3, %l4);
	TRACE_DUMP_3(%i0, %i1, %i2, %i3, %l3, %l4, %l5, %l6);
	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_3)

	ENTRY_NP(trace_trap_4)
	CPU_ADDR(%l3, %l4);
	TRACE_DUMP_4(%i0, %i1, %i2, %i3, %i4, %l3, %l4, %l5, %l6);
	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_4)

	ENTRY_NP(trace_trap_5)
	CPU_ADDR(%l3, %l4);
	TRACE_DUMP_5(%i0, %i1, %i2, %i3, %i4, %i5, %l3, %l4, %l5, %l6);
	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_5)

	ENTRY_NP(trace_trap_write_buffer)
	CPU_ADDR(%l3, %l4);			! %l3 = CPU address
	andncc	%i1, 3, %l6			! %l6 = # of bytes to copy
	bz	9f				! no data, return from trap
	ld	[%l3 + CPU_TRACE_THREAD], %l5	! last thread id
	tst	%l5				! NULL thread pointer?
	bz	9f				! if NULL, bail out
	ld	[%l3 + CPU_TRACE_HEAD], %l5	! %l5 = buffer head address
	add	%l5, %l6, %l4			! %l4 = new buffer head
1:	subcc	%l6, 4, %l6
	ld	[%i0+%l6], %l7
	bg	1b
	st	%l7, [%l5+%l6]
	TRACE_DUMP_TAIL(%l3, %l4, %l5, %l6);
9:	jmp	%l2
	rett	%l2+4
	SET_SIZE(trace_trap_write_buffer)

#endif	/* lint */

#endif	/* TRACE */
