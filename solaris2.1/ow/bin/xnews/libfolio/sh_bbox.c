#ident "@(#)sh_bbox.c	23.4 91/07/06 LIBFOLIO SMI"

/* from bbox.c 2.1 90/01/18 */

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

#include "cdefs.h"
#include "common.h"

/*---------------------------------------------------------------
    	BOUNDING BOXES - TYPESCLR INTERNAL ROUTINES
---------------------------------------------------------------*/


/* 
    expanding a bounding box <*b> to include a point <*p>
*/

void	bbox_iExpandToIncludePoint(b, p)
bbox_iBBox  *b;
pair_iXY    *p;
{
    if ( p->x > b->hix )
    	b->hix = p->x;
    else if ( p->x < b->lox )
    	b->lox = p->x;
    if ( p->y > b->hiy )
    	b->hiy = p->y;
    else if ( p->y < b->loy )
    	b->loy = p->y;

}

/* 
    filling in a bounding box <*b> given the lox <x>, loy <y>,
    x dimension <xsz> and y dimension <ysz>
*/

#ifdef	notdef
void	bbox_iFill(b,x,y,xsz,ysz)
bbox_iBBox  *b;
int32	x, y, xsz, ysz;
{
    b->lox = x;
    b->loy = y;
    b->hix = x + xsz;
    b->hiy = y + ysz;
}
#endif	/*notdef*/

/*-------------------------------------------------------------*/

/*
    enlarge/scale  bbox <*b1> by a value <d>  to get new bbox <*b2> 
*/

#ifdef	notdef
void	bbox_iEnlarge(b2, b1, d)
bbox_iBBox  *b2, *b1;
int32	    d;
{
    b2->lox = b1->lox - d;
    b2->loy = b1->loy - d;
    b2->hix = b1->hix + d;
    b2->hiy = b1->hiy + d;
}
#endif	/*notdef*/

/*-------------------------------------------------------------*/

