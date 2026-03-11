/*
 *	Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)boot_elf.s	1.10	92/07/14 SMI"

#include	"machdep.h"
#include	"profile.h"
#if	defined(lint)
#include	<sys/types.h>
#include	"rtld.h"
#include	"_elf.h"
#else
#include	<sys/stack.h>

	.file	"boot_elf.s"
	.seg	".text"
#endif

/*
 * We got here because the initial call to a function resolved to a procedure
 * linkage table entry.  That entry did a branch to the first PLT entry, which
 * in turn did a CALL to _elf_rtbndr (refer _elf_plt_init()).
 *
 * the code sequence that got us here was:
 *
 * PLT entry for foo():
 *	sethi	(.-PLT0), %g1			! not changed by rtld
 *	ba,a	.PLT0				! patched atomically 2nd
 *	nop					! patched first
 *
 * Therefore on entry, %i7 has the address of the CALL, which will be added
 * to the offset to the plt entry in %g1 to calculate the plt entry address
 * we must also subtract 4 because the address of PLT0 points to the
 * save instruction before the call.
 *
 * the plt entry is rewritten:
 *
 * PLT entry for foo():
 *	sethi	(.-PLT0), %g1
 *	sethi	%hi(entry_pt), %g1
 *	jmpl	%g1 + %lo(entry_pt), %g0
 */

#if	defined(lint)

static void
_elf_rtbndr(caddr_t pc, unsigned long reloc, Rt_pmap * lm, caddr_t from)
{
	(void) _elf_bndr(pc, reloc, lm, from);
}

#else
	.global	_elf_rtbndr
	.type   _elf_rtbndr, #function
	.align	4

_elf_rtbndr:
	mov	%i7, %o0		! Save callers address (profiling)
	save	%sp, -SA(MINFRAME), %sp	! Make a frame
	mov	%i0, %o3		! Callers address is arg 4
	add	%i7, -0x4, %o0		! %o0 now has address of PLT0
	srl	%g1, 10, %g1		! shift offset set by SETHI
	add	%o0, %g1, %o0		! %o0 has the address of jump slot
	mov	%g1, %o1		! %o1 has offset from jump slot
					! to PLT0 which will be used to
					! calculate plt relocation entry
					! by _elf_bndr
	call	_elf_bndr		! returns function address in %o0
	ld	[%i7 + 8], %o2		! %o2 has ptr to lm
	mov	%o0, %g1		! save address of routine binded
	restore				! how many restores needed ? 2
	jmp	%g1			! jump to it
	restore
	.size 	_elf_rtbndr, . - _elf_rtbndr

#endif


/*
 * Initialize the first plt entry so that function calls go to _elf_rtbndr
 *
 * The first plt entry (PLT0) is:
 *
 *	save	%sp, -64, %sp
 *	call	_elf_rtbndr
 *	nop
 *	address of lm
 */

#if	defined(lint)

void
_elf_plt_init(caddr_t plt, Rt_pmap * lm)
{
	/* LINTED */
	*(unsigned long *)(plt + 0) = (unsigned long) SAVESP64;
	/* LINTED */
	*(unsigned long *)(plt + 4) = CALL | (((unsigned long)_elf_rtbndr -
			((unsigned long)plt)) >> 2);
	/* LINTED */
	*(unsigned long *)(plt + 8) = NOP;
	/* LINTED */
	*(unsigned long *)(plt + 12) = (unsigned long) lm;
}

#else
	.global	_elf_plt_init
	.type	_elf_plt_init, #function
	.align	4

_elf_plt_init:
	save	%sp, -SA(MINFRAME), %sp	! Make a frame
1:
	call	2f
	sethi	%hi((_GLOBAL_OFFSET_TABLE_ - (1b - .))), %l7
