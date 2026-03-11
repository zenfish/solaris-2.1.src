/*
 * @(#) arc.h 2.3 90/01/18
 *
 */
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

#ifdef	COMMENT

	The first call to the archandler should always be to split up the
	arc into segments that span at most one quadrant, and push them onto 
	the arc_stack. This is done by a call to 

			arc_SplitArcAndFillStack(arc,LShift) .

	When the stack has been created, the arc segment on the top is the 
	only one that can be used. A call to 

			arc_PopStack(arc,disp)

	will put a copy of the top of the stack into 'arc'. This arc will
	be in 16/16 fixed point, contained in a quadrant and small 
    enough not to overflow the integer arithmetic used in tracing arcs.

#endif /*COMMENT*/


/*----------------------------------------------------------------------
	DEFINITIONS
----------------------------------------------------------------------*/

#define		STKSIZE		((int32)40)	     /* max num of arc segments */  


/*
	STRUCTURES
*/

#define     	arc_LINETYPE    ((int32)0)
#define     	arc_CONICTYPE   ((int32)1)
#define     	arc_BEZIERTYPE  ((int32)2)
#define     	arc_CONIC3DTYPE   ((int32)3)

typedef struct _arc_frSegment{
	int8		type;				/* line, conic or bezier */
	bbox_iBBox	bbox;				/* integer bbox for arc */
	pair_frXY	a, b, c, d;			/* holds one type of arc */
	fract		sh;
	int8		shift;
	int32		dim;
} arc_frSegment;

extern void arc_GetArcBbox(/* arc */ );
extern void arc_ProcessLine( /* arc */ );
extern void arc_ProcessConic( /* arc */ );
extern void arc_ProcessBezier( /* arc */ );
	/* arc_frSegment	*arc; */

#define floorfr_shifted(fr,s) (fr >> s)

#define ceilingfr_shifted(fr,s) ((fr + (1<<s) -1) >>s)

	
