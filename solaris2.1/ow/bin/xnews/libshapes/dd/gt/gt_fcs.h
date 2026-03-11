#ident "@(#)gt_fcs.h 1.3 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_GT_FCS_H
#define _LIBSHAPES_DD_GT_GT_FCS_H

extern void sh_gt_setup_fast_clear();

/*
 * GT fast clear Macros
 */


/* true if INFOP is for a RASTER that has fast clear planes allocated */
/* INFOP is the window grabber info page pointer */

#define GT_IS_FAST_CLEAR_INFOP(INFOP)     \
        (((INFOP) != NULL) && ((INFOP)->wx_dbuf.device.hawk.gt_nfcs != 0)) 



/* true if RASTER is using Fast clear planes */

#define GT_IS_FAST_CLEAR_RAS(RAS) GT_IS_FAST_CLEAR_INFOP(GT_WX_INFO(RAS))


#endif	/* _LIBSHAPES_DD_GT_GT_FCS_H */
