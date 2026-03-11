#pragma ident "@(#)interp.h	1.1 91/11/15	SMI"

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


/*----------------------------------------------------------------
		INTERFACE TO THE CLIENT
----------------------------------------------------------------*/


/*
 * Setting a current font as state for future requests
 */

extern	bool	t1_SetCurrFont( /* fname, mname */ );
/*	char	*fname,	-- the font */
/*		*mname;	-- the map */


/*
 * For obtaining the font matrix
 */

extern	void	t1_CurrFontMatrix( /* trans */ );
/*	trans_dTrans	*trans;	*/


/*
 * For obtaining the bounding box of the current font
 * in character coordinates.
 */

extern	void	t1_CurrFontBBox( /* bbox */ );
/*	bbox_iBBox	*bbox;	*/


/*
 * Interpreting the current path definition so that the rest of the
 * functions below do work.
 */

extern	bool	t1_InterpretCharString( /* index, scx, scy */ );
/*	int32			index;	-- the key */
/*	fract			scx, scy; -- scaling factors in units/em */


/*
 * For obtaining the bounding box, displacement and advance of 
 * the current character in pseudo device coordinates.
 */

extern	void	t1_CurrCharBBox( /* bbox */ );
/*	bbox_frBBox	*bbox;	*/


extern	void	t1_CurrCharDisp( /* disp */ );
/*	pair_frXYPair	*disp;	*/


extern	void	t1_CurrCharAdvance( /* adv */ );
/*	pair_frXYPair	*adv;	*/


/*
 * For obtaining the path of the current character
 * in pseudo device coordinates.
 */

extern	void	t1_CurrCharPath( /* points, pcnt, types, tcnt */ );
/*	fract	**points; --return ptr to sequence of <X,Y> points in path */
/*	int32	*pcnt;	  -- number of elements in the point sequence */
/*	int8	**types;  --return array saying how to interpret <points> */
/*	int32	*tcnt;	  -- number of elements in the type sequence */



/* 
 * Values for entries in <types> array of the current path
 */

/* Outline data 		Explanation (no of arguments) */
#define	t1_END		 0	/* end of path (no points) */
#define	t1_CONTOUR	 1	/* beginning of a contour (1 point) */
#define	t1_BEZIER	 2	/* Bezier definition (3 points) */
#define	t1_LINE		 3	/* line definition (1 point) */



/*
 * To tell if the current character has a contour or is a space character
 */

extern	bool	t1_CurrCharIsSpace();
