#ident "@(#)fb_trans.h	23.4 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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
 * FB_TRANS.h - Point transform macros
 *
 * Scale and Transform Macros
 * XFORM_xxx is used for a general matrix
 * SCALE_xxx is used when the transform has only scaling and translation
 * TRANS_xxx is used when the transform has only translation
 */

#ifndef	_SH_FB_TRANS

#define	Trans_General(trans) 0
#define XFORM_ABS_F2D   sh_trans_mul_f2d
#define XFORM_REL_F2D   sh_trans_mul_f2d
#define SCALE_ABS_F2D(P, M) \
          (((POINT_F2D *) P)->x = ((POINT_F2D *) P)->x * (*M)[0][0] + (*M)[3][0],\
	  ((POINT_F2D *) P)->y = ((POINT_F2D *) P)->y * (*M)[1][1] + (*M)[3][1] )

#define SCALE_REL_F2D(P, M) \
          (((POINT_F2D *) P)->x = ((POINT_F2D *) P)->x * (*M)[0][0],\
          ((POINT_F2D *) P)->y = ((POINT_F2D *) P)->y * (*M)[1][1] )

#define	_SH_FB_TRANS
#endif	/* _SH_FB_TRANS */
