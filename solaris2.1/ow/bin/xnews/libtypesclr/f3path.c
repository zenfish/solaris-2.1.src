#pragma ident "@(#)f3path.c	1.2 92/07/16 LIBTYPESCLR SMI"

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
#include	<fcntl.h>
#include	<sys/types.h>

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

#include	"common.h"
#include    	"arc.h"
#include    	"path.h"
#include    	"f3path.h"

#include	"typesclr.h"
#include	"font_prot.h"
#include	"type_fp.h"


int32		f3_errno;
path_handler	f3_handler;

typedef struct _rname {
    struct _rname	*next;
    char     	 	*name;
    char		*device;
}   rname;

static rname		*RSNames=NULL;
static rname		*RPNames=NULL;
static rname		*RANames=NULL;
static rname		*RNNames=NULL;
static rname		*RPANames=NULL;
static rname		*RXPNames=NULL;

static f3_PathTYPE	 F3Path;

static  char *default_class = "ANY";


char	*f3_RegisterName(name)	/**********************************************/
char	*name;
{
	rname			*p;
	rname			**rnamespp;
	enum return_types	retval;
	char			*devicep;

	devicep = F3Path.device;
	if (0 == strcmp(F3Path.class, (char *)dev_type[PRINTER]))
		rnamespp = &RPNames;
	else if (0 == strcmp(F3Path.class, (char *)dev_type[SCREEN]))
		rnamespp = &RSNames;
	else if (0 == strcmp(F3Path.class, (char *)dev_type[ANY]))
		rnamespp = &RANames;
	else if (0 == strcmp(F3Path.class, (char *)dev_type[NONE]))
		rnamespp = &RNNames;
	else if (0 == strcmp(F3Path.class, (char *)dev_type[PATHFORALL]))
		rnamespp = &RPANames;
	else if (0 == strcmp(F3Path.class, (char *)dev_type[XP]))
		rnamespp = &RXPNames;

	for (p = *rnamespp; p; p = p->next) {
		if (0 == strcmp(p->name, name)) {
			if (0 == strcmp(p->device, F3Path.device))
				return(p->name);
		}
	}

	retval = is_font_accessible(name, F3Path.class, F3Path.device);

/* additional specific check for XP font security - eliminates potential hole*/ 
	if ((retval == FONT_OK) &&
			(!strcmp(F3Path.class, (char *)dev_type[XP])))
		retval = is_font_xp_accessible(name,F3Path.device);

	if (retval == FONT_OK) {
		p = (rname *)malloc(strlen(name) +
				    strlen(F3Path.device) + 2 +
				    sizeof(rname));
		if (!p) {
			f3_errno = type_MEMERR;
		} else {
			p->next = *rnamespp;
			*rnamespp = p;
			p->name   = (char *)(p) + sizeof(rname);
			strcpy(p->name,name);
			p->device = (char *)(p->name) + strlen(name) + 1;
			strcpy(p->device,F3Path.device);
			return(p->name);
		}
	} else if (retval == FONT_NOT_OK) {
		f3_errno = type_DENIEDERR;
	} else {			/* CANNOT_READ or CANNOT_STAT	*/
		f3_errno = type_OPENERR;
	}
	return (NULL);
}

bool	f3_SetFont(name)	/**********************************************/
char	*name;
{
    	F3Path.name = f3_RegisterName(name);
    	return(F3Path.name != NULL);
}

bool	f3_SetDevice(class, device)	/**************************************/
char	*class;
char	*device;
{
	int		i;

	F3Path.class = default_class;
	for(i=0; dev_type[i]; i++)
		if (strcmp(class, (char *)dev_type[i]) == 0)
		{
			F3Path.class  = (char *)dev_type[i];
			break;
		}

	F3Path.device = device;
}

