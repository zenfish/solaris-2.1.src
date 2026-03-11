/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)locore.s	1.238	92/10/06 SMI"

#if defined(lint)
#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/reg.h>
#endif	/* lint */

#include <sys/param.h>
#include <sys/vm_machparam.h>
#include <sys/errno.h>
#include <sys/asm_linkage.h>
#include <sys/clock.h>
#include <sys/cpu.h>
#include <sys/debug/debug.h>
#include <sys/mmu.h>
#include <sys/pcb.h>
#include <sys/psw.h>
#include <sys/pte.h>
#include <sys/reg.h>
#include <sys/trap.h>
#include <sys/scb.h>
#include <sys/reboot.h>
#include <sys/machthread.h>
#include <sys/machlock.h>
#include <sys/physaddr.h>
#include <sys/mutex.h>
#include <sys/msacct.h>

#if defined(lint)

#include <sys/thread.h>
#include <sys/time.h>

struct pte Sysmap[1];
char Sysbase[1];
char Syslimit[1];
char E_Sysbase[1];
char E_Syslimit[1];
char DVMA[1];

#else	/* lint */

#include "assym.s"

/*
 * Sanity checking -
 *	MINFRAME and register offsets are double-word aligned
 *	PCB_WBUF is double-word aligned
 *	MSGBUFSIZE is two pages?
 *	KERNSTACK must be at least 4k
 */

#if	(MINFRAME & 7) == 0 || (G2 & 1) == 0 || (O0 & 1) == 0
ERROR - struct regs not aligned
#endif
#if	(PCB_WBUF & 7)
ERROR - pcb_wbuf not aligned
#endif
#if	MSGBUFSIZE > (2 * NBPG)
ERROR - msgbuf too large
#endif
#if	(USIZEBYTES - KERNSTACK) >= 4096
ERROR - user area too large
#endif


	.section	".data"
/*
 * The thread 0 stack. This must be the first thing in the data
 * segment (other than an sccs string) so that we don't stomp
 * on anything important if the stack overflows. We get a
 * red zone below this stack for free when the kernel text is
 * write protected.
 */
	.global	t0stack
	.align	8
	.type	t0stack, #object
t0stack:
	.skip	T0STKSZ			! thread 0 stack
	.size	t0stack, T0STKSZ

	.global	t0
	.align	MUTEX_PTR_ALIGN		! thread must be aligned for mutex impl.
	.type	t0, #object
t0:
	.skip	THREAD_SIZE		! thread 0
	.size	t0, THREAD_SIZE
	.align	8

/*
 * XXX Remove when realtime people fix console tip watchdog problem.
 */
	.global	console_tip_broken
console_tip_broken:
	.word	0

/*
 * Pointer to kernel symbol table info which is used for debugging and
 * for kvm_nlist so that it can read symbols in modules.  We put it here
 * so that it doesn't move from kernel to kernel since this is the first
 * module linked and data before this point doesn't change that often.
 * bj - what the hell does that mean?
 */

	DGDEF(kobj_symbol_info)
	.word	0

/* FIXME */
	.global debug_springboard
debug_springboard:	.word	0

/*
 * The number of windows, set once on entry.
 */
	.global nwindows
nwindows:
	.word	8

/*
 * The number of windows - 1, set once on entry.
 */
	.global nwin_minus_one
nwin_minus_one:
	.word	7

/*
 * The window mask, set once on entry.
 */
	.global winmask
winmask:
	.word	8

/*
 * panic when utimers is used (sun4d/os/time.c: setcpudelay)
 */
	.global utimers
utimers = 0

/*
 * Absolute external symbols.
 *
 * "msgbuf" occupies the third and fourth pages.
 * The first 2 pages of KERNELBASE are illegal to act as a redzone
 * during copyin/copyout type operations.
 * The message buffer is allocated in low memory to prevent being
 * overwritten during booting operations.
 * (it is small enough to share pages with others)
 */

	.global DVMA
	.global msgbuf

DVMA	= DVMABASE			! address of DVMA area
msgbuf	= KERNELBASE + (2 * NBPG)	! address of printf message buffer

/*
 * Define some variables used by post-mortem debuggers
 * to help them work on kernels with changing structures.
 */
	.global KERNELBASE_DEBUG, VADDR_MASK_DEBUG
	.global PGSHIFT_DEBUG, SLOAD_DEBUG

KERNELBASE_DEBUG	= KERNELBASE
VADDR_MASK_DEBUG	= 0xffffffff
PGSHIFT_DEBUG		= PGSHIFT
SLOAD_DEBUG		= SLOAD

#ifdef DEBUG
/*
 * make these symbols that start with dot be global for debugging so
 * they'll get into the symbol table (so we can see them in sas)
 */
	.global	.clean_windows, .cw_out, .doast, .fix_alignment, .getcc
	.global	.int_rtt, .interrupt_ret, .intr_ret, .led, .setcc
	.global	.sr_align_trap, .sr_assume_stack_res, .sr_out, .sr_samecwp
	.global	.sr_stack_not_res, .sr_sup, .sr_user, .sr_user_regs
	.global	.st_assume_stack_res, .st_cleanglo, .st_cpusave
	.global	.st_flyingleap, .st_have_window, .st_stack_not_res
	.global	.st_stack_res, .st_sys_ovf
	.global	.st_user, .st_user_lastwin, .st_user_ovf

/*
 * Throw in symbols for traps to make debugging easier with sas
 * (if you want to catch illegal instructions just set a breakpoint
 * at "illegal_instruction").  See table 7-1 in SPARC v8 doc.
 * This list is in priority order.
 */

#define	trap_sym(name, tt)	name = scb+(tt*16)

trap_sym(data_store_error,		0x2B)
trap_sym(instruction_access_MMU_miss,	0x3C)
trap_sym(instruction_access_error,	0x21)
trap_sym(r_register_access_error,	0x20)
trap_sym(instruction_access_exception,	0x01)
trap_sym(privileged_instruction,	0x03)
trap_sym(illegal_instruction,		0x02)
trap_sym(fp_disabled,			0x04)
trap_sym(cp_disabled,			0x24)
trap_sym(unimplemented_FLUSH,		0x25)
trap_sym(watchpoint_detected,		0x0B)
trap_sym(window_overflow,		0x05)
trap_sym(window_underflow,		0x06)
trap_sym(mem_address_not_aligned,	0x07)
trap_sym(fp_exception,			0x08)
trap_sym(cp_exception,			0x28)
trap_sym(data_access_error,		0x29)
trap_sym(data_access_MMU_miss,		0x2C)
trap_sym(data_access_exception,		0x09)
trap_sym(tag_overflow,			0x0A)
trap_sym(division_by_zero,		0x2A)
trap_sym(trap_instruction,		0x80)
trap_sym(interrupt_level_15,		0x1F)
trap_sym(interrupt_level_14,		0x1E)
trap_sym(interrupt_level_13,		0x1D)
trap_sym(interrupt_level_12,		0x1C)
trap_sym(interrupt_level_11,		0x1B)
trap_sym(interrupt_level_10,		0x1A)
trap_sym(interrupt_level_9,		0x19)
trap_sym(interrupt_level_8,		0x18)
trap_sym(interrupt_level_7,		0x17)
trap_sym(interrupt_level_6,		0x16)
trap_sym(interrupt_level_5,		0x15)
trap_sym(interrupt_level_4,		0x14)
trap_sym(interrupt_level_3,		0x13)
trap_sym(interrupt_level_2,		0x12)
trap_sym(interrupt_level_1,		0x11)
trap_sym(impl_dependent_exception,	0x60)

#endif

/*
 * If nothing in the unix module references edata, the linker
 * won't include the symbol in the binary.  Since the ksyms
 * module needs to find edata when it is modloaded, we force
 * a reference of it here.
 */

.force_edata:	.word	edata

/*
 * Trap tracing. If TRAPTRACE is defined, every trap records info
 * in a ciruclar buffer. Define TRAPTRACE in Makefile.$ARCH
 */
#ifdef	TRAPTRACE
#define	TRAP_ENT_TBR	0
#define	TRAP_ENT_PSR	4
#define	TRAP_ENT_PC	8
#define	TRAP_ENT_SP	0x0c
#define	TRAP_ENT_G7	0x10
#define	TRAP_ENT_TR	0x14		/* indicates how far into trap */
#define	TRAP_ENT_SIZE	32
#define	TRAP_TSIZE	(TRAP_ENT_SIZE*256)
	.global _trap_trace, _trap_trace_ctl
_trap_trace_ctl:
	.word	_trap_trace		! next
	.word	_trap_trace		! first
	.word	_trap_trace + TRAP_TSIZE	! limit
	.word	0			! junk for alignment of prom dump
_trap_last_intr:
	.word	0
_trap_last_intr2:
	.word	0, 0, 0
_trap_trace:
	.skip	TRAP_TSIZE

/* put next trace pointer into reg, using reg2, reg3 as scratch */
#define	TRACE_PTR(ptr)			\
	set	_trap_trace_ctl, ptr;		\
	ld	[ptr], ptr;

#define	TRACE_NEXT(ptr, scr1, scr2)		\
	set	_trap_trace_ctl, scr1;	\
	add	ptr, TRAP_ENT_SIZE, ptr;	\
	ld	[scr1 + 8], scr2;		\
	cmp	ptr, scr2;			\
	bgeu,a	.+8;				\
	ld	[scr1 + 4], ptr;		\
	st	ptr, [scr1]

#endif	TRAPTRACE

/*
 * convienence macros
 */
#define	vaddr(x)	((((x)-Sysmap)/4)*NBPG + SYSBASE)
#define	SYSMAP(mname, vname, npte)	\
	.global mname;			\
	.type	mname, #object;		\
	.size	mname, (4*npte);	\
mname:	.skip	(4*npte);		\
	.global vname;			\
	.type	vname, #object;		\
	.size	vname, 0;		\
vname = vaddr(mname);

/*
 * System software page tables
 */
	SYSMAP(Sysmap,	Sysbase,	SYSPTSIZE)
	SYSMAP(CMAP1,	CADDR1,		1) ! local tmp
	SYSMAP(mmap,	vmmap,		1) ! XXX
	SYSMAP(ESysmap, Syslimit,	0) ! must be last

	.global Syssize
	.type	Syssize, #object
	.size	Syssize, 0
Syssize = (ESysmap-Sysmap)/4

	.global	E_Sysbase
E_Sysbase = Sysbase
	.global	E_Syslimit
E_Syslimit = Syslimit

#ifdef	SAS
	.global prom_image
	.type	prom_image, #object
	.size	prom_image, 1*1024*1024
prom_image = 0xffd00000
#endif	SAS

/*
 * Opcodes for instructions in PATCH macros
 */
#define	MOVPSRL0	0xa1480000
#define	MOVL4		0xa8102000
#define	BA		0x10800000
#define	NO_OP		0x01000000

/*
 * A SuperSPARC bug that happens in rare circumstances makes the
 * MFAR unreliable for data faults.  Although rare, the bug can happen
 * at any time so the MFAR should never be relied on.  When MFAR2_BUG
 * is defined we calculate the fault address and write it into the
 * writable MFAR.
 */
#define	MFAR2_BUG

/*
 * Trap vector macros.
 *
 * A single kernel that supports machines with differing
 * numbers of windows has to write the last byte of every
 * trap vector with NW-1, the number of windows minus 1.
 * It does this at boot time after it has read the implementation
 * type from the psr.
 *
 * NOTE: All trap vectors are generated by the following macros.
 * The macros must maintain that a write to the last byte to every
 * trap vector with the number of windows minus one is safe.
 *
 * DOUBLE-NOTE: better only do this when a since cpu is running!
 */
#define	VIK_WINDOWS	(8 - 1)
#define	TRAP(H) \
	nop; mov %psr,%l0; b (H); mov VIK_WINDOWS, %l6;

#define	WIN_TRAP(H) \
	mov %psr, %l0; mov %wim, %l3; b (H); mov VIK_WINDOWS, %l6;

#define	SYS_TRAP(T) \
	mov %psr, %l0; mov (T), %l4; b sys_trap; mov VIK_WINDOWS, %l6;

#ifdef MFAR2_BUG
#define	DATA_TRAP \
	ba data_trap; mov %psr, %l0; nop; nop;
#endif

#define	TRAP_MON(T) \
	mov %psr, %l0; b trap_mon; mov (T), %l4; nop;

#ifdef VIKING_BUG_16
#define	GETPSR_TRAP(T) \
	mov %psr, %l0; rd %y, %g0; jmp %l2; rett %l2 + 4;
#else
#define	GETPSR_TRAP(T) \
	mov %psr, %l0; jmp %l2; rett %l2 + 4; nop;
#endif

#define TRAP_PSR_ET(addr) 	\
	b	(addr);		\
	mov	%psr, %l0;	\
	nop;			\
	nop

#define	BAD_TRAP	SYS_TRAP((. - scb) >> 4);

#define	PATCH_ST(T, V) \
	set	scb, %g1; \
	set	MOVPSRL0, %g2; \
	st	%g2, [%g1 + ((V)*16+0*4)]; \
	set	sys_trap, %g2; \
	sub	%g2, %g1, %g2; \
	sub	%g2, ((V)*16 + 4), %g2; \
	srl	%g2, 2, %g2; \
	set	BA, %g3; \
	or	%g2, %g3, %g2; \
	st	%g2, [%g1 + ((V)*16+1*4)]; \
	set	MOVL4 + (T), %g2; \
	st	%g2, [%g1 + ((V)*16+2*4)];

#define	PATCH_T(H, V) \
	set	scb, %g1; \
	set	(H), %g2; \
	sub	%g2, %g1, %g2; \
	sub	%g2, (V)*16, %g2; \
	srl	%g2, 2, %g2; \
	set	BA, %g3; \
	or	%g2, %g3, %g2; \
	st	%g2, [%g1 + ((V)*16+0*4)]; \
	set	MOVPSRL0, %g2; \
	st	%g2, [%g1 + ((V)*16+1*4)];

#endif	/* lint */

/*
 * Trap vector table.
 * This must be the first text in the boot image.
 *
 * When a trap is taken, we vector to KERNELBASE+(TT*16) and we have
 * the following state:
 *	2) traps are disabled
 *	3) the previous state of PSR_S is in PSR_PS
 *	4) the CWP has been incremented into the trap window
 *	5) the previous pc and npc is in %l1 and %l2 respectively.
 *
 * Registers:
 *	%l0 - %psr immediately after trap
 *	%l1 - trapped pc
 *	%l2 - trapped npc
 *	%l3 - wim (sys_trap only)
 *	%l4 - system trap number (sys_trap only)
 *
 * Note: UNIX receives control at vector 0 (trap)
 */

#if defined(lint)

void
_start(void)
{}

#else /* lint */

	ENTRY_NP2(_start, scb)
	TRAP(.entry);				! 00 - reset
	SYS_TRAP(T_FAULT | T_TEXT_FAULT);	! 01 - instruction access
	WIN_TRAP(multiply_check);		! 02 - illegal instruction
	SYS_TRAP(T_PRIV_INSTR);			! 03 - privileged instruction
	SYS_TRAP(T_FP_DISABLED);		! 04 - floating point disabled
#ifdef	TRAPTRACE
	WIN_TRAP(window_overflow_trace);	! 05 - register window overflow
	WIN_TRAP(window_underflow_trace);	! 06 - register window underflow
#else	/* TRAPTRACE */
	WIN_TRAP(_window_overflow);		! 05 - register window overflow
	WIN_TRAP(_window_underflow);		! 06 - register window underflow
#endif	/* TRAPTRACE */
	SYS_TRAP(T_ALIGNMENT);			! 07 - alignment fault
	SYS_TRAP(T_FP_EXCEPTION);		! 08
#ifdef MFAR2_BUG
	DATA_TRAP;				! 09 - data access
#else
	SYS_TRAP(T_FAULT | T_DATA_FAULT);	! 09 - data access
#endif
	BAD_TRAP;				! 0A - tag_overflow
	BAD_TRAP;				! 0B
	BAD_TRAP;				! 0C
	BAD_TRAP;				! 0D
	BAD_TRAP;				! 0E
	BAD_TRAP;				! 0F
	BAD_TRAP;				! 10
	SYS_TRAP(T_INTERRUPT | 1);		! 11
	SYS_TRAP(T_INTERRUPT | 2);		! 12
	SYS_TRAP(T_INTERRUPT | 3);		! 13
	SYS_TRAP(T_INTERRUPT | 4);		! 14
	SYS_TRAP(T_INTERRUPT | 5);		! 15
	SYS_TRAP(T_INTERRUPT | 6);		! 16
	SYS_TRAP(T_INTERRUPT | 7);		! 17
	SYS_TRAP(T_INTERRUPT | 8);		! 18
	SYS_TRAP(T_INTERRUPT | 9);		! 19
	SYS_TRAP(T_INTERRUPT | 10);		! 1A
	SYS_TRAP(T_INTERRUPT | 11);		! 1B
	SYS_TRAP(T_INTERRUPT | 12);		! 1C
	SYS_TRAP(T_INTERRUPT | 13);		! 1D
#ifndef GPROF
	SYS_TRAP(T_INTERRUPT | 14);		! 1E
#else	/* GPROF */
	TRAP(test_prof);			! 1E
#endif /* GPROF */
	SYS_TRAP(T_INTERRUPT | 15);		! 1F

	BAD_TRAP;				! 20
	SYS_TRAP(T_FAULT | T_TEXT_ERROR)	! 21 - instruction access error
	BAD_TRAP;				! 22
	BAD_TRAP;				! 23
	BAD_TRAP;				! 24 - coprocessor disabled
	BAD_TRAP;				! 25 - unimplemented flush
	BAD_TRAP;				! 26
	BAD_TRAP;				! 27
	BAD_TRAP;				! 28 - coprocessor exception
#ifdef MFAR2_BUG
	DATA_TRAP;				! 29 - data access error
#else
	SYS_TRAP(T_FAULT | T_DATA_ERROR);	! 29 - data access error
#endif
	BAD_TRAP;				! 2A - division by zero
#ifdef MFAR2_BUG
	DATA_TRAP;				! 2B - data store error
#else
	SYS_TRAP(T_FAULT | T_DATA_STORE);	! 2B - data store error
#endif

