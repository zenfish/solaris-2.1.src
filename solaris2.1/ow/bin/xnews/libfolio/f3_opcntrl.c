#ident "@(#)f3_opcntrl.c	23.6 91/07/06 LIBFOLIO SMI"

/* from opcntrl.c 2.1 90/01/18 */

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
#include    	"f3io.h"



int	NoOp()		/******************************************************/
{
	return(CONTINUE);
}

int	If()		/******************************************************/
{
#define	THEN -1
#define	COND -2
	f3pair	*sp;
	f3arg	 arg;

	sp = SP; SP -= 2;
    	DCHECK(S_UFLO,SP<SB);

    	DCHECK(INV_OPERAND,sp[COND].funix != NUMBERix);
    	DCHECK(INV_OPERAND,sp[THEN].funix != BLOCKix);

    	if (sp[COND].arg.f < FRHALF)	return(CONTINUE);

	arg = sp[THEN].arg;
	return(ExecBlock(arg)); /* doesn't filter out any return */
#undef	COND
#undef	THEN
}

int	IfElse()	/******************************************************/
{
#define	ELSE -1
#define	THEN -2
#define	COND -3
	f3pair	*sp;
	f3arg	 arg;

	sp = SP; SP -= 3;
    	DCHECK(S_UFLO,SP<SB);

    	DCHECK(INV_OPERAND,sp[COND].funix != NUMBERix);
    	DCHECK(INV_OPERAND,sp[THEN].funix != BLOCKix);
    	DCHECK(INV_OPERAND,sp[ELSE].funix != BLOCKix);

    	if (sp[COND].arg.f >=  FRHALF) /* doesn't filter out any return */
	    arg = sp[THEN].arg;
	else
	    arg = sp[ELSE].arg;
	return(ExecBlock(arg));
#undef	COND
#undef	THEN
#undef	ELSE
}


int	Forever()	/******************************************************/
{
	f3pair	*loopp;
	f3arg	 arg;
	int	 r;

	loopp = --SP;
    	arg = loopp->arg;
    	DCHECK(S_UFLO,SP<SB);
    	DCHECK(INV_OPERAND,loopp->funix != BLOCKix);

	do {
	    r = ExecBlock(arg);
	} while (r == CONTINUE);
	if (r == BREAK)	r = CONTINUE;	/* filters out BREAK */

	return(r);
}

int	Break()		/******************************************************/
{
	return(BREAK);
}

VOID	Return()	/******************************************************/
{
	return(RETURN);
}

int	CallSymbol()	/******************************************************/
{
	f3pair	*ccodep,*transp;
	fract	*transd;
	int32	 ccode;
    	pstate	*psp;
	long	 disp,encryptstate;

    	ccodep =   --SP;
    	transp =   --SP;
    	DCHECK(S_UFLO,SP<SB);
    	DCHECK(INV_OPERAND,ccodep->funix != NUMBERix);
    	DCHECK(INV_OPERAND,transp->funix != ARRAYix);
	ccode =  (int32)(ccodep->arg.f);     /* we want to regard this fract
						as an int */
	transd = f3arraydatap(transp->arg.p);

	/* it is always the same file, of course, but not the same place */
	disp = F3TELL(FP);
	psp = PSP;
	encryptstate = f3_EncryptState;
	SetPSP(PSP->pixratio,transd[0],transd[1],transd[2],transd[3]);
    	CHECK(NO_SYMBOL,FALSE==SeekSymbol(ccode));
	ExecFile(FP);
	PSP =		psp;
	GLOBAL0 =	psp->global0;
	GLOBALL =	psp->globall;
	F3SEEK(FP,disp,(long)0);
	f3_EncryptState = encryptstate;

	return(CONTINUE);
}