bool	f3_IsProtected(class, device)	/**************************************/
char	*class;
char	*device;
{
	FILE	*fp;
	enum return_types     is_font_licensed;

	if (F3Path.name == NULL )
		f3_errno = type_FSETERR;
	else {
		if ((fp = F3OPEN(F3Path.name, "r")) == NULL)
			f3_errno = type_OPENERR;
		if ((is_font_licensed = is_licensed(F3Path.name, fp, class)) == LICENSED)
		{
			F3CLOSE(fp);
			return TRUE;
		}
		else {
			F3CLOSE(fp);
			return FALSE;
		}
	}
}

void	f3_SetSize(size)	/**********************************************/
FLOAT	size;
{
    	F3Path.size = size;
}

void	f3_SetCode(code)	/**********************************************/
int 	code;
{
    	F3Path.code = code;
}

struct tracestate {
	bool	 f3pathisvalid;
	bool	 fitting,
		 dusting;
	int	 dustcontrol;
	FLOAT	 factor1024;
	trans_frTrans
		 autot;
	bbox_iBBox
		 bbdims;
	pair_frXY
		 bbdisp;
	pair_frXY
		 lastpoint;
	f3pair	*cpp0,*cpp;	/* cpp0 -> (curves,points)+; cpp moves
				   between cpp0 and SB */
	fract	*curvep,*curvel,
		*pointp,*pointb,*pointl;
}	TraceState;

#define	MAX4(v1,v2,v3,v4)	(max(max(v1,v2),max(v3,v4)))
#define	MIN4(v1,v2,v3,v4)	(min(min(v1,v2),min(v3,v4)))

#define	MAX_FRACT_MOD 2048	/* the fonts should be able to handle this */


void	f3_SetGridFitting(fitting,dusting)	/******************************/
bool	fitting;
bool	dusting;
{	struct tracestate *ts = &TraceState;

    	ts->fitting = fitting;
    	ts->dusting = dusting;
}

int32 	GetPathSize()	/**********************************************/
{
    	return(sizeof(f3_PathTYPE));
}

void	SavePath(destp)	/**********************************************/
f3_PathTYPE *destp;
{
    	*destp = F3Path;
}

void	RestorePath(sourcep)	/**********************************************/
f3_PathTYPE *sourcep;
{
    	F3Path = *sourcep;
}

VOID	SeekPreamble(psp)	/**********************************************/
pstate	*psp;
{
    	CHECK(INV_FONT,0!=F3SEEK(FP,psp->preambledisp,(int32)0));
        f3_Seed( psp->sumtextbytes + psp->preambledisp );
}


bool	SeekSymbol(target)	/**********************************************/
int32 	    	 target;
{
	pstate	*psp;
	FILE	*fp;
	int32	 hashindex,cacheindex;
    	int32	 disp;
    	bool	 found;

	psp = PSP;
	fp =  FP;

    	hashindex = target & (psp->htabsize - 1);
    	cacheindex = hashindex - psp->htabcachebase;
    	if (cacheindex < 0 || cacheindex >= HTABCACHE) {
    	    int32	    i;
    	    int32	    readcount;

    	    /* remap the cached window so that it is centered around
    	       the target hashing index, but don't misuse the window */
    	    psp->htabcachebase = hashindex - (HTABCACHE/2);
    	    if (psp->htabcachebase + HTABCACHE > psp->htabsize)
    	    	psp->htabcachebase = psp->htabsize - HTABCACHE;
    	    if (psp->htabcachebase < 0)
    	    	psp->htabcachebase = 0;

    	    if ( 0 != F3SEEK(	fp,
				psp->htabdisp + 4*psp->htabcachebase,
				(int32)0) )
    	    	return(FALSE);
    	    readcount = min(psp->htabsize,HTABCACHE);
    	    for (i = 0; i < readcount; i++)
                psp->htabcache[i] = f3_FontReadLINTNE(fp);

    	    cacheindex = hashindex - psp->htabcachebase;
    	}
    	disp = psp->htabcache[cacheindex];
    	found = FALSE;
    	while (disp != 0 && ! found) {
    	    if( 0 != F3SEEK(fp,disp,(int32)0) )
    	    	return(FALSE);
	    if (f3_FontReadLINTNE(fp) == target)
		found = TRUE;
    	    disp = f3_FontReadLINTNE(fp);
    	}

        disp = F3TELL(fp);
        f3_Seed( psp->sumtextbytes + disp );
    	return(found);
}

