#ident "@(#)gtCt.c 1.7 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT

#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "di/sh_WID.h"
#include "di/mpg.h"
#include "sh_scr_dev.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#include "sh_RAS.h"
#include "gtRas.h"

/* Color Map Translation (CT) operators */


/****
 * Set_Ct(ct,attr,val)
 *
 * Specialized to go through the wids and set the wluts to the
 * correct hardware cmap.
 *
 ****/
static void
set_ct(ct, attr, value)
     	CT ct;
     	int attr;
     	int value;
{
	CT_LIST 	list;
	CT_NODE 	node;
	MPG		mpg;
	int		fd = Get_Screen(ct->CT_screen,SCR_DEV_FD);
    
	switch (attr) {
	case CT_HW_CMAP:
	
	    ct->CT_HW_CMAP = value;

	    /* 
	     * Go through all rasters that share wids and 
	     * do one operation per flavor. 
	     */

	    for (list=ct->CT_share; list != NULL; list = list->next) {
	    	node = list->list;
	    	if (node) {
		    mpg = Get_Raster(node->ras, RAS_MPG);
		    for( ; node != NULL; node = node->next) {
		        node->ras->RAS_CMAP =
		         	node->ras->ras_screen->SCR_CMAPS[value];
		    }
		    if (ct->CT_VINDEX == VIS_8_BIT)
		  	gt_init_wlut_entry(list->list->ras,mpg->wid);
	    	}
	    }


	    /* Now do all the unique wid folks */

    	    for (node=ct->CT_unique; node != NULL; node = node->next) {
	    	mpg = Get_Raster(node->ras, RAS_MPG);
	    	node->ras->RAS_CMAP = node->ras->ras_screen->SCR_CMAPS[value];
	    	if (ct->CT_VINDEX == VIS_8_BIT) 
		    gt_init_wlut_entry(node->ras,mpg->wid);
	    }
	    break;

	default:
	    Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Set)(ct,attr,value);
	    break;
    	}
}


/****
 *
 * Bind_Raster_Ct
 *
 ****/
static int
bind_raster_ct(ct,ras,cv)
    	CT ct;
    	RASTER ras;
    	void *cv;
{
    	MPG         mpg = Get_Raster(ras, RAS_MPG);
	SCREEN scr = ras->ras_screen;
	struct gt_scr_private *priv;

	priv = (struct gt_scr_private*) scr->SCR_PRIVATE;

	switch(mpg->visual_index) {

	case VIS_8_BIT:
	    if (scr->SCR_NUM_HWCMAPS == 1) {

		if (mpg->flavor == VIS_SOFT) 
	            Assign_Obj(&mpg->wid, priv->wid_8_soft);
		else 
	            Assign_Obj(&mpg->wid, priv->wid_8_hard);

                ras->RAS_CMAP = scr->SCR_CMAPS[0];
	    }
	    break;

	case VIS_24_BIT:
	    if (!mpg->wid || !Get_Wid(mpg->wid, WID_UNIQUE)) {

	        if (mpg->flavor == VIS_SOFT)
            	    Assign_Obj(&mpg->wid, priv->wid_24_soft);
	        else
            	    Assign_Obj(&mpg->wid, priv->wid_24_hard);
	    }
	    break;

	default:
	    break;
	} 

	return( (int)Call_Class(SCR_DEV_GENERIC, 
				CLASS_CT, CT_OP_Bind_Raster)(ct,ras,cv) );
}


/****
 *
 * Dispatch functions for CT operations
 *
 ****/

CLASS_OPER gt_ops_ct[CT_OPERS] = {
	(CLASS_OPER)	NULL,		/* destroy */
	(CLASS_OPER)	NULL,		/* init */
	(CLASS_OPER)	NULL,		/* get */
	(CLASS_OPER)	set_ct,		/* set */
	(CLASS_OPER)	NULL,		/* print */
	(CLASS_OPER)	NULL,		/* install */
	(CLASS_OPER)	NULL,		/* uninstall */
	(CLASS_OPER)	NULL,		/* load */
	(CLASS_OPER)	bind_raster_ct,	/* bind_raster */
	(CLASS_OPER)	NULL		/* unbind */
};

#endif /* SH_NO_GT */
