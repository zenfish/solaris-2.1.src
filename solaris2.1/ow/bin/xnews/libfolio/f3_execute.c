#ident "@(#)f3_execute.c	23.4 91/07/06 LIBFOLIO SMI"

/* from execute.c 2.1 90/01/18 */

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

#include    	"f3io.h"
#include    	"f3codes.h"


static (*F3Function[])() = {
		Add,               /* 0 */
		Sub,               /* 1 */
		Mul,               /* 2 */
		Div,               /* 3 */
		Sqrt,              /* 4 */
		Neg,               /* 5 */
		Abs,               /* 6 */
		Min,               /* 7 */
		Max,               /* 8 */
		Ceil,              /* 9 */
		Floor,            /* 10 */
		Trunc,            /* 11 */
		Round,            /* 12 */
		Sin,              /* 13 */
		Cos,              /* 14 */
		Tan,              /* 15 */
		ASin,             /* 16 */
		ACos,             /* 17 */
		ATan2,            /* 18 */
		GT,               /* 19 */
		GE,               /* 20 */
		EQ,               /* 21 */
		NE,               /* 22 */
		LT,               /* 23 */
		LE,               /* 24 */
		If,               /* 25 */
		IfElse,           /* 26 */
		Forever,          /* 27 */
		Break,            /* 28 */
		Return,           /* 29 */
		Dup,              /* 30 */
		Constant,         /* 31 */
		Assign,           /* 32 */
		ValueOf,          /* 33 */
		NoOp,
		NoOp,
		MakeArray,        /* 36 */
		Index,            /* 37 */
		Cat,              /* 38 */
		SubArray,         /* 39 */
		Transform,        /* 40 */
		PixRatio,         /* 41 */
		Pop,              /* 42 */
		SizeOf,           /* 43 */
		StackDepth,       /* 44 */
		Roll,             /* 45 */
		Box,              /* 46 */
		CallSymbol,       /* 47 */
		Exchange,         /* 48 */
		Slope,            /* 49 */
		Invert,           /* 50 */
		NoOp,             /* 51 */
		NoOp,             /* 52 */
		NoOp,             /* 53 */
		NoOp,             /* 54 */
		NoOp,             /* 55 */
		NoOp,             /* 56 */
		NoOp,             /* 57 */
		NoOp,             /* 58 */
		NoOp,             /* 59 */
		NoOp,             /* 60 */
		NoOp,             /* 61 */
		NoOp,             /* 62 */
		NoOp,             /* 63 */

		EndBlock,	  /* 64 */
		Number,
		Array,
		Proc,
		Block,
		ExecProc,
		ExecBlock,
		GlobalRef,
		LocalRef,
		Address,
		LocalDisp
	};



int	Number(arg)	/******************************************************/
f3arg	arg;
{
	f3pair	*sp;

	showTRACE(NUMBERix,arg);
	sp = SP; SP++;

    	DCHECK(S_OFLO,SP > SL);

    	sp->funix = NUMBERix;
    	sp->arg.f = arg.f;

	return(CONTINUE);
}

int	Array(arg)	/******************************************************/
f3arg  	arg;
{
	f3pair	*sp;

	showTRACE(ARRAYix,arg);
	sp = SP; SP++;

    	DCHECK(S_OFLO,SP > SL);

    	sp->funix = ARRAYix;
    	sp->arg.p = arg.p;

	return(CONTINUE);
}

int	Address(arg)	/******************************************************/
f3arg	arg;
{
	f3pair	*sp;

	showTRACE(ADDRESSix,arg);
	sp = SP; SP++;

    	DCHECK(S_OFLO,SP > SL);

    	sp->funix = ADDRESSix;
    	sp->arg.p = arg.p;

	return(CONTINUE);
}

int	LocalDisp(arg)	/******************************************************/
f3arg	arg;
{
	f3pair	*sp;

	showTRACE(LOCALDISPix,arg);
	sp = SP; SP++;

    	DCHECK(S_OFLO,SP>SL);
    	DCHECK(LADDX_LO, arg.i < 0);

    	sp->funix = ADDRESSix;
    	sp->arg.p = (char *)(LOCAL0 + arg.i);

    	DCHECK(LADDX_HI,(f3pair *)(sp->arg.p) >= LOCALL);

	return(CONTINUE);
}

