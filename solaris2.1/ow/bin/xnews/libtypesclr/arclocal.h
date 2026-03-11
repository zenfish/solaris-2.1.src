#pragma ident "@(#)arclocal.h	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *	from
 * arclocal.h 2.3 90/01/18
 */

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


/*

	This file contains structures, globals, definitions and functions 
	that are used in the archandler module, but need not be made 
	public. The file "arc.h" needs to be included before this one.
*/

/* DEFINITIONS */

#define	MAXTARRAY			((int32)6)
#define	BEZIERPARALLELTOL	0.005	/* tolerance for parallelism */
#define	BEZIERLINETOL		0.005	/* for bezier approx by line */
#define	MINFRACT			((FRONE)-(FRALMOST1))	/* min fract # */
#define	MINT				0.00001		/* lower bound for param t */
#define	MAXT				(1 - MINT) 		/* upper bound for t */
#define	TINIT				FRHUGENEG		  /* to init the t's */
#define	ZEROBOUND			(1.0e-8)
#define	SQRTBOUND			(1.0e-8)
#define	DEGCONICBOUND		((fract)0x00001000)	/* 1/16 in fract */
#define	ScratchSIZE			((int32)5000)
#define	MAXBITS				13		/* max # bits of int in fract */

/* FUNCTIONS */

extern	void	RigPushTransContext();
extern	void	RigPopTransContext();
extern	void	RigSetCurrentTrans();
extern	void	RigSetTranslation();
extern	void	RigSetScale();
extern	void	RigSetRotation();
extern	void	RigSetFont();
extern	void	RigSetSize();
extern	void	RigBeginPath();
extern	void	RigSetPathAutoRel();
extern	void	RigBeginContour();
extern	void	RigAppendLine();
extern	void	RigAppendConic();
extern	void	RigAppendBezier();
extern	void	RigEndPath();
extern	void	RigSetStrokeMode();
extern	void	RigSetStencilTransformation();
extern	void	RigGetStencilTransformation();
extern	void	RigApply();

/*---------------------------------------------------------------------
	The following are all the routines that manipulate bezier curves.
 *---------------------------------------------------------------------*/

extern	void	arc_BezierPointInterpolation(/*p1,p2,s,t,p*/);
extern	void	arc_BezierMidPoint(/*p1,p2,p*/);
extern	void	arc_BezierSplitAtPoint(/*b0,t,b1,b2*/);
extern	int32	arc_BezierGetTangents(/*A,B,C,D,tempt*/);
extern	int32	arc_BezierGetInflectionPt(/*bez,tempt*/);
extern	fract	arc_BezierFindDeriv(/*A,B,C,D,t*/);
extern	void	arc_BezierGetSlope(/*t,b,dydt,dxdt*/);
extern	int32	arc_BezierComputeQuadrants(/*b*/);
extern	void	arc_BezierTFromSlope(/*sn,sd,bez,t1,t2*/);
extern	bool	arc_BezierVerifyInflection(/*b,t*/);
extern	void	arc_BezierUpdatet(/*b*/);
extern	void	arc_BezierSplitAndFillStack(/*bezier*/);

