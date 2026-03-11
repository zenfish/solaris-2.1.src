/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *	All rights reserved.
 */

#ifndef _SYS_FPU_GLOBALS_H
#define	_SYS_FPU_GLOBALS_H

#pragma ident	"@(#)globals.h	1.22	92/08/11 SMI"	/* SunOS-4.0 1.11 */

/*
 * Sparc floating-point simulator PRIVATE include file.
 */

#include <sys/types.h>
#include <vm/seg.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*	PRIVATE CONSTANTS	*/

#define	INTEGER_BIAS	   31
#define	SINGLE_BIAS	  127
#define	DOUBLE_BIAS	 1023
#define	EXTENDED_BIAS	16383

/* PRIVATE TYPES	*/

#ifdef DEBUG
#define	PRIVATE
#else
#define	PRIVATE static
#endif

#define	DOUBLE_E(n) (n & 0xfffe)	/* More significant word of double. */
#define	DOUBLE_F(n) (1+DOUBLE_E(n))	/* Less significant word of double. */
#define	EXTENDED_E(n) (n & 0xfffc) /* Sign/exponent/significand of extended. */
#define	EXTENDED_F(n) (1+EXTENDED_E(n)) /* 2nd word of extended significand. */
#define	EXTENDED_G(n) (2+EXTENDED_E(n)) /* 3rd word of extended significand. */
#define	EXTENDED_H(n) (3+EXTENDED_E(n)) /* 4th word of extended significand. */


typedef struct {
	int sign;
	enum fp_class_type fpclass;
	int	exponent;		/* Unbiased exponent	*/
	unsigned significand[4];	/* Four significand word . */
	int	rounded;		/* rounded bit */
	int	sticky;			/* stick bit */
} unpacked;


/* PRIVATE FUNCTIONS */

#ifdef	__STDC__
/* pfreg routines use "physical" FPU registers. */

extern void _fp_read_pfreg (FPU_REGS_TYPE *, unsigned);
extern void _fp_write_pfreg (FPU_REGS_TYPE *, unsigned);

/* vfreg routines use "virtual" FPU registers at *_fp_current_pfregs. */

extern void _fp_read_vfreg (FPU_REGS_TYPE *, unsigned, fp_simd_type *);
extern void _fp_write_vfreg (FPU_REGS_TYPE *, unsigned, fp_simd_type *);

extern enum ftt_type _fp_iu_simulator(fp_simd_type *, fp_inst_type,
			struct regs *, struct rwindow *, struct fpu *);

extern void _fp_unpack(fp_simd_type *, unpacked *, unsigned, enum fp_op_type);
extern void _fp_pack(fp_simd_type *, unpacked *, unsigned, enum fp_op_type);
extern void _fp_unpack_word(fp_simd_type *, unsigned *, unsigned);
extern void _fp_pack_word(fp_simd_type *, unsigned *, unsigned);
extern void fpu_normalize(unpacked *);
extern void fpu_rightshift(unpacked *, unsigned);
extern void fpu_set_exception(fp_simd_type *, enum fp_exception_type);
extern void fpu_error_nan(fp_simd_type *, unpacked *);
extern void unpacksingle(fp_simd_type *, unpacked *, single_type);
extern void unpackdouble(fp_simd_type *, unpacked *, double_type, unsigned);
extern unsigned fpu_add3wc(unsigned *, unsigned, unsigned, unsigned);
extern unsigned fpu_sub3wc(unsigned *, unsigned, unsigned, unsigned);
extern unsigned fpu_neg2wc(unsigned *, unsigned, unsigned);
extern int fpu_cmpli(unsigned *, unsigned *, unsigned);

/* extern void _fp_product(unsigned, unsigned, unsigned *); */

extern enum fcc_type _fp_compare (fp_simd_type *, unpacked *, unpacked *, int);

extern void _fp_add(fp_simd_type *, unpacked *, unpacked *, unpacked *);
extern void _fp_sub(fp_simd_type *, unpacked *, unpacked *, unpacked *);
extern void _fp_mul(fp_simd_type *, unpacked *, unpacked *, unpacked *);
extern void _fp_div(fp_simd_type *, unpacked *, unpacked *, unpacked *);
extern void _fp_sqrt(fp_simd_type *, unpacked *, unpacked *);

