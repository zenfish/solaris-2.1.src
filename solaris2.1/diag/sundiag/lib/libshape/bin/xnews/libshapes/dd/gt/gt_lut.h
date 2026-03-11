#ident "@(#)gt_lut.h 1.7 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_GT_LT_H
#define _LIBSHAPES_DD_GT_GT_LT_H


/* Defines used by GT look up tables */


/* WLUT defines for display color mode select */

#define GT_WLUT_CM_8_OVER	0
#define GT_WLUT_CM_8_BLUE	1
#define GT_WLUT_CM_8_GREEN	2
#define GT_WLUT_CM_8_RED	3
#define GT_WLUT_CM_12_HIGH	4
#define GT_WLUT_CM_12_LOW	5
#define GT_WLUT_CM_24_BIT	6


/* defines for fast clear planes */

#define GT_NUM_FCS		4


/* Defines for color lookup tables */ 

#define GT_NUM_INDEXED_CLUTS	14


#endif /* _LIBSHAPES_DD_GT_GT_LT_H */