void	 ActivatePSP()			/**************************************/
{
	PSP->active = TRUE;
	if (PSTATES.lessrecent != PSP) {
	    PSP->lessrecent->morerecent = PSP->morerecent;
	    PSP->morerecent->lessrecent = PSP->lessrecent;
	    PSP->lessrecent = PSTATES.lessrecent;
	    PSP->morerecent = (pstate *)(&PSTATES);
	    PSTATES.lessrecent = PSP->lessrecent->morerecent = PSP;
	}
}

void	DeactivatePSPs()
{	pstate	*psp;

	for (	psp = PSTATES.lessrecent;
		psp != (pstate *)(&PSTATES) && psp->active;
		psp = psp->lessrecent ) {
	    psp->active = FALSE;
	}
}


void   	 SetPSP(pixratio,a,b,c,d)	/**************************************/
fract	 pixratio;
fract	 a,b,c,d;
{	pstate	*psp;
	int8	 lshift;
	int32	 magic;
	int32	 hdrpos,curpos;
	int32	 globalvars;
	int32	 i;
	f3array	*arrayh;
	fract	*arrayd;
	gmem	*gmemp;

	lshift = f3_handler.LShift;

	for (	psp = PSTATES.lessrecent;
		( (psp->fontname != FNAME)	    ||
		  (psp->pixratio != pixratio)	    ||
		  (psp->lshift != lshift)	    ||
		  (psp->a != a)			    ||
		  (psp->b != b)			    ||
		  (psp->c != c)			    ||
		  (psp->d != d) )		&&
		(psp != (pstate *)(&PSTATES));
		psp = psp->lessrecent );

	if (psp != (pstate *)(&PSTATES)) {	/* found */
	    PSP =	psp;
	    ActivatePSP();
	    f3_SetFontEncryption(psp->encrypt);
	    GLOBAL0 =	psp->global0;
	    GLOBALL =	psp->globall;
	    return;
	}

	/* the state isn't cached */
	psp = AllocPState();
	PSP = psp;
	ActivatePSP();

	F3SEEK(FP,0,0);
        magic =			f3_FontReadLINTNE(FP);
	psp->encrypt = ( magic == f3_EMAGICNUMBER ) ? TRUE : FALSE;
	f3_SetFontEncryption(psp->encrypt);
        hdrpos =		f3_FontReadLINTNE(FP);

        psp->sumtextbytes = 0;
        curpos =		F3TELL(FP);
        do {
            psp->sumtextbytes += f3_FontReadBINTNE(FP);
        } while ( ++curpos < hdrpos );

        psp->fontbbox[0] = floatfr(f3_FontReadFREALNE(FP));
        psp->fontbbox[1] = floatfr(f3_FontReadFREALNE(FP));
        psp->fontbbox[2] = floatfr(f3_FontReadFREALNE(FP));
        psp->fontbbox[3] = floatfr(f3_FontReadFREALNE(FP));

	globalvars =		f3_FontReadLINTNE(FP); /* psp? */
        /* globalsize */	f3_FontReadLINTNE(FP);
	/* tempsize */		f3_FontReadLINTNE(FP);
        /* tempsize+ */		f3_FontReadLINTNE(FP);
	/* stacksize */		f3_FontReadLINTNE(FP);	/* !!!!!!!!! */
	psp->htabdisp =		f3_FontReadLINTNE(FP);
	psp->preambledisp =	f3_FontReadLINTNE(FP);
	psp->htabslog =		f3_FontReadLINTNE(FP);
	psp->htabsize =      ((int32)1) << psp->htabslog;
	/* future extensions */	f3_FontReadLINTNE(FP);
				f3_FontReadLINTNE(FP);
				f3_FontReadLINTNE(FP);
				f3_FontReadLINTNE(FP);
				f3_FontReadLINTNE(FP);
				f3_FontReadLINTNE(FP);

	psp->fontname =		FNAME;
        psp->htabcachebase =	-HTABCACHE; /* ie, no part is mapped */
    	psp->pixratio =  pixratio;
    	psp->a = 	    a;
    	psp->b = 	    b;
    	psp->c = 	    c;
    	psp->d = 	    d;

	gmemp = (gmem *)AllocObj(gmembytes(globalvars),PERM);
	tagGMEM(gmemp);
	psp->global0 = gmemdatap(gmemp);
	psp->globall = psp->global0 + globalvars;
        GLOBAL0 =	psp->global0;
        GLOBALL =	psp->globall;
	for (i=0; i<=F3MAXOP; i++) {
	    (psp->global0 + i)->constant =	TRUE;
	    (psp->global0 + i)->funix =		i;
	}
	for (   ; i<globalvars; i++) {
	    (psp->global0 + i)->constant =	FALSE;
	    (psp->global0 + i)->funix =		UNDEFINEDix;
	}
	arrayh = (f3array *)AllocObj(f3arraybytes(4),TEMP);
	arrayh->entries = 4;
	tagARRAY(arrayh);
	arrayd = f3arraydatap(arrayh);
	*(arrayd+0) = a;
	*(arrayd+1) = b;
	*(arrayd+2) = c;
	*(arrayd+3) = d;
	SP->funix = ARRAYix;
	SP->arg.p = (char *)arrayh;
	SP++;

    	SeekPreamble(psp);
	ExecFile(FP);
	AllocPreambleDone();
}

