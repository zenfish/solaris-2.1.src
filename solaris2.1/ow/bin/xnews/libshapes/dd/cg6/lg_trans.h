#ident "@(#)lg_trans.h	23.11 92/01/21 SHAPES/CG6 SMI"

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
 * LEGO_TRANS.H - LEGO specific transform macros
 *
 ****/
#ifndef	_LG_TRANS
#define	_LG_TRANS	1

extern int lego_exception;

/* When reading W, we always read it out from the result of MV,
 * DATA[11] is an unused register, and passing through VDC
 * will not affect the W at all.
 */
#define ASSIGN_TRANS_PT(scr, tec, loc)		\
{						\
	SCR_trans_x(scr) = tec->tec_DATA + loc;	\
	SCR_trans_y(scr) = tec->tec_DATA + loc +1;	\
	SCR_trans_z(scr) = tec->tec_DATA + loc +2;	\
	SCR_trans_w(scr) = tec->tec_DATA + 7;		\
} 

/****
 *
 * SET_PEN_2D(tec, p)
 * Set pen position in TEC and FBC from 2D point.
 *
 ****/
#define	SET_PEN_2D(tec, p) \
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC, ((POINT_B2D *) (p))->x);	\
	TEC_DATA_ST(tec, LEGO_MV_RD_LOC+1, ((POINT_B2D *) (p))->y);	\
	FBC_ST(tec, fbc_IPOINTABSY, floorfr(((POINT_B2D *) (p))->y));	\
	FBC_ST(tec, fbc_IPOINTABSX, floorfr(((POINT_B2D *) (p))->x))

/****
 *
 * FBC_PEN_INDEX(fbc)
 * Returns the byte offset of the FBC register pair containing
 * the current pen position in screen coordinates
 *
 * FBC_PEN_BACK(fbc, n)
 * Returns the byte offset of the FBC register pair containing
 * the pen position N locations back in screen coordinates
 *
 * The fbc_MISC register contains the offset (0-3) of which FBC
 * register set (fbc_X0/Y0) - fbc_X3/Y3) contains the pen position.
 * It is in bits 4 and 5; bits 0-3 are masked to be 0.
 * The byte offset of the current register pair (with respect to the
 * first set fbc_X0/Y0) is the low order 6 bits of fbc_MISC.
 *
 ****/
#define	FBC_PEN_INDEX(fbc) (FBC_RD(fbc, fbc_MISC) & 0x30)
#define	FBC_PEN_BACK(fbc,n) ((FBC_RD(fbc, fbc_MISC) - ((n) << 4)) & 0x30)

/****
 *
 * FB_RD_PEN(fbc, p)
 * Read the pen (in integer screen coordinates) from the FBC and
 * store in POINT_B2D structure
 *
 * The low order 6 bits of fbc_MISC contain the offset of which FBC
 * register set contains the pen position (0, 16, 32, 48).
 * The FBC registers are arranged like:
 *
 *	Unsgn32 fbc_X0, fbc_Y0;
 *	Unsgn32 fbc_pad4[2];
 *	Unsgn32 fbc_X1, fbc_Y1;
 *	Unsgn32 fbc_pad5[2];
 *	...
 *
 * Each register set occupies 4 longwords or 16 bytes. Thus, the address
 * of the register set containing the current pen is:
 *	fbc + (fbc_MISC & 0x3F) + fbc_X0
 *
 ****/
#define	FBC_RD_PEN(fbc, p) { \
register FBC_PTR fbp;						\
	fbp = (FBC_PTR) (((Sgn8 *) (fbc)) + FBC_PEN_INDEX(fbc)); \
	((POINT_B2D *) (p))->x = fracti(FBC_RD(fbp, fbc_X0));	\
	((POINT_B2D *) (p))->y = fracti(FBC_RD(fbp, fbc_Y0));	\
}

