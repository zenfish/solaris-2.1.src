#ident "@(#)blend.c 1.5 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 * blend.c
 * Functions to implement blend functionality
 *-----------------------------------------------------------------------
 */

#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#include "di/mpg.h"
#include "di/sh_WID.h"
#include "smc_disp.h"
#include "smc_plngrps.h"
#include "smc_spam.h"
#include "smc_ct.h"

static void
load_blend(ct)
    CT ct;
{
    if (!Get_Ct(ct,CT_INSTALLED))
      Install_Ct(ct);
    Set_Ct(ct, CT_HW_CMAP, Get_Ct(ct,CT_HW_CMAP));
#ifdef SMC_BLEND
    Load_Cmap_Ct(ct);
#endif /*SMC_BLEND*/
}
/****
 * smc_blend_set
 *
 *  Turns blend on/off between 2 rasters
 *
 ****/

int
smc_blend_set(right_ras,left_ras,left_cv)
    RASTER 	right_ras;
    RASTER 	left_ras;
    int		left_cv;
{
    smc_raster_private		right_rpriv;
    smc_screen_private 		p = screen_priv(right_ras->ras_screen);
    MPG				rmpg = Get_Raster(right_ras,RAS_MPG);
    MPG				lmpg = Get_Raster(left_ras,RAS_MPG);
    CT				ct = rmpg->ct;
    smc_ct_private		ctp = ct_priv(ct);

    if (!rmpg || !lmpg)
      return 1;

    /* vis_24 can't be right hand blender */
    if (rmpg->visual_index == p->vis_24) 
      return 2;

    right_rpriv = ras_priv(right_ras);

    Assign_Obj(&right_rpriv->partner, left_ras);
    right_rpriv->partner_cv  = left_cv;

    if (!Get_Wid(rmpg->wid,WID_UNIQUE)) {
	ctp->left_ras = left_ras;
	ctp->right_ras = right_ras;
    }

    load_blend(ct);
    return 0;
}

int
smc_blend_off(right_ras)
    RASTER 	right_ras;
{
    smc_raster_private		right_rpriv;
    smc_screen_private 		p = screen_priv(right_ras->ras_screen);
    MPG				rmpg = Get_Raster(right_ras,RAS_MPG);
    CT				ct = rmpg->ct;
    smc_ct_private		ctp = ct_priv(ct);

    if (!rmpg)
      return 1;


    /* vis_24 can't be right hand blender */
    if (rmpg->visual_index == p->vis_24) 
      return 2;

    right_rpriv = ras_priv(right_ras);

    if (ctp->right_ras == right_ras)
      ctp->right_ras = ctp->left_ras = 0;

    Assign_Obj(&right_rpriv->partner, NULL);
    right_rpriv->partner_cv  = 0;

    load_blend(ct);
    return 0;
}

/****
 * smc_blend_query
 *  Returns the current blend status on a raster
 *
 ****/

smc_blend_query(ras,partner)
    RASTER 	ras;
    int		*partner;
{
    
    smc_raster_private		rpriv;
    if (!ras->RAS_MPG) {
	*partner = 0;
	return ;
    }

    rpriv = ras_priv(ras);
    *partner = rpriv->partner_cv;
}

/****
 * smc_alpha_query
 *  Returns the alpha values stored in a CT
 *
 ****/
int
smc_alpha_query(ct,alpha)
    CT 		ct;
    sl_u8	*alpha;
{
    int			i;
    smc_ct_private 	ctp = ct_priv(ct);

    if (ctp == 0)
      return 1;
    for (i=0; i<256; i++) {
	alpha[i] = (ctp->alpha[i])>>3;
	if (alpha[i] > 15)
	  alpha[i] = 16;
    }
    return 0;
}

/****
 * smc_alpha_set
 *  Sets the alpha values stored in a CT
 *
 ****/
int
smc_alpha_set(ct,alpha)
    CT 		ct;
    sl_u8	*alpha;
{
    int 		i;
    smc_ct_private	ctp = ct_priv(ct);

    if (ctp == 0)
      return 1;
    for (i=0; i<256; i++) 
      ctp->alpha[i] = ((alpha[i]>15) ? 31 : alpha[i]) << 3;

    load_blend(ct);
    return 0;
}