/*
 * The rest of the traps in the table up to 0x80 should 'never'
 * be generated by hardware.
 */
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 2C - 2F
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 30 - 33
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 34 - 37
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 38 - 3B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 3C - 3F
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 40 - 43
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 44 - 47
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 48 - 4B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 4C - 4F
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 50 - 53
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 54 - 57
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 58 - 5B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 5C - 5F
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 60 - 63
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 64 - 67
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 68 - 6B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 6C - 6F
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 70 - 73
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 74 - 77
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 78 - 7B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 7C - 7F

/*
 * User generated traps
 */
	SYS_TRAP(T_OSYSCALL)			! 80 - SunOS4.x system call
	SYS_TRAP(T_BREAKPOINT)			! 81 - user breakpoint
	SYS_TRAP(T_DIV0)			! 82 - divide by zero
	SYS_TRAP(T_FLUSH_WINDOWS)		! 83 - flush windows
	TRAP(.clean_windows);			! 84 - clean windows
	BAD_TRAP;				! 85 - range check
	TRAP(.fix_alignment)			! 86 - do unaligned references
	BAD_TRAP;				! 87
	SYS_TRAP(T_SYSCALL);			! 88 - SVR4 system call
	BAD_TRAP; BAD_TRAP; BAD_TRAP;		! 89 - 8B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 8C - 8F
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 90 - 93
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 94 - 97
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! 98 - 9B
	BAD_TRAP; BAD_TRAP; BAD_TRAP; 		! 9C - 9E
	WIN_TRAP(fast_window_flush)		! 9F
	TRAP(.getcc)				! A0 - get condition codes
	TRAP(.setcc)				! A1 - set condition codes
	GETPSR_TRAP()				! A2 - get processor status
	TRAP(.setpsr)				! A3 - set condition codes
	TRAP(.get_timestamp)			! A4 - get timestamp
	TRAP(.get_virtime)			! A5 - get lwp virtual time
	TRAP_PSR_ET(.trap_psr_et)		! A6 - trap disable (super)
	BAD_TRAP;				! A7
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! A8 - AB
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! AC - AF
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! B0 - B3
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! B4 - B7
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! B8 - BB
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! BC - BF
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! C0 - C3
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! C4 - C7
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! C8 - CB
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! CC - CF
	BAD_TRAP;				! D0
	BAD_TRAP;				! D1
	BAD_TRAP;				! D2
	BAD_TRAP;				! D3
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! D4 - D7
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! D8 - DB
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! DC - DF
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! E0 - E3
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! E4 - E7
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! E8 - EB
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! EC - EF
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! F0 - F3
	BAD_TRAP; BAD_TRAP; BAD_TRAP; BAD_TRAP; ! F4 - F7
	BAD_TRAP;				! F8
	BAD_TRAP;				! F9
	BAD_TRAP;				! FA - prom re-entry?
	BAD_TRAP;				! FB
	BAD_TRAP;				! FC
	BAD_TRAP;				! FD
	BAD_TRAP;				! FE
	TRAP_MON(0xff)				! FF - prom re-entry?

/*
 * System initialization
 *
 * Our deal with OBP and the boot program is that the kernel will
 * be mapped at its linked address by the boot program using 4k
 * pages.  The boot program determines our link address by looking
 * at the kernel's ELF header.	This means we don't have to mess
 * around with mappings to run at our correct address.
 *
 * XXX how much virtual space does the boot program map for the kernel?
 *
 * We are called with romp in %o0 and dvec in %o1.
 *
 * Our tasks are:
 *	save parameters
 *	initialize stack pointer
 *	initialize trap base register
 *	initialize window invalid mask
 *	initialize psr (with traps enabled)
 *	figure out all the module type stuff
 *	dive into main()
 *
 */
.entry:
	mov	%o0, %g7		! save arg (romp) until bss is clear
	mov	%o1, %g6		! save dvec
	mov	%o2, %g5		! save bootops
	set	PSR_S|PSR_PIL|PSR_ET, %g1	! setup psr, leave traps
						!  enabled for monitor XXX
	mov	%g1, %psr
	mov	0x02, %wim		! setup wim
	nop				! psr delay
	nop

	! Do an absolute jump to set the pc to the
	! correct virtual addresses.
	!
	set	1f, %g1
	jmp	%g1
	nop				! delay slot
1:	! *** now running in high virtual memory ***

firsthighinstr:
	!
	! Now we are running with correct addresses
	! and can use non-position independent code.
	!
	!
	! Patch vector 0 trap to "zero" in case it happens again.
	!
	PATCH_ST(T_ZERO, 0)

	! sun4c version does patch_win_stuff here...

	!
	! Save the romp, dvec and bootops
	!
	sethi	%hi(romp), %g1
	st	%g7, [%g1 + %lo(romp)]
	sethi	%hi(dvec), %g1
	st	%g6, [%g1 + %lo(dvec)]
	sethi	%hi(bootops), %g1
	st	%g5, [%g1 + %lo(bootops)]

	sethi	%hi(debug_springboard), %g1
	st	%g6, [%g1 + %lo(debug_springboard)]

	!
	! Setup trap base and make a kernel stack.
	!
	mov	%tbr, %l4		! save monitor's tbr
	bclr	0xfff, %l4		! remove tt

	!
	! Save monitor's level14 clock interrupt vector code.
	!
	or	%l4, TT(T_INT_LEVEL_14), %o0
	set	mon_clock14_vec, %o1
	ldd	[%o0], %g2
	std	%g2, [%o1]
	ldd	[%o0 + 8], %g2
	std	%g2, [%o1 + 8]

	!
	! Save monitor's breakpoint vector code.
	!
	or	%l4, TT(ST_MON_BREAKPOINT + T_SOFTWARE_TRAP), %o0
	set	mon_breakpoint_vec, %o1
	ldd	[%o0], %g2
	std	%g2, [%o1]
	ldd	[%o0 + 8], %g2
	std	%g2, [%o1 + 8]

	!
	! Switch to our trap base register
	!
	set	scb, %g1		! setup trap handler
	mov	%g1, %tbr

	!
	! Zero thread 0's stack.
	!
	set	t0stack, %g1		! setup kernel stack pointer
	set	T0STKSZ, %l1
0:	subcc	%l1, 4, %l1
	bnz	0b
	clr	[%g1 + %l1]

	set	T0STKSZ, %g2
	add	%g1, %g2, %sp
	sub	%sp, SA(MINFRAME + REGSIZE), %sp
	mov	0, %fp

	!
	! Dummy up fake user registers on the stack.
	!
	set	USRSTACK-WINDOWSIZE, %g1
	st	%g1, [%sp + MINFRAME + SP*4] ! user stack pointer
	set	PSL_USER, %l0
	st	%l0, [%sp + MINFRAME + PSR*4] ! psr
	set	USRTEXT, %g1
	st	%g1, [%sp + MINFRAME + PC*4] ! pc
	add	%g1, 4, %g1
	st	%g1, [%sp + MINFRAME + nPC*4] ! npc


	call	patch_win_stuff
	nop				! delay slot

	!
	! clear status of any registers that might be latching errors.
	!
	set	RMMU_FAV_REG, %g4
	lda	[%g4]ASI_MOD, %g4	! clear FSR by reading it
	set	RMMU_FSR_REG, %g4
	lda	[%g4]ASI_MOD, %g4	! clear FAR by reading it

#ifdef	GOTTA_ZERO_BSS
	!
	! Zero bss.
	! inline bzero - don't have lwp0 yet
	!
	set	edata, %o0
	set	end, %o1
	sub	%o1, %o0, %o1	! count in o1
0:	deccc	%o1
	bnz	0b
	stb	%g0, [%o0 + %o1]
#endif	/* GOTTA_ZERO_BSS */

	!
	! Initialize global thread register.
	!
	set	t0, THREAD_REG
	mov	1, FLAG_REG		! Flag register (%g6) must be non-zero

	!
	! Call mlsetup with address of prototype user registers.
	!
	CPU_ADDR(%o0, %o1)		! *knows* scr is word offset
	add	%sp, MINFRAME, %o0	! struct regs *rp
	srl	%o1, 2, %o1		! int cpu_index
	call	mlsetup
	nop				! delay slot

#if	0	/* bj */
	call	intr_set_mask		! clear all mask bits
	mov	%g0, %o0		! delay slot

	call	set_interrupt_target	! initialize ITR
	mov	%g0, %o0		! delay slot
#endif

	! Initialize the ITR: this is an INTERIM HACK - (bj)
	set	cpu0 + CPU_ID, %o0
	set	(0xff << 23), %o1	! special IGR format
	ldub	[%o0], %o0		! index is 4 bits + A/B
	sll	%o0, 3, %o0		! cpu/BW device_id
	call	intr_igr_set
	or	%o0, %o1, %o0		! device_id in low order 8 bits

	!
	! Now call main. We will return as process 1 (init).
	!
	call	main
	nop
	!
	! Proceed as if this was a normal user trap.
	!
	b	_sys_rtt		! fake return from trap
	nop				! (possible) delay slot
	SET_SIZE(scb)

#ifdef	TRAPTRACE
window_overflow_trace:
	!
	! make trace entry - helps in debugging watchdogs
	!
	TRACE_PTR(%l5)			! get trace pointer
	mov	%tbr, %l3
	st	%l3, [%l5 + TRAP_ENT_TBR]
	st	%l0, [%l5 + TRAP_ENT_PSR]
	st	%l1, [%l5 + TRAP_ENT_PC]
	st	%fp, [%l5 + TRAP_ENT_SP]
	st	%g7, [%l5 + TRAP_ENT_G7]
	add	%l5, TRAP_ENT_TR, %l4	! pointer to trace word
	st	%g0, [%l4]
	TRACE_NEXT(%l5, %l3, %l7)	! set new trace pointer
	b	_window_overflow
	mov	%wim, %l3		! delay slot, restore %l3

window_underflow_trace:
	!
	! make trace entry - helps in debugging watchdogs
	!
	TRACE_PTR(%l5)			! get trace pointer
	mov	%tbr, %l3
	st	%l3, [%l5 + TRAP_ENT_TBR]
	st	%l0, [%l5 + TRAP_ENT_PSR]
	st	%l1, [%l5 + TRAP_ENT_PC]
	st	%fp, [%l5 + TRAP_ENT_SP]
	st	%g7, [%l5 + TRAP_ENT_G7]
	add	%l5, TRAP_ENT_TR, %l4	! pointer to trace word
	st	%g0, [%l4]
	TRACE_NEXT(%l5, %l3, %l7)	! set new trace pointer
	b	_window_underflow
	mov	%wim, %l3		! delay slot, restore %l3

#endif	TRAPTRACE

#endif	/* lint */

#ifdef MFAR2_BUG
/*
 * For data traps calculate the fault address by examining the
 * faulting instruction.  The idea is to insert some code before
 * calling sys_trap to make it look like the hardware worked
 * correctly.  The code looks long, but worst case should
 * be less than 60 instructions.  There are some "jump tables"
 * indexed into by register number to load the value from that
 * register.
 *
 * Register Usage:
 *	%l0 = %psr
 *	%l1 = trap %pc
 *	%l2 = trap %npc
 *	%l3 = %wim
 *	%l4 = faulting instruction
 *	%l5 = fault address
 *	%l6 = scratch/saved %g1
 *	%l7 = scratch/saved %g2
 */
	ENTRY_NP(data_trap)
#if 0
	/*
	 * When SuperSPARC 3.0 parts are out make this workaround
	 * be dynamic.  Change DATA_TRAP macro to put trap type in
	 * %l4.
	 */
	sethi	%hi(mfar2_bug), %l6
	ld	[%l6 + %lo(mfar2_bug)], %l6
	tst	%l6
	be	sys_trap
	nop
#endif
	ld	[%l1], %l4		! load faulting instruction
	mov	%wim, %l3		! save %wim
	mov	%g0, %wim		! clear wim so we can move around

	srl	%l4, 14, %l6		! shift/and to get rs1
	and	%l6, 0x1F, %l6
	cmp	%l6, 7			! is it a global?
	bg	2f
	nop
	sll	%l6, 3, %l6		! mult by 8 for jump tbl offset
	set	1f, %l7			! set base of table
	jmpl	%l7 + %l6, %g0		! go to it
	nop
1:
	ba	.have_rs1;	mov	%g0, %l5
	ba	.have_rs1;	mov	%g1, %l5
	ba	.have_rs1;	mov	%g2, %l5
	ba	.have_rs1;	mov	%g3, %l5
	ba	.have_rs1;	mov	%g4, %l5
	ba	.have_rs1;	mov	%g5, %l5
	ba	.have_rs1;	mov	%g6, %l5
	ba	.have_rs1;	mov	%g7, %l5
2:
	mov	%l6, %l7		! swap %g1 and %l6
	mov	%g1, %l6
	mov	%l7, %g1
	mov	%g2, %l7		! save %g2

	restore				! move into fault window

	sub	%g1, 8, %g1		! rs1 in %g1, sub 8
	sll	%g1, 3, %g1		! mult by 8 for jmp tbl offset
	set	3f, %g2			! set base of table
	jmpl	%g2 + %g1, %g0		! jump to it
	nop
3:
	ba	4f;	mov	%o0, %g2
	ba	4f;	mov	%o1, %g2
	ba	4f;	mov	%o2, %g2
	ba	4f;	mov	%o3, %g2
	ba	4f;	mov	%o4, %g2
	ba	4f;	mov	%o5, %g2
	ba	4f;	mov	%o6, %g2
	ba	4f;	mov	%o7, %g2

	ba	4f;	mov	%l0, %g2
	ba	4f;	mov	%l1, %g2
	ba	4f;	mov	%l2, %g2
	ba	4f;	mov	%l3, %g2
	ba	4f;	mov	%l4, %g2
	ba	4f;	mov	%l5, %g2
	ba	4f;	mov	%l6, %g2
	ba	4f;	mov	%l7, %g2

	ba	4f;	mov	%i0, %g2
	ba	4f;	mov	%i1, %g2
	ba	4f;	mov	%i2, %g2
	ba	4f;	mov	%i3, %g2
	ba	4f;	mov	%i4, %g2
	ba	4f;	mov	%i5, %g2
	ba	4f;	mov	%i6, %g2
	ba	4f;	mov	%i7, %g2
4:
	save				! back to trap window

	mov	%g2, %l5		! put rs1 in %l5
	mov	%l6, %g1		! restore %g1
	mov	%l7, %g2		! restore %g2

.have_rs1:
	/*
	 * now we've got rs1 in %l5, let's
	 * get rs2 or simm13
	 */
	srl	%l4, 13, %l6		! shift inst to get 'i' bit
	btst	1, %l6			! check for immediate
	be	0f
	nop
	/* immediate */
	sll	%l4, 19, %l6		! it's immediate, so
	sra	%l6, 19, %l6		! sign-extend the 13-bit number
	add	%l5, %l6, %l5		! add rs1 + simm13
	ba	.have_both
	nop
0:
	/* rs2 */
	and	%l4, 0x1F, %l6		! get rs2
	cmp	%l6, 7			! is it global?
	bg	2f
	nop
	sll	%l6, 3, %l6		! mult by 8 for jmp tbl offset
	set	1f, %l7			! set base of table
	jmpl	%l7 + %l6, %g0		! jump to it
	nop
1:
	ba	.have_both;	add	%g0, %l5, %l5
	ba	.have_both;	add	%g1, %l5, %l5
	ba	.have_both;	add	%g2, %l5, %l5
	ba	.have_both;	add	%g3, %l5, %l5
	ba	.have_both;	add	%g4, %l5, %l5
	ba	.have_both;	add	%g5, %l5, %l5
	ba	.have_both;	add	%g6, %l5, %l5
	ba	.have_both;	add	%g7, %l5, %l5
2:
	mov	%l6, %l7		! swap %g1 and %l6
	mov	%g1, %l6
	mov	%l7, %g1
	mov	%g2, %l7		! save %g2

	restore				! fault window

	sub	%g1, 8, %g1		! rs2 in %g1, sub 8
	sll	%g1, 3, %g1		! mult by 8 for jmp tbl offset
	set	3f, %g2
	jmpl	%g2 + %g1, %g0		! jump to it
	nop
3:
	ba	4f;	mov	%o0, %g2
	ba	4f;	mov	%o1, %g2
	ba	4f;	mov	%o2, %g2
	ba	4f;	mov	%o3, %g2
	ba	4f;	mov	%o4, %g2
	ba	4f;	mov	%o5, %g2
	ba	4f;	mov	%o6, %g2
	ba	4f;	mov	%o7, %g2

	ba	4f;	mov	%l0, %g2
	ba	4f;	mov	%l1, %g2
	ba	4f;	mov	%l2, %g2
	ba	4f;	mov	%l3, %g2
	ba	4f;	mov	%l4, %g2
	ba	4f;	mov	%l5, %g2
	ba	4f;	mov	%l6, %g2
	ba	4f;	mov	%l7, %g2

	ba	4f;	mov	%i0, %g2
	ba	4f;	mov	%i1, %g2
	ba	4f;	mov	%i2, %g2
	ba	4f;	mov	%i3, %g2
	ba	4f;	mov	%i4, %g2
	ba	4f;	mov	%i5, %g2
	ba	4f;	mov	%i6, %g2
	ba	4f;	mov	%i7, %g2
4:
	save				! back to trap window

	add	%g2, %l5, %l5		! rs1 + rs2
	mov	%l6, %g1		! restore %g1
	mov	%l7, %g2		! restore %g2
.have_both:
	/* write it to the writable far */
	set	0x1400, %l6
	sta	%l5, [%l6]ASI_MOD

	/* restore %wim */
	mov	%l3, %wim

	/* set up the locals like sys_trap expects them */
	mov	%tbr, %l4
	srl	%l4, 4, %l4
	and	%l4, 0xFF, %l4
	or	%l4, T_FAULT, %l4
	sethi   %hi(nwin_minus_one), %l6
	ba	sys_trap
	ld      [%l6+%lo(nwin_minus_one)], %l6
	SET_SIZE(data_trap)
#endif /* MFAR2_BUG */

/*
 * Generic system trap handler.
 *
 * Register Usage:
 *	%l0 = trap %psr
 *	%l1 = trap %pc
 *	%l2 = trap %npc
 *	%l3 = %wim
 *	%l4 = trap type
 *	%l5 = CWP
 *	%l6 = nwindows - 1
 *	%l7 = stack pointer
 *
 *	%g4 = scratch
 *	%g5 = lwp pointer
 *	%g6 = FLAG_REG
 *	%g7 = thread pointer
 */

