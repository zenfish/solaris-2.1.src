#ident "@(#)f3_opother.c	23.4 91/07/06 LIBFOLIO SMI"

/* from opother.c 2.1 90/01/18 */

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



int	MakeArray()	/******************************************************/
/*
 *  	num:size    ARRAY   array:result
 */
{	f3pair	*sp;
    	int	 entries;
	f3array	*arrayp;
	fract	*data;

	sp = SP-1;
	DCHECK(S_UFLO,SP<=SB);
	DCHECK(INV_OPERAND,	sp->funix != NUMBERix);
	entries = floorfr(sp->arg.f);
    	DCHECK(INV_OPERAND,entries < 0);

	arrayp = (f3array *)AllocObj(f3arraybytes(entries),TEMP);
	arrayp->entries = entries;
	data = f3arraydatap(arrayp);
	tagARRAY(arrayp);
	while (entries-- > 0)
	    *data++ = FRZERO;
    	sp->funix= ARRAYix;
    	sp->arg.p = (char *)arrayp;

	return(CONTINUE);
}

int	Index()		/******************************************************/
/*
 *	array:base    num:ix	    INDEX     num:base[index]
 *  	array:base  array:index	    INDEX   array:base[index[*]]
 */
{
	f3pair	*sp1,*sp2;
	f3array	*arrayp;
	int	 basesize;
	fract	*basedata;
	int	 index;
	int	 indexsize;
	fract	*indexdata;
	fract	*resultdata;


	sp1 = --SP;
    	DCHECK(S_UFLO,SP<SB);
	sp2 = sp1-1;

	DCHECK(INV_OPERAND,	sp1->funix != NUMBERix &&
				sp1->funix != ARRAYix);
	DCHECK(INV_OPERAND,	sp2->funix != ARRAYix);

	arrayp = (f3array *)(sp2->arg.p);
	basesize = arrayp->entries;
	basedata = f3arraydatap(arrayp);

	if (sp1->funix == NUMBERix) {	/* case 1 */
	    index = floorfr(sp1->arg.f);
	    DCHECK(INV_OPERAND,	index < 0 || index >= basesize);
	    sp2->funix = NUMBERix;
	    sp2->arg.f = *(basedata + index);
	} else {				/* case 2 */
	    arrayp = (f3array *)(sp1->arg.p);
	    indexsize = arrayp->entries;
	    indexdata = f3arraydatap(arrayp);

	    arrayp = (f3array *)AllocObj(f3arraybytes(indexsize),TEMP);
	    arrayp->entries = indexsize;
	    tagARRAY(arrayp);
	    resultdata = f3arraydatap(arrayp);
	    while (indexsize--) {
		index = floorfr(*indexdata);
		DCHECK(INV_OPERAND,index < 0 || index >= basesize);
		*resultdata++ = *(basedata + index);
		  indexdata++;
	    }

	    sp2->funix = ARRAYix;
	    sp2->arg.p = (char *)arrayp;
	}

	return(CONTINUE);
}

int	Cat()		/******************************************************/
/*
 *  	array:a  array:b	CAT 	array:c = a|b
 */
{
	f3pair	*sp2,*sp1;
	f3array	*arrayp;
	fract	*adata,*bdata,*cdata;
	int	 asize,bsize;

    	sp1 = --SP;
    	DCHECK(S_UFLO,SP<=SB);
    	sp2 = sp1-1;

    	DCHECK(INV_OPERAND,sp1->funix != ARRAYix);
    	DCHECK(INV_OPERAND,sp2->funix != ARRAYix);

    	arrayp = (f3array *)(sp2->arg.p);
	asize = arrayp->entries;
	adata = f3arraydatap(arrayp);

    	arrayp = (f3array *)(sp1->arg.p);
	bsize = arrayp->entries;
	bdata = f3arraydatap(arrayp);

	arrayp = (f3array *)AllocObj(f3arraybytes(asize+bsize),TEMP);
	arrayp->entries = asize + bsize;
	tagARRAY(arrayp);
	cdata = f3arraydatap(arrayp);
    	while (asize--)	*cdata++ = *adata++;
    	while (bsize--)	*cdata++ = *bdata++;

	sp2->funix = ARRAYix;
	sp2->arg.p = (char *)arrayp;

	return(CONTINUE);
}

