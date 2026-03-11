#ident "@(#)ctx.h	23.6 91/07/07 SHAPES/CG6 SMI"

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


/****
 *
 * LEGO_CTX.H - LEGO CONTEXT information
 *
 ****/
#ifndef	_LEGO_CTX

/*
 * LEGO specific pipeline types (ctx_pipe_type)
 *	FB_PIPE_VEC	optimized thin vectors
 *	FB_PIPE_AREA	filled areas
 *	FB_PIPE_HOL	thin vectors with closure
 *
 *	LG_PIPE_ANAL | FB_PIPE_VEC	analyzed optimized thin vectors
 *	LG_PIPE_ANAL | FB_PIPE_AREA	analyzed filled areas
 *	LG_PIPE_ANAL | FB_PIPE_HOL	analyzed thin vectors with closure
 *
 * note: These bits are shifted over by one before they are used to
 * dispatch into tables. The dispatch offsets are 4, 8.
 * The tables are defined in rasCg6.c
 */
#define	LG_PIPE_ANAL	8

/*
 * LG_CLOSE_HOLLOW is used by the Hollow pipeline to close the polygon.
 * FB_hol_move is in FRACT and must be converted to INT first before
 * passing to the FBC
 */
#define LG_CLOSE_HOLLOW(fbc, out) { \
	FBC_ST(fbc, fbc_ILINEABSY, lfloorfr(FB_hol_move.y));\
	FBC_ST(fbc, fbc_ILINEABSX, lfloorfr(FB_hol_move.x));\
	FBC_DRAWCHECK(fbc, out); }

/****
 *
 * AddRasOfs(ras)
 * Add raster offset to current render transform
 *
 * SubRasOfs(ras)
 * Subtract raster offset from current render transform
 *
 ****/
#define	AddRasOfs(ras) { \
	SCR_ras_ofs_on(ras->ras_screen) = 0;				\
	FBC_ST_RASOFFXY(SCR_FBC(ras->ras_screen), 0, 0);		\
	TEC_DATA_ST(SCR_FBC(ras->ras_screen),LEGO_IDENT_LOC+2, FB_xorg);\
	TEC_DATA_ST(SCR_FBC(ras->ras_screen),LEGO_IDENT_LOC+5, FB_yorg);\
}

#define	SubRasOfs(ras) { \
	TEC_DATA_ST(SCR_FBC(ras->ras_screen), LEGO_IDENT_LOC+2, 0);\
	TEC_DATA_ST(SCR_FBC(ras->ras_screen), LEGO_IDENT_LOC+5, 0);\
	}

/****
 *
 * TecExcRel(start, pptr, pipe)
 * Process TEC exception on relative coordinate
 *
 * TecExcAbs(pptr, pipe)
 * Process TEC exception on relative coordinate
 *
 ****/
#define	TecExcRel(ctx, start, pptr, pipe) do {		\
	extern	void	sh_lg_tec_ex_rel();		\
	sh_lg_tec_ex_rel(ctx, start, pptr, 0); } while (0)

#define	TecExcAbs(ctx, pptr, pipe) do {			\
	extern	void	sh_lg_tec_ex_abs();		\
	sh_lg_tec_ex_abs(ctx, pptr, 0); } while (0)


#define	_LEGO_CTX
#endif