#if defined(lint)

void
sys_trap(void)
{}

void
_sys_trap(void)
{}

#else	/* lint */

	ENTRY_NP(_sys_trap)
	ENTRY_NP(sys_trap)
#ifdef	TRAPTRACE
	!
	! make trace entry - helps in debugging watchdogs
	!
	TRACE_PTR(%l5)			! get trace pointer
	mov	%tbr, %l3
	st	%l3, [%l5 + TRAP_ENT_TBR]
	st	%l0, [%l5 + TRAP_ENT_PSR]
	st	%l1, [%l5 + TRAP_ENT_PC]
	st	%fp, [%l5 + TRAP_ENT_SP]
	st	%g7, [%l5 + TRAP_ENT_G7]
	TRACE_NEXT(%l5, %l3, %l7)	! set new trace pointer
#endif	TRAPTRACE

	!
	! Prepare to go to C (batten down the hatches).
	!

	mov	0x01, %l5		! CWM = 0x01 << CWP
	sll	%l5, %l0, %l5
	mov	%wim, %l3		! get WIM
	btst	PSR_PS, %l0		! test pS
	bz	.st_user		! branch if user trap
	btst	%l5, %l3		! delay slot, compare WIM and CWM

	!
	! Trap from supervisor.
	! We can be either on the system stack or interrupt stack.
	!
	sub	%fp, MINFRAME+REGSIZE, %l7 ! save sys globals on stack

	SAVE_GLOBALS(%l7 + MINFRAME)

.st_cleanglo:
	!
	! Call mmu_getsyncflt to get the synchronous fault status
	! register and the synchronous fault address register stored in
	! the per-CPU structure.
	!
	! The reason for reading these synchronous fault registers now is
	! that the window overflow processing that we are about to do may
	! also cause another fault.
	!
	! Note that mmu_getsyncflt assumes that it can clobber %g1 and %g4.
	!

	btst	T_FAULT, %l4
	bnz	3f
	nop
	CPU_ADDR(%g1, %g4)
	b	2f
	st	%g0, [%g1 + CPU_SYNCFLT_STATUS]
3:
	mov	%o7, %g3		! save %o7 in %g3
	call	mmu_getsyncflt
	nop
	mov	%g3, %o7		! restore %o7.
2:
	!
	! Restore %g7 (THREAD_REG) in case we came in from the PROM or kadb
	!
	CPU_ADDR(%l6, THREAD_REG)		! load CPU struct addr
	ld	[%l6 + CPU_THREAD], THREAD_REG	! load thread pointer

	sethi	%hi(nwin_minus_one), %l6	! re-load NW - 1
	ld	[%l6 + %lo(nwin_minus_one)], %l6

#ifdef TRAPWINDOW
	.global	.st_trapsave
.st_trapsave:
	!
	! store the window at the time of the trap into a static area.
	!
	set	trap_window, %g1
	mov	%wim, %g2
	st	%g2, [%g1+96]
	mov	%psr, %g2
	restore
	st %o0, [%g1   ]; st %o1, [%g1+ 4]; st %o2, [%g1+ 8]; st %o3, [%g1+12]
	st %o4, [%g1+16]; st %o5, [%g1+20]; st %o6, [%g1+24]; st %o7, [%g1+28]
	st %l0, [%g1+32]; st %l1, [%g1+36]; st %l2, [%g1+40]; st %l3, [%g1+44]
	st %l4, [%g1+48]; st %l5, [%g1+52]; st %l6, [%g1+56]; st %l7, [%g1+60]
	st %i0, [%g1+64]; st %i1, [%g1+68]; st %i2, [%g1+72]; st %i3, [%g1+76]
	st %i4, [%g1+80]; st %i5, [%g1+84]; st %i6, [%g1+88]; st %i7, [%g1+92]
	mov	%g2, %psr	! why isn't this "save"?
	nop; nop; nop;		! delay required here?
#endif TRAPWINDOW
.st_cpusave:
	st	%fp, [%l7 + MINFRAME + SP*4]	! stack pointer
	st	%l0, [%l7 + MINFRAME + PSR*4]	! psr
	st	%l1, [%l7 + MINFRAME + PC*4]	! pc
	! st	%l2, [%l7 + MINFRAME + nPC*4]	! npc - moved to delay slot.

	!
	! If we are in last trap window, all windows are occupied and
	! we must do window overflow stuff in order to do further calls
	!
	btst	%l5, %l3			! retest ((CWM & WIM) == 0)
	bz	.st_have_window			! if (true) no overflow
	st	%l2, [%l7 + MINFRAME + nPC*4]	! npc, delay slot
	b	.st_sys_ovf
	nop				! (possible) delay slot

.st_user:
	!
	! Trap from user. Save user globals and prepare system stack.
	! Test whether the current window is the last available window
	! in the register file (CWM == WIM).
	!
	CPU_ADDR(%l6, %l7)		! load CPU struct addr to %l6 using %l7
	ld	[%l6 + CPU_THREAD], %l6 ! load thread pointer
	ld	[%l6 + T_STACK], %l7	! %l7 is lwp's kernel stack
	SAVE_GLOBALS(%l7 + MINFRAME)
	SAVE_OUTS(%l7 + MINFRAME)

	!
	! Call mmu_getsyncflt to get the synchronous fault status
	! register and the synchronous fault address register stored in
	! the per-CPU structure.
	!
	! The reason for reading these synchronous fault registers now is
	! that the window overflow processing that we are about to do may
	! also cause another fault.
	!
	! Note that mmu_getsyncflt assumes that it can clobber %g1 and %g4.
	!

	btst	T_FAULT, %l4
	bnz	2f
	nop
	CPU_ADDR(%g1, %g4)
	b	1f
	st	%g0, [%g1 + CPU_SYNCFLT_STATUS]
2:
	mov	%o7, %g3		! save %o7 in %g3
	call	mmu_getsyncflt
	nop
	mov	%g3, %o7		! restore %o7.
1:

	mov	%l6, THREAD_REG		! finally move thread pointer to global
	mov	1, FLAG_REG
	ld	[%l6 + T_LWP], %g5	! put kt's lwp in %g5
	sethi	%hi(nwin_minus_one), %l6 ! re-load NW - 1
	ld	[%l6 + %lo(nwin_minus_one)], %l6
	st	%l0, [%l7 + MINFRAME + PSR*4] ! psr
	st	%l1, [%l7 + MINFRAME + PC*4] ! pc
	st	%l2, [%l7 + MINFRAME + nPC*4] ! npc

.st_user_lastwin:
	!
	! If we are in last trap window, all windows are occupied and
	! we must do window overflow stuff in order to do further calls
	!
	sethi	%hi(winmask), %g3
	ld	[%g3 + %lo(winmask)], %g3

	btst	%l5, %l3		! if ((CWM & WIM) == 0)
	bz	1f			!	no overflow
	clr	[%g5 + PCB_WBCNT]	! delay slot, *(save buffer) = 0

	not	%l5, %g2		! UWM = ~CWM
	andn	%g2, %g3, %g2
	b	.st_user_ovf		! overflow
	srl	%l3, 1, %g1		! ror(WIM, 1, NW)
1:
	!
	! Compute the user window mask (lwp_pcb.pcb_uwm), which is a mask of
	! window which contain user data. It is all the windows "between"
	! CWM and WIM.
	!
	subcc	%l3, %l5, %g1	! if (WIM >= CWM)
	bneg,a	2f		!	lwp_pcb.pcb_uwm = (WIM-CWM)&~CWM
	sub	%g1, 1, %g1	! else
2:				!	lwp_pcb.pcb_uwm = (WIM-CWM-1)&~CWM
	bclr	%l5, %g1
	andn	%g1, %g3, %g1
	st	%g1, [%g5 + PCB_UWM]

.st_have_window:
	!
	! The next window is open.
	!
	mov	%l7, %sp		! setup previously computed stack
	!
	! Process trap according to type
	!
	btst	T_INTERRUPT, %l4	! interrupt
	bnz	_interrupt
	cmp	%l4, T_SYSCALL		! syscall
	be	.syscall
	cmp	%l4, T_OSYSCALL		! bin compat syscall
	be	.syscall
	btst	T_FAULT, %l4		! fault

fixfault:
	bnz,a	.fault
	bclr	T_FAULT, %l4
	cmp	%l4, T_FP_EXCEPTION	! floating point exception
	be	_fp_exception
	cmp	%l4, T_FLUSH_WINDOWS	! flush user windows to stack
	bne	1f
	wr	%l0, PSR_ET, %psr	! enable traps

	!
	! Flush windows trap.
	!
	call	flush_user_windows	! flush user windows
	nop
	!
	! Don't redo trap instruction.
	!
	ld	[%sp + MINFRAME + nPC*4], %g1
	st	%g1, [%sp + MINFRAME + PC*4]	! pc = npc
	add	%g1, 4, %g1
	b	_sys_rtt
	st	%g1, [%sp + MINFRAME + nPC*4] ! npc = npc + 4

1:
	!
	! All other traps. Call C trap handler.
	!
	mov	%l4, %o0		! trap(t, rp)
	clr	%o2			!  addr = 0
	clr	%o3			!  be = 0
	mov	S_OTHER, %o4		!  rw = S_OTHER
	call	trap			! C trap handler
	add	%sp, MINFRAME, %o1
	b	_sys_rtt		! return from trap
	nop				! (possible) delay slot
	SET_SIZE(sys_trap)

/*
 * Sys_trap overflow handling.
 * Psuedo subroutine returns to .st_have_window.
 */
.st_sys_ovf:
	!
	! Overflow from system.
	! Determine whether the next window is a user window.
	! If lwp->lwp_pcb->pcb_uwm has any bits set, then it is a user
	! which must be saved.
	!
#ifdef PERFMETER
	sethi	%hi(overflowcnt), %g5
	ld	[%g5 + %lo(overflowcnt)], %g2
	inc	%g2
	st	%g2, [%g5 + %lo(overflowcnt)]
#endif PERFMETER
	ld	[THREAD_REG + T_LWP], %g5
	tst	%g5			! lwp == 0 for kernel threads
	bz	1f			! skip uwm checking when lwp == 0
	nop

	ld	[%g5 + PCB_UWM], %g2	! if (lwp_pcb.pcb_uwm)
	tst	%g2			!	user window
	bnz	.st_user_ovf
	.empty
1:
	srl	%l3, 1, %g1		! WIM = %g1 = ror(WIM, 1, NW)
	!
	! Save supervisor window. Compute the new WIM and change current window
	! to the window to be saved.
	!
	sll	%l3, %l6, %l3		! %l6 == NW-1
	or	%l3, %g1, %g1
	save				! get into window to be saved
	mov	%g1, %wim		! install new WIM

.st_stack_res:
	!
	! Save window on the stack.
	!
	SAVE_WINDOW(%sp)
	b	.st_have_window		! finished overflow processing
	restore				! delay slot, back to original window

.st_user_ovf:
	!
	! Overflow. Window to be saved is a user window.
	! Compute the new WIM and change the current window to the
	! window to be saved.
	!
	! On entry:
	!
	!	%l6 = nwindows - 1
	!	%g1 = ror(WIM, 1)
	!	%g2 = UWM
	!	%g5 = lwp pointer
	!

	sll	%l3, %l6, %l3		! %l6 == NW-1
	or	%l3, %g1, %g1
	bclr	%g1, %g2		! turn off uwm bit for window
	st	%g2, [%g5 + PCB_UWM]	! we are about to save
	save				! get into window to be saved
	mov	%g1, %wim		! install new WIM

	!
	! In order to save the window onto the stack, the stack
	! must be aligned on a word boundary, and the part of the
	! stack where the save will be done must be present.
	! We first check for alignment.
	!
	btst	0x7, %sp		! test sp alignment
	bnz	.st_stack_not_res	! stack misaligned, catch it later
	nop				! (possible) delay slot

	!
	! Branch to code which is dependent upon the particular
	! type of SRMMU module.	 This code will attempt to save
	! the overflowed window onto the stack, without first
	! verifying the presence of the stack.
	!
	! Most of the time the stack is resident in main memory,
	! so we don't verify its presence before attempting to save
	! the window onto the stack.  Rather, we simply set the
	! no-fault bit of the SRMMU's control register, so that
	! doing the save won't cause another trap in the case
	! where the stack is not present.  By checking the
	! synchronous fault status register, we can determine
	! whether the save actually worked (ie. stack was present),
	! or whether we first need to fault in the stack.
	!
	! Other sun4/sun4c trap handlers first probe for the stack, and
	! then, if the stack is present, they store to the stack.
	! This approach CANNOT be used with a multiprocessor system
	! because of a race condition between the time that the
	! stack is probed, and the store to the stack is done, the
	! stack could be stolen by the page daemon.
	!
	! Uses %g1 and %g2
	!
.st_assume_stack_res:
	set	RMMU_FSR_REG, %g1	! clear any old faults out
	lda	[%g1]ASI_MOD, %g0	! of the SFSR.

	lda	[%g0]ASI_MOD, %g2	! turn on no-fault bit in
	or	%g2, MMCREG_NF, %g2	! mmu control register to
	sta	%g2, [%g0]ASI_MOD	! prevent taking a fault.

	SAVE_WINDOW(%sp)		! try to save reg window

	andn	%g2, MMCREG_NF, %g2	! turn off no-fault bit
	sta	%g2, [%g0]ASI_MOD

	set	RMMU_FAV_REG, %g2
	lda	[%g2]ASI_MOD, %g2	! read SFAR
	lda	[%g1]ASI_MOD, %g1	! read SFSR

	btst    SFSREG_FAV, %g1         ! did a fault occurr?
	bz,a	.st_have_window
	restore				! delay slot, back to original window

	!
	! A fault occurred, so the stack is not resident.
	!
.st_stack_not_res:
	!
	! User stack is not resident, save in u area for processing in sys_rtt.
	!
	ld	[%g5 + PCB_WBCNT], %g1
	sll	%g1, 2, %g1		! convert to spbuf offset

	add	%g1, %g5, %g2
	st	%sp, [%g2 + PCB_SPBUF]	! save sp in %g1 + curthread + PCB_SPBUF
	sll	%g1, 4, %g1		! convert wbcnt to pcb_wbuf offset

	add	%g1, %g5, %g2
	add	%g2, PCB_WBUF, %g2
	SAVE_WINDOW(%g2)
	srl	%g1, 6, %g1		! increment lwp->lwp_pcb->pcb_wbcnt
	add	%g1, 1, %g1
	st	%g1, [%g5 + PCB_WBCNT]
	b	.st_have_window		! finished overflow processing
	restore				! delay slot, back to original window
	SET_SIZE(_sys_trap)


	DGDEF(_fzero)
	.word	0
	DGDEF(_f0save)
	.word	0
	DGDEF(_fsrsave)
	.word 0

#endif	/* lint */

/*
 * Return from sys_trap routine.
 */

#if defined(lint)

void
lwp_rtt(void)
{}

void
_sys_rtt(void)
{}

#else	/* lint */

	ENTRY_NP(lwp_rtt)
	ld	[THREAD_REG + T_STACK], %sp
	ld	[%sp + MINFRAME + PSR*4], %l0 ! get saved psr
	btst	PSR_PS, %l0		! test pS for return to supervisor
	bnz	_sys_rtt
	nop
	call	lwp_rttchk		! lwp_rttchk(curthread)
	mov	THREAD_REG, %o0

	ALTENTRY(_sys_rtt)
	ld	[%sp + MINFRAME + PSR*4], %l0 ! get saved psr
	btst	PSR_PS, %l0		! test pS for return to supervisor
	bnz	.sr_sup
	mov	%psr, %g1

.sr_user:
	!
	! Return to User.
	! Turn off traps using the current CWP
	! (because we are returning to user).
	! Test for AST for resched. or prof.
	!
	and	%g1, PSR_CWP, %g1	! insert current CWP in old psr
	andn	%l0, PSR_CWP, %l0
	or	%l0, %g1, %l0
	mov	%l0, %psr		! install old psr, disable traps
	nop; nop; nop;			! psr delay

#ifdef	WRITE_UPDATE
	/*  
	 * We (hopefully) guarantee that *all* traps from user mode
	 * get us to this piece of code so that we can properly 
	 * change state information, i.e. PSO, Write-Update. 
	 */
	set	0x01f00a04, %g5		! mxcc_cntrl
	lda     [%g5]0x02, %g1
	or	%g1, 0x40, %g1		! Write-Invalidate
	sta	%g1, [%g5]0x02
#endif	/* WRITE_UPDATE */
	!
	! Check for an AST that's posted to the lwp
	!
	ld	[THREAD_REG + T_LWP], %g5

	ALTENTRY(.sys_rtt_syscall)		! system calls return here
	ldub	[%g5 + LWP_AST], %g1
	tst	%g1
	bz	1f
	ld	[%g5 + PCB_WBCNT], %g3	! delay - user regs been saved?

.doast:
	!
	! Let trap handle the AST.
	!
	or	%l0, PSR_PIL, %o1	! spl8 first to protect CPU base pri
	mov	%o1, %psr		! in case of changed priority (IU bug)
	wr	%o1, PSR_ET, %psr	! turn on traps
	call	splx			! splx()
	mov	%l0, %o0		! delay - pass old %psr to splx()
	mov	T_AST, %o0
	call	trap			! trap(T_AST, rp)
	add	%sp, MINFRAME, %o1
	b	_sys_rtt
	nop				! delay slot

1:
	!
	! If user regs have been saved to the window buffer we must clean it.
	!
	tst	%g3
	bz,a	2f
	ld	[%g5 + PCB_UWM], %l4	! delay slot, user windows in reg file?

	!
	! User regs have been saved into the u area.
	! Let trap handle putting them on the stack.
	!
	or	%l0, PSR_PIL, %o1	! spl8 first to protect CPU base pri
	mov	%o1, %psr		! set priority before enabling (IU bug)
	wr	%o1, PSR_ET, %psr	! turn on traps
	call	splx			! splx()
	mov	%l0, %o0		! delay - pass old %psr to splx()
	mov	T_WIN_OVERFLOW, %o0
	call	trap			! trap(T_WIN_OVERFLOW, rp)
	add	%sp, MINFRAME, %o1
	b	_sys_rtt
	nop				! (possible) delay slot