2:
	sethi	%hi(SAVESP64), %o0	! Get save instruction
	or	%o0, %lo(SAVESP64), %o0
	or	%l7, %lo((_GLOBAL_OFFSET_TABLE_ - (1b - .))), %l7
	st	%o0, [%i0]		! Store in plt[0]
	iflush	%i0
	add	%l7, %o7, %l7
	ld	[%l7 + _elf_rtbndr], %l7
	inc	4, %i0			! Bump plt to point to plt[1]
	sub	%l7, %i0, %o0		! Determine -pc so as to produce
					! offset from plt[1]
	srl	%o0, 2, %o0		! Express offset as number of words
	sethi	%hi(CALL), %o4		! Get sethi instruction
	or	%o4, %o0, %o4		! Add _elf_rtbndr address
	st	%o4, [%i0]		! Store instruction in plt
	iflush	%i0
	sethi	%hi(NOP), %o0		! Generate nop instruction
	st	%o0, [%i0 + 4]		! Store instruction in plt[2]
	iflush	%i0 + 4
	st	%i1, [%i0 + 8]		! Store instruction in plt[3]
	iflush	%i0 + 8
	ret
	restore
	.size	_elf_plt_init, . - _elf_plt_init
#endif

#ifdef	PROF

/*
 * If the function to which a plt has been bound is within a shared library
 * that is being profiled, then the plt will have jumped here (refer to
 * _elf_plt_cg_write).
 *
 * By referencing the plt we've come from we can extract the symbol index of
 * the function we are calling.  This index and the address of the original
 * caller are passed to _plt_cg_interp which creates a call graph entry for
 * this call.  On return the real function is called.
 *
 * Note, it is possible that the calling plt only had the first and second
 * patches applied before another thread accessed this plt.  If the plt[0]
 * entry isn't what we expect then return back to the plt.
 */

#if	defined(lint)

static void
_elf_plt_cg(int ndx, caddr_t from)
{
	(void) _plt_cg_interp(ndx, from, (caddr_t)0);
}

#else
	.type   _elf_plt_cg, #function
	.align	4

_elf_plt_cg:
	save	%sp, -SA(MINFRAME), %sp	! Make a frame
	mov	%i7, %l0		! Get address of plt we've come from
	ld	[%l0 - 4], %l2		! If plt[0] doesn't contain a move
	set	MOV07TOG1, %l3		!	instruction then we got here
	cmp	%l2, %l3		!	while a profile plt was
	be	1f			!	being written.
	ld	[%l0 + 4], %l1		! Get symbol index from plt[2]
	jmpl	%i7 - 4, %g0		! Return to re-read plt
	restore
