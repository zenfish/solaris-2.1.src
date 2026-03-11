#ident "@(#)m1FlS.c	23.2 91/07/07 LIBSHAPES_DD_MEM1 SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * Shapes depth 1 rectangle fill -- D. DiGiacomo
 */

#include "sh_pr_impl.h"

/* types */
typedef u_long	PIX;

/* left and right shifts */
#define LSL(a,b)	((a) ENDIAN(>>,<<) (b))
#define LSR(a,b)	((a) ENDIAN(<<,>>) (b))

/* op selection */
#define CLR(a,b,c) a
#define XOR(a,b,c) b
#define SET(a,b,c) c

/* unroll control */
#ifndef UN16
#define _UNLOG		3
#define IF16		IFFALSE
#else
#define _UNLOG		4
#define IF16		IFTRUE
#endif

#define _UNROLL		(1 << _UNLOG)
#define _UNMASK		(_UNROLL - 1)

/* generate fill code for one op */
#define FILL1(op) _STMT( \
	/* left and right edge code */ \
	if (lm == 0) \
		goto _CAT(rm_,op); \
_CAT(lm_,op): \
		hloop = h; \
		\
		switch (hs) { \
		case 0: do {	{ MWORD(op,d,lm,bpsl); } \
		case 1:		{ MWORD(op,d,lm,bpsl); } \
		case 2:		{ MWORD(op,d,lm,bpsl); } \
		case 3:		{ MWORD(op,d,lm,bpsl); } \
		case 4:		{ MWORD(op,d,lm,bpsl); } \
		case 5:		{ MWORD(op,d,lm,bpsl); } \
		case 6:		{ MWORD(op,d,lm,bpsl); } \
		case 7:		{ MWORD(op,d,lm,bpsl); } \
		IF16( \
		case 8:		{ MWORD(op,d,lm,bpsl); } \
		case 9:		{ MWORD(op,d,lm,bpsl); } \
		case 10:	{ MWORD(op,d,lm,bpsl); } \
		case 11:	{ MWORD(op,d,lm,bpsl); } \
		case 12:	{ MWORD(op,d,lm,bpsl); } \
		case 13:	{ MWORD(op,d,lm,bpsl); } \
		case 14:	{ MWORD(op,d,lm,bpsl); } \
		case 15:	{ MWORD(op,d,lm,bpsl); } \
		, ) \
			} while ((hloop -= _UNROLL) > 0); \
		} \
		\
_CAT(rm_,op): \
		if (lm = rm) { \
			d = dst + w; \
			rm = 0; \
			goto _CAT(lm_,op); \
		} \
	/* center section */ \
	if (w > 0) { \
		/* recycle SET code for CLR */ \
		op( \
			k = 0; \
			goto u_set; \
		, \
			_FILL_CENTER(XOR) \
		, \
			k = ~0; \
u_set: \
			_FILL_CENTER(SET) \
		) \
	} )