2:
	!
	! We must insure that the rett will not take a window underflow trap.
	!
	RESTORE_OUTS(%sp + MINFRAME)	! restore user outs
	tst	%l4
	bnz	.sr_user_regs
	ld	[%sp + MINFRAME + PC*4], %l1 ! restore user pc

	!
	! The user has no windows in the register file.
	! Try to get one from his stack.
	!
#ifdef PERFMETER
	sethi	%hi(underflowcnt), %l6
	ld	[%l6, + %lo(underflowcnt)], %l3
	inc	%l3
	st	%l3, [%l6 + %lo(underflowcnt)]
#endif PERFMETER
	sethi	%hi(nwin_minus_one), %l6	! NW-1 for rol calculation
	ld	[%l6 + %lo(nwin_minus_one)], %l6

	mov	%wim, %l3		! get wim
	sll	%l3, 1, %l4		! next WIM = rol(WIM, 1, NW)
	srl	%l3, %l6, %l5		! %l6 == NW-1
	or	%l5, %l4, %l5
	mov	%l5, %wim		! install it

	!
	! In order to restore the window from the stack, the stack
	! must be aligned on a word boundary, and the part of the
	! stack where the save will be done must be present.
	! We first check for alignment.
	!
	btst	0x7, %fp		! test fp alignment
	bz	.sr_assume_stack_res
	nop

	!
	! A user underflow with a misaligned sp.
	! Fake a memory alignment trap.
	!
	mov	%l3, %wim		! restore old wim

.sr_align_trap:
	or	%l0, PSR_PIL, %o1	! spl8 first to protect CPU base pri
	mov	%o1, %psr		! set priority before enabling (IU bug)
	wr	%o1, PSR_ET, %psr	! turn on traps
	call	splx			! splx()
	mov	%l0, %o0		! delay - pass old %psr to splx()
	mov	T_ALIGNMENT, %o0
	call	trap			! trap(T_ALIGNMENT, rp)
	add	%sp, MINFRAME, %o1
	b	_sys_rtt
	nop				! (possible) delay slot

	!
	! Most of the time the stack is resident in main memory,
	! so we don't verify its presence before attempting to restore
	! the window from the stack.  Rather, we simply set the
	! no-fault bit of the SRMMU's control register, so that
	! doing the restore won't cause another trap in the case
	! where the stack is not present.  By checking the
	! synchronous fault status register, we can determine
	! whether the restore actually worked (ie. stack was present),
	! or whether we first need to fault in the stack.
	!
	! Other sun4 trap handlers first probe for the stack, and
	! then, if the stack is present, they restore from the stack.
	! This approach CANNOT be used with a multiprocessor system
	! because of a race condition: between the time that the
	! stack is probed, and the restore from the stack is done, the
	! stack could be stolen by the page daemon.
	!
.sr_assume_stack_res:
	set	RMMU_FSR_REG, %g1	! clear any old faults out
	lda	[%g1]ASI_MOD, %g0	! of the SFSR.

	lda	[%g0]ASI_MOD, %g2	! turn on no-fault bit in
	or	%g2, MMCREG_NF, %g2	! mmu control register to
	sta	%g2, [%g0]ASI_MOD	! prevent taking a fault

	restore
	RESTORE_WINDOW(%sp)		! try to restore reg window
	save

	andn	%g2, MMCREG_NF, %g2	! turn off no-fault bit
	sta	%g2, [%g0]ASI_MOD

	set	RMMU_FAV_REG, %g2
	lda	[%g2]ASI_MOD, %g2	! read SFAR
	lda	[%g1]ASI_MOD, %g1	! read SFSR

	btst    SFSREG_FAV, %g1         ! did a fault occurr?
	bz	.sr_user_regs
	nop

.sr_stack_not_res:
	!
	! Restore area on user stack is not resident.
	! We punt and fake a page fault so that trap can bring the page in.
	!
	mov	%l3, %wim		! restore old wim
	or	%l0, PSR_PIL, %o1	! spl8 first to protect CPU base pri
	mov	%o1, %psr		! set priority before enabling (IU bug)
	wr	%o1, PSR_ET, %psr	! turn on traps
	call	splx			! splx() (preserves %g1, %g2)
	mov	%l0, %o0		! delay - pass old %psr to splx()
	mov	T_DATA_FAULT, %o0
	add	%sp, MINFRAME, %o1
	mov	%g2, %o2		! save fault address
	mov	%g1, %o3		! save fault status
	call	trap			! trap(T_DATA_FAULT,
	mov	S_READ, %o4		!	rp, addr, be, S_READ)
	b	_sys_rtt
	nop				! (possible) delay slot