#define	FBC_RD_PEN_I(fbc, p) { \
register FBC_PTR fbp;						\
	fbp = (FBC_PTR) (((Sgn8 *) (fbc)) + FBC_PEN_INDEX(fbc)); \
	((POINT_B2D *) (p))->x = FBC_RD(fbp, fbc_X0);	\
	((POINT_B2D *) (p))->y = FBC_RD(fbp, fbc_Y0);	\
}

/****
 *
 * FBC_RD_NEXT_PEN(fbc, p, ix, ox, oy)
 * Read the pen (in integer screen coordinates) from the FBC and
 * store in POINT_B2D structure. The IX argument gives the index
 * of the pen. It is incremented after reading.
 *
 ****/
#define FBC_RD_NEXT_PEN(fbc, p, ix, ox, oy){ \
register FBC_PTR fbp;						\
	fbp = (FBC_PTR) (((Sgn8 *) (fbc)) + ix);		\
	((POINT_B2D *) (p))->x = fracti(FBC_RD(fbp, fbc_X0)+ox);\
	((POINT_B2D *) (p))->y = fracti(FBC_RD(fbp, fbc_Y0)+oy);\
	ix = (ix + 4 * sizeof(Unsgn32)) % 64; }

/****
 *
 * FBC_ST_PEN(fbc, p)
 * Store the pen into the FBC (in all 4 register pairs)
 *
 ****/
#define	FBC_ST_PEN(fbc, p) \
        FBC_ST(fbc, fbc_IPOINTABSY, lfloorfr(((POINT_B2D *) (p))->y));\
        FBC_ST(fbc, fbc_IPOINTABSX, lfloorfr(((POINT_B2D *) (p))->x))


/*****
 *
 * VALIDATE_IDENT(ctx)
 * Load the identity matrix into LEGO_IDENT_LOC if render transform
 * references identity location and the identity matrix is not valid.
 * This is the case when we are applying the viewing pipeline at
 * path construction time (which ties up the Lego MV/VDC). We keep 
 * a spare identity matrix in LEGO_IDENT_LOC. It becomes invalid
 * if this matrix is used for something else (matrix multiplication,
 * lighting, etc.) and must be re-loaded.
 *
 *****/
#define VALIDATE_IDENT(lgscr) 					\
	if (!SCR_ident_valid(lgscr))				\
	  { sh_lg_load_ident(lgscr, LEGO_IDENT_LOC);}


/****
 *
 * TEC_CHECK(tec, out)
 * Check for TEC exception. If an exception has occurred,
 * it is cleared and control transfers to label "out".
 *
 ****/
#define TEC_CHECK(tec, out) \
	if (TEC_RD(tec, tec_CLIPCHKFMT) < 0)	\
	  {					\
	   CLEAR_EXCEPTION(tec);		\
	   goto out;				\
	  }

/****
 *
 * FBC_DRAWCHECK(fbc, _loc)
 * Draw and check for FBC exception. If a "busy signal" is detected, loop
 * until not busy. If another exception has occurred,
 * transfer control to label "_loc".
 * Note that this macro assumed that an unsigned integer variable,
 * "status", is available to read the status into.
 *
 ****/
#define FBC_DRAWCHECK(fbc, _loc) {				\
	if ((status = FBC_RD((fbc), fbc_DRAWSTATUS)) < 0)	\
	  {							\
	   while (status & FBC_DRAW_STATUS_FULL)		\
	      status = FBC_RD((fbc), fbc_DRAWSTATUS);		\
	   if (status < 0) goto _loc;				\
	  }							\
}

/****
 *
 * LEGO_CHECK(fbc, _loc)
 * Check for FBC exception (do not draw). If an exception has occurred,
 * transfer control to label "_loc".
 * Note that this macro assumed that an unsigned integer variable,
 * "status", is available to read the status into. It also requires
 * a TEC address as input, not an FBC address. It does NOT check
 * for FBC busy or full - this should never occur at this point.
 *
 ****/
