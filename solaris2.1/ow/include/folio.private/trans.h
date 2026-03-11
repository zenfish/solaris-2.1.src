/*
 * @(#)trans.h 2.1 90/01/18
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

/*---------------------------------------------------------------
    	TRANSFORMATIONS
---------------------------------------------------------------*/

/*
    Construction of transformation matrices
*/

extern	void	trans_MakeTranslation (/*dx,dy,tm*/);
/*  FLOAT   	    dx,dy;	*/
/*  trans_dTrans    *tm;	*/


extern	void	trans_MakeScale (/*sx,sy,tm*/);
/*  FLOAT	    sx,sy;	*/
/*  trans_dTrans    *tm;	*/


extern	void	trans_MakeRotation (/*ang,tm*/);
/*  FLOAT	    ang;	*/
/*  trans_dTrans    *cmt;	*/

extern void	trans_Identity(/*tm*/);
/* trans_dTrans	    *tm;	*/

/*---------------------------------------------------------------*/

/*
    Operations on transformation matrices
*/


extern	void	trans_Multiply (/*m1,m2,m3*/);
/*  trans_dTrans    	*m1,*m2,*m3; */


extern	bool	trans_Invert(/*cmt,res*/);
/*  trans_dTrans	*cmt,*res;  */


extern	void	trans_Concatenate (/*mt,cmt*/);
/*  trans_dTrans	*mt,*cmt;   */


extern	void	trans_Translate(/*x,y,cmt*/);
/*  FLOAT	    x,y;    */
/*  trans_dTrans    *cmt;   */


extern	void	trans_Scale(/*sx,sy,cmt*/);
/*  FLOAT	    sx,sy;  */
/*  trans_dTrans    *cmt;   */


extern	void	trans_Rotate(/*ang,cmt*/);
/*  FLOAT	    ang;    */
/*  trans_dTrans    *cmt;   */


extern	void	trans_GridFit(/*cmt*/);
/*  trans_dTrans    *cmt;   */

/*----------------------------------------------------------------*/

/*
    Operations of transformation matrices on points and distances
*/


extern void	trans_Apply(/*cmt,p*/);
/* trans_dTrans	    *cmt;	*/
/* pair_dXY   	    *p;  	*/

extern void	trans_ApplyFloating(/*cmt,p*/);
/* transdfTrans     *cmt;	*/
/* pair_dXY    	    *p;  	*/

extern void	trans_ApplyDisplacement(/*cmt,p*/);
/* trans_dTrans     *cmt;	*/
/* pair_dXY    	    *p;  	*/

extern void trans_dTofr(/*frmt,dmt*/);
/*trans_frTrans   *frmt;	*/
/*trans_dTrans    *dmt;		*/

extern void trans_frTod(/*dmt,frmt*/);
/*trans_dTrans    *dmt;		*/
/*trans_frTrans   *frmt;	*/

/*----------------------------------------------------------------*/
