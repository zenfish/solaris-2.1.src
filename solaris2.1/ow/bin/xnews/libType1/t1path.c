#ident "@(#)t1path.c	1.2 91/12/09	LIBTYPE1 SMI"

/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1989, 1987 by Sun Microsystems, Inc.      *
 *                                                           *
 *   This program is protected by Federal Copyright Law.     *
 *   No part of this program may be reproduced, stored in    *
 *   a retrieval system, translated, transcribed, or         *
 *   transmitted, in any form or by any means manual,        *
 *   electric, electronic, electro-magnetic, mechanical,     *
 *   optical, or otherwise, without prior explicit written   *
 *   permission from Sun Microsystems, Inc.                  *
 *                                                           *
 *************************************************************
 */

#include	<stdio.h>
#include	<math.h>

#include	<Core/core.h>

#include	<folio/cdefs.h>
#include	<folio/frmath.h>

#include	<folio.private/common.h>
#include	<folio.private/arc.h>
#include	<folio.private/path.h>

/* #include	"psscanner.h" */
/* #include	"map.h" */
/* #include	"fontcache.h" */
#include	"t1font.h"
#include	"interp.h"



/*---------------------------------------------------------------
  		ADOBE TYPE 1 PATH DEFINTION
-----------------------------------------------------------------*/
/*
 *    	The paths handled by this path handler are shapes contained inside
 *	Adobe Type 1 fonts.
 *    	A path is defined by four items:
 *    	    - Character name: The PS name identifying the character of the
 *		font.
 *    	    - Character size: A scale to be applied to the dimensions of the
 *		item (the actual size depends also on the transformation, of
 *		course).
 *	    - The font handle: which gives direct access to the internal
 *		form of the font
 *	    - The path handler: a collection of routines that know how
 *		to deal with this particular type of path definition.
 */

#define	t1_MXNMSZ	128

typedef struct {
	t1_TYPFont	*font;
	struct object	name;
    	FLOAT	 	size;	
    	path_handler	*handler;/* progs that know about t1 paths */
} t1_TYPPath;


t1_TYPPath	t1_CurrPath;



/*
 *	THE ADOBE TYPE 1 PATH HANDLER
 */

path_handler	t1_Handler;



/*
 *	DEFINING THE CURRENT PATH
 */

/*  	
 * Each of the following two functions sets a component 
 * of the current Type 1 path definition.
 */

void	t1_SetSize( size )
FLOAT	size;
{
	t1_CurrPath.size = size;
}

void	t1_SetCode( name )
struct object	name;
{
	t1_CurrPath.name = name;
}

bool   	t1_SetFont( font )
t1_TYPFont	*font;
{
	t1_CurrPath.font = font;
}	


/*---------------------------------------------------------------
	    CONTROL OF IMAGING AND MEMORY USAGE
-----------------------------------------------------------------*/

bool		t1_GridFitting,
		t1_Dusting;


void	t1_SetGridFitting( gridfitting, dusting)
bool	gridfitting;
bool	dusting;
{	
    	t1_GridFitting = gridfitting;
    	t1_Dusting = dusting;
}


/*---------------------------------------------------------------
		PATH TRACING STATE
-----------------------------------------------------------------*/


typedef struct {
	fract		xscale,	/* from font to pseudo device coordinates */
			yscale,
			resta,	/* remainder of the transformation */
			restb,
			restc,
			restd;
	int8		*tstart,/* to traverse the path types */
			*tcurr;
	fract		*pstart,/* to traverse the path coordinates */
			*pcurr;
	int32		pcnt,	/* number of elements in point sequence */
			tcnt;	/* number of elements in types sequence */
} t1_TYPTState;


t1_TYPTState	t1_TraceState;


/* 
 * To generate contours that leave the inside to the right 
 * contrary to the Type 1 assumption in which the inside is
 * to the left set the following variable to TRUE; if FALSE,
 * the Type 1 direction is kept.
 * I should have made it a compiler switch, but I like it better
 * like this and the amount of code to be saved is negligible.
 */

bool	t1_REVERSET1PATH = TRUE;