/*-------------------------------------------------------------------------*/

void	GetPoint(pp)	/******************************************************/
pair_frXY    *pp;
{	struct tracestate *ts = &TraceState;

	if (ts->pointp >= ts->pointl)
		ts->pointp = ts->pointb;
    	pp->x = *ts->pointp++;
    	pp->y = *ts->pointp++;
	if (ts->factor1024 != 1) {
	    fract factor = fractf(ts->factor1024);

	    pp->x = frdiv(pp->x, factor);
	    pp->y = frdiv(pp->y, factor);
	}
}


/*-------------------------------------------------------------------------*/


bool 	NextSubpath( )	/**********************************************/
{	struct tracestate *ts = &TraceState;
	f3array	*arrayp;

    	if (! ts->f3pathisvalid)	return(FALSE);
    	if (ts->cpp <= SB) 	return(FALSE);

    	ts->cpp--;
	arrayp = (f3array *)(ts->cpp->arg.p);
    	DCHECK(INV_FONT,    ts->cpp->funix != ARRAYix);
    	ts->curvep = f3arraydatap(arrayp);
    	ts->curvel = ts->curvep + arrayp->entries;
    	ts->cpp--;
	arrayp = (f3array *)(ts->cpp->arg.p);
    	DCHECK(INV_FONT,    ts->cpp->funix != ARRAYix);
    	ts->pointp = ts->pointb = f3arraydatap(arrayp);
	ts->pointl = ts->pointb + arrayp->entries;

    	GetPoint(&ts->lastpoint);

    	return(TRUE);
}


