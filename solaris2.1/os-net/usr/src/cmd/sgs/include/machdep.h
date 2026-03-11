/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)machdep.h	1.8	92/07/14 SMI"	/* from SVr4.0 H6.2 load  */

#ifndef	MACHDEP_DOT_H
#define	MACHDEP_DOT_H

/*
 * SPARC machine dependent macros, constants and declarations.
 */

/*
 * Object file macros.
 */
#define	ELF_TARGET_SPARC 1
#define	M_MACH	EM_SPARC
#define	M_CLASS	ELFCLASS32
#define	M_DATA	ELFDATA2MSB

/*
 * Segment boundary.
 */
#ifdef	ELF_SPARC_MAXPGSZ
#define	SEGSIZE		ELF_SPARC_MAXPGSZ
#else
#define	SEGSIZE		0x2000	/* 8k */
#endif

/*
 * Macro to truncate to previous page boundary.
 */
#define	PTRUNC(X)	((X) & ~(_syspagsz - 1))

/*
 * Macro to truncate to previous segment boundary.
 */
#define	STRUNC(X)	((X) & ~(SEGSIZE - 1))

/*
 * Macro to round to next page boundary.
 */
#define	PROUND(X)	(((X) + _syspagsz - 1) & ~(_syspagsz - 1))

/*
 * Macro to round to next segment boundary.
 */
#define	SROUND(X)	(((X) + SEGSIZE - 1) & ~(SEGSIZE - 1))

/*
 * Macro to round to next double word boundary.
 */
#define	DROUND(X)	(((X) + sizeof (double) - 1) & ~(sizeof (double) - 1))

/*
 * General align and round macros.
 */
#define	ALIGN(x, a)		((int)(x) & ~((int)(a) - 1))
#define	ROUND(x, a)		(((int)(x) + ((int)(a) - 1)) & \
				    ~((int)(a) - 1))

/*
 * SPARC instruction encodings - used for procedure linkage table entries.
 */

/*
 * Opcodes:
 */
#define	SAVE		0x81E02000
#define	SAVESP64	0x9DE3BFC0		/* save %sp, -64, %sp */
#define	CALL		0x40000000
#define	SETHI		0x01000000
#define	JMPL		0x81c06000		/* jmpl %g1 + simm13, %g0 */
#define	SETHIG0		0x01000000		/* sethi %hi(val), %g0 */
#define	SETHIG1		0x03000000		/* sethi %hi(val), %g1 */
#define	SETHIG2		0x05000000		/* sethi %hi(val), %g2 */
#define	ORIT		0x82106000		/* or %g1, val, %g1 */
#define	JMPI		0x81c04000		/* jmp %g1, %g0 */
#define	NOP		0x01000000		/* sethi 0, %o0 (nop) */
#define	BA		0x10800000		/* branch always */
#define	BA_A		0x30800000		/* ba,a */
#define	TRAP		0x91d02001		/* breakpoint trap */
#define	MOV07TOG1	0x8210000F		/* mov %o7, %g1 */

/*
 * PLT entry size in bytes.
 */
#define	PLT_ENTRY_SIZE 12

/*
 * Generic bit mask.
 */
#define	MASK(N)	((1 << (N)) -1)

/*
 * Is V in the range supportable in N bits?
 */
#define	IN_RANGE(V, N)  (((-(1 << (N))) < (V)) && ((V) < (1 << (N))))

#endif