/*---------------------------------------------------------------
		THE ADOBE TYPE 1 PATH HANDLER
-----------------------------------------------------------------*/


/*
 *	SAVING AND RESTORING THE CURRENT PATH DEFINITION
 */

int32 	t1_GetPathSize()
{
    	return(sizeof(t1_TYPPath));
}

void	t1_SavePath( destp )
int32	*destp;
{
    	*((t1_TYPPath *)destp) = t1_CurrPath;
}

void	t1_RestorePath(sourcep)
int32	*sourcep;
{
    	t1_CurrPath = *((t1_TYPPath *) sourcep);
}


/*
 *	SETTING EVERYTHING UP
 */

#define	t1_MAX4(v1,v2,v3,v4)	(max(max(v1,v2),max(v3,v4)))
#define	t1_MAXMODULUS		4

bool	t1_InitTraversal( trans, pixratio )
trans_dTrans	*trans;
FLOAT	    	 pixratio;
{
	path_handler	*h = &t1_Handler;
	t1_TYPPath	*p = &t1_CurrPath;
	t1_TYPTState	*s = &t1_TraceState;
	trans_dTrans	fonttr;
	FLOAT		determ,
			sx, sy,
			fla, flb, flc, fld,
			modulus;
	fract		fra, frb, frc, frd;
	int32		imodulus;
	/* get the appropriate font handle */
	t1_SetCurrFont(p->font);
#ifdef notdef
	/* get the font transformation */
	t1_CurrFontMatrix(&fonttr);
	/* pre-multiply it to the client-supplied transform */
	fla = (fonttr.a * trans->a) + (fonttr.b * trans->c);
	flb = (fonttr.a * trans->b) + (fonttr.b * trans->d);
	flc = (fonttr.c * trans->a) + (fonttr.d * trans->c);
	fld = (fonttr.c * trans->b) + (fonttr.d * trans->d);
#else
	fla = trans->a;
	flb = trans->b;
	flc = trans->c;
	fld = trans->d;
#endif
	/* break it down into a shift, a scale and the rest */
	modulus = t1_MAX4( fla, flb, flc, fld ) * p->size;
	determ = abs( (fla * fld) - (flc * flb) );
	sx = determ / max( abs(flc), abs(fld) );
	sy = determ / max( abs(fla), abs(flb) );
	fla /= sx; flc /= sx;
	flb /= sy; fld /= sy;
	sx *= p->size; sy *= p->size;
	imodulus = round(modulus);
	h->LShift = 0;
	while ( imodulus >= t1_MAXMODULUS ) {
		imodulus >>= 1;
		h->LShift++;
	}
	sx /= (FLOAT) ((int32) 1 << h->LShift);
	sy /= (FLOAT) ((int32) 1 << h->LShift);
	s->xscale = fractf(sx);
	s->yscale = fractf(sy);
	s->resta = fractf(fla);
	s->restb = fractf(flb);
	s->restc = fractf(flc);
	s->restd = fractf(fld);
	/* interpret the appropriate character from the font */
	if ( ! t1_InterpretChar( p->name,
				 s->xscale, 
				 s->yscale ) )
		return( FALSE );
	t1_CurrCharPath( &s->pstart, &s->pcnt, &s->tstart, &s->tcnt );
	if ( t1_REVERSET1PATH ) {
		s->pcurr = s->pstart + s->pcnt + 1;
		s->tcurr = s->tstart + s->tcnt - 1;
	} else {
		s->pcurr = s->pstart - 2;
		s->tcurr = s->tstart;
	}
	return( TRUE );
}


/*
 *	SETTING UP THE RE-TRAVERSING OF THE PATH
 */

void	t1_RestartTraversal()
{
	t1_TYPTState	*s = &t1_TraceState;
	if ( t1_REVERSET1PATH ) {
		s->pcurr = s->pstart + s->pcnt + 1;
		s->tcurr = s->tstart + s->tcnt - 1;
	} else {
		s->pcurr = s->pstart - 2;
		s->tcurr = s->tstart;
	}
}


/*
 *	TRAVERSING THE PATH AND GETTING CHARACTER DEPENDENT INFO
 *	ALL THESE FUNCTIONS REQUIRE PRIOR EXECUTION OF InitTraversal
 */