bool    NextArc(arcp)	/**********************************************/
register arc_frSegment 	*arcp;
{	struct tracestate *ts = &TraceState;
    	register int32 	curve;

    	if (! ts->f3pathisvalid)	return(FALSE);

     	curve =	(ts->curvep >= ts->curvel) ?
			f3_NOTACURVE :
			floorfr(*ts->curvep++);

	arcp->a = ts->lastpoint;
    	if        (curve == f3_LINETOKEN) {
    	    arcp->type = arc_LINETYPE;
	    if (ts->curvep >= ts->curvel)	ts->pointp = ts->pointb;
    	    GetPoint(&(arcp->b));
    	    ts->lastpoint = arcp->b;
    	} else if (curve == f3_CONICTOKEN) {
    	    arcp->type = arc_CONICTYPE;
    	    arcp->sh = frdiv(ts->curvep[0],ts->curvep[1]);
	    ts->curvep += 2;
    	    GetPoint(&(arcp->b));
	    if (ts->curvep >= ts->curvel)	ts->pointp = ts->pointb;
    	    GetPoint(&(arcp->c));
    	    ts->lastpoint = arcp->c;
    	} else if (curve == f3_BEZIERTOKEN) {
    	    arcp->type = arc_BEZIERTYPE;
    	    GetPoint(&(arcp->b));
    	    GetPoint(&(arcp->c));
	    if (ts->curvep >= ts->curvel)	ts->pointp = ts->pointb;
    	    GetPoint(&(arcp->d));
    	    ts->lastpoint = arcp->d;
    	} else {
    	    return(FALSE);
    	}

    	return(TRUE);
}