extern enum ftt_type	_fp_write_word(caddr_t, unsigned, fp_simd_type *);
extern enum ftt_type	_fp_read_word(caddr_t, int *, fp_simd_type *);
extern enum ftt_type	read_iureg(fp_simd_type *, unsigned, struct regs *,
					struct rwindow *, int *);
#else /* __STDC__ */

extern void _fp_read_pfreg(/* pf, n */);
/*	FPU_REGS_TYPE *pf		Where to put current %fn. */
/*	unsigned n;			Want to read register n. */

extern void _fp_write_pfreg(/* pf, n */);
/*	FPU_REGS_TYPE *pf		Where to get new %fn. */
/*	unsigned n;			Want to read register n. */

/* vfreg routines use "virtual" FPU registers at *_fp_current_pfregs. */

extern void _fp_read_vfreg(/* pf, n, pfpsd */);
/*	FPU_REGS_TYPE *pf		Where to put current %fn. */
/*	unsigned n;			Want to read register n. */

extern void _fp_write_vfreg(/* pf, n, pfpsd */);
/*	FPU_REGS_TYPE *pf		Where to get new %fn. */
/*	unsigned n;			Want to read register n. */

extern enum ftt_type _fp_iu_simulator(/* pinst, pregs, pwindow, pfpu */);
/*	fp_inst_type	pinst;	  FPU instruction to simulate. */
/*	struct regs	*pregs;	  Pointer to PCB image of registers. */
/*	struct rwindow	*pwindow; Pointer to locals and ins. */
/*	struct fpu	*pfpu;	  Pointer to FPU register block. */

extern void _fp_unpack(/* pu, n, type */);
/*	unpacked	*pu;	unpacked result */
/*	unsigned	n;	register where data starts */
/*	fp_op_type	type;	type of datum */

extern void _fp_pack(/* pu, n, type */);
/*	unpacked	*pu;	unpacked result */
/*	unsigned	n;	register where data starts */
/*	fp_op_type	type;	type of datum */

extern void _fp_unpack_word(/* pu, n */);
/*	unsigned	*pu;	unpacked result */
/*	unsigned	n;	register where data starts */

extern void _fp_pack_word(/* pu, n, type */);
/*	unsigned	*pu;	unpacked result */
/*	unsigned	n;	register where data starts */

extern void fpu_normalize(/* pu */);
/*	unpacked	*pu;	unpacked operand and result */

extern void fpu_rightshift(/* pu, n */);
/*	unpacked *pu; unsigned n;	*/
/*	Right shift significand sticky by n bits. */

extern void fpu_set_exception(/* ex */);
/*	enum fp_exception_type ex;	exception to be set in curexcep */

extern void fpu_error_nan(/* pu */);
/*	unpacked *pu; 		Set invalid exception and error nan in *pu */

extern void unpacksingle(/* pu, x */);
/*	unpacked	*pu;	unpacked result */
/*	single_type	x;	packed single */

unpackdouble();			/* pu, x, y */
/*	unpacked	*pu;	unpacked result */
/*	double_type	x;	packed double */
/*	unsigned	y;	*/


extern void _fp_product(/* x, y, z */);
/*	unsigned x, y;		*/
/*	unsigned z[2];		*/
/*	Computes product x * y into *z[2] */

extern enum fcc_type _fp_compare(/* px, py */);

extern unsigned fpu_add3wc(/* pz, x, y, carry */);
extern unsigned fpu_sub3wc(/* pz, x, y, carry */);
extern unsigned fpu_neg2wc(/* pz, x, carry*/);
extern unsigned fpu_cmpli(/* px, py, n */);

extern void _fp_add(/* pfpsd, px, py, pz */);
extern void _fp_sub(/* pfpsd, px, py, pz */);
extern void _fp_mul(/* pfpsd, px, py, pz */);
extern void _fp_div(/* pfpsd, px, py, pz */);
extern void _fp_sqrt(/* pfpsd, px, pz */);

extern enum ftt_type	_fp_write_word(/* caddr_t, value */);
extern enum ftt_type	_fp_read_word(/* caddr_t, pvalue */);
extern enum ftt_type	read_iureg(/* n, pregs, pwindow, pvalue */);

#endif	/* __STDC__ */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_FPU_GLOBALS_H */