int	SubArray()	/******************************************************/
/*
 *  	array:a  num:i0  num:i1  SUBARRAY  array:b=a[i0]...a[i1]
 */
{
	f3pair	*sp;
	int	 i0,i1;
	f3array	*arrayp;
	int	 asize,bsize;
	fract	*adata,*bdata;

	sp = --SP;
	     --SP;
    	DCHECK(S_UFLO,SP<=SB);
    	DCHECK(INV_OPERAND,	sp->funix != NUMBERix);
    	i1 = floorfr(sp->arg.f);

	sp--;
    	DCHECK(INV_OPERAND,	sp->funix != NUMBERix);
    	i0 = floorfr(sp->arg.f);

	sp--;
    	DCHECK(INV_OPERAND,	sp->funix != ARRAYix);
	arrayp = (f3array *)(sp->arg.p);
    	asize = arrayp->entries;
	adata = f3arraydatap(arrayp);
    	DCHECK(INV_OPERAND,i0 < 0 || i0 >= asize);
    	DCHECK(INV_OPERAND,i1 < 0 || i1 >= asize);
    	DCHECK(INV_OPERAND,i1 < i0);

	bsize = i1 - i0 + 1;
	arrayp = (f3array *)AllocObj(f3arraybytes(bsize),TEMP);
	arrayp->entries = bsize;
	tagARRAY(arrayp);
	bdata = f3arraydatap(arrayp);
	while (i0 <= i1) {
	    *bdata++ = *(adata + i0);
	     i0++;
	}

	sp->funix = ARRAYix;
	sp->arg.p = (char *)arrayp;

	return(CONTINUE);
}

int	SizeOf()	/******************************************************/
/*
 *	array:a  SIZEOF  num:sizeof(a)
 */
{
	f3pair	*sp;
	f3array	*arrayp;

    	DCHECK(S_UFLO,SP<=SB);

    	sp = SP-1;
    	DCHECK(INV_OPERAND,	sp->funix != ARRAYix);
	arrayp = (f3array *)(sp->arg.p);
	sp->funix = NUMBERix;
	sp->arg.f = fracti(arrayp->entries);

	return(CONTINUE);
}

int	Pop()		/******************************************************/
{
    	SP--;
    	DCHECK(S_UFLO,SP<SB);

	return(CONTINUE);
}

int	Exchange()	/******************************************************/
/*
 *	any:a  any:b  EXCHANGE  any:b  any:a
 */
{
	f3pair	*sp1,*sp2,auxpair;

	sp1 = SP-1;
	sp2 = sp1-1;
    	DCHECK(S_UFLO,	sp2 < SB);

	auxpair = *sp1;
	*sp1 = *sp2;
	*sp2 = auxpair;

	return(CONTINUE);
}

int	StackDepth()	/******************************************************/
/*
 *	-   STACKDEPTH   num:depth (before pushing the result)
 */
{
	f3pair	*sp;

    	DCHECK(S_OFLO,SP>=SL);

	sp = SP++;
	sp->funix = NUMBERix;
	sp->arg.f = fracti(sp-SB);

	return(CONTINUE);
}

VOID	Roll()	/**************************************************************/
/*
 *	num:depth   num:count   ROLL   -
 *
 *	Pops <count> and <depth>; the (now) topmost <depth> entries
 *	in the stack are rolled <count % depth> positions; ie, if
 *	e[0] is the top of the stack, e[1] the entry immediately
 *	below, etc, and <count = count % depth, count > 0>, then
 *	e[0]...e[count-1] are moved down to positions [depth-count]...
 *	...[depth-1], and e[count]...e[depth-1] are moved up to
 *	positions [0]...[depth-count-1]. If <count < 0> then the
 *	effect is identical to <count = depth + count>. Yes, all this
 *	could be explained in the usual 'before' and 'after' notation,
 *	but it becomes messy.
 */
{
	f3pair	*spcount,*spdepth,*sp,*spaux,aux;
	int	 count,depth,auxdepth;

	spcount = --SP;
	spdepth = --SP;
	sp = spdepth-1;
	DCHECK(S_UFLO,SP<SB);
	DCHECK(INV_OPERAND,spcount->funix != NUMBERix);
	DCHECK(INV_OPERAND,spdepth->funix != NUMBERix);
	count = floorfr(spcount->arg.f);
	depth = floorfr(spdepth->arg.f);
	DCHECK(S_UFLO,(SP-SB)<depth);

	if (depth < 1)
		return(CONTINUE);

	count %= depth;
	if (count < 0)	count += depth;

	/* simple and slow, but then <count> and <depth> are usually
	   small... */
	while (count--) {
	    spaux = sp;
	    aux = *spaux;
	    for (auxdepth = depth-1; auxdepth > 0; auxdepth--) {
		*spaux = *(spaux-1);
		 spaux--;
	    }
	    *spaux = aux;
	}

	return(CONTINUE);
}

