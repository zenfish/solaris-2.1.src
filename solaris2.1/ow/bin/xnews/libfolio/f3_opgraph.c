#ident "@(#)f3_opgraph.c	23.5 91/07/06 LIBFOLIO SMI"

/* from opgraph.c 2.1 90/01/18 */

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

#include        <stdio.h>
#include        <string.h>
#include        <math.h>
#include    	<setjmp.h>
#include	<memory.h>

#include        "cdefs.h"
#include	"frmath.h"
#include	"execute.h"
#include    	"opcntrl.h"
#include    	"oparith.h"
#include    	"opgraph.h"
#include    	"opother.h"
#include    	"glbvars.h"
#include	"alloc.h"		
#include    	"error.h"

#include    	"f3.h"



void	TransformOp2(tp,ap,size)	/**************************************/
fract	*tp;	/* the displacement vector	*/
fract	*ap;	/* the array of pair of numbers	*/
int	 size;
{
	while ( size ) {
	    ap[0] = fradd(ap[0],tp[0]);
	    ap[1] = fradd(ap[1],tp[1]);
	    ap   += 2;
	    size -= 2;
	}
}

void	TransformOp4(tp,ap,size)	/**************************************/
fract	*tp;	/* the transformation matrix abcd */
fract	*ap;	/* the array of pair of numbers	*/
int	 size;
{
	fract		x, y;

	while ( size ) {
	    x = ap[0];
	    y = ap[1];
	    ap[0] = fradd(frmul(tp[0],x),frmul(tp[2],y));
	    ap[1] = fradd(frmul(tp[1],x),frmul(tp[3],y));
	    ap   += 2;
	    size -= 2;
	}
}


int	Transform()	/******************************************************/
/*
 *	array:p    array:t  TRANSFORM  array:p'	case 1
 *	 addx:->p  array:t  TRANSFORM  -	case 2
 *
 *	In case 2 the array of points <p> is transformed in situ
 *	<t> is the transformation matrix [a  b
 *	                                  c  d]
 *	or the displacement [dx dy]
 */
{
#define T	-1
#define	P	-2
	f3pair	*sp;
	f3pair	*addxp;
	f3array	*arrayp;
	int	 tsize,
		 psize;
	fract	*tdata,
		*pdata;

	sp = SP; SP -= 2;
	DCHECK(	S_UFLO, SP < SB );

	DCHECK( INV_OPERAND,	sp[T].funix != ARRAYix );
	DCHECK( INV_OPERAND,	sp[P].funix != ARRAYix &&
				sp[P].funix != ADDRESSix);

	arrayp = (f3array *)(sp[T].arg.p);
	tsize = arrayp->entries;
	tdata = f3arraydatap(arrayp);
	DCHECK( INV_OPERAND, tsize != 4 && tsize != 2 );

	if ( sp[P].funix == ARRAYix ) {		/* case 1 */
	    /*	an array, passed by value; we duplicate it, and will
		use it later as destination; it is already in the
		right stack position
	     */
	     arrayp = (f3array *)(sp[P].arg.p);
	    psize = arrayp->entries;
	    pdata = f3arraydatap(arrayp);

	    arrayp = (f3array *)AllocObj(f3arraybytes(psize),TEMP);
	    arrayp->entries = psize;
	    tagARRAY(arrayp);
	    memcpy((char *)f3arraydatap(arrayp),(char *)pdata,psize*sizeof(fract));
	    pdata = f3arraydatap(arrayp);
	    sp[P].arg.p = (char *)arrayp;

	    SP++;
	}
	else {						/* case 2 */
	    addxp = (f3pair *)(sp[P].arg.p);
	    DCHECK( INV_OPERAND, addxp->funix != ARRAYix );
	    arrayp = (f3array *)(addxp->arg.p);
	    psize = arrayp->entries;
	    pdata = f3arraydatap(arrayp);
	}

	DCHECK( INV_OPERAND, psize & 0x0001 );
	if (tsize == 4)	TransformOp4(tdata,pdata,psize);
	else		TransformOp2(tdata,pdata,psize);

	return(CONTINUE);
#undef T
#undef P
}

int	PixRatio()	/******************************************************/
{
	f3pair	*sp;

	sp = SP; SP++;
    	DCHECK(S_OFLO,SP >= SL);

	sp->funix = NUMBERix;
	sp->arg.f = PSP->pixratio;

	return(CONTINUE);
}

