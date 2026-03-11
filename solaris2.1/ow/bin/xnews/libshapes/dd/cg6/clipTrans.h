#ident "@(#)clipTrans.h	23.4 91/07/07 SHAPES/CG6 SMI"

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
 * LEGO_TRANS.H - LEGO specific point transform macros
 *
 ****/
#ifndef	_SH_LG_CLIP_TRANS
#define	_SH_LG_CLIP_TRANS	1

#define	TEC_HIDDEN	(1 << 30)
#define	TEC_INTERSECT	(1 << 29)


#define TEC_CHECK_CLIP(tec, out, clip) {			\
	if ((status = TEC_RD(tec, tec_CLIPCHKFMT)) < 0)	\
	  {							\
	   CLEAR_EXCEPTION(tec);				\
	   goto out;						\
	 }							\
	else if (status & (TEC_INTERSECT | TEC_HIDDEN))	\
	   goto clip;						\
} 

#define LEGO_DRAWCHECK_CLIP(fbc, _loc, _clip)			\
	if ((status = FBC_RD(fbc, fbc_DRAWSTATUS)) < 0)	\
	  {							\
	   if (status & FBC_DRAW_STATUS_FULL)		\
	      while ((status = FBC_RD(fbc, fbc_DRAWSTATUS)) &  \
			FBC_DRAW_STATUS_FULL);			\
	   else if (status &					\
		(FBC_DRAW_TEC_INTERSECT | FBC_DRAW_TEC_HIDDEN))	\
	      goto _clip;					\
	   else if (!(status & FBC_DRAW_SOFTWARE))		\
	      goto _loc;					\
	  } 

#define VEC_ABS_F2D_CC(s, tec, l, c){ \
	TEC_ST(tec, tec_FLINEABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_FLINEABSX, (((POINT_B2D *)s)->x));\
	LEGO_DRAWCHECK_CLIP(tec, l, c); \
}

#define VEC_ABS_B2D_CC(s, tec, l, c) {\
	TEC_ST(tec, tec_BLINEABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BLINEABSX, (((POINT_B2D *)s)->x));\
	LEGO_DRAWCHECK_CLIP(tec, l, c); \
}

#define VEC_REL_F2D_CC(s, tec, l, c) {\
	TEC_ST(tec, tec_FLINERELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_FLINERELX, (((POINT_B2D *)s)->x));\
	LEGO_DRAWCHECK_CLIP(tec, l, c); \
}

#define VEC_REL_B2D_CC(s, tec, l, c) {\
	TEC_ST(tec, tec_BLINERELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BLINERELX, (((POINT_B2D *)s)->x));\
	LEGO_DRAWCHECK_CLIP(tec, l, c); \
}








#define XFORM_ABS_F2D_CC(s, d, tecptr, out, clip, tx, ty){ \
	TEC_ST(tecptr, tec_FPOINTABSY, (((POINT_F2D *)s)->y));\
	TEC_ST(tecptr, tec_FPOINTABSX, (((POINT_F2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK_CLIP(tecptr, out, clip); \
}

#define XFORM_ABS_B2D_CC(s, d, tecptr, out, clip, tx, ty){ \
	TEC_ST(tecptr, tec_BPOINTABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tecptr, tec_BPOINTABSX, (((POINT_B2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK_CLIP(tecptr, out, clip); \
}


#define XFORM_REL_F2D_CC(s, d, tecptr, out, clip, tx, ty){ \
	TEC_ST(tecptr, tec_FPOINTRELY, (((POINT_F2D *)s)->y));\
	TEC_ST(tecptr, tec_FPOINTRELX, (((POINT_F2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK_CLIP(tecptr, out, clip); \
}


#define XFORM_REL_B2D_CC(s, d, tecptr, out, clip, tx, ty){ \
	TEC_ST(tecptr, tec_BPOINTRELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tecptr, tec_BPOINTRELX, (((POINT_B2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK_CLIP(tecptr, out, clip);	\
}


#endif