.sr_user_regs:
	!
	! Fix saved %psr so the PIL will be CPU->cpu_base_pri
	!
	ld	[THREAD_REG + T_CPU], %o1	! get CPU_BASE_SPL
	ld	[%o1 + CPU_BASE_SPL], %o1
	andn	%l0, PSR_PIL, %l0
	or	%o1, %l0, %l0			! fixed %psr

	!
	! User has at least one window in the register file.
	!
	ld	[THREAD_REG + T_LWP], %g5
	ld	[%g5 + PCB_FLAGS], %l3
	ld	[%sp + MINFRAME + nPC*4], %l2 ! user npc

	!
	! check user pc alignment.  This can get messed up either using
	! ptrace, or by using the '-T' flag of ld to place the text
	! section at a strange location (bug id #1015631)
	!
	or	%l1, %l2, %g2
	btst	0x3, %g2
	bz,a	1f
	btst	CLEAN_WINDOWS, %l3
	b	.sr_align_trap
	nop				! (possible) delay slot

1:
	bz,a	3f
	mov	%l0, %psr		! install old PSR_CC

	!
	! Maintain clean windows.
	!
	mov	%wim, %g2		! put wim in global
	mov	0, %wim			! zero wim to allow saving
	mov	%l0, %g3		! put original psr in global
	b	2f			! test next window for invalid
	save
	!
	! Loop through windows past the trap window
	! clearing them until we hit the invlaid window.
	!
1:
	clr	%l1			! clear the window
	clr	%l2
	clr	%l3
	clr	%l4
	clr	%l5
	clr	%l6
	clr	%l7
	clr	%o0
	clr	%o1
	clr	%o2
	clr	%o3
	clr	%o4
	clr	%o5
	clr	%o6
	clr	%o7
	save
2:
	mov	%psr, %g1		! get CWP
	srl	%g2, %g1, %g1		! test WIM bit
	btst	1, %g1
	bz,a	1b			! not invalid window yet
	clr	%l0			! clear the window

	!
	! Clean up trap window.
	!
	mov	%g3, %psr		! back to trap window, restore PSR_CC
	mov	%g2, %wim		! restore wim
	nop; nop;			! psr delay
	RESTORE_GLOBALS(%sp + MINFRAME)	! restore user globals
	clr	%l0			! clear the rest of the window
	clr	%l1
	clr	%l2
	clr	%l3
	clr	%l4
	clr	%l5
	clr	%l6
	clr	%l7
	clr	%o0
	clr	%o1
	clr	%o2
	clr	%o3
	clr	%o4
	clr	%o5
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%o6			! return
	rett	%o7
3:
	RESTORE_GLOBALS(%sp + MINFRAME) ! restore user globals
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l1			! return
	rett	%l2			! delay slot
	!SET_SIZE(something)

.sr_sup:
#ifdef	KSLICE
	!
	! Check for a kernel preemption request
	!
	ld	[THREAD_REG + T_CPU], %g5	
	ldub	[%g5 + CPU_KPRUNRUN], %g5	! get CPU->cpu_kprunrun
	tst	%g5
	bz	2f
	nop					! delay slot

	!
	! Attempt to preempt
	!
	! XXXX Remove this test when realtime people fix the console tip
	! watchdog problem
	!
	sethi	%hi(console_tip_broken), %o0
	ld	[%o0 + %lo(console_tip_broken)], %o0
	tst	%o0
	bnz	1f
	nop

	call	splx			! splx()
	mov	%l0, %o0		! restore original interrupt level

	call	kpreempt
	mov	1, %o0			! indicate asynchronous call
1:
	mov	%psr, %g1		! reload psr
2:
#endif	KSLICE
	!
	! Returning to supervisor.
	! We will restore the trap psr. This has the effect of disabling
	! traps and changing the CWP back to the original trap CWP. This
	! completely restores the PSR (except possibly for the PIL).
	! Kernel code modifying the PSR must mask interrupts and then
	! compare the proposed new PIL to the one in CPU->cpu_base_spl.
	! We only do this for supervisor return since users can't manipulate
	! the psr.
	!
	sethi	%hi(nwindows), %g5
	ld	[%g5 + %lo(nwindows)], %g5	! number of windows

	ld	[%sp + MINFRAME + SP*4], %fp	! get sys sp
	wr	%g1, PSR_ET, %psr		! disable traps, for later
	xor	%g1, %l0, %g2			! test for CWP change
	btst	PSR_CWP, %g2			! watch out for wr %psr
	bz	.sr_samecwp
	mov	%l0, %g3			! delay - save old psr
	!
	! The CWP will be changed. We must save sp and the ins
	! and recompute WIM. We know we need to restore the next
	! window in this case.
	!
! using %g4 here doesn't interfere with fault info. stored in %g4,
! since we are currently returning from the trap.
	mov	%sp, %g4		! save sp, ins for new window
	std	%i0, [%sp +(8*4)]	! normal stack save area
	std	%i2, [%sp +(10*4)]
	std	%i4, [%sp +(12*4)]
	std	%i6, [%sp +(14*4)]
	mov	%g3, %psr		! old psr, disable traps, CWP, PSR_CC
	mov	0x4, %g1		! psr delay, compute mask for CWP + 2
	sll	%g1, %g3, %g1		! psr delay, won't work for NW == 32
	srl	%g1, %g5, %g2		! psr delay
	or	%g1, %g2, %g1
	mov	%g1, %wim		! install new wim
	mov	%g4, %sp		! reestablish sp
	ldd	[%sp + (8*4)], %i0	! reestablish ins
	ldd	[%sp + (10*4)], %i2
	ldd	[%sp + (12*4)], %i4
	ldd	[%sp + (14*4)], %i6
	restore				! restore return window
	RESTORE_WINDOW(%sp)
	b	.sr_out
	save

.sr_samecwp:
	!
	! There is no CWP change.
	! We must make sure that there is a window to return to.
	!
	mov	0x2, %g1		! compute mask for CWP + 1
	sll	%g1, %l0, %g1		! XXX won't work for NW == 32
	srl	%g1, %g5, %g2		! %g5 == NW, from above
	or	%g1, %g2, %g1
	mov	%wim, %g2		! cmp with wim to check for underflow
	btst	%g1, %g2
	bz	.sr_out
	nop
	!
	! No window to return to. Restore it.
	!
	sll	%g2, 1, %g1		! compute new WIM = rol(WIM, 1, NW)
	dec	%g5			! %g5 == NW-1
	srl	%g2, %g5, %g2
	or	%g1, %g2, %g1
	mov	%g1, %wim		! install it
	nop; nop; nop;			! wim delay
	restore				! get into window to be restored
	RESTORE_WINDOW(%sp)
	save				! get back to original window
	!
	! Check the PIL in the saved PSR.  Don't go below CPU->cpu_base_spl
	!
.sr_out:
	ld	[THREAD_REG + T_CPU], %g4
	and	%g3, PSR_PIL, %g1	! check saved PIL
	ld	[%g4 + CPU_BASE_SPL], %g4
	subcc	%g4, %g1, %g4		! form base - saved PIL
	bg,a	1f			! base PIL is greater so
	add	%g3, %g4, %g3		! fix PSR by adding (base - saved) PIL
1:
	mov	%g3, %psr		! restore PSR with correct PIL, CC
	RESTORE_GLOBALS(%sp + MINFRAME) ! restore system globals
	ld	[%sp + MINFRAME + PC*4], %l1 ! delay slot, restore sys pc
	ld	[%sp + MINFRAME + nPC*4], %l2 ! sys npc
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l1			! return to trapped instruction
	rett	%l2			! delay slot
	SET_SIZE(lwp_rtt)

/*
 * System call handler.
 */
	ENTRY_NP(.syscall)
#ifdef	WRITE_UPDATE
	/*
	 * We (hopefully) guarantee that *all* traps from user mode
	 * get us to this piece of code so that we can properly
	 * change state information, i.e. PSO, Write-Update.
	 */
	set	0x01f00a04, %o1		! mxcc_cntrl
	lda	[%o1]0x02, %o0 
	andn	%o0, 0x40, %o0		! (NOT) Write-Invalidate
	sta	%o0, [%o1]0x02 
#endif	/* WRITE_UPDATE */
	! GET_HRTIME(%o2, %o3, %o4, %o5)	! get high res time in %o2/%o3
	ld	[THREAD_REG + T_LWP], %g5	! get LWP pointer
	mov	LWP_SYS, %o4
	stb	%o4, [%g5 + LWP_STATE]		! now in kernel 

	wr	%l0, PSR_ET, %psr	! enable traps (no priority change)
	nop				! psr delay
	mov	%l4, %o0		! trap number (0 or 8)

#if	0
	!
	! Update time in user mode.
	!
	ldd	[%g5 + LWP_STATE_START], %o4	! psr delay
	subcc	%o3, %o5, %o5			! delta = curtime - start time
	subx	%o2, %o4, %o4
	std	%o2, [%g5 + LWP_STATE_START]	! new start time
	ldd	[%g5 + LWP_ACCT_USER], %o2	! time in user
	addcc	%o3, %o5, %o5
	addx	%o2, %o4, %o4
	std	%o4, [%g5 + LWP_ACCT_USER]	! updated time in user
#endif	/* 0 */
	mov	LMS_USER, %o2
	st	%o2, [%g5 + LWP_MS_PREV]
	mov	LMS_SYSTEM, %o2
	st	%o2, [THREAD_REG + T_MSTATE]
	call	syscall			! syscall(rp)
	add	%sp, MINFRAME, %o1	! ptr to reg struct

	!
	! Turn off traps and update time in system call.
	!
	ld	[%sp + MINFRAME + PSR*4], %l0	! get saved psr
	mov	%psr, %g1
	and	%g1, PSR_CWP, %g1		! insert current CWP in old psr
	andn	%l0, PSR_CWP, %l0
	or	%l0, %g1, %l0
	mov	%l0, %psr			! install old psr, disable traps
	ld	[THREAD_REG + T_LWP], %g5	! psr delay -  get LWP pointer
	mov	LMS_SYSTEM, %o2			! psr delay
	st	%o2, [%g5 + LWP_MS_PREV]	! psr delay - set prev state
	mov	LWP_USER, %o2
	stb	%o2, [%g5 + LWP_STATE]		! now in user (or about to be)
	mov	LMS_USER, %o2
	st	%o2, [THREAD_REG + T_MSTATE]	! set new state in thread

#if	0
	GET_HRTIME(%o2, %o3, %o4, %o5)		! get high res time in %o2/%o3
	ldd	[%g5 + LWP_STATE_START], %o4	! time in syscall
	subcc	%o3, %o5, %o5			! delta = curtime - start time
	subx	%o2, %o4, %o4
	std	%o2, [%g5 + LWP_STATE_START]	! new start time
	ldd	[%g5 + LWP_ACCT_SYSTEM], %o2	! time in system
	addcc	%o3, %o5, %o5
	addx	%o2, %o4, %o4
	std	%o4, [%g5 + LWP_ACCT_SYSTEM]	! delay - updated time in system
#endif	/* 0 */
	b	.sys_rtt_syscall
	nop				! (possible) delay slot
	SET_SIZE(.syscall)

#define	ST_OP_SHIFT	21	/* opcode bit that determines ld vs st */

#define GPL_MAX_SPIN	(10 * 1000)
#define	GET_PTE_LOCK(reg1, reg2, reg3)		\
	set	pte_mutex, reg1;		\
1:	ldstub	[reg1 + M_SPINLOCK], reg2;	\
	tst	reg2;				\
	bz	3f;				\
	nop;					\
	set	GPL_MAX_SPIN, reg3;		\
2:	ldub	[reg1 + M_SPINLOCK], reg2;	\
	tst	reg2;				\
	bz	1b;				\
	deccc	reg3;				\
	bz	lock_trouble;			\
	nop;					\
	ba	2b;				\
	nop;					\
3:
#define	CLR_PTE_LOCK(reg)			\
	set	pte_mutex, reg;			\
	stb	%g0, [reg + M_SPINLOCK]

#define PROBE(addr, fsr, scr)					\
	set	RMMU_FSR_REG, fsr;				\
	lda	[fsr]ASI_MOD, fsr;	/* clear fsr */		\
	andn	addr, 0xFFF, scr;	/* mask address */	\
	or	scr, 4 << 8, scr;	/* "entire" probe */	\
	lda	[scr]ASI_FLPR, %g0;	/* do the probe */	\
	set	RMMU_FSR_REG, fsr;				\
	lda	[fsr]ASI_MOD, fsr	/* read fsr */

	ENTRY_NP(lock_trouble)
	wr	%l0, PSR_ET, %psr	! enable traps (no priority change)
	! clear the lock because the panic code may use the hat
	! layer (start_mon_clock -> write_scb_int ...)
	CLR_PTE_LOCK(%o0)
	set	1f, %o0
	call	panic
	nop
1:
	.asciz	"lock not released in fault handler"
	.align	4
	SET_SIZE(lock_trouble)

/*
 * Fault handler.
 */
	ENTRY_NP(.fault)
#ifdef	FIXME
	!
	! FIXME: need to make sure MEMERR_ADDR (or memory error register)
	!	 is the same as coded here.
	!
	! XXX - Enable this code when MEMERR_ADDR fix is in.
	!
	mov	S_EXEC, %o4		! assume execute fault
	cmp	%l4, T_TEXT_FAULT	! text fault?
	be,a	2f
	mov	%l1, %o2		! pc is text fault address
#endif	FIXME
#ifdef	FIXME
	set	MEMERR_ADDR, %g1
	ld	[%g1 + ME_VADDR], %o2	! get data fault address in mem err reg
	ld	[%g1], %g2		! is this a memory error or a fault?
	!
	! FIXME: ER_INTR is defined for sun4 but not sun4c. How about us?
	!
	btst	ER_INTR, %g2
	bz,a	1f			! memory error
	clr	[%g1 + ME_VADDR]	! clear fault address
	!
	! Memory error. Enable traps to let interrupt happen.
	!
	wr	%l0, PSR_ET, %psr
	nop				! psr delay
	b	_sys_rtt			! return from trap
	nop
#endif	FIXME

1:
	!
	! The synchronous fault status register (SFSR) and
	! synchronous fault address register (SFAR) were obtained
	! above by calling mmu_getsyncflt, and have been stored
	! in the per-CPU area.
	!
	! For the call to trap below, move the status reg into
	! %o3, and the fault address into %o2
	!
	CPU_ADDR(%g2, %g4)
	mov	%l1, %o2		! put saved pc in %o2
	ld	[%g2 + CPU_SYNCFLT_STATUS], %o3
	cmp	%l4, T_TEXT_FAULT	! text fault?
	bne,a	2f			! use MFAR if not
	ld	[%g2 + CPU_SYNCFLT_ADDR], %o2
2:

	/*
	 * If the OW bit is set and this is an instruction fault
	 * we need to probe the saved %pc to get the correct fsr
	 * contents.  Probing won't give us the correct AT field,
	 * so we construct it.
	 */
ow_text_fault_ck:
	btst	SFSREG_OW, %o3		! check overwrite bit
	bz	trans_err_ck		! skip if not set
	and	%l4, 0xFF, %g2		! was this a text fault?
	cmp	%g2, T_TEXT_FAULT
	bne	trans_err_ck		! skip if not
	nop

ow_get_lock:
	GET_PTE_LOCK(%g2, %g3, %o0)
ow_probe:
	PROBE(%o2, %g4, %g3)
ow_release_lock:
	CLR_PTE_LOCK(%g2)
ow_set_at:
	! clear AT field and FAV
	andn	%g4, SFSREG_AT | SFSREG_FAV, %g4
	! or in execute
	or	%g4, AT_UEXECUTE << FS_ATSHIFT, %g4
	btst	PSR_PS, %l0		! was this supervisor or user?
	bnz,a	2f			! if supervisor update AT
	or	%g4, AT_SEXECUTE << FS_ATSHIFT, %g4
2:	mov	%g4, %o3		! move to trap() arg

	/*
	 * If the fault type is a translation error, probe the
	 * FAR and reexecute the instruction if the new fault
	 * type is not a translation error.
	 */
trans_err_ck:
	and	%o3, SFSREG_FT, %g2
	cmp	%g2, FT_TRANS
	bne	inv_err_ck
	nop

te_get_lock:
	GET_PTE_LOCK(%g2, %g3, %o0)
te_probe:
	PROBE(%o2, %g4, %g3)
te_release_lock:
	CLR_PTE_LOCK(%g2)
te_check_at:
	and	%g4, SFSREG_FT, %g2	! check fault type to see if
	cmp	%g2, FT_TRANS		! the translation error persists
	bne	_sys_rtt		! if it doesn't reexecute the
	nop				! instruction to get correct fsr

	/*
	 * If the fault type is an invalid error, probe the
	 * FAR and reexecute the instruction if the probe
	 * results in nothing being set in the fsr (i.e. a
	 * valid mapping exists).
	 */
inv_err_ck:
	and	%o3, SFSREG_FT, %g2
	cmp	%g2, FT_INVAL
	bne	other_faults
	nop

ie_get_lock:
	GET_PTE_LOCK(%g2, %g3, %o0)
ie_probe:
	PROBE(%o2, %g4, %g3)
ie_release_lock:
	CLR_PTE_LOCK(%g2)

ie_check_fsr:
	tst	%g4			! no fault so reexecute the
	bz	_sys_rtt		!   instruction
	nop
	! if there is a fault, fall through
	! using the original fsr in %o3

other_faults:
	srl	%o3, FS_ATSHIFT, %g2	! Get the access type bits
	and	%g2, FS_ATMASK, %g2
	set	S_READ, %o4		! set to S_READ
	cmp	%g2, AT_UREAD
	be	3f
	nop
	cmp	%g2, AT_SREAD
	be	3f
	nop
	add	%o4, 1, %o4
	cmp	%g2, AT_UWRITE
	be	3f
	nop
	cmp	%g2, AT_SWRITE
	be	3f
	nop
	! Must be an execute cycle
	add	%o4, 1, %o4
3:
	wr	%l0, PSR_ET, %psr	! enable traps (no priority change)
	/*
	 * %o0, %o1 are setup by SYS_TRAP,
	 * %o2 from fav,
	 * %o3 from fsr, and
	 * %o4 from looking at fsr
	 */
	mov	%l4, %o0		! trap(t, rp, addr, fsr, rw)
	call	trap			! C Trap handler
	add	%sp, MINFRAME, %o1
	b	_sys_rtt		! return from trap
	nop				! (possible) delay slot
	SET_SIZE(.fault)

/*
 * Interrupt vector table
 *	all interrupts are vectored via the following table
 *	can't vector directly from scb because window setup hasn't been done
 */
	.section	".data"
	.align	4
	.global _int_vector
_int_vector:
	.word	spurious	! level 0
	.word	.level1		! level 1
	.word	.level2		! level 2,	sbus-1
	.word	.level3		! level 3,	sbus-2
	.word	.level4		! level 4
	.word	.level5		! level 5,	sbus-3
	.word	.level6		! level 6
	.word	.level7		! level 7,	sbus-4
	.word	.level8		! level 8
	.word	.level9		! level 9,	sbus-5
	.word	_level10	! level 10,	cpu_unit: tick timer
	.word	.level11	! level 11,	sbus-6
	.word	.level12	! level 12,	cpu_unit: uart(s)
	.word	.level13	! level 13,	sbus-7
	.word	.level14	! level 14,	cpu_unit: profile timer
	.word	.level15	! level 15,	asynchronous error

	.section	".text"

#endif	/* lint */

/*
 * Generic interrupt handler.
 *	Entry:	traps disabled.
 *		%l4 = T_INTERRUPT ORed with level (1-15)
 *		%l0, %l1, %l2 = saved %psr, %pc, %npc.
 *		%l7 = saved %sp
 *	Uses:
 *		%l4 = interrupt level (1-15).
 *		%l5 = old PSR with PIL cleared (for vme_interrupt)
 *		%l6 = new thread pointer
 */

#if defined(lint)

void
_interrupt(void)
{}

#else	/* lint */

	ENTRY_NP(_interrupt)
#if	defined(DEBUG) && defined(COUNT_INTRS)
	set	int_count, %o7
	and	%l4, T_INT_LEVEL, %o0
	sll	%o0, 2, %o0
	add	%o7, %o0, %o7
	ld	[%o7], %o0
	inc	%o0
	st	%o0, [%o7]
#endif	/* DEBUG && COUNT_INTRS */

	call	intr_get_pend		! remember: traps are disabled.
	nop				! delay slot
	tst	%o0			! got any?
	! bz	.interrupt_ret		! no, the butler did it?
	bnz	1f			! yes, the butler did it?
	nop				! delay slot
	set     int_count, %o7
	ld      [%o7], %o0
	inc     %o0			! int_count[0]++ (spurious)
	st      %o0, [%o7]
1:
	call	intr_clear_pend		! stop pestering me
	and	%l4, T_INT_LEVEL, %o0	! delay slot - sparc level

	and	%l4, T_INT_LEVEL, %l4
	sll	%l4, PSR_PIL_BIT, %g1
	andn	%l0, PSR_PIL, %l5	! compute new psr with proper PIL
	or	%l5, %g1, %l0

	!
	! Hook for mutex_enter().  If mutex_enter() was interrupted after the
	! lock was set, but before the owner was, the FLAG_REG will be zero,
	! and we should set the owner now, into the mutex pointed to by %i0,
	! which was %o0 before the trap.  See mutex_enter() in
	! mach/ml/lock_prim.s.
	!
	and	%l0, PSR_PS, %l6	! make %l6 non-zero if from supervisor
	xor	%l6, PSR_PS, %l6	! make %l6 zero if from supervisor
	orcc	FLAG_REG, %l6, %g0
	bnz	0f			! not from mutex_enter().
	sll	THREAD_REG, MUTEX_PTR_SHIFT, %l6 ! delay - shift out of byte 3
	!
	! Be sure we were in the kernel, and not in the PROM or kadb.
	!
	set	etext, %l3
	cmp	%l1, %l3
	bgeu	0f			! not in the kernel
	mov	1, FLAG_REG		! delay - set flag register non-zero
	!
	! Before fixing the owner of the mutex pointed to by %i0, do a
	! sanity check to be sure this address is mapped and looks like
	! a mutex.  Getting here should be relatively rare.
	!
	btst	3, %i0			! check word alignment
	bnz	intr_mutex_panic
	nop
#if 0
	lda	[%i0]ASI_PM, %l3	! read page map
	srl	%l3, PG_S_BIT, %l3	! get vws (valid, writable, system) bits
        and	%l3, ((PG_V | PG_W | PG_S) >> PG_S_BIT), %l3
	cmp	%l3, ((PG_V | PG_W | PG_S) >> PG_S_BIT)
	bne	intr_mutex_panic	! not (valid, writable, and system)
#endif
	or	%l6, 0xff, %l6		! delay - OR in lock setting
	ld	[%i0 + M_OWNER], %l3	! load the owner field
	cmp	%l3, 0xff		!
	be,a	0f			! lock + NULL, set owner field
	st	%l6, [%i0 + M_OWNER]	! delay set lock owner field
	cmp	%l6, %l3		! otherwise, should have owner + lock
	bne	intr_mutex_panic	! mismatch .. bad lock
	nop
0:

#ifdef	PANIC_IGNORE_LOCKS
	sethi	%hi(panicstr), %l6	! test if panicking
	ld	[%l6 + %lo(panicstr)], %l6
	tst	%l6
	bnz,a	1f			! if NULL, test for lock level
	or	%l0, PSR_PIL, %l0	! delay - mask everthing if panicing
1:
#endif	/* PANIC_IGNORE_LOCKS */

	cmp	%l4, LOCK_LEVEL		! compare to highest thread level
	bl	intr_thread		! process as a separate thread
	ld	[THREAD_REG + T_CPU], %l3	! delay - get CPU pointer

#if	CLOCK_LEVEL != LOCK_LEVEL
	cmp	%l4, CLOCK_LEVEL
#endif
	be	_level10		! go direct for clock interrupt
	ld	[%l3 + CPU_ON_INTR], %l6

	tst	%l6			! hi-priority, anybody else here?
	bz,a	1f			! if not on the stack, don't annul
	ld	[%l3 + CPU_INTR_STACK], %sp	! %sp = cpu->intr_stack
1:	inc	%l6			! cpu->on_intr++
	st	%l6, [%l3 + CPU_ON_INTR]

	!
	! If we just took a memory error we don't want to turn interrupts
	! on just yet in case there is another memory error waiting in the
	! wings. So disable interrupts if the PIL is 15.
	!
	cmp	%g1, PSR_PIL		! level-15?
	bne	2f
	sll	%l4, 2, %l3		! convert level to word offset
somebody_is_mad:

#define	MXCC_IMR	0x01f00000+0x506
#define	LOCAL_LED	0xf02e0000

	/*
	 * XXX Yuck!  We want to *mask* out these silly level-15
	 * asynchronous errors until we know a bit more about exactly
	 * what went wrong!
	 */
	set	MXCC_IMR, %g1
	lduha	[%g1]0x02, %l6		! previous IMR value
	set	(1 << 15), %g1
	or	%l6, %g1, %l6
	set	MXCC_IMR, %g1
	stha	%l6, [%g1]0x02		! updated IMR value

	set	LOCAL_LED, %g1
	stba	%l4, [%g1]0x2f		! led's = PIL

	/*
	 * Get vector for high-priority level.
	 */
2:
	mov	%l0, %psr		! set level (IU bug)
	wr	%l0, PSR_ET, %psr	! enable traps
	set	_int_vector, %g1
	ld	[%g1 + %l3], %l3	! grab vector
	/* TRACEITX(TR_INTR_START) */
	jmp	%l3			! interrupt handler
	nop				! delay slot

/*
 * returning from a "separated" interrupt thread?
 */
.interrupt_ret:
	cmp	%l4, LOCK_LEVEL
	bl	.int_rtt		! slow-int, *is* interrupt thread
	nop				! delay slot

.intr_ret:
	/* TRACEITX(TR_INTR_END) */

	ld	[THREAD_REG + T_CPU], %l3 	! reload CPU pointer
	ld	[%l3 + CPU_SYSINFO_INTR], %g2
	inc	%g2				! cpu_sysinfo.intr++
	st	%g2, [%l3 + CPU_SYSINFO_INTR]

	!
	! Disable interrupts while changing %sp and cpu_on_intr
	! so any subsequent intrs get a precise state.	
	!
	mov	%psr, %g2
	wr	%g2, PSR_ET, %psr		! disable traps
	nop
	ld	[%l3 + CPU_ON_INTR], %l6	! decrement on_intr
	dec	%l6				! psr delay 3
	st	%l6, [%l3 + CPU_ON_INTR]	! store new on_intr
	mov	%l7, %sp			! reset stack pointer
	mov	%g2, %psr			! enable traps
	nop
	b	_sys_rtt			! return from trap
	nop					! psr delay 3

	!
	! interrupt() branches here if the mutex-fixup hook detects a problem.
	!
intr_mutex_panic:
        set	1f, %o0
	mov	%l0, %psr		! set level (IU bug)
	wr	%l0, PSR_ET, %psr	! enable traps
	nop				! psr delay
	call	panic			! psr delay
	nop				! psr delay
1:	.asciz  "interrupt: mutex fixup failed"
	.align  4

/*
 * Handle an interrupt in a new thread.
 *	Entry:	traps disabled.
 *		%l3 = CPU pointer
 *		%l4 = interrupt level
 *		%l0 = old psr with new PIL
 *		%l1, %l2 = saved %psr, %pc, %npc.
 *		%l7 = saved %sp
 *	Uses:
 *		%l4 = interrupt level (1-15).
 *		%l5 = old PSR with PIL cleared (for vme_interrupt)
 *		%l6 = new thread pointer
 */
	! ENTRY_NP(intr_thread)
intr_thread:
	!
	! Get set to run interrupt thread.
	! There should always be an interrupt thread since we allocate one
	! for each level on the CPU, and if we release an interrupt, a new
	! thread gets created.
	!
	ld	[%l3 + CPU_INTR_THREAD], %l6	! interrupt thread pool
#ifdef DEBUG
	tst	%l6
	bnz	2f
	nop
	set	1f, %o0
	mov	%l0, %psr		! set level (IU bug)
	wr	%l0, PSR_ET, %psr	! enable traps
	call	panic
	nop
1:	.asciz	"no interrupt thread"
	.align	4
2:
#endif	DEBUG

	ld	[%l6 + T_LINK], %o2		! unlink thread from CPU's list
	st	%o2, [%l3 + CPU_INTR_THREAD]	! cpu.intr_thread = link;

	!
	! Consider the new thread part of the same LWP so that
	! window overflow code can find the PCB.
	!
	ld	[THREAD_REG + T_LWP], %o2
	st	%o2, [%l6 + T_LWP]

	!
	! Threads on the interrupt thread free list could have state already
	! set to TS_ONPROC, but it helps in debugging if they're TS_FREE
	! Could eliminate the next two instructions with a little work.
	!
	mov	ONPROC_THREAD, %o3
	st	%o3, [%l6 + T_STATE]

	!
	! Push interrupted thread onto list from new thread.
	! Set the new thread as the current one.
	!
	st	THREAD_REG, [%l6 + T_INTR]	! push old thread
	st	%l6, [%l3 + CPU_THREAD]		! set new thread
	mov	%l6, THREAD_REG			! set global curthread register
	ld	[%l6 + T_STACK], %sp		! interrupt stack pointer

	!
	! Initialize thread priority level from intr_pri
	!
	set	intr_pri, %g1
	ldsh	[%g1], %l3		! grab base interrupt priority
	add	%l4, %l3, %l3		! convert level to dispatch priority
	sth	%l3, [THREAD_REG + T_PRI]

.st_flyingleap:
	!
	! Get handler address for level.
	!
	sll	%l4, 2, %l3		! convert level to word offset
	set	_int_vector, %g1
	ld	[%g1 + %l3], %l3	! grab vector
#ifdef	TRAPTRACE
	!
	! make trace entry - helps in debugging watchdogs
	!
	TRACE_PTR(%g1)			! get trace pointer
	set	_trap_last_intr, %g2
	st	%g1, [%g2]		! save last interrupt trace record
	mov	-1, %g2
	st	%g2, [%g1 + TRAP_ENT_TBR]
	st	%l0, [%g1 + TRAP_ENT_PSR]
	st	%l1, [%g1 + TRAP_ENT_PC]
	st	%sp, [%g1 + TRAP_ENT_SP]
	st	%g7, [%g1 + TRAP_ENT_G7]
	ld	[%l7 + MINFRAME + PSR*4], %o1 ! get saved psr
	st	%o1, [%g1 + 0x14]	! put saved psr in trace
	clr	[%g1 + 0x18]
	st	%l6, [%g1 + 0x1c]	! interrupt thread
	TRACE_NEXT(%g1, %o1, %g2)	! set new trace pointer
#endif	TRAPTRACE

	mov	%l0, %psr		! set level (IU bug)
	wr	%l0, PSR_ET, %psr	! enable traps
	nop				! psr delay (jre/bj)
	/* TRACEITX(TR_INTR_START) */

	call	%l3			! interrupt handler
	nop				! delay slot, next instr can be "save"
	SET_SIZE(intr_thread)

	! ENTRY_NP(.int_rtt)
	!
	! return from interrupt - this is return from call above or
	! just jumpped to.
	! %l0-%l4 and %l7 should be the same as they were before the call.
	! Note that intr_passivate(), below, relies on this.
	!
.int_rtt:
#ifdef	TRAPTRACE
	!
	! make trace entry - helps in debugging watchdogs
	!
	mov	%psr, %g1
	wr	%g1, PSR_ET, %psr	! disable traps
	TRACE_PTR(%l5)			! get trace pointer
	set	_trap_last_intr2, %g2
	st	%l5, [%g2]		! save last interrupt trace record
	mov	-2, %g2			! interrupt return
	st	%g2, [%l5 + TRAP_ENT_TBR]
	st	%g1, [%l5 + TRAP_ENT_PSR]
	clr	[%l5 + TRAP_ENT_PC]
	st	%fp, [%l5 + TRAP_ENT_SP]
	st	%g7, [%l5 + TRAP_ENT_G7]
	ld	[THREAD_REG + T_CPU], %g2
	ld	[%g2 + CPU_INTR_ACTV], %g2
	st	%g2, [%l5 + 0x14]	! interrupts active
	clr	[%l5 + 0x18]
	ld	[THREAD_REG + T_INTR], %g2
	st	%g2, [%l5 + 0x1c]	! thread underneath
	TRACE_NEXT(%l5, %o1, %g2)	! set new trace pointer
	wr	%g1, %psr		! enable traps
#endif	TRAPTRACE

	/* TRACEITX(TR_INTR_END) */

	ld	[THREAD_REG + T_CPU], %g1	! get CPU pointer
	ld	[%g1 + CPU_SYSINFO_INTR], %g2
	inc	%g2				! cpu_sysinfo.intr++
	st	%g2, [%g1 + CPU_SYSINFO_INTR]

	!
	! block interrupts to protect the interrupt thread pool.
	! XXX - May be able to avoid this by assigning a thread per level.
	!
	mov	%psr, %l5
	andn	%l5, PSR_PIL, %l5	! mask out old PIL
	or	%l5, LOCK_LEVEL << PSR_PIL_BIT, %l5
	mov	%l5, %psr		! mask all interrupts

	!
	! If there is still an interrupted thread underneath this one,
	! then the interrupt was never blocked or released and the
	! return is fairly simple.  Otherwise jump to intr_thread_exit.
	!
	ld	[THREAD_REG + T_INTR], %g2	! psr delay
	tst	%g2				! psr delay
	bz	intr_thread_exit		! no interrupted thread
	ld	[THREAD_REG + T_CPU], %g1	! delay - load CPU pointer

	!
	! link the thread back onto the interrupt thread pool
	!
	ld	[%g1 + CPU_INTR_THREAD], %l6
	st	%l6, [THREAD_REG + T_LINK]
	st	THREAD_REG, [%g1 + CPU_INTR_THREAD]

	!
	!	Set the thread state to free so kadb doesn't see it
	!
	mov	FREE_THREAD, %l6
	st	%l6, [THREAD_REG + T_STATE]

	!
	! Switch back to the interrupted thread
	!
	st	%g2, [%g1 + CPU_THREAD]
	mov	%g2, THREAD_REG

	b	_sys_rtt		! restore previous stack pointer
	mov	%l7, %sp		! restore %sp

	!
	! An interrupt returned on what was once (and still might be)
	! an interrupt thread stack, but the interrupted process is no longer
	! there.  This means the interrupt must've blocked or called
	! release_interrupt().
	!
	! There is no longer a thread under this one, so put this thread back
	! on the CPU's free list and resume the idle thread which will dispatch
	! the next thread to run.
	!
	! All interrupts are disabled here (except machine checks), but traps
	! are enabled.
	!
	! Entry:
	!	%g1 = CPU pointer.
	!	%l4 = interrupt level (1-15)
	!
intr_thread_exit:
	!
	! Put thread back on the either the interrupt thread list if it is still
	! an interrupt thread, or the CPU's free thread list, if it did a
	! release interrupt.
	!
	ld	[THREAD_REG + T_FLAGS], %l5
	btst	T_INTR_THREAD, %l5		! still an interrupt thread?
	bz	1f				! No, so put back on free list
	mov	1, %o4				! delay

	!
	! This was an interrupt thread, so clear the pending interrupt flag
	! for this level.
	!
	ld	[%g1 + CPU_INTR_ACTV], %o5	! get mask of interrupts active
	sll	%o4, %l4, %o4			! form mask for level
	andn	%o5, %o4, %o5			! clear interrupt flag
	call	intr_set_spl			! set CPU's base SPL level
	st	%o5, [%g1 + CPU_INTR_ACTV]	! delay - store active mask

	!
	! Set the thread state to free so kadb doesn't see it
	!
	mov	FREE_THREAD, %l6
	st	%l6, [THREAD_REG + T_STATE]

	!
	! Put thread on either the interrupt pool or the free pool and
	! call swtch() to resume another thread.
	!
	ld	[%g1 + CPU_INTR_THREAD], %l4	! get list pointer
	st	%l4, [THREAD_REG + T_LINK]
	call	swtch				! switch to best thread
	st	THREAD_REG, [%g1 + CPU_INTR_THREAD] ! delay - put thread on list

	/*
	 * call die(...)?
	 */
	b	.				! swtch() shouldn't return
	nop					! (possible) delay slot
1:
	mov	TS_ZOMB, %l6			! set zombie so swtch will free
	call	swtch				! run next process - free thread
	st	%l6, [THREAD_REG + T_STATE]	! delay - set state to zombie
	SET_SIZE(_interrupt)

#endif	/* lint */

/*
 * Set CPU's base SPL level, based on which interrupt levels are active.
 *	Called at spl7 or above.
 */

#if defined(lint)

void
set_base_spl(void)
{}

#else	/* lint */

	ENTRY_NP(set_base_spl)
	ld	[THREAD_REG + T_CPU], %g1	! load CPU pointer
	ld	[%g1 + CPU_INTR_ACTV], %o5	! load active interrupts mask
intr_set_spl:					! intr_thread_exit enters here
	!
	! Determine highest interrupt level active.  Several could be blocked
	! at higher levels than this one, so must convert flags to a PIL
	! Normally nothing will be blocked, so test this first.
	!
	tst	%o5
	bz	2f				! nothing active
	sra	%o5, 11, %l6			! delay - set %l6 to bits 15-11
	set	_intr_flag_table, %l3
	tst	%l6				! see if any of the bits set
	ldub	[%l3 + %l6], %l6		! load bit number
	bnz,a	1f				! yes, add 10 and we're done
	add	%l6, 11-1, %l6			! delay - add bit number - 1

	sra	%o5, 6, %l6			! test bits 10-6
	tst	%l6
	ldub	[%l3 + %l6], %l6
	bnz,a	1f
	add	%l6, 6-1, %l6

	sra	%o5, 1, %l6			! test bits 5-1
	ldub	[%l3 + %l6], %l6
	!
	! highest interrupt level number active is in %l6
	!
1:
	sll	%l6, PSR_PIL_BIT, %o5		! move PIL into position
2:
	retl
	st	%o5, [%g1 + CPU_BASE_SPL]	! delay - store base priority
	SET_SIZE(set_base_spl)

/*
 * Table that finds the most significant bit set in a five bit field.
 * Each entry is the high-order bit number + 1 of it's index in the table.
 * This read-only data is in the text segment.
 */
_intr_flag_table:
	.byte	0, 1, 2, 2,	3, 3, 3, 3,	4, 4, 4, 4,	4, 4, 4, 4
	.byte	5, 5, 5, 5,	5, 5, 5, 5,	5, 5, 5, 5,	5, 5, 5, 5

#endif	/* lint */

/*
 * int
 * intr_passivate(from, to)
 *	kthread_id_t	from;		interrupt thread
 *	kthread_id_t	to;		interrupted thread
 *
 * Gather state out of partially passivated interrupt thread.
 * Caller has done a flush_windows();
 *
 * RELIES ON REGISTER USAGE IN interrupt(), above.
 * In interrupt(), %l7 contained the pointer to the save area of the
 * interrupted thread.	Now the bottom of the interrupt thread should
 * contain the save area for that register window.
 *
 * Gets saved state from interrupt thread which belongs on the
 * stack of the interrupted thread.  Also returns interrupt level of
 * the thread.
 */

#if defined(lint)

/* ARGSUSED */
int
intr_passivate(kthread_id_t from, kthread_id_t to)
{ return (0); }

#else	/* lint */

	ENTRY_NP(intr_passivate)
	save	%sp, -SA(MINFRAME), %sp ! get a new window
	call	flush_windows		! force register windows to stack
	!
	! restore registers from the base of the stack of the interrupt thread.
	!
	ld	[%i0 + T_STACK], %i2	! get stack save area pointer
	ldd	[%i2 + (0*4)], %l0	! load locals
	ldd	[%i2 + (2*4)], %l2
	ldd	[%i2 + (4*4)], %l4
	ldd	[%i2 + (6*4)], %l6
	ldd	[%i2 + (8*4)], %o0	! put ins from stack in outs
	ldd	[%i2 + (10*4)], %o2
	ldd	[%i2 + (12*4)], %o4
	ldd	[%i2 + (14*4)], %i4	! copy stack/pointer without using %sp
	!
	! put registers into the save area at the top of the interrupted
	! thread's stack, pointed to by %l7 in the save area just loaded.
	!
	std	%l0, [%l7 + (0*4)]	! save locals
	std	%l2, [%l7 + (2*4)]
	std	%l4, [%l7 + (4*4)]
	std	%l6, [%l7 + (6*4)]
	std	%o0, [%l7 + (8*4)]	! save ins using outs
	std	%o2, [%l7 + (10*4)]
	std	%o4, [%l7 + (12*4)]
	std	%i4, [%l7 + (14*4)]	! fp, %i7 copied using %i4

	set	_sys_rtt-8, %o3		! routine will continue in _sys_rtt.
	clr	[%i2 + ((8+6)*4)]	! clear frame pointer in save area
	st	%o3, [%i1 + T_PC]	! setup thread to be resumed.
	st	%l7, [%i1 + T_SP]
	ret
	restore %l4, 0, %o0		! return interrupt level from %l4
	SET_SIZE(intr_passivate)

#endif	/* list */

/*
 * Return a thread's interrupt level.
 * Since this isn't saved anywhere but in %l4 on interrupt entry, we
 * must dig it out of the save area.
 *
 * Caller 'swears' that this really is an interrupt thread.
 *
 * int
 * intr_level(t)
 *	kthread_id_t	t;
 */

#if defined(lint)

/* ARGSUSED */
int
intr_level(kthread_id_t t)
{ return (0); }

#else	/* lint */

	ENTRY_NP(intr_level)
	save	%sp, -SA(MINFRAME), %sp ! get a new window
	call	flush_windows		! force register windows into stack
	ld	[%i0 + T_STACK], %o2	! get stack save area pointer
	ld	[%o2 + 4*4], %i0	! get interrupt level from %l4 on stack
	ret				! return
	restore
	SET_SIZE(intr_level)

#endif	/* lint */


/*
 * Spurious trap... 'should not happen'
 * %l4 - processor interrupt level
 * %l3 - interrupt handler address
 */
#if defined(lint)

void
spurious(void)
{}

#else	/* lint */

	ENTRY_NP(spurious)
	set	1f, %o0
	call	printf
	mov	%l4, %o1
	b	.interrupt_ret
	nop				! (possible) delay slot
	SET_SIZE(spurious)

	.section	".data"
1:	.asciz	"spurious interrupt at processor level %d\n"
	.section	".text"

/*
 * SBINTR: SBus interrupt
 *	if no sbus int pending, drop out bottom
 *	if anyone on sbus list claims it, branch out
 *	set parameters for "spurious sbus level LEVEL" report
 */
#define	SBINTR(LEVEL)							\
	call	sbus_intr;		/* We can forget us now! */	\
	mov	LEVEL, %o0;		/* delay slot - sbus-level */	\
	b       .interrupt_ret;         /* all done! */                 \
	nop;                            /* delay slot */

#define	CPUINTR(LEVEL)							\
	call	cpu_intr;		/* do accumulated softcalls */	\
	mov	LEVEL, %o0;		/* delay slot */		\
	b	.interrupt_ret;		/* all done! */			\
	nop;				/* delay slot */

/*
 * there's a horrible race here that we just can't cure!
 * basically, zs_asm_intr has to clear the chip,
 * and then we have to clear the IPR - cause it's not latched anywhere.
 */
#define	BBINTR(LEVEL)							\
	call	slow_intr;		/* slowbus interrupt */		\
	mov	LEVEL, %o0;		/* delay slot */		\
	call	intr_clear_pend;	/* gotta clean up after bbc */	\
	mov	LEVEL, %o0;		/* delay slot */		\
	b	.interrupt_ret;		/* all done! */			\
	nop;				/* delay slot */

/*
 * Level 1, softint() processing
 */
	ENTRY_NP2(.level1, _level1)
	CPUINTR(1)
	SET_SIZE(.level1)
/*
 * Level 2, SBus level 1
 */
	ENTRY_NP(.level2)
	SBINTR(1)
	SET_SIZE(.level2)
/*
 * Level 3, SBus level 2
 */
	ENTRY_NP(.level3)
	SBINTR(2)
	SET_SIZE(.level3)
/*
 * Level 4, out of the blue?
 */
	ENTRY_NP(.level4)
	CPUINTR(4)
	SET_SIZE(.level4)
/*
 * Level 5, SBus level 3
 */
	ENTRY_NP(.level5)
	SBINTR(3)
	SET_SIZE(.level5)
/*
 * Level 6, out of the blue?
 */
	ENTRY_NP(.level6)
	CPUINTR(6)
	SET_SIZE(.level6)
/*
 * Level 7, from SBus level 4
 */
	ENTRY_NP(.level7)
	SBINTR(4)
	SET_SIZE(.level7)
/*
 * Level 8, out of the blue?
 */
	ENTRY_NP(.level8)
	CPUINTR(8)
	SET_SIZE(.level8)
/*
 * Level 9, from SBus level 5
 */
	ENTRY_NP(.level9)
	SBINTR(5)
	SET_SIZE(.level9)
/*
 * Level 10, from cpu_unit: tick timer
 * for now, we use _level10 instead!
 */

/*
 * Level 11, from SBus level 6
 */
	ENTRY_NP(.level11)
	SBINTR(6)
	SET_SIZE(.level11)
/*
 * Level 12, from cpu_unit: uart
 */
	ENTRY_NP(.level12)
	BBINTR(12)
	SET_SIZE(.level12)
/*
 * Level 13, from SBus level 7
 */
	ENTRY_NP(.level13)
	SBINTR(7)
	SET_SIZE(.level13)
/*
 * Level 14, from cpu_unit: profile timer
 */
	ENTRY_NP(.level14)
	call	level14_handler
	nop
	b	.interrupt_ret
	nop
	/* CPUINTR(14); */
	SET_SIZE(.level14)
/*
 * Level 15, asynchronous error
 */
	ENTRY_NP(.level15)
	call	level15_handler		! I wonder, will we make it?
	nop				! delay slot
	b	.interrupt_ret		! could use .int_rtt here.
	nop				! (possible) delay slot
	SET_SIZE(.level15)

/*
 * LED data for front-panel light.
 * NOTE: pattern is sampled at 100hz.
 */
	.section	".data"
	.type	.led, #object
.led:
	! LEDPAT
	.byte	0x7e, 0x7e
	.byte	0x7e, 0xbd
	.byte	0xbd, 0xbd
	.byte	0xdb, 0xdb
	.byte	0xdb, 0xe7
	.byte	0xe7, 0xe7
	.byte	0xdb, 0xdb
	.byte	0xdb, 0xbd
	.byte	0xbd, 0xbd	! end of LEDPAT
	.byte	0		! LEDCNT - current count of ticks
	.byte	0		! LEDPTR - offset in pattern
	.byte	33		! LEDTICKS - update frequency

LEDPAT =	0
LEDPATCNT =	18
LEDCNT =	18
LEDPTR =	19
LEDTICKS =	20

	.section	".text"
/*
 * This code assumes that the real time clock interrupts 100 times
 * per second, for SUN4M we call hardclock at that rate.
 */
	.section	".bss"
	.global	clk_intr
	.align	4
clk_intr:
	.skip 4

#if	0
/*
 * REORGANIZATION NOTE:
 *	level 10 hardint should be handled
 *	by the "real time clock driver", which
 *	should be linked into the level-10
 *	onboard vector. In turn, it should
 *	trigger the LED update either by directly
 *	calling the "led display driver" or by
 *	pending a level-10 software interrupt.
 *	The softint route is more general.
 *	Making these separate device modules
 *	will make it easier to work with possible
 *	alternate implementations (like different
 *	numbers of LEDs, or different clock chips).
 *
 *	Not Yet, tho.
 */
#endif

/*
 * BW Interrupt Table - Misc Interrupt assignment (bit masks)
 */
#define	INTTABLE_PROFILE	(1 << 0)
#define	INTTABLE_TICK		(1 << 1)
#define	INTTABLE_MQH_CE		(1 << 2)
#define	INTTABLE_MQH_UCE	(1 << 3)
#define	INTTABLE_MQH_BOTH	(1 << 4)
#define	INTTABLE_SBI		(1 << 5)

/*
 * Level 10 clock interrupt - entered with traps disabled
 * May swtch to new stack.
 *
 * On entry:  traps disabled.
 *	%l3 = CPU pointer
 *	%l4 = interrupt level throughout.  intr_passivate() relies on this.
 *	%l7 = saved %sp
 *
 * Register Usage:
 *	%g1 - %g3 = scratch
 *	%l0 = new %psr
 *	%l1, %l2 = %pc, %npc
 *	%l5 = scratch
 *	%l6 = clock thread pointer
 */
	ENTRY_NP(_level10)
	call	intr_get_table		! requesting devices
	clr	%o0			! delay slot - pseudo level
	and	%o0, INTTABLE_TICK, %o0 ! check to see if it's us
					! anybody home? (assume it was ok?)
	/*
	 * now we'll clean up a bit
	 */
	mov	%o0, %o1		! mask: just tick timer
	call	intr_clear_table	! We can forget it now!
	mov	%g0, %o0		! delay slot - pseudo level
	call	intr_tick_getlimit	! to clear limit bit
	nop				! delay slot

	set	.led, %l5
	btst	PSR_PS, %l0		! user mode? (i.e. not idle)
	bz	4f			! from user, THREAD_REG not valid
	nop

	!
	! Check if executing in the idle loop.
	!
	ld	[THREAD_REG + T_CPU], %g1
	ld	[%g1 + CPU_IDLE_THREAD], %g1
	cmp	THREAD_REG, %g1		! curthread == cpu->idle?
	beq	1f			! idle, update LEDs
	nop
4:
	ldub	[%l5 + LEDCNT], %g1
	subcc	%g1, 1, %g1		! cnt--;
	bge,a	3f			! not zero, don't write LEDs
	stb	%g1, [%l5 + LEDCNT]	! delay, annul store of zero
1:
	ldub	[%l5 + LEDTICKS], %g1
	stb	%g1, [%l5 + LEDCNT]	! cnt = ticks; 

	ldub	[%l5 + LEDPTR], %g1
	ldub	[%l5 + %g1], %g2
	subcc	%g1, 1, %g1		! ptr--;
	bneg,a	2f
	mov	LEDPATCNT-1, %g1	! delay, annul ptr=patcnt;
2:
	stb	%g1, [%l5 + LEDPTR]
	call	intr_bb_led_set		! led = pattern[ptr];
	mov	%g2, %o0
3:
	sethi	%hi(hrtimestamp), %g2
	ld	[%lo(hrtimestamp) + %g2], %g3
	inc	%g3				! clk_intr++
	st	%g3, [%lo(hrtimestamp) + %g2]

	sethi	%hi(clk_intr), %g2
	ld	[%lo(clk_intr) + %g2], %g3
	inc	%g3				! clk_intr++
	st	%g3, [%lo(clk_intr) + %g2]

	ld	[THREAD_REG + T_CPU], %g1	! get CPU pointer
	ld	[%g1 + CPU_SYSINFO_INTR], %g2	! cpu_sysinfo.intr++
	inc	%g2
	st	%g2, [%g1 + CPU_SYSINFO_INTR]

	!
	! Try to activate the clock interrupt thread.  Set the t_lock first.
	!
	sethi	%hi(clock_thread), %g2
	ld	[%g2 + %lo(clock_thread)], %l6	! clock thread pointer
	ldstub	[%l6 + T_LOCK], %o0	! try to set clock_thread->t_lock
	tst	%o0
	bnz	9f			! clock already running
	ld	[%l6 + T_STATE], %o0	! delay - load state

	!
	! Check state.	If it isn't TS_FREE (FREE_THREAD), it must be blocked
	! on a mutex or something.
	!
	cmp	%o0, FREE_THREAD
	bne,a	9f			! clock_thread not idle
	clrb	[%l6 + T_LOCK]		! delay - release the lock

	!
	! Consider the clock thread part of the same LWP so that window
	! overflow code can find the PCB.
	!
	ld	[THREAD_REG + T_LWP], %o0
	mov	ONPROC_THREAD, %o1	! set running state
	st	%o0, [%l6 + T_LWP]
	st	%o1, [%l6 + T_STATE]

	!
	! Push the interrupted thread onto list from the clock thread.
	! Set the clock thread as the current one.
	!
	st	%l7, [THREAD_REG + T_SP]	! mark stack
	st	THREAD_REG, [%l6 + T_INTR]	! point clock at old thread
	st	%l3, [%l6 + T_CPU]		! set new thread's CPU pointer
	st	%l6, [%l3 + CPU_THREAD]		! point CPU at new thread
	mov	%l6, THREAD_REG			! set curthread register
	ld	[%l6 + T_STACK], %sp		! set new stack pointer

	!
	! Initialize clock thread priority level based on intr_pri
	!
	set	intr_pri, %g1
	ldsh	[%g1], %l5			! grab base priority
	add	LOCK_LEVEL, %l5, %l5
	sth	%l5, [%l6 + T_PRI]

	!
	! Now that we're on the new stack, enable traps and do the trace
	!
	mov	%l0, %psr		! set level (IU bug)
	wr	%l0, PSR_ET, %psr	! enable traps
	ld	[%l7 + MINFRAME + PC*4], %o0 ! psr delay - load pc arg to clock

	/* TRACEITX(TR_INTR_START) */

	!
	! Finally call clock(pc, psr)
	!
	call	clock
	ld	[%l7 + MINFRAME + PSR*4], %o1 ! delay - load psr arg

	/* TRACEITX(TR_INTR_END) */		/* trace interrupt return */

	!
	! On return, we must determine whether the interrupted thread is
	! still pinned or not.	If not, just call swtch().
	! Note %l6 = THREAD_REG = clock_intr
	!
	ld	[%l6 + T_INTR], %l5	! is there a pinned thread?
	tst	%l5
#if	FREE_THREAD != 0	/* Save an instruction */
	mov	FREE_THREAD, %o0	! use reg since FREE not 0
	bz	1f			! nothing pinned - swtch
	st	%o0, [%l6 + T_STATE]	! delay - set thread free
#else
	bz	1f			! nothing pinned - swtch
	clr	[%l6 + T_STATE]		! delay - set thread free
#endif	FREE_THREAD

	st	%l5, [%l3 + CPU_THREAD] ! set CPU thread back to pinned one
	mov	%l5, THREAD_REG		! set curthread register
	clrb	[%l6 + T_LOCK]		! unlock clock_thread->t_lock
	b	_sys_rtt		! return to restore previous stack
	mov	%l7, %sp		! delay - restore %sp

1:
	call	swtch			! swtch() - give up CPU - won't be back
	nop

	!
	! Returning from _level10 without calling clock().
	! Increment clock_pend so clock() will rerun tick processing.
	! Must enable traps before returning to allow sys_rtt to call C.
	!
9:
	mov	%l0, %psr		! set level (IU bug)
	wr	%l0, PSR_ET, %psr	! enable traps
#ifdef TRACE
	nop				! psr delay
	nop				! psr delay
	/* TRACEITX(TR_INTR_START) */	/* trace interrupt (a quick one) */
#endif /* TRACE */

	!
	! On a Uniprocessor like the sun4c, we're protected by SPL level
	! and don't need clock_lock.
	!
#ifdef MP
	set	clock_lock, %l6		! psr delay
	call	lock_set
	mov	%l6, %o0
#endif	MP
	sethi	%hi(clock_pend), %g1	! psr delay (depending on ifdefs)
	ld	[%g1 + %lo(clock_pend)], %o0
	inc	%o0			!  increment clock_pend
	st	%o0, [%g1 + %lo(clock_pend)]
#ifdef MP
	clrb	[%l6]			! clear the clock_lock
#endif	MP
	/* TRACEITX(TR_INTR_END) */	/* trace interrupt return */
	b	_sys_rtt
	nop				! psr delay
	SET_SIZE(_level10)

#endif	/* lint */


/*
 * Level 14 interrupts can be caused by the clock when
 * kernel profiling is enabled. It is handled immediately
 * in the trap window.
 */
#ifdef GPROF

#if defined(lint)

void
test_prof(void)
{}

#else	/* lint */

	ENTRY_NP(test_prof)
	! clear prof_timer limit bit

	CPU_ADDR(%l4, %l3)
	ld	[%l4 + CPU_PROFILING], %l3
	tst	%l3				! no profile struct, just return
	bnz	kprof			
	nop

	b	sys_trap		! do normal interrupt processing
	mov	(T_INTERRUPT | 14), %l4
	SET_SIZE(test_prof)

#endif	/* lint */

#endif GPROF

/*
 * return non-zero if an interrupt is being serviced,
 * otherwise return 0.
 */

#if defined(lint)

int
servicing_interrupt(void)
{ return (0); }

#else	/* lint */

	ENTRY_NP(servicing_interrupt)
	ld	[THREAD_REG + T_FLAGS], %o0
	ld	[THREAD_REG + T_CPU], %o1
	ld	[%o1 + CPU_ON_INTR], %o2	! load 'on interrupt stack' flag
	and	%o0, T_INTR_THREAD, %o0 ! mask interrupt thread flag
	retl
	or	%o0, %o2, %o0		! delay - interrupt thread or on intr
	SET_SIZE(servicing_interrupt)

/*
 * void
 * patch_win_stuff()
 */
	! Find the the number of implemented register windows.
	! The last byte of every trap vector is set to be equal
	! to the number of windows in the implementation minus one.
	!
	! flush_windows() has MAXWIN save/restore pairs.  Since our
	! implementation may be less, we need to no-op an appropriate
	! number of instructions.
	!
	ENTRY_NP(patch_win_stuff)
	mov	%g0, %wim		! note psr has cwp = 0
	sethi	%hi(nwin_minus_one), %g4 ! initialize pointer to nwindows - 1

	save				! decrement cwp, wraparound to NW-1
	mov	%psr, %g1
	and	%g1, PSR_CWP, %g1	! we now have nwindows-1
	restore				! get back to orignal window
	mov	0x2, %wim		! reset initial wim

#if	0
	set	scb, %g2
	mov	256, %g3		! number of trap vectors
0:
	stb	%g1, [%g2 + 15]		! write last byte of trap vectors
	subcc	%g3, 1, %g3		! with nwindows-1
	bnz	0b
	add	%g2, 16, %g2
#endif	0

	st	%g1, [%g4 + %lo(nwin_minus_one)] ! initialize nwin_minus_one

	inc	%g1			! initialize the nwindows variable
	sethi	%hi(nwindows), %g4	! initialzie pointer to nwindows
	st	%g1, [%g4 + %lo(nwindows)] ! initialize nwin_minus_one

	!
	! Now calculate winmask.  0's set for each window.
	!
	dec	%g1
	mov	-2, %g2
	sll	%g2, %g1, %g2
	sethi	%hi(winmask), %g4
	st	%g2, [%g4 + %lo(winmask)]

fix_flush_win:
	sethi	%hi(nwindows), %g1
	ld	[%g1 + %lo(nwindows)], %g1
	set	MAXWIN, %g2
	sub	%g2, %g1, %g1		! MAXWIN - nwindows
	set	NO_OP, %g2		! opcode for a nop
	set	fixnwindows, %g4	! point to first restore instr
	sub	%g4, 4, %g3		! point to last save instruction
1:
	tst	%g1
	bz	2f			! we done?
	dec	%g1
	st	%g2, [%g3]		! nop a save
	st	%g2, [%g4]		! nop a restore
	dec	4, %g3			! point to previous save
	ba	1b
	inc	4, %g4			! point to next restore
2:
	retl
	nop				! delay slot
	SET_SIZE(patch_win_stuff)

#endif	/* lint */

/*
 * Flush all windows to memory, except for the one we entered in.
 * We do this by doing NWINDOW-2 saves then the same number of restores.
 * This leaves the WIM immediately before window entered in.
 * This is used for context switching.
 *
 * This kernel supports up to MAXWIN register windows (currently
 * defined as 12 in sparc/sys/pcb.h).  Below should be exactly
 * MAXWIN - 2 save/restore pairs.  For implementations where the
 * the actual number of windows is less than MAXWIN, "MAXWIN - nwindows"
 * save/restore pairs should be no-op'd.  This is done above where
 * the number of register windows is calculated.  fixwindows identifies
 * the center of the save/restores for the code that writes the no-op's.
 */

#if defined(lint)

void
flush_windows(void)
{}

#else	/* lint */

	ENTRY_NP(flush_windows)
	save	%sp, -WINDOWSIZE, %sp		! 1
	save	%sp, -WINDOWSIZE, %sp		! 2
	save	%sp, -WINDOWSIZE, %sp		! 3
	save	%sp, -WINDOWSIZE, %sp		! 4
	save	%sp, -WINDOWSIZE, %sp		! 5
	save	%sp, -WINDOWSIZE, %sp		! 6
	save	%sp, -WINDOWSIZE, %sp		! 7
	save	%sp, -WINDOWSIZE, %sp		! 8
	save	%sp, -WINDOWSIZE, %sp		! 9
	save	%sp, -WINDOWSIZE, %sp		! 10

	ALTENTRY(fixnwindows)
	restore					! 10
	restore					! 9
	restore					! 8
	restore					! 7
	restore					! 6
	restore					! 5
	restore					! 4
	restore					! 3
	restore					! 2
	ret
	restore					! 1
	SET_SIZE(fixnwindows)
	SET_SIZE(flush_windows)

#endif	/* lint */

/*
 * flush user windows to memory.
 * This is a leaf routine that only wipes %g1, %g2, and %g5.
 * Some callers may depend on this behavior.
 */

#if defined(lint)

void
flush_user_windows(void)
{}

#else	/* lint */

	ENTRY_NP(flush_user_windows)
	ld	[THREAD_REG + T_LWP], %g5
	tst	%g5			! lwp == 0 for kernel threads
	bz	3f			! return immediately when true
	nop
	ld	[%g5 + PCB_UWM], %g1	! get user window mask
	tst	%g1			! do save until mask is zero
	bz	3f
	clr	%g2
1:
	save	%sp, -WINDOWSIZE, %sp
	ld	[%g5 + PCB_UWM], %g1	! get user window mask
	tst	%g1			! do save until mask is zero
	bnz	1b
	add	%g2, 1, %g2
2:
	subcc	%g2, 1, %g2		! restore back to orig window
	bnz	2b
	restore
3:
	retl
	nop
	SET_SIZE(flush_user_windows)

#endif	/* lint */

#if defined(lint)

void
fast_window_flush(void)
{}

#else	/* lint */


	ENTRY_NP(fast_window_flush)

	sethi   %hi(nwin_minus_one), %l6
	ld      [%l6+%lo(nwin_minus_one)], %l6

	mov	%g7, %l7		! save %g7 in %l7
	mov	%l6, %g7		! save NW-1 in %g7
	mov	%g6, %l6
	mov	%g0, %g6
	!
	! create a bit mask that has a bit for each register window.
	! this mask is used to implement a rotate left operation that
	! simulates the operation of a register window restore.
	! 
	sub 	%g0, 1, %l5		! put a minus 1 into %l5
	mov	32, %g1			! number of bits in a word
	add	%g7, 1, %l4		! number of windows
	sub	%g1, %l4, %l4		! right shift -1 by 32 - (NW)
	srl	%l5, %l4, %g1		! bits in number of windows

	mov	1, %l5
	sll	%l5, %l0, %l4		! calculate CWM (1<<CWP)

	mov	%l0, %g5		! save PSR
	!
	! skip over the trap window and the caller's window by rotating
	! the CWM left by 2.
	!	
	sub	%g7, 1, %l5		! nwindows - 2
	srl	%l4, %l5, %l5		! shift CWM right by NW-2
	sll	%l4, 2, %l4		! shift CWM left by 2	
	and	%l4, %g1, %l4		! mask off NW-1 bits
	or	%l4, %l5, %l4		! save CWM in %l4
	!
	! check if there are any registers windows between the CWM
	! and the WIM that are left to be saved.
	!
	andcc	%l4, %l3, %g0		! WIM & CWM
	mov	%g5, %l5		! save %g5 in %l5
	mov	%l0, %g5		! save PSR in %g5
	mov	%g2, %l0		! save %g2 in %l0
	mov	%l4, %g2		! save CWM in %g2
	mov	%g4, %l4		! save %g4 in %l4
	mov	%g1, %g4		! save window bit mask in %g4
	mov	%g3, %l3		! save %g3 in %l3
	bnz,a	.ff_out_ret		! branch if masks are equal
	mov	%g5, %psr		! restore psr to trap window

	restore				! advance to CWP to window to save
	restore				! discard trap and calling window
	!
	! flush user windows to the stack. this is an inlined version
	! of the window overflow code.
	!
	! Most of the time the stack is resident in main memory,
	! so we don't verify its presence before attempting to save
	! the window onto the stack.  Rather, we simply set the
	! no-fault bit of the SRMMU's control register, so that
	! doing the save won't cause another trap in the case
	! where the stack is not present.  By checking the
	! synchronous fault status register, we can determine
	! whether the save actually worked (ie. stack was present),
	! or whether we first need to fault in the stack.
	! Other sun4 trap handlers first probe for the stack, and
	! then, if the stack is present, they store to the stack.
	! This approach CANNOT be used with a multiprocessor system
	! because of a race condition: between the time that the
	! stack is probed, and the store to the stack is done, the
	! stack could be stolen by the page daemon.
	!

	set	RMMU_FSR_REG, %g1	! clear old faults from SFSR
	lda	[%g1]ASI_MOD, %g0


	set	RMMU_CTL_REG, %g1
	lda	[%g1]ASI_MOD, %g3	! turn on no-fault bit in
	or	%g3, MMCREG_NF, %g3	! mmu control register to
	sta	%g3, [%g1]ASI_MOD	! prevent taking a fault.
.ff_ustack_res:
	!
	! advance to the next window to save. if the CWM is equal to
	! the WIM then there are no more windows left. terminate loop
	! and return back to the user.
	!
	std     %l0, [%sp + (0*4)]
	std     %l2, [%sp + (2*4)]
	std     %l4, [%sp + (4*4)]
	std     %l6, [%sp + (6*4)]
	std     %i0, [%sp + (8*4)]
	std     %i2, [%sp + (10*4)]
	std     %i4, [%sp + (12*4)]
	std     %i6, [%sp + (14*4)]

	set	RMMU_FAV_REG, %g3
	lda	[%g3]ASI_MOD, %g0	! read SFAR
	set	RMMU_FSR_REG, %g1
	lda	[%g1]ASI_MOD, %g1	! read SFSR

	btst	MMU_SFSR_FAV, %g1	! did a fault happen?
	bnz	.ff_failed		! terminate loop if fault happened

	mov	%wim, %l3
	srl     %g2, %g7, %l5           ! shift CWM right by NW-1
	sll	%g2, 1, %g2		! shift CWM left by 1	
	and	%g2, %g4, %g2		! mask off NW-1 bits
	or	%g2, %l5, %g2		! new CWM, CWM = mod(CWP+1, NW)
	andcc	%g2, %l3, %g0		! new CWM & WIM
	bz,a	.ff_ustack_res		! continue loop as long as CWM != WIM
	restore				! delay, advance window
.ff_out:

	set	RMMU_CTL_REG, %g1	! turn off no-fault bit
	lda	[%g1]ASI_MOD, %g3
	andn	%g3, MMCREG_NF, %g3
	sta	%g3, [%g1]ASI_MOD

	! restore CWP and set WIM to mod(CWP+2, NW).

	and	%g5, PSR_CWP, %l5	! get CWP from saved PSR
	mov	1, %l4			
	sll	%l4, %l5, %l5		! calculate new WIM
	sub	%g7, 1, %l3		! put NW-2 in %l3
	srl	%l5, %l3, %l4		! mod(CWP+2, NW) == WIM	
	sll	%l5, 2, %l5
	and	%l5, %g4, %l5
	or	%l5, %l4, %l4
	mov	%l4, %wim		! install wim
	mov	%g5, %psr		! restore PSR	
.ff_out_ret:
	nop;nop;nop
	mov	%l7, %g7		! restore %g7
	mov	%l6, %g6		! restore %g6
	mov	%l5, %g5		! restore %g5
	mov	%l4, %g4		! restore %g4
	mov	%l3, %g3		! restore %g3
	mov	%l0, %g2		! restore %g2
	jmp	%l2			! reexecute save
	rett	%l2+4
.ff_failed:
	!
	! The user's stack is not accessable. reset the WIM, and PSR to
	! the trap window. call sys_trap(T_FLUSH_WINDOWS) to do the dirty
	! work.
	!

	set	RMMU_CTL_REG, %g1	! turn off no-fault bit
	lda	[%g1]ASI_MOD, %g3
	andn	%g3, MMCREG_NF, %g3
	sta	%g3, [%g1]ASI_MOD

	mov	%g5, %psr		! restore PSR back to trap window
	nop;nop;nop
	mov	%l7, %g7		! restore %g7
	mov	%l6, %g6		! restore %g6
	mov	%l5, %g5		! restore %g5
	mov	%l4, %g4		! restore %g4
	mov	%l3, %g3		! restore %g3
	mov	%l0, %g2		! restore %g2
	SYS_TRAP(T_FLUSH_WINDOWS);
	SET_SIZE(fast_window_flush)

#endif /* lint */

/*
 * Throw out any user windows in the register file.
 * Used by setregs (exec) to clean out old user.
 * Used by sigcleanup to remove extraneous windows when returning from a
 * signal.
 */

#if defined(lint)

void
trash_user_windows(void)
{}

#else	/* lint */

	ENTRY_NP(trash_user_windows)
	ld	[THREAD_REG + T_LWP], %g5	! constant throughout.
	ld	[%g5 + PCB_UWM], %g1		! get user window mask
	tst	%g1				! user windows?
	bz	3f
	nop					! delay slot

	!
	! There are old user windows in the register file. We disable traps
	! and increment the WIM so that we don't overflow on these windows.
	! Also, this sets up a nice underflow when first returning to the
	! new user.
	!
	! using %g4 here doesn't interfere with fault info stored in %g4,
	! since this routine is not called during the time that the fault
	! info is valid.
	!
	mov	%psr, %g4
	or	%g4, PSR_PIL, %g1	! spl hi to prevent interrupts
	mov	%g1, %psr

	ld	[%g5 + PCB_UWM], %g1	! get user window mask
	clr	[%g5 + PCB_UWM]		! throw user windows away

	sethi	%hi(nwindows), %g5
	ld	[%g5 + %lo(nwindows)], %g5
	dec	%g5

	b	2f
	nop				! delay slot
1:
	srl	%g2, 1, %g3		! next WIM = ror(WIM, 1, NW)
	sll	%g2, %g5, %g2		! %g5 == NW-1
	or	%g2, %g3, %g2
	mov	%g2, %wim		! install wim
	bclr	%g2, %g1		! clear bit from UWM
2:
	tst	%g1			! more user windows?
	bnz,a	1b
	mov	%wim, %g2		! get wim

	ld	[THREAD_REG + T_LWP], %g5
	clr	[%g5 + PCB_WBCNT]	! zero window buffer cnt
	b	splx			! splx and return
	mov	%g4, %o0
3:
	retl
	clr	[%g5 + PCB_WBCNT]	! zero window buffer cnt
	SET_SIZE(trash_user_windows)

/*
 * Clean out register file.
 */
	.type	.clean_windows, #function
.clean_windows:
	CPU_ADDR(%l5, %l4)		! load CPU struct addr to %l5 using %l4
	ld	[%l5 + CPU_THREAD], %l5 ! load thread pointer
	ld	[%l5 + T_LWP], %l5	! load lwp pointer
	ld	[%l5 + PCB_FLAGS], %l4	! set CLEAN_WINDOWS in pcb_flags

	mov	%wim, %l3
	bset	CLEAN_WINDOWS, %l4
	st	%l4, [%l5 + PCB_FLAGS]
	srl	%l3, %l0, %l3		! test WIM bit
	btst	1, %l3
	bnz,a	.cw_out			! invalid window, just return
	mov	%l0, %psr		! restore PSR_CC

	mov	%g1, %l5		! save some globals
	mov	%g2, %l6
	mov	%g3, %l7
	mov	%wim, %g2		! put wim in global
	mov	0, %wim			! zero wim to allow saving
	mov	%l0, %g3		! put original psr in global
	b	2f			! test next window for invalid
	save


	!
	! Loop through windows past the trap window
	! clearing them until we hit the invlaid window.
	!
1:
	clr	%l1			! clear the window
	clr	%l2
	clr	%l3
	clr	%l4
	clr	%l5
	clr	%l6
	clr	%l7
	clr	%o0
	clr	%o1
	clr	%o2
	clr	%o3
	clr	%o4
	clr	%o5
	clr	%o6
	clr	%o7
	save
2:
	mov	%psr, %g1		! get CWP
	srl	%g2, %g1, %g1		! test WIM bit
	btst	1, %g1
	bz,a	1b			! not invalid window yet
	clr	%l0			! clear the window

	!
	! Clean up trap window.
	!
	mov	%g3, %psr		! back to trap window, restore PSR_CC
	mov	%g2, %wim		! restore wim
	nop; nop;			! psr delay
	mov	%l5, %g1		! restore globals
	mov	%l6, %g2
	mov	%l7, %g3
	mov	%l2, %o6		! put npc in unobtrusive place
	clr	%l0			! clear the rest of the window
	clr	%l1
	clr	%l2
	clr	%l3
	clr	%l4
	clr	%l5
	clr	%l6
	clr	%l7
	clr	%o0
	clr	%o1
	clr	%o2
	clr	%o3
	clr	%o4
	clr	%o5
	clr	%o7
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%o6			! return to npc
	rett	%o6 + 4			! delay slot

.cw_out:
	nop				! psr delay
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l2			! return to npc
	rett	%l2 + 4			! delay slot
	SET_SIZE(.clean_windows)

#endif	/* lint */

/*
 * Enter the monitor -- called from console abort
 */

#if defined(lint)

/* ARGSUSED */
void
montrap(void (*func)(void))
{}

#else	/* lint */

	ENTRY_NP(montrap)
	save	%sp, -SA(MINFRAME), %sp ! get a new window
	call	flush_windows		! flush windows to stack
	nop
	call	%i0			! go to monitor
	nop				! delay slot
	ret
	restore
	SET_SIZE(montrap)

#endif	/* lint */

/*
 *	Setup g7 via the CPU data structure
 */
#if defined(lint)

void
set_tbr(void)
{}

#else	/* lint */

	ENTRY_NP(set_tbr)
	mov	%psr, %o1
	or	%o1, PSR_PIL, %o2
	mov	%o2, %psr
	nop
	nop
	mov	%tbr, %o4
	mov	%o0, %tbr
	nop
	nop
	nop
	mov	%o1, %psr	! restore psr
	nop
	nop
	retl
	mov	%o4, %o0	! return value = old tbr
	SET_SIZE(set_tbr)

#endif	/* lint */

/*
 * void
 * reestablish_curthread(void)
 *    - reestablishes the invariant that THREAD_REG contains
 *      the same value as the cpu struct for this cpu (implicit from
 *      where we're running). This is needed for OBP callback routines.
 */

#if defined(lint)

void
reestablish_curthread(void)
{}

#else	/* lint */

	ENTRY_NP(reestablish_curthread)
	CPU_ADDR(%o0, %o1)
	retl
	ld	[%o0 + CPU_THREAD], THREAD_REG
	SET_SIZE(reestablish_curthread)

/*
 * ??what??
 */
	ENTRY_NP(curthread_setup)
	retl
	ld	[%o0 + CPU_THREAD], THREAD_REG
	SET_SIZE(curthread_setup)

/*
 * return the condition codes in %g1
 */
	.type	.getcc, #function
.getcc:
	sll	%l0, 8, %g1		! right justify condition code
	srl	%g1, 28, %g1
1:
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l2			! return, skip trap instruction
	rett	%l2 + 4			! delay slot
	SET_SIZE(.getcc)

/*
 * set the condtion codes from the value in %g1
 */
	.type	.setcc, #function
.setcc:
	sll	%g1, 20, %l5		! mov icc bits to their position in psr
	set	PSR_ICC, %l4		! condition code mask
	andn	%l0, %l4, %l0		! zero the current bits in the psr
	or	%l5, %l0, %l0		! or new icc bits
	mov	%l0, %psr		! write new psr
	nop				! psr delay
	ba	1b
	nop				! psr delay
	SET_SIZE(.setcc)

/*
 * some user has to do unaligned references, yuk!
 * set a flag in the pcb so that when alignment traps happen
 * we fix it up instead of killing the user
 * Note: this routine is using the trap window
 */
	.type	.fix_alignment, #function
.fix_alignment:
	CPU_ADDR(%l5, %l4)		! load CPU struct addr to %l5 using %l4
	ld	[%l5 + CPU_THREAD], %l5 ! load thread pointer
	ld	[%l5 + T_LWP], %l5	! load lwp pointer (pcb is first in lwp)
	ld	[%l5 + PCB_FLAGS], %l4	! get pcb_flags
	bset	FIX_ALIGNMENT, %l4
	ba	1b
	st	%l4, [%l5 + PCB_FLAGS]
	SET_SIZE(.fix_alignment)

#endif	/* lint */

/*
 * Return the current THREAD pointer.
 * This is also available as an inline function.
 */
#if defined(lint)

kthread_id_t
threadp(void)
{ return ((kthread_id_t)0); }

trapvec mon_clock14_vec;
trapvec kclock14_vec;
trapvec kadb_tcode;
trapvec trap_kadb_tcode;
trapvec trap_monbpt_tcode;

#else	/* lint */

	ENTRY_NP(threadp)
	retl
	mov	THREAD_REG, %o0
	SET_SIZE(threadp)

/*
 * Set CPU pointer register (during startup and thread switch).
 */
	ENTRY_NP(set_threadp)
	retl
	mov	%o0, THREAD_REG
	SET_SIZE(set_threadp)

#define	PSR_DISABLE	0xA6

/*
 * This code supports a 'traps disable' operation.
 * Calling this 'trap_psr_et' is a lousy idea, but it's an operation on 'et'.
 *
 * .trap_psr_et
 *	%l0 = psr
 *	%l1 = pc (ta PSR_DISABLE instruction)
 *	%l2 = npc
 */
	ENTRY_NP(.trap_psr_et)
	andcc	%l0, PSR_PS, %g0
	bz	sys_trap		! from user mode, shame on you!
	mov	PSR_DISABLE | T_SOFTWARE_TRAP, %l4	! delay slot
	jmp	%l2			! instruction after 'ta PSR_DISABLE'
	restore				! gets us back out of trap window
	SET_SIZE(.trap_psr_et)

/*
 * The level 14 interrupt vector can be handled by both the
 * kernel and the monitor.  The monitor version is copied here
 * very early before the kernel sets the tbr.  The kernel copies its
 * own version a little later in mlsetup.  They are write proteced
 * later on in kvm_init() when the the kernels text is made read only.
 * The monitor's vector is installed when we call the monitor and
 * early in system booting before the kernel has set up its own
 * interrupts, oterwise the kernel's vector is installed.
 */
	.align	8
	.global mon_clock14_vec, kclock14_vec
mon_clock14_vec:
	SYS_TRAP(0x1e)			! gets overlaid.
kclock14_vec:
	SYS_TRAP(0x1e)			! gets overlaid.

/*
 * Glue code for traps that should take us to the monitor/kadb if they
 * occur in kernel mode, but that the kernel should handle if they occur
 * in user mode.
 */
	.global kadb_tcode
	.global mon_breakpoint_vec

/*
 * tcode to replace trap vectors if kadb steals them away
 */
#define	TCODE_KADB	0xfe
#define	TCODE_MONBPT	0xff

	ENTRY_NP(trap_monbpt_tcode)
	mov	%psr, %l0
	sethi	%hi(trap_mon), %l4
	jmp	%l4 + %lo(trap_mon)
	mov	TCODE_MONBPT, %l4
	SET_SIZE(trap_monbpt_tcode)

	ENTRY_NP(trap_kadb_tcode)
	mov	%psr, %l0
	sethi	%hi(trap_kadb), %l4
	jmp	%l4 + %lo(trap_kadb)
	mov	TCODE_KADB, %l4
	SET_SIZE(trap_kadb_tcode)

/*
 * This code assumes that:
 * 1. the monitor uses trap ff to breakpoint us
 * 2. kadb steals both fe and fd when we call scbsync()
 * 3. kadb uses the same tcode for both fe and fd.
 * Note: the ".align 8" is needed so that the code that copies
 *	the vectors at system boot time can use ldd and std.
 * XXX The monitor shouldn't use the same trap as kadb!
 */
	.align	8
trap_mon:
	btst	PSR_PS, %l0		! test pS
	bnz,a	1f			! branch if kernel trap
	mov	%l0, %psr		! delay slot, restore psr
	b	sys_trap		! user-mode, treat as bad trap
	nop				! delay slot
1:
	nop;nop;nop			! psr delay, plus alignment
mon_breakpoint_vec:
	SYS_TRAP(0xff)			! gets overlaid.

trap_kadb:
	btst	PSR_PS, %l0		! test pS
	bnz,a	1f			! branch if kernel trap
	mov	%l0, %psr		! delay slot, restore psr
	b	sys_trap		! user-mode, treat as bad trap
	nop				! delay slot
1:
	nop;nop;nop			! psr delay, plus alignment
kadb_tcode:
	SYS_TRAP(0xfe)			! gets overlaid.

/*
 * remote debugger interface code
 */
	.common _db_kernel_breakpoint_handler_adr, 4, 4

	ENTRY_NP(_db_kernel_breakpoint_handler)
	set _db_kernel_breakpoint_handler_adr, %l4
	ld	[%l4], %l4
	jmpl	%l4, %g0
	nop
	SET_SIZE(_db_kernel_breakpoint_handler)

	.common _db_kernel_breakpoint_handler_new_adr, 4, 4

	ENTRY_NP(_db_kernel_breakpoint_handler_new)
	set _db_kernel_breakpoint_handler_new_adr, %l4
	ld	[%l4], %l4
	jmpl	%l4, %g0
	nop
	SET_SIZE(_db_kernel_breakpoint_handler_new)

	ENTRY_NP(call_gdb)
	t	0x70
	retl
	nop
	SET_SIZE(call_gdb)

#endif	/* lint */

#if !defined(lint)

/*
 * void
 * .setpsr(state)
 *	int state;
 */
	ENTRY_NP(.setpsr)
	set	PSL_UBITS, %l1
	andn	%l0, %l1, %l0		! clear user bits from %psr
	and	%i0, %l1, %i0		! reduce to maximum permissible(new)
	wr	%i0, %l0, %psr
	!nop				! psr delay
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l2
	rett	%l2 + 4
	SET_SIZE(.setpsr)

#endif	/* lint */

#if defined(lint)
/*
 * These need to be defined somewhere to lint and there is no "hicore.s"...
 */
char etext[1], end[1];
#endif	/* lint*/

/*
 * grrrr... I wish we could use the %oX registers!
 * double check these definitions against intr_misc.s
 */
#define	ASI_BW		0x2f
#define	BW_BASE		0xe0000000	/* CSR */
#define	BW_LOCALBASE	0xfff00000
#define	BWB_LOCALBASE	(BW_LOCALBASE + (1 << 8))
#define	PROF_LIMIT	0x2000

#if !defined(lint)
/*
 * Fast trap - uses trap window, leaves traps disabled.
 * 64-bit usecs-since-boot returned in %g2 and %g3.
 * scale factor available via sysconf() system call.
 *
 * longlong_t
 * .get_timestamp(void)
 * {
 * 	longlong_t wall = 0;
 * 	return (wall);
 * }
 */
	ENTRY_NP(.get_timestamp)
	set	BWB_LOCALBASE+PROF_LIMIT, %g2	/* temporary - xdbus #1 */
	ldda	[%g2]ASI_BW, %g2
	mov	%l0, %psr			! restore psr
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l2
	rett	%l2 + 4
	SET_SIZE(.get_timestamp)

/*
 * Fast trap - uses trap window, leaves traps disabled.
 * 64-bit lwp-usecs-consumed returned in %g2 and %g3.
 * scale factor available via sysconf() system call.
 *
 * hrtimer_t
 * .get_virtime(void)
 * {
 * 	struct cpu *cpu = CPU;
 * 	struct thread *thread = cpu->cpu_thread;
 * 	struct lwp *lwp = thread->t_lwp;
 * 	hrtimer_t ms_state_start = lwp->lwp_mstate.ms_state_start;
 * 	hrtimer_t ms_acct_user = lwp->lwp_mstate.ms_acct[LMS_USER];
 * 	hrtimer_t wall = 0;
 * 	hrtimer_t virtual = (wall - ms_state_start) + ms_acct_user;
 * 	return (virtual);
 * }
 */
	ENTRY_NP(.get_virtime)
	set	BWB_LOCALBASE+PROF_LIMIT, %g2	/* temporary - xdbus #1 */
	ldda	[%g2]ASI_BW, %g2

	CPU_ADDR(%l3, %l4)			! CPU struct ptr to %l3
	ld	[%l3 + CPU_THREAD], %l3		! thread pointer to %l3
	ld	[%l3 + T_LWP], %l4		! lwp pointer to %l4

	/*
	 * Subtract start time of current microstate from time
	 * of day (g2,g3) to get increment for lwp virtual time.
	 */
	ldd	[%l4 + LWP_STATE_START], %l6	! ms_state_start
	subcc	%g3, %l7, %g3
	subx	%g2, %l6, %g2

	/*
	 * Add current value of ms_acct[LMS_USER]
	 */
	ldd	[%l4 + LWP_ACCT_USER], %l6	! ms_acct[LMS_USER]
	addcc	%g3, %l7, %g3
	addx	%g2, %l6, %g2

	mov	%l0, %psr			! restore psr
#ifdef VIKING_BUG_16
	rd	%y, %g0
#endif
	jmp	%l2
	rett	%l2 + 4
	SET_SIZE(.get_virtime)

#endif	/* lint */