bool	t1_NextSubpath()
{
	int8	*tp = t1_TraceState.tcurr;
	fract	*pp = t1_TraceState.pcurr;
	bool	done = FALSE;
	do {
		switch ( *tp ) {
			case t1_CONTOUR:
				if ( t1_REVERSET1PATH ) {
					pp -= 2;
					tp--;
				} else {
					pp += 2;
					tp++;
				}
				done = true;
				break;
			case t1_LINE:
				if ( t1_REVERSET1PATH ) {
					pp -= 2;
					tp--;
				} else {
					pp += 2;
					tp++;
				}
				break;
			case t1_BEZIER:
				if ( t1_REVERSET1PATH ) {
					pp -= 6;
					tp--;
				} else {
					pp += 6;
					tp++;
				}
				break;
			case t1_END:
				if ( t1_REVERSET1PATH ) {
					if ( t1_TraceState.tcnt == 1 )
						return( FALSE );
					pp -= 2;
					tp--;
					done = true;
				} else
					return( FALSE );
				break;
			default: /* uhh???? */
				return( FALSE );
		}
	} while ( !done );
	t1_TraceState.tcurr = tp;
	t1_TraceState.pcurr = pp;
	return ( TRUE );
}


bool	t1_NextArc( arc )
arc_frSegment	*arc;
{
	int8	t = *t1_TraceState.tcurr;
	if ( (t == t1_CONTOUR) || (t == t1_END) )
			return( FALSE );
	{
		t1_TYPTState	*s = &t1_TraceState;
		fract		*pp = t1_TraceState.pcurr,
				x, y,
				a, b, c, d;
		a = s->resta; b = s->restb; 
		c = s->restc; d = s->restd;
		if ( t == t1_LINE ) {
			arc->type = arc_LINETYPE;
			if ( t1_REVERSET1PATH ) {
				y = *pp--; x = *pp--;
			} else {
				x = *pp++; y = *pp++;
			}
			arc->a.x = frmul(x,a) + frmul(y,c);
			arc->a.y = frmul(x,b) + frmul(y,d);
			if ( t1_REVERSET1PATH ) {
				y = *pp--; x = *pp;
			} else {
				x = *pp++; y = *pp;
			}
			arc->b.x = frmul(x,a) + frmul(y,c);
			arc->b.y = frmul(x,b) + frmul(y,d);
			if ( t1_REVERSET1PATH ) {
				t1_TraceState.pcurr = pp + 1;
				t1_TraceState.tcurr--;
			} else {
				t1_TraceState.pcurr = pp - 1;
				t1_TraceState.tcurr++;
			}
			return ( TRUE );
		} else  if ( t == t1_BEZIER ) {
			arc->type = arc_BEZIERTYPE;
			if ( t1_REVERSET1PATH ) {
				y = *pp--; x = *pp--;
			} else {
				x = *pp++; y = *pp++;
			}
			arc->a.x = frmul(x,a) + frmul(y,c);
			arc->a.y = frmul(x,b) + frmul(y,d);
			if ( t1_REVERSET1PATH ) {
				y = *pp--; x = *pp--;
			} else {
				x = *pp++; y = *pp++;
			}
			arc->b.x = frmul(x,a) + frmul(y,c);
			arc->b.y = frmul(x,b) + frmul(y,d);
			if ( t1_REVERSET1PATH ) {
				y = *pp--; x = *pp--;
			} else {
				x = *pp++; y = *pp++;
			}
			arc->c.x = frmul(x,a) + frmul(y,c);
			arc->c.y = frmul(x,b) + frmul(y,d);
			if ( t1_REVERSET1PATH ) {
				y = *pp--; x = *pp;
			} else {
				x = *pp++; y = *pp;
			}
			arc->d.x = frmul(x,a) + frmul(y,c);
			arc->d.y = frmul(x,b) + frmul(y,d);
			if ( t1_REVERSET1PATH ) {
				t1_TraceState.pcurr = pp + 1;
				t1_TraceState.tcurr--;
			} else {
				t1_TraceState.pcurr = pp - 1;
				t1_TraceState.tcurr++;
			}
			return ( TRUE );
		} else /* uh??? */
			return( FALSE );
	}
}


