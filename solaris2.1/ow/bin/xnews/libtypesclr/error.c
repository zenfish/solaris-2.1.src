#pragma ident "@(#)error.c	1.2 92/07/16 LIBTYPESCLR SMI"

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


#include        <stdio.h>
#include        <string.h>
#include    	<setjmp.h>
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

#ifdef FOLIO_DEBUG

#include	"f3codes.h"
char	*showNAMES[]={
		"ADD",
		"SUB",
		"MUL",
		"DIV",
		"SQRT",
		"NEG",
		"ABS",
		"MIN",
		"MAX",
		"CEIL",
		"FLOOR",
		"TRUNC",
		"ROUND",
		"SIN",
		"COS",
		"TAN",
		"ASIN",
		"ACOS",
		"ATAN2",
		"GT",
		"GE",
		"EQ",
		"NE",
		"LT",
		"LE",
		"IF",
		"IFELSE",
		"FOREVER",
		"BREAK",
		"RETURN",
		"DUP",
		"CONSTANT",
		"ASSIGN",
		"VALUEOF",
		"NOOP34",
		"NOOP35",
		"MAKEARRAY",
		"INDEX",
		"CAT",
		"SUBARRAY",
		"TRANSFORM",
		"PIXRATIO",
		"POP",
		"SIZEOF",
		"STACKDEPTH",
		"ROLL",
		"BOX",
		"CALLSYM",
		"EXCHANGE",
		"SLOPE",
		"INVERT",
		"NOOP51",
		"NOOP52",
		"NOOP53",
		"NOOP54",
		"NOOP55",
		"NOOP56",
		"NOOP57",
		"NOOP58",
		"NOOP59",
		"NOOP60",
		"NOOP61",
		"NOOP62",
		"NOOP63",
		"endblock",
		"number",
		"array",
		"proc",
		"block",
		"execproc",
		"execblock",
		"globalref",
		"localref",
		"address",
		"localdisp"
	};

char	*showTAGS[]={"GMEM ","ARRAY","PROC ","BLOCK"};

int	showVERBOSE;

char	showXS[500],*showXP;

void	showBEGINEXEC(s,p)
char	*s;
char	*p;
{
	showXP++;
	sprintf(showXP," %s0x%08x |",s,p);
	while (*++showXP);
	showXP--;
}

void	showENDEXEC()
{
	showXP--;		/* now it points to '|' */
	while(*--showXP!='|');	/* back to previous '|' */
	*(showXP+1) = 0;
}

void	showBCODE(bcode)
int	bcode;
{
	int	disp;
	bool	quoted,global;

	if (f3_BYTE_IE_OR_SA(bcode)==f3_SA) {
	/* short forms of address reference and quoted address */
	    quoted = f3_BYTE_AR_OR_QA(bcode)==f3_QA;
	    disp =   f3_BYTE_ADDX_BITS(bcode);
	    global = f3_ADDX_IS_GLOBAL(disp);
	    if (quoted) {	/* quoted addresses */
		if (global) {
		    printf("addx g:%3d\n",disp);
		} else {
		    printf("addx l:%3d\n",disp);
		}
	    } else {	/* address references */
		if (global) {
		    printf(" ref g:%3d\n",disp);
		} else {
		    printf(" ref l:%3d\n",disp);
		}
	    }
	} else {
	/* small integers and escaped tokens */
	    if (bcode <= f3_VSINT_MAX) {	/* a small integer */
		    printf(" num %3d\n",bcode);
	    } else {			/* a escaped form */
		switch ((int)bcode) {
		case f3_BINT_ESC:
		    printf(" esc BINT\n");
		    break;
		case f3_WINT_ESC:
		    printf(" esc WINT\n");
		    break;
		case f3_SREAL_ESC:
		    printf(" esc SREAL\n");
		    break;
		case f3_FREAL_ESC:
		    printf(" esc FREAL\n");
		    break;
		case f3_BIARRAY_ESC:
		    printf(" esc BINT ARRAY\n");
		    break;
		case f3_WIARRAY_ESC:
		    printf(" esc WINT ARRAY\n");
		    break;
		case f3_SRARRAY_ESC:
		    printf(" esc SREAL ARRAY\n");
		    break;
		case f3_FRARRAY_ESC:
		    printf(" esc FREAL ARRAY\n");
		    break;
		case f3_GAR_ESC:
		    printf(" esc GREF\n");
		    break;
		case f3_LAR_ESC:
		    printf(" esc LREF\n");
		    break;
		case f3_GQA_ESC:
		    printf(" esc GADDX\n");
		    break;
		case f3_LQA_ESC:
		    printf(" esc LADDX\n");
		    break;
		case f3_BEGINOP:
		    printf(" esc {\n");
		    break;
		case f3_ENDOP:
		    printf(" esc }\n");
		    break;
		default:
		    printf(" ???\n");
		}	/* switch((int)bcode) */
	    }   /* escaped form */
	}	/* not a short form */
}