int	GlobalRef(arg)	/******************************************************/
f3arg	arg;
{	int	 r;
	f3pair	*gp;
	int	(**f3fp)() = F3Function;

	showTRACE(GLOBALREFix,arg);
	gp = (f3pair *)arg.p;

	DCHECK(GADDX_LO,gp <  GLOBAL0);
	DCHECK(GADDX_HI,gp >= GLOBALL);
	if (gp->funix > F3MAXNOARG) {
	    r = f3fp[gp->funix](gp->arg);
	} else {
	    showTRACE(gp->funix,0);
	    r = f3fp[gp->funix]();
	}

	return(r);
}

int	LocalRef(arg)	/******************************************************/
f3arg	arg;
{	int	 r;
	f3pair	*lp;
	int	(**f3fp)() = F3Function;

	showTRACE(LOCALREFix,arg);
	lp = LOCAL0 + arg.i;

    	DCHECK(LADDX_LO,lp <  LOCAL0);
    	DCHECK(LADDX_HI,lp >= LOCALL);
	if (lp->funix > F3MAXNOARG) {
	    r = f3fp[lp->funix](lp->arg);
	} else {
	    showTRACE(lp->funix,0);
	    r = f3fp[lp->funix]();
	}

	return(r);
}

int	Proc(arg)	/******************************************************/
f3arg	arg;
{
	f3pair	*sp;

	showTRACE(PROCix,arg);
	sp = SP; SP++;

    	DCHECK(S_OFLO,SP > SL);
    	sp->funix = PROCix;
    	sp->arg.p = arg.p;

	return(CONTINUE);
}

int	Block(arg)	/******************************************************/
f3arg	arg;
{
	f3pair	*sp;

	showTRACE(BLOCKix,arg);
	sp = SP; SP++;

    	DCHECK(S_OFLO,SP>=SL);

	sp->funix = BLOCKix;
    	sp->arg.p = arg.p;

	return(CONTINUE);
}

int	ExecProc(arg)	/******************************************************/
f3arg	arg;
{				/* execute the proc */
	f3proc	*procp;
	f3pair	*savelocalp;
	char	*funixp;
	f3arg	*argp;
	int	 r;

	showTRACE(EXECPROCix,arg);
	procp = (f3proc *)(arg.p);

	showBEGINEXEC("p ",(char *)procp);

	savelocalp = LOCAL0;
	LOCAL0 = LOCALL;
	LOCALL += procp->locals;
	DCHECK(L_OFLO,LOCALL > LOCALE);

	funixp = f3procfunixp(procp);
	argp =	 f3procargp(procp);

	do {
	    if (*funixp > F3MAXNOARG) {
		r = F3Function[*funixp](*argp++);
	    } else {
		showTRACE(*funixp,0);
		r = F3Function[*funixp]();
	    }
	    funixp++;
	} while (r == CONTINUE);

	LOCALL = LOCAL0;
	LOCAL0 = savelocalp;

	showENDEXEC();

	return(CONTINUE);	/* filters out everything */
}

int	ExecBlock(arg)	/******************************************************/
f3arg	arg;
{				/* execute the block */
	f3block	*blockp;
	char	*funixp;
	f3arg	*argp;
	int	 r;

	showTRACE(EXECBLOCKix,arg);
	blockp = (f3block *)(arg.p);

	showBEGINEXEC("b ",(char *)blockp);

	funixp = f3blockfunixp(blockp);
	argp =	 f3blockargp(blockp);

	do {
	    if (*funixp > F3MAXNOARG) {
		r = F3Function[*funixp](*argp++);
	    } else {
		showTRACE(*funixp,0);
		r = F3Function[*funixp]();
	    }
	    funixp++;
	} while (r == CONTINUE);
	if (r == ENDBLOCK)
	    r = CONTINUE;	/* filters out ENDBLOCKs */

	showENDEXEC();

	return(r);
}

int   	EndBlock()	/******************************************************/
{
	return(ENDBLOCK);
}