void	t1_GetBBox( bx )
bbox_iBBox	*bx;
{
	t1_TYPTState	*s = &t1_TraceState;
	bbox_frBBox	bb;
	fract		a, b, c, d;
	t1_CurrCharBBox( &bb );
	a = s->resta; b = s->restb; 
	c = s->restc; d = s->restd;
	/* shifty way of transforming the bbox */
	if ( a > 0 ) {
		if ( c > 0 ) {
			bx->lox = floorfr(frmul(a,bb.lox)+frmul(c,bb.loy));
			bx->hix = ceilingfr(frmul(a,bb.hix)+frmul(c,bb.hiy));
		} else { /* c <= 0 */
			bx->lox = floorfr(frmul(a,bb.lox)+frmul(c,bb.hiy));
			bx->hix = ceilingfr(frmul(a,bb.hix)+frmul(c,bb.loy));
		}
	} else { /* a <=0 */
		if ( c > 0 ) {
			bx->lox = floorfr(frmul(a,bb.hix)+frmul(c,bb.loy));
			bx->hix = ceilingfr(frmul(a,bb.lox)+frmul(c,bb.hiy));
		} else { /* c <= 0 */
			bx->lox = floorfr(frmul(a,bb.hix)+frmul(c,bb.hiy));
			bx->hix = ceilingfr(frmul(a,bb.lox)+frmul(c,bb.loy));
		}
	}
	if ( b > 0 ) {
		if ( d > 0 ) {
			bx->loy = floorfr(frmul(b,bb.lox)+frmul(d,bb.loy));
			bx->hiy = ceilingfr(frmul(b,bb.hix)+frmul(d,bb.hiy));
		} else { /* d <= 0 */
			bx->loy = floorfr(frmul(b,bb.lox)+frmul(d,bb.hiy));
			bx->hiy = ceilingfr(frmul(b,bb.hix)+frmul(d,bb.loy));
		}
	} else { /* b <=0 */
		if ( d > 0 ) {
			bx->loy = floorfr(frmul(b,bb.hix)+frmul(d,bb.loy));
			bx->hiy = ceilingfr(frmul(b,bb.lox)+frmul(d,bb.hiy));
		} else { /* d <= 0 */
			bx->loy = floorfr(frmul(b,bb.hix)+frmul(d,bb.hiy));
			bx->hiy = ceilingfr(frmul(b,bb.lox)+frmul(d,bb.loy));
		}
	}
}


void	t1_GetDisp( disp )
pair_frXY	*disp;
{
	t1_TYPTState	*s = &t1_TraceState;
	pair_frXY	ds;
	fract		a, b, c, d;
	t1_CurrCharDisp( &ds );
	a = s->resta; b = s->restb; 
	c = s->restc; d = s->restd;
	disp->x = frmul(ds.x,a) + frmul(ds.y,c);
	disp->y = frmul(ds.x,b) + frmul(ds.y,d);
}


void	t1_GetAutoRelative( tr )
trans_frTrans	*tr;
{
	t1_TYPTState	*s = &t1_TraceState;
	pair_frXY	ad;
	fract		a, b, c, d;
	t1_CurrCharAdvance( &ad );
	a = s->resta; b = s->restb; 
	c = s->restc; d = s->restd;
	tr->a = tr->d = FRONE;
	tr->b = tr->c = FRZERO;
	tr->dx = frmul(ad.x,a) + frmul(ad.y,c);
	tr->dy = frmul(ad.x,b) + frmul(ad.y,d);
}


int32	t1_GetDustControl()
{
	t1_TYPTState	*s = &t1_TraceState;
	if ( !t1_Dusting )
		return( path_NOFDUST );
	if ( frmul(s->resta,s->restd) >= frmul(s->restc,s->restb) )
		return( t1_REVERSET1PATH?path_RIGHTFDUST:path_LEFTFDUST );
	return( t1_REVERSET1PATH?path_LEFTFDUST:path_RIGHTFDUST );
}


int32	t1_GetFillMode()
{
	return(path_NZFILL);
}