void	showFRACT(f)
fract	f;
{
	printf("%12.5f\n",floatfr(f));
}


void	showGMEM(p)
objhead	*p;
{
	int	size;

	size = p->size;
	if (size < 0)	size = -size;
	printf("%3d locations\n",(size - sizeof(gmem))/sizeof(f3pair));
}

void	showARRAY(p)
f3array	*p;
{
	int	 entries;
	fract	*data;
	int	 i;

	printf("%4d entries\n",p->entries);
	if (!showVERBOSE)	return;
	data = f3arraydatap(p);
	for (i=0; i<p->entries; i++) {
	    printf("\t%3d: %12.5f\n",i,floatfr(*(data+i)));
	}
}

void	showPROC(p)
f3proc	*p;
{
	int	 size,simple;
	char	*funixp;
	f3arg	*argp;

	size = p->head.size;
	if (size < 0)	size = -size;
	simple = size - sizeof(f3proc) - p->args*sizeof(f3arg) - p->args;
	printf("%d locals %di=%ds+%dd\n",
		p->locals,simple+p->args,simple,p->args);
	if (!showVERBOSE)	return;
	funixp = f3procfunixp(p);
	argp =	 f3procargp(p);
	do {
	    if (*funixp > F3MAXNOARG) {
		printf("0x%08x %s\n",argp->i,showNAMES[*funixp]);
		argp++;
	    } else {
		printf("           %s\n",showNAMES[*funixp]);
	    }
	} while (*funixp++ != ENDBLOCKix);
}

void	showBLOCK(p)
f3block	*p;
{
	int 	 size,simple;
	char	*funixp;
	f3arg	*argp;

	size = p->head.size;
	if (size < 0)	size = -size;
	simple = size - sizeof(f3block) - p->args*sizeof(f3arg);
	printf("          %di=%ds+%dd\n",
		simple+p->args,simple,p->args);
	if (!showVERBOSE)	return;
	funixp = f3blockfunixp(p);
	argp =	 f3blockargp(p);
	do {
	    if (*funixp > F3MAXNOARG) {
		printf("0x%08x %s\n",argp->i,showNAMES[*funixp]);
		argp++;
	    } else {
		printf("           %s\n",showNAMES[*funixp]);
	    }
	} while (*funixp++ != ENDBLOCKix);
}

void	showOBJ(p)
objhead	*p;
{
	int	 size;
	bool	 perm;
	char	*tag;

	tag = p->tag;
	if (	tag != showTAGS[0]	&&
		tag != showTAGS[1]	&&
		tag != showTAGS[2]	&&
		tag != showTAGS[3] )
	    tag = "?????";

	size = p->size;
	perm = FALSE;
	if (size < 0) {
	    perm = TRUE;
	    size = -size;
	}
	printf("0x%08x=%s  link->0x%08x  %s  %4d bytes  ",
		(long)p,
		tag,
		(long)(p->link),
		perm ? "PERM" : "TEMP",
		size);
	if (tag == showTAGS[0]) { showGMEM(p);	return; }
	if (tag == showTAGS[1]) { showARRAY(p);	return; }
	if (tag == showTAGS[2]) { showPROC(p);	return; }
	if (tag == showTAGS[3]) { showBLOCK(p);	return; }
	printf("\n");
}