bool	InitTraversal(trans,pixratio)		/******************************/
trans_dTrans	*trans;
FLOAT	    	 pixratio;
{	struct tracestate *ts = &TraceState;
    	FLOAT	 tmod;
	int32	 itmod;
    	FLOAT	 fsize;
	fract	 fra,frb,frc,frd;
	f3array	*arrayh;
    	fract	*arrayd;
	FLOAT	 fla,flb,flc,fld;
 	f3pair	*sp;

    	ts->f3pathisvalid = TRUE;

    	fsize =	    F3Path.size;

	ts->dustcontrol = ((trans->a*trans->d - trans->c*trans->b) > 0) ?
			path_RIGHTFDUST : path_LEFTFDUST;
	fla = abs(trans->a);
	flb = abs(trans->b);
	flc = abs(trans->c);
	fld = abs(trans->d);

	tmod = fsize * MAX4(fla,flb,flc,fld);
	itmod = tmod;

	ts->factor1024 = 1;
	if (!ts->fitting) {
	    ts->factor1024 = 1024/tmod;
	    if (ts->factor1024 < 1)	ts->factor1024 = 1.0;
	    fsize *= ts->factor1024;
	    tmod  *= ts->factor1024;
	    itmod = tmod;
	}
	f3_handler.LShift = 0;
	while (itmod >= MAX_FRACT_MOD) {
		itmod >>= 1;
		f3_handler.LShift++;
	}
	fsize /= (((int32)1)<<f3_handler.LShift);

	fra = fractf(fsize*trans->a);
	frb = fractf(fsize*trans->b);
	frc = fractf(fsize*trans->c);
	frd = fractf(fsize*trans->d);

    	if (!ts->dusting) {
    	    ts->dustcontrol = path_NOFDUST;
    	}

    	ERRORCODE = 0;
    	setjmp(ERRORJMP);
    	if (ERRORCODE != 0) {
	    ts->f3pathisvalid = FALSE;
	    DeactivatePSPs();
	    return(FALSE);
	}

	if (F3Path.name != FNAME) {		/* switch files */
	    if (FP) {
		F3CLOSE(FP);
		FNAME = NULL;
	    }
	    FP =	F3OPEN(F3Path.name,"r");
	    CHECK(NO_FONT,FP==NULL);
	    fcntl(fileno(FP), F_SETFD, 1);	/* close on exec */
	    FNAME =	F3Path.name;
	}

	AllocSymbolDone2();	/* the previous symbol's paths (in the stack)
				   will not be accessed anymore */
    	SP = SB;
    	LOCALL = LOCALB;
    	SetPSP(fractf(pixratio),fra,frb,frc,frd);

    	CHECK(NO_SYMBOL,FALSE==SeekSymbol((int32)F3Path.code));
    	SP = SB;	/* XXXX */
    	LOCALL = LOCALB;
	ExecFile(FP);
	AllocSymbolDone1();
	DeactivatePSPs();

    	/* now the stack should contain a normal character:
    	 *
    	 *  	TOP 	array: advance vector
    	 *  	    	array: displacement to contours' origin
    	 *  	    	array: bounding box [minx miny maxx maxy]
    	 *  	    	array: curves types + sharpness |
    	 *  	    	array: control points	    	|
    	 *
	 *
    	 * or a space character
	 *
    	 *  	TOP 	array: advance vector
    	 */

    	DCHECK(S_UFLO, (SP < (SB+5)) && (SP > (SB+1)));

	sp = SP;

    	/* raster advance */
    	sp--;
    	DCHECK(INV_FONT,    sp->funix != ARRAYix);
    	arrayh = (f3array *)(sp->arg.p);
	arrayd = f3arraydatap(arrayh);
    	DCHECK(INV_FONT,    arrayh->entries < 2);
    	ts->autot.a = fractf(trans->a);
    	ts->autot.b = fractf(trans->b);
    	ts->autot.c = fractf(trans->c);
    	ts->autot.d = fractf(trans->d);
    	ts->autot.dx = arrayd[0];
    	ts->autot.dy = arrayd[1];
	if (ts->factor1024 != 1) {
	    fract factor = fractf(ts->factor1024);

	    ts->autot.dx = frdiv(ts->autot.dx, factor);
	    ts->autot.dy = frdiv(ts->autot.dy, factor);
	}

    	if ( sp == SB ) {	/* this is a space character; make a null
				   bounding box and box displacement and
				   set <ts->cpp0> pointing to sp=SB */
	    ts->bbdims.lox = ts->bbdims.loy = ts->bbdims.hix = ts->bbdims.hiy = 0;
	    ts->bbdisp.x = ts->bbdisp.y = 0;
    	    ts->cpp0 = ts->cpp = SB;

    	    return( TRUE );
	}

	/* a normal (ie, non space) character */

    	sp--;		    	/* set box displacement */
    	DCHECK(INV_FONT,    sp->funix != ARRAYix);
    	arrayh = (f3array *)(sp->arg.p);
	arrayd = f3arraydatap(arrayh);
    	DCHECK(INV_FONT,    arrayh->entries < 2);
    	ts->bbdisp.x = arrayd[0];
    	ts->bbdisp.y = arrayd[1];

    	sp--;		    	/* set bounding box */
    	DCHECK(INV_FONT,    sp->funix != ARRAYix);
    	arrayh = (f3array *)(sp->arg.p);
	arrayd = f3arraydatap(arrayh);
    	DCHECK(INV_FONT,    arrayh->entries < 4);
#ifndef	sun386
	{
	    Rint32 shift = 16 - f3_handler.LShift;
	    ts->bbdims.lox = floorfr_shifted(arrayd[0], shift);
	    ts->bbdims.loy = floorfr_shifted(arrayd[1], shift);
	    ts->bbdims.hix = ceilingfr_shifted(arrayd[2], shift);
	    ts->bbdims.hiy = ceilingfr_shifted(arrayd[3], shift);
	}
#else
	ts->bbdims.lox = floorfr_shifted(arrayd[0],16 - f3_handler.LShift);
	ts->bbdims.loy = floorfr_shifted(arrayd[1],16 - f3_handler.LShift);
	ts->bbdims.hix = ceilingfr_shifted(arrayd[2],16 - f3_handler.LShift);
	ts->bbdims.hiy = ceilingfr_shifted(arrayd[3],16 - f3_handler.LShift);
#endif	/*sun386*/

	ts->cpp0 = ts->cpp = sp;	/* set ts->crvpntp pointing to sp,
		   			   just above the first subpath */

	if (ts->factor1024 != 1) {	/* scale box and box displacement */
	    fract factor = fractf(ts->factor1024);

	    ts->bbdisp.x = frdiv(ts->bbdisp.x, factor);
	    ts->bbdisp.y = frdiv(ts->bbdisp.y, factor);
	    ts->bbdims.lox = floorfr(frdiv(ts->bbdims.lox, factor));
	    ts->bbdims.loy = floorfr(frdiv(ts->bbdims.loy, factor));
	    ts->bbdims.hix = ceilingfr(frdiv(ts->bbdims.hix, factor));
	    ts->bbdims.hiy = ceilingfr(frdiv(ts->bbdims.hiy, factor));
	}

    	return(TRUE);
}

