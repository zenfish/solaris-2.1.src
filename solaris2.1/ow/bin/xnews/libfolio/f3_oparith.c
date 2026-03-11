#ident "@(#)f3_oparith.c	23.4 91/07/06 LIBFOLIO SMI"

/* from oparith.c 2.1 90/01/18 */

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
#include    	<setjmp.h>
#include	<memory.h>
#include        <math.h>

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


/*	Diadic arithmetic/logic operators
 *
 *	  num:a          num:b  OP    num:r = a OP b		case 1
 *	array:a          num:b  OP  array:r[i] = a[i] OP b	case 2
 *	array:a        array:b  OP  array:r[i] = a[i] OP b[i]	case 3
 *	 addx:->num      num:b  OP  -                           case 4
 *	 addx:->array    num:b  OP  -                           case 5
 *	 addx:->array  array:b  OP  -                           case 6
 *
 *    	In cases 3 and 6, both arrays must have the same size, which will
 *    	also be the size of the result; cases 4, 5 and 6 are analogous to 1,
 *	2 and 3, except for (i) operand <a> is an address, containing either
 *    	a number (4) or an array (5,6) and (ii) the result is not pushed on
 *    	the stack but replaces the previous contents of the addx (4) or
 *	modifies the array (5,6).
 */

void	Diadic(operation)	/**********************************************/
fract	    (*operation)();
{
#define	A -2
#define	B -1
#define R -2
	f3pair	*sp,
		*addxp;
	f3array	*arrayp;
	int	 size;
	fract	*adata,
		*bdata,
		*rdata;


	sp = SP;

    	DCHECK(S_UFLO,SP < (SB+2));

	DCHECK(INV_OPERAND,	sp[A].funix != NUMBERix	&&
				sp[A].funix != ARRAYix	&&
				sp[A].funix != ADDRESSix);

	if (sp[A].funix != ADDRESSix) {	/* cases 1,2,3 */
	    SP -= 1;

	    if (sp[A].funix == NUMBERix) {	/* case 1 */
		DCHECK(INV_OPERAND, sp[B].funix != NUMBERix);

		sp[R].arg.f = operation(sp[A].arg.f,sp[B].arg.f);
	    }
	    else {			/* cases 2,3 */
		DCHECK(INV_OPERAND, sp[B].funix != NUMBERix &&
				    sp[B].funix != ARRAYix);

		arrayp = (f3array *)(sp[A].arg.p);
		size = arrayp->entries;
		adata = f3arraydatap(arrayp);

		/* the result <c> will be an array of the same
		   size as <a>, in the same stack entry */
		sp[R].arg.p = AllocObj(f3arraybytes(size),TEMP);
		arrayp = (f3array *)(sp[R].arg.p);
		arrayp->entries = size;
		tagARRAY(arrayp);
		rdata = f3arraydatap(arrayp);
		if (sp[B].funix == NUMBERix) {	/* case 2 */
		    while (size > 0) {
			*rdata = operation(*adata,sp[B].arg.f);
			 adata++;
			 rdata++;
			 size--;
		    }
		}
		else {				/* case 3 */
		    arrayp = (f3array *)(sp[B].arg.p);
		    bdata = f3arraydatap(arrayp);

		    DCHECK(INV_OPERAND, arrayp->entries != size);
		    while (size > 0) {
			*rdata = operation(*adata,*bdata);
			 adata++;
			 bdata++;
			 rdata++;
			 size--;
		    }
		}
	    }
	}
	else {				/* cases 4,5,6 */
	    SP -= 2;

	    addxp = (f3pair *)(sp[A].arg.p);

	    DCHECK(INV_OPERAND, addxp->funix != NUMBERix &&
				addxp->funix != ARRAYix);
	    if (addxp->funix == NUMBERix) {	/* case 4 */
		DCHECK(INV_OPERAND, sp[B].funix != NUMBERix);

		addxp->arg.f = operation(addxp->arg.f,sp[B].arg.f);
	    }
	    else {			/* cases 5,6 */
		DCHECK(INV_OPERAND, sp[B].funix != NUMBERix &&
				    sp[B].funix != ARRAYix);

		arrayp = (f3array *)(addxp->arg.p);
		size = arrayp->entries;
		adata = f3arraydatap(arrayp);
		if (sp[B].funix == NUMBERix) {	/* case 5 */
		    while (size > 0) {
			*adata = operation(*adata,sp[B].arg.f);
			 adata++;
			 size--;
		    }
		}
		else {				/* case 6 */
		    arrayp = (f3array *)(sp[B].arg.p);
		    bdata = f3arraydatap(arrayp);

		    DCHECK(INV_OPERAND, arrayp->entries != size);
		    while (size > 0) {
			*adata = operation(*adata,*bdata);
			 adata++;
			 bdata++;
			 size--;
		    }
		}
	    }
	}
#undef	A
#undef	B
#undef	C
}

fract	AddOp(a,b)
fract a,b;
{ return(fradd(a,b)); }
int Add()
{	Diadic(AddOp); return(CONTINUE); }

fract	SubOp(a,b)
fract a,b;
{ return(frsub(a,b)); }
int Sub()
{	Diadic(SubOp); return(CONTINUE); }

int Mul()
{	Diadic(frmul); return(CONTINUE); }

int Div()
{	Diadic(vfrdiv); return(CONTINUE); }

fract	MinOp(a,b)
fract a,b;
{	return(a>b?b:a); }
int Min()
{	Diadic(MinOp); return(CONTINUE); }

fract	MaxOp(a,b)
fract a,b;
{	return(b>a?b:a); }
int Max()
{	Diadic(MaxOp); return(CONTINUE); }

fract	GTOp(a,b)
fract a,b;
{	return(a>b?FRONE:0); }
int GT()
{	Diadic(GTOp); return(CONTINUE); }