1:
	set	0x3fffff, %o2		! Set up a MASK(22) and get symbol
	and	%l1, %o2, %o0		!	index as first argument
	mov	%g1, %o1		! `from' address is second argument
	mov	%g1, %i7		! Set `from' address for return
	call	_plt_cg_interp		! Call interpreter
	mov	%g0, %o2		! `to' address is unused (debugging)
	jmpl	%o0, %g0		! On return, jump to target
	restore
	.size	_elf_plt_cg, . - _elf_plt_cg

#endif
#endif

/*
 * After the first call to a plt, _elf_bndr() will have determined the true
 * address of the function being bound.  The plt is now rewritten so that
 * any subsequent calls go directly to the bound function.  If the library
 * to which the function belongs is being profiled refer to _plt_cg_write.
 *
 * the new plt entry is:
 *
 *	sethi	(.-PLT0), %g1			! constant
 *	sethi	%hi(function address), %g1	! patched second
 *	jmpl	%g1 + %lo(function address, %g0	! patched first
 */

#if	defined(lint)

void
_elf_plt_write(caddr_t pc, unsigned long symval)
{
	/* LINTED */
	*(unsigned long *)(pc + 8) = (JMPL | (symval & MASK(10)));
	/* LINTED */
	*(unsigned long *)(pc + 4) = (SETHIG1 | (symval >> (32 - 22)));
}

#else
	.global	_elf_plt_write
	.type	_elf_plt_write, #function
	.align	4

_elf_plt_write:
	sethi	%hi(JMPL), %o3		! Get jmpl instruction
	and	%o1, 0x3ff, %o2		! Lower part of function address
	or	%o3, %o2, %o3		!	is or'ed into instruction
	st	%o3, [%o0 + 8]		! Store instruction in plt[2]
	iflush	%o0 + 8
	stbar
	srl	%o1, 10, %o1		! Get high part of function address
	sethi	%hi(SETHIG1), %o3	! Get sethi instruction
	or	%o3, %o1, %o3		! Add sethi and function address
	st	%o3, [%o0 + 4]		! Store instruction in plt[1]
	retl
	iflush	%o0 + 4
	.size 	_elf_plt_write, . - _elf_plt_write

#endif

#ifdef	PROF

/*
 * After the first call to a plt, _elf_bndr() will have determined the true
 * address of the function being bound.  If the library to which the function
 * belongs is being profiled then the plt is written to call _elf_plt_cg
 * (which counts the fact that the library was called), and then the real
 * function is called.
 *
 * Note, it is possible that after performing the first and second patch
 * another thread accesses this plt.  Thus _elf_plt_cg() could be called
 * with an incorrect caller (provided by the third patch) and must therefore
 * verify the plt[0] instruction.
 *
 * the new plt entry is:
 *
 *	mov	%o7, %g1			! patched third
 *	call	_elf_plt_cg			! patched second
 *	sethi	<symbol index>, %g0		! patched first
 */

#if	defined(lint)

void
_elf_plt_cg_write(caddr_t pc, int symndx)
{
	/* LINTED */
	*(unsigned long *)(pc + 8) = (NOP | (symndx & MASK(22)));
	/* LINTED */
	*(unsigned long *)(pc + 4) = (CALL | (((unsigned long)&_elf_plt_cg -
					(unsigned long)pc) >> 2));
	/* LINTED */
	*(unsigned long *)pc = (unsigned long)MOV07TOG1;
}

#else
	.global	_elf_plt_cg_write
	.type	_elf_plt_cg_write, #function
	.align	4

_elf_plt_cg_write:
	save	%sp, -SA(MINFRAME), %sp	! Make a frame
1:
	call	2f
	sethi	%hi((_GLOBAL_OFFSET_TABLE_ - (1b - .))), %l7
2:
	sethi	%hi(SETHI), %o0		! Generate a sethi instruction
	or	%o0, %i1, %o0		! Add the symbol index
	st	%o0, [%i0 + 8]		! Store instruction in plt[2]
	iflush	%i0 + 8
	stbar
	or	%l7, %lo((_GLOBAL_OFFSET_TABLE_ - (1b - .))), %l7
	inc	4, %i0			! Bump pc to point to plt[1]
	add	%l7, %o7, %l7
	ld	[%l7 + _elf_plt_cg], %l7
	sub	%l7, %i0, %o0		! Determine -pc so as to produce
					! offset from plt[1]
	srl	%o0, 2, %o0		! Express offset as number of words
	sethi	%hi(CALL), %o4		! Generate a call instruction
	or	%o4, %o0, %o4		! Add _elf_plt_cg offset
	st	%o4, [%i0]		! Store instruction in plt[1]
	iflush	%i0
	stbar
	sethi	%hi(MOV07TOG1), %o0	! Generate move instruction
	or	%o0, %lo(MOV07TOG1), %o0
	st	%o0, [%i0 - 4]		! Store instruction in plt[0]
	iflush	%i0 - 4
	ret
	restore
	.size 	_elf_plt_cg_write, . - _elf_plt_cg_write

#endif
#endif

/*
 * Update a relocation offset, the value is added to any original value
 * in the relocation offset.
 */

#if	defined(lint)

void
_elf_reloc_write(unsigned long * offset, unsigned long value, int textrel)
{
	*offset = *offset + value;
	/* LINTED */
	if (textrel)			/* CSTYLED */
		;			/* iflush instruction */
}

#else
	.global	_elf_reloc_write
	.type	_elf_reloc_write, #function
	.align	4

_elf_reloc_write:
	ld	[%o0], %o3		! Get the original offset contents
	tst	%o2			! Are we relocating in text?
	add	%o3, %o1, %o3		! Add the value
	be	1f
	st	%o3, [%o0]		! Store result back in the offset
 	iflush	%o0			! flush instruction memory
1:
	retl
	nop
	.size	_elf_reloc_write, . - _elf_reloc_write

#endif