int	Box()		/******************************************************/
/*
 *	array:p  BOX  array:b
 *
 *	<p> is an array of points
 *	<b> is an array of 4 numbers [minx miny maxx maxy]
 */
{
#define	P -1
#define	B -1
	f3pair	*sp;
	f3array	*arrayp;
	int	 psize;
	fract	*pdata,
		*bdata;

	DCHECK(	S_UFLO, SP <= SB );

	sp = SP;

	DCHECK(INV_OPERAND, sp[P].funix != ARRAYix);

	arrayp = (f3array *)(sp[P].arg.p);
	psize = arrayp->entries;
	pdata = f3arraydatap(arrayp);

	DCHECK( INV_OPERAND, psize & 0x0001 );

	sp[B].arg.p = AllocObj(f3arraybytes(4),TEMP);
	arrayp = (f3array *)(sp[B].arg.p);
	arrayp->entries = 4;
	tagARRAY(arrayp);
	bdata = f3arraydatap(arrayp);

	bdata[0] = bdata[1] = FRHUGE;
	bdata[2] = bdata[3] = FRHUGENEG;
	while (psize) {
	    if (pdata[0] < bdata[0])	bdata[0] = pdata[0];
	    if (pdata[0] > bdata[2])	bdata[2] = pdata[0];
	    if (pdata[1] < bdata[1])	bdata[1] = pdata[1];
	    if (pdata[1] > bdata[3])	bdata[3] = pdata[1];
	    pdata += 2;
	    psize -= 2;
	}

	return(CONTINUE);
#undef	P
#undef	B
}

int	Slope()		/******************************************************/
{
	return(CONTINUE);
}

int	Invert()	/******************************************************/
/*
 *	array:p  array:c  INVERT  array:p'  array:c'
 *
 *	<p> is an array of points; <p'> is an array with the same points
 *	as <p>, in inverse order; ditto for <c>, <c'>, arrays of curves.
 */
{
#define	C -1
#define	P -2
	f3pair	*sp;
	f3array	*arrayp;
	int	 size;
	fract	*src,
		*end,
		*dst;

	DCHECK(	S_UFLO, SP < (SB+2));

	sp = SP;

	/* process curves */
	DCHECK(INV_OPERAND, sp[C].funix != ARRAYix);
	arrayp = (f3array *)(sp[C].arg.p);
	size = arrayp->entries;
	src = f3arraydatap(arrayp);
	end = src + size;
	sp[C].arg.p = AllocObj(f3arraybytes(size),TEMP);
	arrayp = (f3array *)(sp[C].arg.p);
	arrayp->entries = size;
	tagARRAY(arrayp);
	dst = f3arraydatap(arrayp) + size;
	while (src < end) {
	    int	ctype;

	    ctype = floorfr(src[0]);
	    if (  ctype == f3_LINETOKEN ||
		  ctype == f3_BEZIERTOKEN  ) {	/* LINE and BEZIER take one
						   entry [ code ] */
		dst -= 1;
		dst[0] = src[0];
		src += 1;
	    }
	    else {				/* CONIC takes three entries
						   [ code shnum shden ] */
		dst -= 3;
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
		src += 3;
	    }
	}

	/* process points 

	   A B C ... M N (A)<- implicit repetition of 1st point
	   becomes
	   A N M ... C B (A)<- ditto
	*/

	DCHECK(INV_OPERAND, sp[P].funix != ARRAYix);
	arrayp = (f3array *)(sp[P].arg.p);
	size = arrayp->entries;
	src = f3arraydatap(arrayp);
	end = src + size;
	sp[P].arg.p = AllocObj(f3arraybytes(size),TEMP);
	arrayp = (f3array *)(sp[P].arg.p);
	arrayp->entries = size;
	tagARRAY(arrayp);

	/* 1st point doesn't change */
	dst = f3arraydatap(arrayp);
	dst[0] = src[0];
	dst[1] = src[1];

	/* invert rest of the points */
	src += 2;
	dst += size; /* <dst> points after the end */
	while (src < end) {
	    dst -= 2;
	    dst[0] = src[0];
	    dst[1] = src[1];
	    src += 2;
	}

	return(CONTINUE);
#undef	P
#undef	B
}