fract	GEOp(a,b)
fract a,b;
{	return(a>=b?FRONE:0); }
int GE()
{	Diadic(GEOp); return(CONTINUE); }

fract	EQOp(a,b)
fract a,b;
{	return(a==b?FRONE:0); }
int EQ()
{	Diadic(EQOp); return(CONTINUE); }

fract	NEOp(a,b)
fract a,b;
{	return(a!=b?FRONE:0); }
int NE()
{	Diadic(NEOp); return(CONTINUE); }

fract	LTOp(a,b)
fract a,b;
{	return(a<b?FRONE:0); }
int LT()
{	Diadic(LTOp); return(CONTINUE); }

fract	LEOp(a,b)
fract a,b;
{	return(a<=b?FRONE:0); }
int LE()
{	Diadic(LEOp); return(CONTINUE); }

fract	AndOp(a,b)
fract a,b;
{	return(a&&b?FRONE:0); }
int And()
{	Diadic(AndOp); return(CONTINUE); }

fract	OrOp(a,b)
fract a,b;
{	return(a||b?FRONE:0); }
int Or()
{	Diadic(OrOp); return(CONTINUE); }

int ATan2()
{	Diadic(fratan2); return(CONTINUE); }


/*	Monadic arithmetic/logic operators
 *
 *	  num:a        OP    num:r = OP a              case 1
 *	array:a        OP  array:r[i] = OP a[i]        case 2
 *	 addx:->num    OP  -                           case 3
 *	 addx:->array  OP  -                           case 4
 *
 *	Cases 4 and 5 are analogous to 1 and 2 except for (i) the operand
 *	is an address, containing either a number (3) or an array (4) and
 *	(ii) the result replaces the contents of the address (3) or
 *	modifies the array (4).
 */

void	Monadic(operation)	/**********************************************/
fract	(*operation)();
{
#define	A -1
	f3pair	*sp,
		*addxp;
	f3array	*arrayp;
	int	 size;
	fract	*adata,
		*rdata;

	sp = SP;

    	DCHECK(S_UFLO,SP <= SB);

	DCHECK(INV_OPERAND,	sp[A].funix != NUMBERix	&&
				sp[A].funix != ARRAYix	&&
				sp[A].funix != ADDRESSix);

	if (sp[A].funix != ADDRESSix) {	/* cases 1,2 */
	    if (sp[A].funix == NUMBERix) {	/* case 1 */
		sp[A].arg.f = operation(sp[A].arg.f);
	    }
	    else {				/* case 2 */
		arrayp = (f3array *)(sp[A].arg.p);
		size = arrayp->entries;
		adata = f3arraydatap(arrayp);

		/* the result will be an array of the same
		   size as <a>, in the same stack entry */
		sp[A].arg.p = AllocObj(f3arraybytes(size),TEMP);
		arrayp = (f3array *)(sp[A].arg.p);
		arrayp->entries = size;
		tagARRAY(arrayp);
		rdata = f3arraydatap(arrayp);
		while (size > 0) {
		    *rdata = operation(*adata);
		     adata++;
		     rdata++;
		     size--;
		}
	    }
	}
	else {				/* cases 3,4 */
	    SP -= 1;
	    addxp = (f3pair *)(sp[A].arg.p);

	    DCHECK(INV_OPERAND, addxp->funix != NUMBERix &&
				addxp->funix != ARRAYix);
	    if (addxp->funix == NUMBERix) {	/* case 3 */
		addxp->arg.f = operation(addxp->arg.f);
	    }
	    else {				/* case 4 */
		arrayp = (f3array *)(addxp->arg.p);
		size = arrayp->entries;
		adata = f3arraydatap(arrayp);
		while (size > 0) {
		    *adata = operation(*adata);
		     adata++;
		     size--;
		}
	    }
	}
#undef	A
}

int	Sqrt()
{	Monadic( frsqrt); return(CONTINUE); }

fract   NegOp(a)
fract   a;
{   return( -a ); }
int    Neg()
{	Monadic( NegOp ); return(CONTINUE); }

fract   AbsOp(a)
fract   a;
{   return( (a>=0) ? a : -a ); }
int    Abs()
{	Monadic( AbsOp ); return(CONTINUE); }

fract	CeilOp(a)
fract   a;
{   return( ceilingfr(a) ); }
int Ceil()
{	Monadic( CeilOp ); return(CONTINUE); }

fract	FloorOp(a)
fract   a;
{   return( frfloor(a) ); }
int    Floor()
{	Monadic( FloorOp ); return(CONTINUE); }

fract	TruncOp(a)
fract   a;
{   return(a>=0? frfloor(a) : frceiling(a) ); }
int    Trunc()
{	Monadic( TruncOp ); return(CONTINUE); }

fract	RoundOp(a)
fract   a;
{   return( frround(a) ); }
int    Round()
{	Monadic( RoundOp ); return(CONTINUE); }

int    Sin()
{	Monadic(frsind); return(CONTINUE); }

int    Cos()
{	Monadic(frcosd); return(CONTINUE); }

fract	TanOp(a)		/* should dissappear or be fixed */
fract   a;
{   return( 0 ); }
int    Tan()
{	Monadic( TanOp ); return(CONTINUE); }

fract	ASinOp(a)		/* should dissappear or be fixed */
fract   a;
{   return( 0 ); }
int    ASin()
{	Monadic( ASinOp ); return(CONTINUE); }

fract	ACosOp(a)		/* should dissappear or be fixed */
fract   a;
{   return( 0 ); }
int    ACos()
{	Monadic( ACosOp ); return(CONTINUE); }

fract	NotOp(a)
fract   a;
{   return(!a); }
int    Not()
{	Monadic( NotOp ); return(CONTINUE); }