void	showF3PAIR(pairp,cons)
f3pair	*pairp;
bool	 cons;
{
	if (cons)
	    printf("%c ",pairp->constant? 'C' : 'V');
	else
	    printf("  ");
	switch(pairp->funix) {
	case ENDBLOCKix:
	    printf("     ENDBLOCK\n");
	    break;
	case NUMBERix:
	    printf("   # %12.5f\n",floatfr(pairp->arg.f));
	    break;
	case ARRAYix:
	    printf("  [] 0x%08x\n",(long)pairp->arg.p);
	    break;
	case PROCix:
	    printf("  {} 0x%08x    (proc)\n",(long)pairp->arg.p);
	    break;
	case BLOCKix:
	    printf("  {} 0x%08x    (block)\n",(long)pairp->arg.p);
	    break;
	case EXECPROCix:
	    printf("exec 0x%08x    (proc)\n",(long)pairp->arg.p);
	    break;
	case EXECBLOCKix:
	    printf("exec 0x%08x    (block)\n",(long)pairp->arg.p);
	    break;
	case GLOBALREFix: {
	    f3pair	*adx;

	    adx = (f3pair *)(pairp->arg.p);
	    printf(" ref ");
	    if (adx >= GLOBAL0 && adx < GLOBALL)
		printf("g:%3d  0x%08x\n",adx-GLOBAL0,adx);
	    else
		printf("unknown address\n");
	    break;
	}
	case LOCALREFix:
	    printf(" ref l:%03d\n",pairp->arg.i);
	    break;
	case ADDRESSix: {
	    f3pair	*adx;

	    adx = (f3pair *)(pairp->arg.p);
	    printf("\\adx ");
	    if (adx >= GLOBAL0 && adx < GLOBALL)
		printf("g:%3d  0x%08x\n",adx-GLOBAL0,adx);
	    else if (adx >= LOCAL0 && adx < LOCALL)
		printf("l:%3d  0x%08x\n",adx-LOCAL0,adx);
	    else if (adx >= LOCALB && adx < LOCALE)
		printf("absolute local %3d - inactive\n",adx-LOCALB);
	    else
		printf("unknown address\n");
	    break;
	}
	case LOCALDISPix:
	    printf("\\loc %3d\n",pairp->arg.i);
	    break;
	default:
	    if (pairp->funix <= F3MAXOP)
		printf("     %s\n",showNAMES[pairp->funix]);
	    else
		printf("???? ????????????\n");
	}
}

void	showSTACK()
{
	f3pair	*sp;
	for (sp = SP-1; sp >= SB; sp--)
	    showF3PAIR(sp,TRUE);
}

bool	showGLOBALLAST;
int	showGLDISP;

void	showGLOBAL(d)
int	d;
{
	showGLOBALLAST = 1;
	showGLDISP = d;
	printf("g %3d  0x%08x: ",d,GLOBAL0+d);
	if (d<0 || (GLOBAL0+d) > GLOBALL)
	    printf("NOT A VALID GLOBAL ADDRESS\n");
	else
	    showF3PAIR(GLOBAL0 + d,TRUE);
}

void	showLOCAL(d)
int	d;
{
	showGLOBALLAST = 0;
	showGLDISP = d;;
	printf("l %3d  0x%08x: ",d,LOCAL0+d);
	if (d<0 || (LOCAL0+d) > LOCALL)
	    printf("NOT A VALID LOCAL ADDRESS\n");
	else
	    showF3PAIR(LOCAL0 + d,FALSE);
}