void    RestartTraversal()	/**********************************************/
{
	struct tracestate *ts = &TraceState;

    	if (!ts->f3pathisvalid)	return;

    	ts->cpp = ts->cpp0;
}


bool	f3_GetFontBBox(trans,bboxp)	/**************************************/
trans_dTrans	*trans;
bbox_dBBox  	*bboxp;
{	struct tracestate *ts = &TraceState;
	FLOAT		 v1,v2,v3,v4;
	pstate		*psp;

    	ts->f3pathisvalid = TRUE;

    	ERRORCODE = 0;
    	setjmp(ERRORJMP);
    	if (ERRORCODE != 0) {
	    ts->f3pathisvalid = FALSE;
	    return(FALSE);
	}

	if (F3Path.name != FNAME) {		/* switch files */
	    if (FP) {
		F3CLOSE(FP);
		FNAME = NULL;
	    }
	    FP =	F3OPEN(F3Path.name,"r");
	    CHECK(NO_FONT,FP==NULL);
	    fcntl(fileno(FP), F_SETFD, 1);	/* close on exec */
	    FNAME =	F3Path.name;
	}

    	SP = SB;
    	LOCALL = LOCALB;
    	SetPSP(FRONE,FRONE,FRZERO,FRONE,FRZERO); /* args don't matter; we just
						    want the header... */
	DeactivatePSPs();
	psp = PSP;

#define	LOX	psp->fontbbox[0]
#define	LOY	psp->fontbbox[1]
#define	HIX	psp->fontbbox[2]
#define	HIY	psp->fontbbox[3]

	v1 = LOX * trans->a;
	v3 = HIX * trans->a;
	v2 = LOY * trans->c;
	v4 = HIY * trans->c;
	bboxp->lox = F3Path.size * (min(v1,v3) + min(v2,v4));
	bboxp->hix = F3Path.size * (max(v1,v3) + max(v2,v4));

	v1 = LOX * trans->b;
	v3 = HIX * trans->b;
	v2 = LOY * trans->d;
	v4 = HIY * trans->d;
	bboxp->loy = F3Path.size * (min(v1,v3) + min(v2,v4));
	bboxp->hiy = F3Path.size * (max(v1,v3) + max(v2,v4));

	return(TRUE);
}


void	GetBBox(bboxp)	/**********************************************/
bbox_iBBox  	*bboxp;
{	struct tracestate *ts = &TraceState;

    	*bboxp = ts->bbdims;
}

void	GetDisp(dispp)	/**********************************************/
pair_frXY    	*dispp;
{	struct tracestate *ts = &TraceState;

    	*dispp = ts->bbdisp;
}

void	GetAutoRelative(tp)	/**********************************************/
trans_frTrans	*tp;
{	struct tracestate *ts = &TraceState;

    	*tp = ts->autot;
}

int32	GetDustControl()	/**********************************************/
{	struct tracestate *ts = &TraceState;

    	return(ts->dustcontrol);
}

/* edm Jun 20, 91 */
int32	GetFillMode()		/**********************************************/
{
	return(path_NZFILL);
}

void	f3_SetCacheLimit(allowed)	/**************************************/
long	allowed;
{
	AllocAllowed(allowed);
}

