#ident "@(#)gtWid.c 1.12 92/05/07 LIBSHAPES_DD_GT SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1992  Sun Microsystems, Inc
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

/*
 * Operators to allocate and free window id's
 *
 */

#include "di/shapes.h"
#include "di/sh_WID.h"
#include "di/sh_SCR.h"
#include "di/mpg.h"
#include "di/mpg_wid.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#ifdef	SYSV
#include <sys/fbio.h>
#else
#include "fbio.h"	/* TODO: should be <sun/fbio.h> */
#endif
#include "gtRas.h"

#include <sys/ioctl.h>


static int
alloc_wid(wid, count)
	WID 	wid;
	int 	count;
{
	struct fb_wid_alloc walloc;
	int fd, rval;
	struct gt_scr_private* scr_priv;
	SCREEN scr = wid->wid_screen;
	VISUAL_INFO vinfo;

	vinfo = scr->SCR_VISUAL_INFO;

        fd= Get_Screen(scr, SCR_DEV_FD);
	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;
	
	switch(Get_Wid(wid, WID_PLANE_GROUP)) {
	case GT_SOFT_8_PG:
	case GT_SOFT_8_PG_MONO:
	case GT_SOFT_24_PG:
	case GT_SOFT_24_PG_MONO:
#ifdef GT_SIM
	    rval = wid_alloc( gt_soft_wid_table, 
			      count, 0 ) << scr_priv->gt_nbits_hard_wid;
#else
	    walloc.wa_index = 0;
	    walloc.wa_type = FB_WID_DBL_8;
	    walloc.wa_count = count;

	    /* Get a software clipping wid from the GT device driver */

	    rval = ioctl(fd, FBIO_WID_ALLOC, &walloc);


	    if (rval == 0 && walloc.wa_index == 0) {
	    	/* 
		 * For GT OW software clip wids, "0" is a reserved value.  
		 * Try again. 
		 */
	        rval = ioctl(fd, FBIO_WID_ALLOC, &walloc);
	    }

	    if (rval == 0 && walloc.wa_index == 1 && 
	        vinfo->sv_support_level == SUNVIEW_INPUT_AND_APPS) {
	    	/* 
		 * For GT SunView, "1" is a reserved value.  
		 * Try again. 
		 */
	        rval = ioctl(fd, FBIO_WID_ALLOC, &walloc);
	    }

	    if (rval == -1) { 
		wid->WID_VALUE = NO_WID;
		wid->WID_NUMBER = 0;
	    }
	    else {
	        wid->WID_VALUE = 
			walloc.wa_index << scr_priv->gt_nbits_hard_wid;
		wid->WID_NUMBER = walloc.wa_count;
	    }
#endif /* GT_SIM */
	    break;

	case GT_HARD_8_PG:	
	case GT_HARD_8_PG_MONO:	
	case GT_HARD_24_PG:
	case GT_HARD_24_PG_MONO:
#ifdef GT_SIM
	    rval = wid_alloc(gt_hard_wid_table, count, 0);
#else
	    walloc.wa_index = 0;
	    walloc.wa_type = FB_WID_DBL_24;
	    walloc.wa_count = count;

	    /* Get a hardware clipping wid from the GT device driver */

	    rval = ioctl(fd, FBIO_WID_ALLOC, &walloc);

	    if (rval == 0 && walloc.wa_index == 0) {
	    	/* 
		 * For GT hardware clip wids, "0" is a reserved value.  
		 * Try again.
		 */
	        rval = ioctl(fd, FBIO_WID_ALLOC, &walloc);
	    }

	    if (rval == -1) {
		wid->WID_VALUE = NO_WID;
		wid->WID_NUMBER = 0;
	    }
	    else {
		wid->WID_VALUE = walloc.wa_index;
		wid->WID_NUMBER = walloc.wa_count;
	    }
#endif /* GT_SIM */
	    break;

	default:
#ifdef DEBUG
	    fprintf(stderr, "gt alloc_wid: illegal plane group, %d\n",
			Get_Wid(wid, WID_PLANE_GROUP));
#endif
	    break;
	}

	return wid->WID_VALUE != NO_WID;
}