void	Compile(filep,fap)	/**********************************************/
FILE	*filep;
f3pair	*fap;	/* >>>compile on stack ? */
{
	int	 locals,funixcnt,argcnt;
	int	 bcode;
	int	 disp;
	bool	 global,quoted;
	f3pair	 fa;
	int	 entries;
	f3array	*arrayp;
	fract	*fractp;
	f3pair	*savesp;
	char	*funixp;
	f3arg	*argp;

	locals = f3_FontReadBINT(filep);

	savesp = SP;
	argcnt = 0;
	do {
	    bcode = f3_FontReadBINT(filep);
	    if (f3_BYTE_IE_OR_SA(bcode)==f3_SA) {
	    /*	short forms of address reference and quoted address */
		quoted = f3_BYTE_AR_OR_QA(bcode)==f3_QA;
		disp =	 f3_BYTE_ADDX_BITS(bcode);
		global = f3_ADDX_IS_GLOBAL(disp);
		if (quoted) {	/* quoted addresses */
	            if (global) {
			fa.funix =	ADDRESSix;
	                fa.arg.p =	(char *)(GLOBAL0 + disp);
		    } else {
			fa.funix =	LOCALDISPix;
			fa.arg.i =	f3_ADDX_LOCAL_DISP(disp);
		    }
		} else {	/* address references */
		    if (global) {
			if ((GLOBAL0 + disp)->constant)
	                    fa =	*(GLOBAL0 + disp);
			else {
			    fa.funix =	GLOBALREFix;
			    fa.arg.p =  (char *)(GLOBAL0 + disp);
			}
		    } else {
			fa.funix =	LOCALREFix;
			fa.arg.i =  f3_ADDX_LOCAL_DISP(disp);
	            }
	        }
	    } else {
	    /*	small integers and escaped tokens */
	        if (bcode <= f3_VSINT_MAX) {	/* a small integer */
	            fa.funix =	NUMBERix;
	            fa.arg.f =	fracti(bcode);
	        } else {			/* a escaped form */
	            switch ((int)bcode) {
		    case f3_BINT_ESC:
			fa.funix = NUMBERix;
			fa.arg.f = fracti(f3_FontReadBINT(filep));
			break;
		    case f3_WINT_ESC:
			fa.funix = NUMBERix;
			fa.arg.f = fracti(f3_FontReadWINT(filep));
			break;
		    case f3_SREAL_ESC:
			fa.funix = NUMBERix;
			fa.arg.f = f3_FontReadSREAL(filep);
			break;
		    case f3_FREAL_ESC:
			fa.funix = NUMBERix;
			fa.arg.f = f3_FontReadFREAL(filep);
			break;
		    case f3_BIARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			fa.funix = ARRAYix;
			fa.arg.p = AllocObj(f3arraybytes(entries),PERM);
			arrayp = (f3array *)(fa.arg.p);
			arrayp->entries = entries;
			tagARRAY(arrayp);
			fractp = f3arraydatap(arrayp);
			while (entries--) {
			    *fractp++ = fracti(f3_FontReadBINT(filep));
			}
			break;
		    case f3_WIARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			fa.funix = ARRAYix;
			fa.arg.p = AllocObj(f3arraybytes(entries),PERM);
			arrayp = (f3array *)(fa.arg.p);
			arrayp->entries = entries;
			tagARRAY(arrayp);
			fractp = f3arraydatap(arrayp);
			while (entries--) {
			    *fractp++ = fracti(f3_FontReadWINT(filep));
			}
			break;
		    case f3_SRARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			fa.funix = ARRAYix;
			fa.arg.p = AllocObj(f3arraybytes(entries),PERM);
			arrayp = (f3array *)(fa.arg.p);
			arrayp->entries = entries;
			tagARRAY(arrayp);
			fractp = f3arraydatap(arrayp);
			while (entries--) {
			    *fractp++ = f3_FontReadSREAL(filep);
			}
			break;
		    case f3_FRARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			fa.funix = ARRAYix;
			fa.arg.p = AllocObj(f3arraybytes(entries),PERM);
			arrayp = (f3array *)(fa.arg.p);
			arrayp->entries = entries;
			tagARRAY(arrayp);
			fractp = f3arraydatap(arrayp);
			while (entries--) {
			    *fractp++ = f3_FontReadFREAL(filep);
			}
			break;
		    case f3_GAR_ESC:
			disp = f3_FontReadBINT(filep);
			if ((GLOBAL0 + disp)->constant) {
			    fa =	*(GLOBAL0 + disp);
			} else {
			    fa.funix =	GLOBALREFix;
			    fa.arg.p =  (char *)(GLOBAL0 + disp);
			}
			break;
		    case f3_LAR_ESC:
			fa.funix =	LOCALREFix;
			fa.arg.i =	f3_FontReadBINT(filep);
			break;
		    case f3_GQA_ESC:
			disp =		f3_FontReadBINT(filep);
			fa.funix  =	ADDRESSix;
	                fa.arg.p =	(char *)(GLOBAL0 + disp);
			break;
		    case f3_LQA_ESC:
			fa.funix =	LOCALDISPix;
			fa.arg.i =	f3_FontReadBINT(filep);
			break;
		    case f3_BEGINOP:
			Compile(filep,&fa); /* >>>compile on stack ? */
			break;
		    case f3_ENDOP:
			fa.funix =	ENDBLOCKix;
			break;
		    }	/* switch((int)bcode) */
		}   /* escaped form */
	    }	/* not a short form */

	    /* token in <fa>; update <argcnt> and push it */
	    if (fa.funix > F3MAXNOARG)
		argcnt++;
	    DCHECK(S_OFLO,SP>=SL);
	    *SP++ = fa;
	} while (bcode != f3_ENDOP);

	funixcnt = SP - savesp;
	if( ! f3_BYTE_SIMPLEBLOCK(locals) ) {
	    f3proc	*procp;

	    procp = (f3proc *)AllocObj(f3procbytes(funixcnt,argcnt),PERM);
	    tagPROC(procp);
	    fap->funix =	PROCix;
	    fap->arg.p =	(char *)procp;
	    procp->locals =	locals;
	    procp->args =	argcnt;
	    funixp =	f3procfunixp(procp);
	    argp =	f3procargp(procp);
	} else {
	    f3block	*blockp;

	    blockp = (f3block *)AllocObj(f3blockbytes(funixcnt,argcnt),PERM);
	    tagBLOCK(blockp);
	    fap->funix =	BLOCKix;
	    fap->arg.p =	(char *)blockp;
	    blockp->args =	argcnt;
	    funixp =	f3blockfunixp(blockp);
	    argp =	f3blockargp(blockp);
	}

	SP = savesp;
	do {
	    *funixp++ = savesp->funix;
	    if (savesp->funix > F3MAXNOARG)
		*argp++ = savesp->arg;
	} while ((savesp++)->funix != ENDBLOCKix);
}