#ifdef notdef
/*
 *	GETTING THE INFO THAT DEPENDS ONLY ON THE FONT, NOT THE
 *	CURRENT CHARACTER
 */


void	t1_GetFontBBox( tr, bx )
trans_dTrans	*tr;
bbox_dBBox	*bx;
{
	trans_dTrans	ft;
	bbox_iBBox	fb;
	FLOAT		a, b, c, d, size;
	t1_TYPPath	*p = &t1_CurrPath;
	t1_SetCurrFont(p->font);
	t1_CurrFontMatrix( &ft );
	t1_CurrFontBBox( &fb );
	size = p->size;
	a = size * (ft.a * tr->a + ft.b * tr->c);
	b = size * (ft.a * tr->b + ft.b * tr->d);
	c = size * (ft.c * tr->a + ft.d * tr->c);
	d = size * (ft.c * tr->b + ft.d * tr->d);
	if ( a > 0.0 ) {
		if ( c > 0.0 ) {
			bx->lox = a * (FLOAT)fb.lox + c * (FLOAT)fb.loy;
			bx->hix = a * (FLOAT)fb.hix + c * (FLOAT)fb.hiy;
		} else { /* c <= 0.0 */
			bx->lox = a * (FLOAT)fb.lox + c * (FLOAT)fb.hiy;
			bx->hix = a * (FLOAT)fb.hix + c * (FLOAT)fb.loy;
		}
	} else { /* a <=0.0 */
		if ( c > 0.0 ) {
			bx->lox = a * (FLOAT)fb.hix + c * (FLOAT)fb.loy;
			bx->hix = a * (FLOAT)fb.lox + c * (FLOAT)fb.hiy;
		} else { /* c <= 0.0 */
			bx->lox = a * (FLOAT)fb.hix + c * (FLOAT)fb.hiy;
			bx->hix = a * (FLOAT)fb.lox + c * (FLOAT)fb.loy;
		}
	}
	if ( b > 0.0 ) {
		if ( d > 0.0 ) {
			bx->loy = b * (FLOAT)fb.lox + d * (FLOAT)fb.loy;
			bx->hiy = b * (FLOAT)fb.hix + d * (FLOAT)fb.hiy;
		} else { /* d <= 0.0 */
			bx->loy = b * (FLOAT)fb.lox + d * (FLOAT)fb.hiy;
			bx->hiy = b * (FLOAT)fb.hix + d * (FLOAT)fb.loy;
		}
	} else { /* b <=0.0 */
		if ( d > 0.0 ) {
			bx->loy = b * (FLOAT)fb.hix + d * (FLOAT)fb.loy;
			bx->hiy = b * (FLOAT)fb.lox + d * (FLOAT)fb.hiy;
		} else { /* d <= 0.0 */
			bx->loy = b * (FLOAT)fb.hix + d * (FLOAT)fb.hiy;
			bx->hiy = b * (FLOAT)fb.lox + d * (FLOAT)fb.loy;
		}
	}
}

#endif


/*
 *	INITIALIZATION OF EVERYTHING
 */


bool	t1_PathInitialize()
{
	t1_TYPPath	*p = &t1_CurrPath;
	path_handler	*ph = &t1_Handler;
    	ph->InitTraversal =  	t1_InitTraversal;
    	ph->RestartTraversal =	t1_RestartTraversal;
    	ph->NextSubpath =    	t1_NextSubpath;
    	ph->NextArc =	    	t1_NextArc;
    	ph->SavePath =	    	t1_SavePath;
    	ph->RestorePath =    	t1_RestorePath;
    	ph->GetBBox =	    	t1_GetBBox;
    	ph->GetDisp =	    	t1_GetDisp;
    	ph->GetAutoRelative =	t1_GetAutoRelative;
    	ph->GetPathSize =    	t1_GetPathSize;
    	ph->GetDustControl = 	t1_GetDustControl;
	ph->GetFillMode =	t1_GetFillMode;
	ph->LShift = 0;
	p->font = NULL;
	p->size = 1.0;
	p->handler = ph;
	t1_GridFitting = TRUE;
	t1_Dusting = TRUE;
	return( TRUE );
}