static void
free_wid(wid)
    	WID wid;
{
	struct fb_wid_alloc walloc;
	int fd, wid_pg, rval;
	struct gt_scr_private* scr_priv;
	SCREEN scr = wid->wid_screen;
	PER_VISUAL_INFO	dv;
	VISUAL_INFO 	vinfo;

	fd = Get_Screen(scr, SCR_DEV_FD); 
	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;
	vinfo = Get_Screen(wid->wid_screen,SCR_VISUAL_INFO);
	wid_pg = Get_Wid(wid, WID_PLANE_GROUP);


	/* If WID is for 8-bit visual, release any associated CT overloading */

	if (wid_pg == GT_SOFT_8_PG || wid_pg == GT_HARD_8_PG ||
	    wid_pg == GT_SOFT_8_PG_MONO || wid_pg == GT_HARD_8_PG_MONO) {
	    dv = &vinfo->vinfo[VIS_8_BIT];
	    if (dv->lri && (dv->overload_count > 0)) 
		Release_Overload_Ct(dv->lri);
	}


	/* Free WID */

	switch(wid_pg) {
	case GT_SOFT_8_PG:
	case GT_SOFT_8_PG_MONO:
	case GT_SOFT_24_PG:
	case GT_SOFT_24_PG_MONO:
#ifdef GT_SIM
	    wid_free(gt_soft_wid_table, Get_Wid(wid,WID_VALUE),
		     Get_WID(wid, WID_NUMBER) >> 6);
#else /* GT_SIM */
	    walloc.wa_type = FB_WID_DBL_8;
	    walloc.wa_index = 
		Get_Wid( wid, WID_VALUE) >> scr_priv->gt_nbits_hard_wid;;
	    walloc.wa_count = Get_Wid(wid,WID_NUMBER);
	    rval = ioctl(fd, FBIO_WID_FREE, &walloc);
#ifdef DEBUG
	    if (rval < 0) {
		fprintf(stderr,"gt free_wid: failed, soft wid, %d, %d\n", 
			Get_Wid(wid,WID_VALUE),
			Get_Wid(wid,WID_NUMBER));
	    }
#endif /* DEBUG */
#endif /* GT_SIM */
	    break;

	case GT_HARD_8_PG:	
	case GT_HARD_8_PG_MONO:	
	case GT_HARD_24_PG:
	case GT_HARD_24_PG_MONO:
#ifdef GT_SIM
	    wid_free(gt_hard_wid_table, Get_Wid(wid,WID_VALUE),
		     Get_WID(wid, WID_NUMBER));
#else /* GT_SIM */
	    walloc.wa_type = FB_WID_DBL_24;
	    walloc.wa_index = Get_Wid(wid,WID_VALUE);
	    walloc.wa_count = Get_Wid(wid,WID_NUMBER);
	    rval = ioctl(fd, FBIO_WID_FREE, &walloc);
#ifdef DEBUG
	    if (rval < 0) {
		fprintf(stderr,"gt free_wid: failed, hard wid, %d, %d\n", 
			Get_Wid(wid,WID_VALUE),
			Get_Wid(wid,WID_NUMBER));
	    }
#endif /* DEBUG */
#endif /* GT_SIM */
	    break;

	default:
#ifdef DEBUG
	    fprintf(stderr, "gt free_wid: illegal plane group, %d\n",
			Get_Wid(wid, WID_PLANE_GROUP));
#endif
	    break;
	}
}


/****
 *
 * Dispatch functions for WID operations
 *
 ****/
CLASS_OPER gt_ops_wid[WID_OPERS] = {
    (CLASS_OPER)	NULL,		/* destroy */
    (CLASS_OPER)	alloc_wid,	/* install */
    (CLASS_OPER)	free_wid,	/* uninstall */
  };

#endif /* SH_NO_GT */
