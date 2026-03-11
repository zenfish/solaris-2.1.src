#pragma ident "@(#)hints.h	1.1 91/11/15	SMI"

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



/*
This file deals with the hint interpretation. The process is a two
step affair, where the font-wide information is used to affect
the stem definitions and the stem definitions affect how the
character space coordinates get transformed into raster space
coordinates.
*/



/*
The state information shared with the interpreter 
*/

extern	t1_TYPIState	t1_InterpState;


/* 
This should be called before any of the calls below.
It uses the state information (assumed initialized) to set up
the global font structure that affects the stem definitions.
*/

extern	void t1_InitHints();


/* 
This resets the per-character stem structure to having no stems.
Should be used at the beginning of a character and when doing 
hint replacement
*/

extern	void t1_NewStemStructure();


/* 
This adds one stem to the current stem structure 
*/

extern	void t1_NewStem( /* edge, width, hor */ );
/*	int32	edge,	-- position of one edge of the stem in char units */
/*		width;	-- width of the stem in char units */
/*	bool	hor;	-- TRUE iff a horizontal stem */


/* Help to invoke the above */
#define	t1_NewHStem(e,w)	t1_NewStem(e,w,TRUE)
#define	t1_NewVStem(e,w)	t1_NewStem(e,w,FALSE)


/*
Like the above but for triple stems
Returns TRUE iff it has to position the rightmost stem one
pixel further from 0 than normal to preserve the spacing
*/

extern	bool t1_New3Stem( /* e1, w1, e2, w2, e3, w3, hor */ );
/*	int32	e1, w1, e2, w2, e3, w3; */
/*	bool	hor;			*/


#define	t1_NewH3Stem(e1,w1,e2,w2,e3,w3)	t1_New3Stem(e1,w1,e2,w2,e3,w3,TRUE)
#define	t1_NewV3Stem(e1,w1,e2,w2,e3,w3)	t1_New3Stem(e1,w1,e2,w2,e3,w3,FALSE)




/* 
These two functions grid-fit coordinates using the current stem 
structure 
*/

extern	fract t1_ScaleAndFit( /* c, scale, delta, isx */ );
/*	int32		c;	-- the character space coordinate */
/*	fract		scale,	-- basic transformation scale */
/*			delta;	-- displacement in raster space */
/*	bool		isx;	-- TRUE iff an x coordinate */


#define	t1_ScaleAndFitX(x)			\
	t1_ScaleAndFit(x,t1_InterpState.scalex,t1_InterpState.deltax,TRUE)
#define	t1_ScaleAndFitY(y)			\
	t1_ScaleAndFit(y,t1_InterpState.scaley,t1_InterpState.deltay,FALSE)