int	Assign()	/******************************************************/
/*
 *  	any:value   addx:dest	            ASSIGN  	-	(1)
 *  	num:value   addx:dest	num:index   ASSIGN  	-	(2)
 *    array:value   addx:dest array:index   ASSIGN  	-	(3)
 *	num:value   addx:dest array:index   ASSIGN  	-	(4)
 */
{
	f3pair	*pairp;	/* <pairp> first points to a stack entry,
			   later to the global or local address
			   contained in the stack entry */
	f3array	*arrayp;
	int	 index,indexsize;
	fract	*indexdata;
	int	 destsize;
	fract	*destdata;
	fract	*srcdata;

	pairp = --SP;
	if (pairp->funix == ADDRESSix) {	/* case 1 */
	    pairp = (f3pair *)(pairp->arg.p);
/*	    DCHECK(INV_OPERAND,pairp->constant); should be checked,
						 but now may fail with
						 local destinations */
	   *pairp = *--SP;	pairp->constant = FALSE;
	    if (pairp->funix == PROCix)		/* PROC -> EXECPROC */
		pairp->funix = EXECPROCix;

	    return(CONTINUE);
	}					/* end 1 */
	else {					/* cases 2, 3 or 4 */
	    DCHECK(INV_OPERAND,	pairp->funix != NUMBERix &&
				pairp->funix != ARRAYix);
	    if (pairp->funix == NUMBERix) {	/* case 2 */
		index = floorfr(pairp->arg.f);

		pairp = --SP;
		DCHECK(INV_OPERAND, pairp->funix != ADDRESSix);
		pairp = (f3pair *)(pairp->arg.p);
		DCHECK(INV_OPERAND, pairp->funix != ARRAYix);
		arrayp = (f3array *)(pairp->arg.p);
		destsize = arrayp->entries;
		destdata = f3arraydatap(arrayp);
		DCHECK(INV_OPERAND, index < 0 || index >= destsize);

		pairp = --SP;
		DCHECK(INV_OPERAND, pairp->funix != NUMBERix);
		*(destdata + index) = pairp->arg.f;

		return(CONTINUE);
	    }					/* end 2 */
	    else {				/* cases 3 or 4 */
		arrayp = (f3array *)(pairp->arg.p);
		indexsize = arrayp->entries;
		indexdata = f3arraydatap(arrayp);

		pairp = --SP;
		DCHECK(INV_OPERAND, pairp->funix != ADDRESSix);
		pairp = (f3pair *)(pairp->arg.p);
		DCHECK(INV_OPERAND, pairp->funix != ARRAYix);
		arrayp = (f3array *)(pairp->arg.p);
		destsize = arrayp->entries;
		destdata = f3arraydatap(arrayp);

		pairp = --SP;
		DCHECK(INV_OPERAND, pairp->funix != NUMBERix &&
				    pairp->funix != ARRAYix);
		if (pairp->funix == ARRAYix) {	/* case 3 */
		    arrayp = (f3array *)(pairp->arg.p);
		    srcdata = f3arraydatap(arrayp);

		    DCHECK(INV_OPERAND,	indexsize != arrayp->entries);

		    while (indexsize--) {
			index = floorfr(*indexdata);
			DCHECK(INV_OPERAND,index < 0 || index >= destsize);
			*(destdata + index) = *srcdata++;
			indexdata++;
		    }
		    return(CONTINUE);
		}				/* end 3 */
		else {				/* case 4 */
		    while (indexsize--) {
			index = floorfr(*indexdata);
			DCHECK(INV_OPERAND,index < 0 || index >= destsize);
			*(destdata + index) = pairp->arg.f;
			indexdata++;
		    }
		    return(CONTINUE);
		}				/* end 4 */
	    }					/* end 3,4 */
	}					/* end 2,3,4 */
}

int	ValueOf()	/******************************************************/
/*
 *  	addx:source 	VALUEOF	    any:contents of <addx>
 */
{
	f3pair *sp,*addxp;

    	sp = SP-1;
    	DCHECK(S_UFLO,SP <= SB);
    	DCHECK(INV_OPERAND,(sp->funix != ADDRESSix));
	addxp = (f3pair *)(sp->arg.p);
    	*sp = *addxp;
	if (sp->funix == EXECPROCix)		/* EXECPROC -> PROC */
	    sp->funix = PROCix;

	return(CONTINUE);
}

int	Constant()	/******************************************************/
/*
 *  	addx:target 	CONSTANT	addx:target
 */
{
	f3pair	*pairp;

	pairp = SP-1;
    	DCHECK(S_UFLO,SP < SB);
    	DCHECK(INV_OPERAND,(pairp->funix != ADDRESSix));
	pairp = (f3pair *)(pairp->arg.p);
	pairp->constant = TRUE;

	return(CONTINUE);
}

int	Dup()		/******************************************************/
{
	f3pair	*sp0,*sp1;

    	DCHECK(S_UFLO,SP <= SB);
	sp0 = SP++;
	sp1 = sp0-1;
    	DCHECK(S_OFLO,SP >= SL);

	*sp0 = *sp1;

	return(CONTINUE);
}