void	showGLNEXT(next)
bool	next;
{
	if (next)	showGLDISP++;
	else		showGLDISP--;
	if (showGLOBALLAST)
		showGLOBAL(showGLDISP);
	else
		showLOCAL(showGLDISP);
}


int	showTRACEN;
int	showTRACELEVEL;
char	showTRACEOP[30];

void	showTRACETOGGLE()
{
	showTRACELEVEL++;
	if (showTRACELEVEL < 0)	showTRACELEVEL = 0;
	if (showTRACELEVEL > 3)	showTRACELEVEL = 0;
	switch(showTRACELEVEL) {
	case 0:
		printf("TRACE LEVEL 0: trace disabled\n"); break;
	case 1:
		printf("TRACE LEVEL 1: display next\n"); break;
	case 2:
		printf("TRACE LEVEL 2: print next\n"); break;
	case 3:
		printf("TRACE LEVEL 3: print and verify memory\n"); break;
	}
}

void	showTRACE(i,a)
int	i;
f3arg	a;
{
	if (showTRACELEVEL < 1)	return;

	if (i<=F3MAXNOARG)
	    sprintf(showTRACEOP,"%4d S:%2d %s",
			showTRACEN,SP-SB,showNAMES[i]);
	else
	    sprintf(showTRACEOP,"%4d S:%2d %s 0x%08x",
			showTRACEN,SP-SB,showNAMES[i],a.i);
	showTRACEN++;
	if (showTRACELEVEL > 1)
	    printf("%s\n",showTRACEOP);
	if (showTRACELEVEL > 2)
	    malloc_verify();
}

	showPSTATES()
{
	pstate	*plist[20],*psp;
	int	 n;

	for (	psp = PSTATES.lessrecent, n=0;
		psp != (pstate *)(&PSTATES) && n<20;
		psp = psp->lessrecent, n++ ) {
	    plist[n] = psp;
	}
	if (n>=20) {
	    printf("more than 20 psp's; cannot check\n"); fflush(stdout);
	    return;
	}

	for (	psp = PSTATES.morerecent;
		psp != (pstate *)(&PSTATES);
		psp = psp->morerecent ) {
	    n--;
	    if ((n < 0) || (psp != plist[n])) goto WRONG;
	}
	if (n != 0) goto WRONG;

	printf("MOST REC -> "); fflush(stdout);
	for (	psp = PSTATES.lessrecent;
		psp != (pstate *)(&PSTATES);
		psp = psp->lessrecent ) {
	    printf("%08x(%c) ",psp,psp->active?'A':'-'); fflush(stdout);
	}
	printf("<- LEAST REC\n"); fflush(stdout);
	return;
WRONG:
	printf("WRONG PSTATES\n"); fflush(stdout);
	return;
}


	showFP(fp)
FILE *fp;
{	int	i;

	printf("fp %08x->(cnt,ptr,base,bsiz,flag,file)=(%d,%x,%x,%d,%d,%d)\n",
fp,fp->_cnt,fp->_ptr,fp->_base,fp->_bufsiz,fp->_flag,fp->_file); fflush(stdout);
	if (!fp->_ptr) return;
	printf("\tptr-> ");
	for (i=0; i<20; i++) {
	    printf("%02x ",0xFF&(fp->_ptr)[i]); fflush(stdout);
	}
	printf("\n"); fflush(stdout);
}	


	
void	showINIT()
{
	showTRACEN = 0;
	showVERBOSE = 0;
	showXP = showXS;
	showXS[0] = '|';
	showXS[1] = 0;
}

#endif


void	f3_Error(code)
int 	code;
{
	long	allowed;

   	ERRORCODE = code;
#ifdef DEBUG
	printf("ERROR #%d\n",code);
#endif
	allowed = ALLOWED;
	AllocAllowed(0);
	AllocAllowed(allowed);

    	longjmp(ERRORJMP,1);
}