bool	f3_PathInitialize()	/**********************************************/
{	struct tracestate *ts = &TraceState;
	register path_handler *ph = &f3_handler;

	AllocInitialize();

    	ts->fitting = TRUE;
	ts->dusting = TRUE;

	FP = NULL;

	SP = SB =	(f3pair *)malloc(sizeof(f3pair)*STACKSIZE);
	SL =		SB + STACKSIZE;
	LOCALB =	(f3pair *)malloc(sizeof(f3pair)*LOCALSIZE);
	LOCALE =	LOCALB + LOCALSIZE;
	
    	ph->InitTraversal =  	InitTraversal;
    	ph->RestartTraversal =	RestartTraversal;
    	ph->NextSubpath =    	NextSubpath;
    	ph->NextArc =	    	NextArc;
    	ph->SavePath =	    	SavePath;
    	ph->RestorePath =    	RestorePath;
    	ph->GetBBox =	    	GetBBox;
    	ph->GetDisp =	    	GetDisp;
    	ph->GetAutoRelative =	GetAutoRelative;
    	ph->GetPathSize =    	GetPathSize;
    	ph->GetDustControl = 	GetDustControl;
    	ph->GetFillMode = 	GetFillMode;
    	F3Path.handler =    	ph;

	F3Path.name   = NULL;
	F3Path.class  = "ANY";
	F3Path.device = "";
	f3_errno = 0;

	showINIT();

    	return(TRUE);
}





void	HeapSort(array,n)	/**********************************************/
int32   *array;
int32    n;
{
    /* from Numerical Recipes by Press, Flannery, Teukolsky and Vetterling */
    int32   l,i,j,k, val;

    if ( n == 1 ) return;    /* so that we can handle 1 symbol. may 5/18/89  */

    l = n/2+1;
    k = n;

    while (TRUE) {
    	if (l > 1) {
    	    l--;
    	    val=array[l-1];
    	} else {
    	    val = array[k-1];
    	    array[k-1] = array[0];
    	    k--;
    	    if (k==1) {
    	    	array[0] = val;
    	    	break;
    	    }
    	}
    	i = l;
    	j = l+l;
    	while (j <= k) {
    	    if (j < k) {
    	    	if (array[j-1] < array[j])
    	    	    j++;
    	    }
    	    if (val<array[j-1]) {
    	    	array[i-1] = array[j-1];
    	    	i = j;
    	    	j += j;
    	    } else
    	    	j = k + 1;
    	}
    	array[i-1] = val;
    }
}

int32	f3_GetSymbolCodes(codes,maxcount)	/******************************/
int32	*codes;
int32	 maxcount;
{	struct tracestate *ts = &TraceState;
	pstate	*psp;
	FILE	*fp;
	int32	*savecodes;
	int32	 hashindex,
		 cacheindex,
		 disp;
	int	 count;
	int32	 code;

    	ts->f3pathisvalid = TRUE;

    	ERRORCODE = 0;
    	setjmp(ERRORJMP);
    	if (ERRORCODE != 0) {
	    return(-1);
	}

	if (F3Path.name != FNAME) {		/* switch files */
	    if (FP) {
		F3CLOSE(FP);
		FNAME = NULL;
	    }
	    FP =	F3OPEN(F3Path.name,"r");
	    CHECK(NO_FONT,FP==NULL);
	    fcntl(fileno(FP), F_SETFD, 1);	/* close on exec */
	    FNAME =	F3Path.name;
	}
	fp = FP;

    	SP = SB;
    	LOCALL = LOCALB;
    	SetPSP(FRONE,FRONE,FRZERO,FRONE,FRZERO); /* args don't matter; we just
						    want the header... */
	DeactivatePSPs();
	psp = PSP;

	count = 0;
	savecodes = codes;
	for (hashindex=0; hashindex < psp->htabsize; hashindex++) {
	    (void) SeekSymbol(hashindex); /* this repositions the hashing
						table, if necessary */
	    cacheindex = hashindex - psp->htabcachebase;

	    disp = psp->htabcache[cacheindex];
	    while (disp) {
		if (0 != F3SEEK(fp,disp,(long)0))
		    return(-1);
		code = f3_FontReadLINTNE(fp);
		if (count >= maxcount)
		    return(-1);
		*codes++ = code;
		count++;
		disp = f3_FontReadLINTNE(fp);
	    }
	}

    	if (count > 1)
    	    HeapSort(savecodes,count);

    	return(count);
}

int32	f3_ExtError()
{
	return (f3_errno);
}
