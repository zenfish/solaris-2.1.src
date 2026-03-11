#ident "@(#)sh_line.c	23.4 91/07/06 LIBFOLIO SMI"

/* from line.c 2.1 90/01/18 */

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

#include	"cdefs.h"
#include	"common.h"

/*-------------------------------------------------------------------
  	MANIPULATION OF STRAIGHT LINES
-------------------------------------------------------------------*/

/*
    Simple manipulations on lines of the form mx+ny+p
*/

/*-----------------------------------------------------------------*/

/* creating a vertical line x = v*/

void	line_dLineVertical(v,l)
FLOAT	v;
line_dLine	*l;
{
   	l->m = 1.0; l->n = 0.0; l->p = -v;
}


#ifdef	notdef
void	line_iLineVertical(v,l)
int32	v;
line_iLine	*l;
{
   	l->m = 1; l->n = 0; l->p = -v;
}
#endif	/*notdef*/

/*-----------------------------------------------------------------*/

/* creating a horizontal line  y = h */

#ifdef	notdef
void	line_iLineHorizontal(h,l)
int32	h;
line_iLine	*l;
{
   	l->m = 0; l->n = 1; l->p = -h;
}
#endif	/*notdef*/


void	line_dLineHorizontal(h,l)
FLOAT	h;
line_dLine	*l;
{
   	l->m = 0.0; l->n = 1.0; l->p = -h;
}

/*-----------------------------------------------------------------*/

/* creating a line from two points */

void	line_iLineFrom2Points(p1,p2,l)
pair_iXY	*p1;
pair_iXY	*p2;
line_iLine	*l;
{
   	l->m = (p2->y - p1->y);
   	l->n = (p1->x - p2->x);
    	l->p = (p1->y)*(p2->x) - (p2->y)*(p1->x);
}

void	line_dLineFrom2Points(p1,p2,l)
pair_dXY	*p1;
pair_dXY	*p2;
line_dLine	*l;
{
   	l->m = ((p2->y) - (p1->y));
   	l->n = ((p1->x) - (p2->x));
    	l->p = (p1->y)*(p2->x) - (p2->y)*(p1->x);
}

/*-----------------------------------------------------------------*/

/* creating a line from a point and a slope */

#ifdef	notdef
void	line_iLineFromPointAndSlope(pt,sl,l)
pair_iXY	*pt;
pair_iXY	*sl;
line_iLine	*l;
{
   	l->m = sl->y;
   	l->n = -(sl->x);
   	l->p = -( ((l->m)*(pt->x)) + ((l->n)*(pt->y)) );
}
#endif	/*notdef*/

#ifdef	notdef
void	line_dLineFromPointAndSlope(pt,sl,l)
pair_dXY	*pt;
pair_dXY	*sl;
line_dLine	*l;
{
   	l->m = sl->y;
   	l->n = -(sl->x);
   	l->p = -( ((l->m)*(pt->x)) + ((l->n)*(pt->y)) );
}
#endif	/*notdef*/

/*-----------------------------------------------------------------*/

/* to scale a line equation */

void	line_iLineScaling(r,l,f)
line_iLine	*r;
line_iLine	*l;
int32	f;
{
   	r->m = f*(l->m); r->n = f*(l->n); r->p = f*(l->p);
}

#ifdef	notdef
void	line_dLineScaling(r,l,f)
line_dLine	*r;
line_dLine	*l;
FLOAT	f;
{
   	r->m = f*(l->m); r->n = f*(l->n); r->p = f*(l->p);
}
#endif	/*notdef*/

/*-----------------------------------------------------------------*/
/* particular case of the above */

#ifdef	notdef
void	line_iLineFlip(l)
line_iLine	*l;
{
   	l->m = -(l->m); l->n = -(l->n); l->p = -(l->p);
}
#endif	/*notdef*/

#ifdef	notdef
void	line_dLineFlip(l)
line_dLine	*l;
{
   	l->m = -(l->m); l->n = -(l->n); l->p = -(l->p);
}
#endif	/*notdef*/

/*-----------------------------------------------------------------*/

/* to evaluate a line of the above form at a point */

int32	line_iLineEvaluation(l,pt)
line_iLine	*l;
pair_iXY	*pt;
{
    return( ((l->m) * (pt->x)) + ((l->n) * (pt->y)) + (l->p) );
}

FLOAT	line_dLineEvaluation(l,pt)
line_dLine	*l;
pair_dXY	*pt;
{
    return( ((l->m) * (pt->x)) + ((l->n) * (pt->y)) + (l->p) );
}

/*-----------------------------------------------------------------*/

/* line intersection */

#ifdef	notdef
void	line_iLineIntersection(l1,l2,pt)
line_iLine	*l1;
line_iLine	*l2;
pair_iXY	*pt;
{
   	int32   den;
   	den = ( ((l1->m) * (l2->n)) - ((l2->m) * (l1->n)) );
    if ( den == 0 )
  	 	pt->x = pt->y = 0;
   	else {
   	    pt->x = ( ((l1->n) * (l2->p)) - ((l2->n)*(l1->p)) )/den;
   	    pt->y = -( ((l1->m) * (l2->p)) - ((l2->m) * (l1->p)) )/den;
   	}
}
#endif	/*notdef*/

void	line_dLineIntersection(l1,l2,pt)
line_dLine	*l1;
line_dLine	*l2;
pair_dXY	*pt;
{
   	FLOAT   den;
   	den = ( ((l1->m) * (l2->n)) - ((l2->m) * (l1->n)) );
    if ( den == 0 )
  	 	pt->x = pt->y = 0;
   	else {
   	    pt->x = ( ((l1->n) * (l2->p)) - ((l2->n)*(l1->p)) )/den;
   	    pt->y = -( ((l1->m) * (l2->p)) - ((l2->m) * (l1->p)) )/den;
   	}
}

/*-----------------------------------------------------------------*/

/* manhattan distance between a point and a line */

#ifdef	notdef
FLOAT	line_iLineManhattanDistance(l,p)
line_iLine	*l;
pair_iXY	*p;
{	
	FLOAT	result;

	result = (math_FloatAbs(line_iLineEvaluation(l,p)) /
    			max(math_FloatAbs(l->m),math_FloatAbs(l->n)) );
	return(result);

}
#endif	/*notdef*/

#ifdef	notdef
FLOAT	line_dLineManhattanDistance(l,p)
line_dLine	*l;
pair_dXY	*p;
{	
	FLOAT	result;

	result = (math_FloatAbs(line_dLineEvaluation(l,p)) /
    			max(math_FloatAbs(l->m),math_FloatAbs(l->n)) );
	return(result);

}
#endif	/*notdef*/

/*-----------------------------------------------------------------*/