#define LEGO_CHECK(fbc, _loc) \
  if ((status = FBC_RD(fbc, fbc_STATUS)) < 0) goto _loc;



/*
 * LEGO exception handling
 * If a TEC exception occurs, we clear the exception bits and continue
 * on instead of switching to the generic pipeline.
 * If compiled with DEBUG, the error message will appear on the screen,
 * otherwise, Shapes error no. will be set.
 * We checked that the message will be displayed once only for the
 * whole path.
 */
#define EXCEPTION_MSG(tec, msgs)     \
        if (no_msg) { Error_Internal(SH_CG6_EXCEPTION, msgs); no_msg = 0; } \
        CLEAR_EXCEPTION(tec);   \
        goto loop;


/****
 *
 * XFORM_ABS_xxx(src, dst, tec, out)
 * XFORM_REL_xxx(src, dst, tec, out)
 * Transform absolute/relative coordinate (POINT) in "src" using the
 * TEC and store the result in "dst". If a TEC exception occurs,
 * transfer to label "out".
 * 
 ****/
#define XFORM_ABS_F2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_FPOINTABSY, (((POINT_F2D *)s)->y));\
	TEC_ST(tecptr, tec_FPOINTABSX, (((POINT_F2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK(tecptr, out); \
}

#define XFORM_ABS_B2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_BPOINTABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tecptr, tec_BPOINTABSX, (((POINT_B2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK(tecptr, out); \
}


#define XFORM_REL_F2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_FPOINTRELY, (((POINT_F2D *)s)->y));\
	TEC_ST(tecptr, tec_FPOINTRELX, (((POINT_F2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK(tecptr, out); \
}


#define XFORM_REL_B2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_BPOINTRELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tecptr, tec_BPOINTRELX, (((POINT_B2D *)s)->x));\
	(((POINT_B2D *) d)->x) = *tx;\
	(((POINT_B2D *) d)->y) = *ty;\
	TEC_CHECK(tecptr, out);	\
}


/****
 *
 * PT_ABS_xxx(src, tec, out)
 * PT_REL_xxx(src, tec, out)
 * Transform absolute/relative coordinate (POINT) in "src" using the
 * TEC and auto-load to the FBC. If a TEC exception occurs,
 * transfer to label "out". The coordinate is loaded into the FBC
 * "POINT" register which causes all 4 FBC index registers to
 * get the same coordinate (it will be in X0/Y0, X1/Y1 X2/Y2 and X3/Y3).
 * These macros will not draw anything.
 * 
 ****/
#define PT_ABS_F2D(s, tec, l){ \
	TEC_ST(tec, tec_FPOINTABSY, (((POINT_F2D *)s)->y));\
	TEC_ST(tec, tec_FPOINTABSX, (((POINT_F2D *)s)->x));\
	LEGO_CHECK(tec, l);		\
}

#define PT_ABS_B2D(s, tec, l){ \
	TEC_ST(tec, tec_BPOINTABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BPOINTABSX, (((POINT_B2D *)s)->x));\
	LEGO_CHECK(tec, l); \
}

#define PT_REL_F2D(s, tec, l) {\
	TEC_ST(tec, tec_FPOINTRELY, (((POINT_F2D *)s)->y));\
	TEC_ST(tec, tec_FPOINTRELX, (((POINT_F2D *)s)->x));\
	LEGO_CHECK(tec, l); \
}

#define PT_REL_B2D(s, tec, l) {\
	TEC_ST(tec, tec_BPOINTRELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BPOINTRELX, (((POINT_B2D *)s)->x));\
	LEGO_CHECK(tec, l); \
}

/****
 *
 * VEC_ABS_xxx(src, tec, out)
 * VEC_REL_xxx(src, tec, out)
 * Transform absolute/relative coordinate (POINT) in "src" using the
 * TEC and auto-load to the FBC. If a TEC exception occurs,
 * transfer to label "out". The coordinate is loaded into the FBC
 * "LINE" register which causes 3 FBC index registers to
 * get the same coordinate (it will be in X1/Y1 X2/Y2 and X3/Y3).
 * Loading the LINE registers also cause a line to be drawn between
 * the current coordinate and the one in X0/Y0.
 * 
 ****/