int   	ExecFile(filep)	/******************************************************/
FILE	*filep;
{
	int	 locals;
	f3pair	*savelocalp;
	int	 bcode,r;
	int	 disp;
	bool	 global,quoted;
	f3arg	 auxarg;
	fract	*fractp;
	int	 entries;
	f3pair	 fa;

	locals = f3_FontReadBINT(filep);
	savelocalp = LOCAL0;
	LOCAL0 = LOCALL;
	LOCALL += locals;
	DCHECK(L_OFLO,LOCALL > LOCALE);

	showBEGINEXEC("f psp=",(char *)PSP);

	do {
	    r = CONTINUE;

	    bcode = f3_FontReadBINT(filep);
	    if (f3_BYTE_IE_OR_SA(bcode)==f3_SA) {
	    /*	short forms of address reference and quoted address */
		quoted = f3_BYTE_AR_OR_QA(bcode)==f3_QA;
		disp =   f3_BYTE_ADDX_BITS(bcode);
		global = f3_ADDX_IS_GLOBAL(disp);
		if (quoted) {	/* quoted addresses */
	            if (global) {
			auxarg.p = (char *)(GLOBAL0 + disp);
			Address(auxarg);
		    } else {
			auxarg.i = f3_ADDX_LOCAL_DISP(disp);
			LocalDisp(auxarg);
		    }
		} else {	/* address references */
		    if (global) {
			auxarg.p = (char *)(GLOBAL0 + disp);
			r = GlobalRef(auxarg);
		    } else {
			auxarg.i = f3_ADDX_LOCAL_DISP(disp);
			r = LocalRef(auxarg);
	            }
	        }
	    } else {
	    /*	small integers and escaped tokens */
	        if (bcode <= f3_VSINT_MAX) {	/* a small integer */
		    auxarg.f = fracti(bcode);
		    Number(auxarg);
	        } else {			/* a escaped form */
	            switch ((int)bcode) {
		    case f3_BINT_ESC:
			auxarg.f = fracti(f3_FontReadBINT(filep));
			Number(auxarg);
			break;
		    case f3_WINT_ESC:
			auxarg.f = fracti(f3_FontReadWINT(filep));
			Number(auxarg);
			break;
		    case f3_SREAL_ESC:
			auxarg.f = f3_FontReadSREAL(filep);
			Number(auxarg);
			break;
		    case f3_FREAL_ESC:
			auxarg.f = f3_FontReadFREAL(filep);
			Number(auxarg);
			break;
		    case f3_BIARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			auxarg.p = AllocObj(f3arraybytes(entries),TEMP);
			tagARRAY(auxarg.p);
			((f3array *)(auxarg.p))->entries = entries;
			fractp = f3arraydatap(auxarg.p);
			while (entries--) {
			    *fractp++ = fracti(f3_FontReadBINT(filep));
			}
			Array(auxarg);
			break;
		    case f3_WIARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			auxarg.p = AllocObj(f3arraybytes(entries),TEMP);
			tagARRAY(auxarg.p);
			((f3array *)(auxarg.p))->entries = entries;
			fractp = f3arraydatap(auxarg.p);
			while (entries--) {
			    *fractp++ = fracti(f3_FontReadWINT(filep));
			}
			Array(auxarg);
			break;
		    case f3_SRARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			auxarg.p = AllocObj(f3arraybytes(entries),TEMP);
			tagARRAY(auxarg.p);
			((f3array *)(auxarg.p))->entries = entries;
			fractp = f3arraydatap(auxarg.p);
			while (entries--) {
			    *fractp++ = f3_FontReadSREAL(filep);
			}
			Array(auxarg);
			break;
		    case f3_FRARRAY_ESC:
			entries = f3_FontReadWINT(filep);
			auxarg.p = AllocObj(f3arraybytes(entries),TEMP);
			tagARRAY(auxarg.p);
			((f3array *)(auxarg.p))->entries = entries;
			fractp = f3arraydatap(auxarg.p);
			while (entries--) {
			    *fractp++ = f3_FontReadFREAL(filep);
			}
			Array(auxarg);
			break;
		    case f3_GAR_ESC:
			disp = f3_FontReadBINT(filep);
			auxarg.p = (char *)(GLOBAL0 + disp);
			r = GlobalRef(auxarg);
			break;
		    case f3_LAR_ESC:
			auxarg.i = f3_FontReadBINT(filep);
			r = LocalRef(auxarg);
			break;
		    case f3_GQA_ESC:
			auxarg.p = (char *)(GLOBAL0 + f3_FontReadBINT(filep));
			Address(auxarg);
			break;
		    case f3_LQA_ESC:
			auxarg.i = f3_FontReadBINT(filep);
			LocalDisp(auxarg);
			break;
		    case f3_BEGINOP:
			DCHECK(S_OFLO,SP>=SL);

			Compile(filep,&fa);  /* >>>compile on stack ? */

			*SP++ = fa;
			break;
		    case f3_ENDOP:
			r = RETURN;
			break;
		    }	/* switch((int)bcode) */
		}   /* escaped form */
	    }	/* not a short form */
	} while (r == CONTINUE);

	LOCALL = LOCAL0;
	LOCAL0 = savelocalp;

	showENDEXEC();

	return(CONTINUE);	/* mighty unnecessary... */
}

/******************************************************************************/

