#ident "@(#)upd_mac.h	23.5 91/07/07 SHAPES/CG6 SMI"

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



#ifndef _LG_UPD_MACRO
#define _LG_UPD_MACRO 1

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 * @(#)upd_mac.h 23.5 91/07/07 Copyright 1988 Sun Micro
 */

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
 

/*
 * The macros in this file is for doing path transform. 
 * In order to parallel with the generic version, we are not doing
 * overflow checking.
 */


#define XFORM_ABS_F2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_FPOINTABSY,  ( ((POINT_F2D *)s)->y) );\
	TEC_ST(tecptr, tec_FPOINTABSX,  ( ((POINT_F2D *)s)->x) );\
	( ( (POINT_B2D *) d)->x) = *tx;\
	( ( (POINT_B2D *) d)->y) = *ty;\
}

#define XFORM_ABS_B2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_BPOINTABSY,  ( ((POINT_B2D *)s)->y) );\
	TEC_ST(tecptr, tec_BPOINTABSX,  ( ((POINT_B2D *)s)->x) );\
	( ( (POINT_B2D *) d)->x) = *tx;\
	( ( (POINT_B2D *) d)->y) = *ty;\
}


#define XFORM_REL_F2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_FPOINTRELY,  ( ((POINT_F2D *)s)->y) );\
	TEC_ST(tecptr, tec_FPOINTRELX,  ( ((POINT_F2D *)s)->x) );\
	( ( (POINT_B2D *) d)->x) = *tx;\
	( ( (POINT_B2D *) d)->y) = *ty;\
}


#define XFORM_REL_B2D(s, d, tecptr, out, tx, ty){ \
	TEC_ST(tecptr, tec_BPOINTRELY,  ( ((POINT_B2D *)s)->y) );\
	TEC_ST(tecptr, tec_BPOINTRELX,  ( ((POINT_B2D *)s)->x) );\
	( ( (POINT_B2D *) d)->x) = *tx;\
	( ( (POINT_B2D *) d)->y) = *ty;\
}


/*
 * Macro for doing path_transform
 *
 * To parallel with the generic version, We don't check overflows with
 * this macros 
 *
 */

#define UPD_ABS_2D(s, d, tecptr, v, l ) {\
	TEC_DATA_ST(tecptr, LEGO_A_LOC,  ( ((POINT_B2D *)s)->x) );\
	TEC_DATA_ST(tecptr, LEGO_A_LOC+1,  ( ((POINT_B2D *)s)->y) );\
	TEC_DATA_ST(tecptr, LEGO_A_LOC+2,  v.bv); \
	TEC_ST(tecptr, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_XREND ); \
	( ( (POINT_B2D *) d)->x) = TEC_DATA_RD(tecptr, LEGO_C_LOC); \
	( ( (POINT_B2D *) d)->y) = TEC_DATA_RD(tecptr, LEGO_C_LOC+1); \
}

#define UPD_REL_2D(s, d, tecptr, l) {\
	TEC_DATA_ST(tecptr, LEGO_A_LOC,  ( ((POINT_B2D *)s)->x) );\
	TEC_DATA_ST(tecptr, LEGO_A_LOC+1,  ( ((POINT_B2D *)s)->y) );\
	TEC_DATA_ST(tecptr, LEGO_A_LOC+2,  0); \
	TEC_ST(tecptr, tec_COMMAND1, L_CMD_2DMUL | L_CMD_USE_XREND); \
	( ( (POINT_B2D *) d)->x) = TEC_DATA_RD(tecptr, LEGO_C_LOC); \
	( ( (POINT_B2D *) d)->y) = TEC_DATA_RD(tecptr, LEGO_C_LOC+1); \
}


#endif _LG_UPD_MACRO
