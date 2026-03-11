#ident "@(#)smc_ct.h 1.3 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *-----------------------------------------------------------------------
 * Private data stored on spam CT's 
 *-----------------------------------------------------------------------
 */

typedef struct smc_ct_private_struct {
    Unsgn8	real_vindex;
#ifdef SMC_BLEND
    Unsgn8	alpha[256];	/* Alpha values for blending */
    RASTER	left_ras;	/* Blend raster for non-unique wid rasters */
    RASTER	right_ras;	/* Blend partner for non-unique wid rasters */
#endif	/*SMC_BLEND*/
} *smc_ct_private;

#define ct_priv(ct)	(smc_ct_private)(ct)->CT_private