#define	_FILL_CENTER(op) \
		/* special case for x11perf -rect100 */ \
		if (w == 2) { \
			\
			d = dst; \
			switch (hs) { \
			case 0: do {	{ UWORD2(op,d,k,bpsl); } \
			case 1:		{ UWORD2(op,d,k,bpsl); } \
			case 2:		{ UWORD2(op,d,k,bpsl); } \
			case 3:		{ UWORD2(op,d,k,bpsl); } \
			case 4:		{ UWORD2(op,d,k,bpsl); } \
			case 5:		{ UWORD2(op,d,k,bpsl); } \
			case 6:		{ UWORD2(op,d,k,bpsl); } \
			case 7:		{ UWORD2(op,d,k,bpsl); } \
			IF16( \
			case 8:		{ UWORD2(op,d,k,bpsl); } \
			case 9:		{ UWORD2(op,d,k,bpsl); } \
			case 10:	{ UWORD2(op,d,k,bpsl); } \
			case 11:	{ UWORD2(op,d,k,bpsl); } \
			case 12:	{ UWORD2(op,d,k,bpsl); } \
			case 13:	{ UWORD2(op,d,k,bpsl); } \
			case 14:	{ UWORD2(op,d,k,bpsl); } \
			case 15:	{ UWORD2(op,d,k,bpsl); } \
			, ) \
				} while ((h -= _UNROLL) > 0); \
			} \
		} \
		else { \
			ws = -w & _UNMASK; \
			d = dst - ws; \
			offset = bpsl - \
			((w + _UNROLL - 1) >> _UNLOG << (_UNLOG + 2)); \
			\
			do { \
				wloop = w; \
				switch (ws) { \
				case 0: do {	{ UWORD(op,0,d,k); } \
				case 1:		{ UWORD(op,1,d,k); } \
				case 2:		{ UWORD(op,2,d,k); } \
				case 3:		{ UWORD(op,3,d,k); } \
				case 4:		{ UWORD(op,4,d,k); } \
				case 5:		{ UWORD(op,5,d,k); } \
				case 6:		{ UWORD(op,6,d,k); } \
				case 7:		{ UWORD(op,7,d,k); } \
				IF16( \
				case 8:		{ UWORD(op,8,d,k); } \
				case 9:		{ UWORD(op,9,d,k); } \
				case 10:	{ UWORD(op,10,d,k); } \
				case 11:	{ UWORD(op,11,d,k); } \
				case 12:	{ UWORD(op,12,d,k); } \
				case 13:	{ UWORD(op,13,d,k); } \
				case 14:	{ UWORD(op,14,d,k); } \
				case 15:	{ UWORD(op,15,d,k); } \
				, ) \
						d += _UNROLL; \
					} while ((wloop -= _UNROLL) > 0); \
				} \
				PTR_INCR(PIX *, d, offset); \
			} while (--h > 0); \
		}

#define MWORD(op,d,m,off)	(*(d) = MOP(op,*(d),(m)), \
					PTR_INCR(PIX *, d, bpsl))
#define MOP(op,d,m)		((d) op(& ~, ^, |) (m))

#define UWORD(op,i,d,k)		((d)[(i)] op(= 0, ^= ~0, = (k)))

#define UWORD2(op,d,k,off)	(UWORD(op,0,d,k), UWORD(op,1,d,k), \
					PTR_INCR(PIX *, d, bpsl))

/**************************************************************/

void
sh_fillrect_mem1(op, dst, x, w, h, bpsl)
	int op;		/* 0, 1, 2, 3 = clear, xor, nop, set */
	PIX *dst;	/* points to left edge of first scanline */
	int x;		/* x coord of left pixel */
	int w;		/* width, pixels */
	int h;		/* height, must be > 0 */
	int bpsl;	/* bytes per scan line */
{
	PIX *d;		/* dst pointer */
	int offset;	/* scan line offset */
	int ws;		/* switch w */
	int wloop;	/* w loop counter */
	int hs;		/* switch h */
	int hloop;	/* h loop counter */
	PIX lm, rm;	/* left, right masks */
	PIX k;		/* fill constant */

	/* point to first word of dst */
	d = (dst += x >> 5);

	/* compute left partial mask */
	lm = 0;
	if (x &= 31) {
		lm = LSR((PIX) ~0, x);
		w -= 32 - x;
		dst++;
	}

	/* compute right partial mask */
	rm = 0;
	if (x = w & 31) {
		rm = LSL((PIX) ~0, 32 - x);
		w -= x;
	}

	/* just one word? */
	if (w < 0) {
		lm &= rm;
		rm = 0;
	}

	/* convert width from pixels to words */
	w >>= 5;

	/* vert. switch variable */
	hs = -h & _UNMASK;

	if (op != 1)
		if (op)
			FILL1(SET);
		else
			FILL1(CLR);
	else
		FILL1(XOR);
}