#define VEC_ABS_F2D(s, tec, l){ \
	TEC_ST(tec, tec_FLINEABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_FLINEABSX, (((POINT_B2D *)s)->x));\
	FBC_DRAWCHECK(tec, l); \
}

#define VEC_ABS_B2D(s, tec, l) {\
	TEC_ST(tec, tec_BLINEABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BLINEABSX, (((POINT_B2D *)s)->x));\
	FBC_DRAWCHECK(tec, l); \
}

#define VEC_REL_F2D(s, tec, l) {\
	TEC_ST(tec, tec_FLINERELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_FLINERELX, (((POINT_B2D *)s)->x));\
	FBC_DRAWCHECK(tec, l); \
}

#define VEC_REL_B2D(s, tec, l) {\
	TEC_ST(tec, tec_BLINERELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BLINERELX, (((POINT_B2D *)s)->x));\
	FBC_DRAWCHECK(tec, l); \
}


/****
 *
 * PT_ABS_xxx_NC(src, tec)
 * PT_REL_xxx_NC(src, tec)
 * Transform absolute/relative coordinate (POINT) in "src" using the
 * TEC and auto-load to the FBC. These macros do NOT check for
 * a TEC exception.  The coordinate is loaded into the FBC
 * "POINT" register which causes all 4 FBC index registers to
 * get the same coordinate (it will be in X0/Y0, X1/Y1 X2/Y2 and X3/Y3).
 * These macros will not draw anything. They are used for starting
 * the QUAD command for which no status is checked later.
 */
#define PT_ABS_F2D_NC(s, tec){ \
	TEC_ST(tec, tec_FPOINTABSY, (((POINT_F2D *)s)->y));\
	TEC_ST(tec, tec_FPOINTABSX, (((POINT_F2D *)s)->x));\
}

#define PT_ABS_B2D_NC(s, tec){ \
	TEC_ST(tec, tec_BPOINTABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BPOINTABSX, (((POINT_B2D *)s)->x));\
}

#define PT_REL_F2D_NC(s, tec) {\
	TEC_ST(tec, tec_FPOINTRELY, (((POINT_F2D *)s)->y));\
	TEC_ST(tec, tec_FPOINTRELX, (((POINT_F2D *)s)->x));\
}

#define PT_REL_B2D_NC(s, tec) {\
	TEC_ST(tec, tec_BPOINTRELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BPOINTRELX, (((POINT_B2D *)s)->x));\
}


/****
 *
 * QUAD_ABS_xxx(src, tec)
 * QUAD_REL_xxx(src, tec)
 * Transform absolute/relative coordinate (POINT) in "src" using the
 * TEC and auto-load to the FBC. Do not check for TEC exception.
 * The coordinate is loaded into the current FBC "QUAD" register.
 * These macros do not draw anything. The quad (or triangle)
 * will be drawn when the status is checked.
 * 
 ****/
#define QUAD_ABS_F2D(s, tec) {\
	TEC_ST(tec, tec_FQUADABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_FQUADABSX, (((POINT_B2D *)s)->x)); \
}

#define QUAD_ABS_B2D(s, tec) {\
	TEC_ST(tec, tec_BQUADABSY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BQUADABSX, (((POINT_B2D *)s)->x)); \
}

#define QUAD_REL_F2D(s, tec) {\
	TEC_ST(tec, tec_FQUADRELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_FQUADRELX, (((POINT_B2D *)s)->x)); \
}

#define QUAD_REL_B2D(s, tec) {\
	TEC_ST(tec, tec_BQUADRELY, (((POINT_B2D *)s)->y));\
	TEC_ST(tec, tec_BQUADRELX, (((POINT_B2D *)s)->x)); \
}

#endif

