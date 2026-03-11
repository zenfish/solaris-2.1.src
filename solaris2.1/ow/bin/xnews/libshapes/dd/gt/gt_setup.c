#ident "@(#)gt_setup.c 1.35 92/06/08 LIBSHAPES_DD_GT SMI"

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


/* Functions to set up the GT device for rendering */
 
#include "di/shapes.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/sh_WID.h"
#include "di/mpg.h"
#include "sh_win_grab.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "gt.h"
#include "gtRas.h"
#include "gt_lut.h"
#include "gt_fcs.h"

#ifdef GT_SIM
#ifndef GT_SIMULATE_CURSOR
#define GT_USE_MEM1_CURSOR
#endif
#endif

#define MPG_FCS_DISABLE 	0xFC

int     screen_to_raster_offset[GT_NUM_SCREENS] = {
        GT_FB_CD_VOFFSET,      	/* CURS_SCR */
        GT_FB_CE_VOFFSET,	/* CURS_E_SCR */
        GT_FB_BACCESS_VOFFSET, 	/* BYTE_MODE_SCR */
        GT_FB_VOFFSET,		/* SOFT_WID_SCR */
        GT_FB_VOFFSET,		/* HARD_WID_SCR */
        GT_FB_VOFFSET,		/* IMAGE_SCR */
        GT_FB_VOFFSET,		/* PIXEL_MODE_SCR_A */
        GT_FB_VOFFSET		/* PIXEL_MODE_SCR_B */
};


/*
 * Init_GT_for_Rendering
 *	sets up the registers of the GT frame buffer for rendering to
 *	a given plane group. After this function returns the GT frame buffer
 *	is ready for rendering by generic memory shapes code
 *	and the GT specific rendering functions
 */
void
Init_GT_for_Rendering(ras, attrs)

	RASTER	ras;
    	FBATTR	*attrs;
{
	GT_ctrl_regs	*gtc;
	SCREEN		scr, wid_scr;
	struct gt_scr_private* scr_priv;
	int		stereo_select = HKPP_SC_MONO;
	int		plane_group = Get_Raster(ras, RAS_PLNGRP);
	MPG		mpg = Get_Raster(ras, RAS_MPG);
	WXINFO 		*infop = GT_WX_INFO(ras);


#ifdef	SH_USER
	if ((infop) && (infop->wx_dbuf.number_buffers < 2))
	    infop = NULL;
#endif	SH_USER

	scr = ras->ras_screen;
	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;


	switch (plane_group) {

	case IMAGE_PG_RT_A:
	case IMAGE_PG_RT_B:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case IMAGE_PG_A:
	case IMAGE_PG_B:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO  &&
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case IMAGE_PG_A_MONO:
	case IMAGE_PG_B_MONO:
#ifdef GT_SIM
	    /* pointers are modified during copying, fix them up */
	    scr->SCR_RAS_START = GT_SIM_FB_RAS_START;
	    ras->RAS_DATA = scr->SCR_RAS_START;
#endif /* GT_SIM */

	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 

#ifdef GT_WID_REPLACE_MODE
	    gt_set_wid_control(gtc, GT_WID_REPLACE);

	    if (mpg->flavor == VIS_SOFT) {
	        wid_scr = scr->SCR_PSCREENS[SOFT_WID_SCR];
	    }
	    else {
	        wid_scr = scr->SCR_PSCREENS[HARD_WID_SCR];
	    }

	    gt_set_window_write_mask( gtc, 
				      wid_scr->SCR_MAX_PLANE_MASK, scr_priv );

	    if (mpg->wid)
	        gt_set_current_wid(gtc, Get_Wid(mpg->wid,WID_VALUE));
#endif /* GT_WID_REPLACE_MODE */

	    gt_set_address_space(gtc, HKAS_IMAGE, scr_priv);

	    gt_set_buffer_select(gtc, GT_WBUF_TO_DBUF(mpg, infop), scr_priv);
	    gt_set_stereo_control(gtc, stereo_select, scr_priv);


	    if (GT_IS_FAST_CLEAR_INFOP(infop))
		sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv);
	    else
		gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);



	    gt_set_rop(gtc, (Sgn32)attrs->rop, scr_priv);
	    gt_set_image_write_mask(gtc, attrs->plane_enable, scr_priv);
	    gt_set_foreground_color(gtc, attrs->col, scr_priv);
	    gt_set_background_color(gtc, attrs->bcol, scr_priv);



	    break;


	case RED_PG_RT_A:
	case RED_PG_RT_B:
	case GREEN_PG_RT_A:
	case GREEN_PG_RT_B:
	case BLUE_PG_RT_A:
	case BLUE_PG_RT_B:
	case OVER_PG_RT_A:
	case OVER_PG_RT_B:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case RED_PG_A:
	case RED_PG_B:
	case GREEN_PG_A:
	case GREEN_PG_B:
	case BLUE_PG_A:
	case BLUE_PG_B:
	case OVER_PG_A:
	case OVER_PG_B:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO && 
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case RED_PG_A_MONO:
	case RED_PG_B_MONO:
	case GREEN_PG_A_MONO:
	case GREEN_PG_B_MONO:
	case BLUE_PG_A_MONO:
	case BLUE_PG_B_MONO:
	case OVER_PG_A_MONO:
	case OVER_PG_B_MONO:
	    {
		int	channel = GT_WBUF_TO_CHAN(mpg, infop);
#ifdef GT_SIM
		/* pointers are be modified during copying, fix them */
		scr->SCR_RAS_START = GT_SIM_FB_BACCESS_RAS_START;
		ras->RAS_DATA = scr->SCR_RAS_START;
#endif /* GT_SIM */

		gtc = GT_CTRL_REGS_BYTE_MODE(ras->RAS_DATA); 

#ifdef GT_WID_REPLACE_MODE
	        gt_set_wid_control(gtc, GT_WID_REPLACE);

		if (mpg->flavor == VIS_SOFT) {
	            wid_scr = scr->SCR_PSCREENS[SOFT_WID_SCR];
		}
	    	else {
	            wid_scr = scr->SCR_PSCREENS[HARD_WID_SCR];
	    	}

	        gt_set_window_write_mask( gtc, 
					  wid_scr->SCR_MAX_PLANE_MASK, 
					  scr_priv );

		if (mpg->wid)
		    gt_set_current_wid( gtc, Get_Wid(mpg->wid,WID_VALUE));
#endif /* GT_WID_REPLACE_MODE */

		gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);

		gt_set_buffer_select( gtc, 
				      GT_WBUF_TO_DBUF(mpg, infop), scr_priv );
	        gt_set_stereo_control(gtc, stereo_select, scr_priv);

		if (GT_IS_FAST_CLEAR_INFOP(infop))
		    sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv);
		else
		    gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);

		gt_set_byte_mode_chan_select(gtc, channel, scr_priv);
		gt_set_byte_mode_write_mask( gtc, 
					     (Unsgn8) attrs->plane_enable,
					     scr_priv ); 

		/*
		 * shift the write mask and colors into the proper byte
		 * for this plane groups channel
		 */
		gt_set_image_write_mask( gtc, 
		    GT_BYTE_COLOR_TO_PIXEL_COLOR(attrs->plane_enable, channel),
		    scr_priv );

		gt_set_foreground_color( gtc,
		    GT_BYTE_COLOR_TO_PIXEL_COLOR(attrs->col, channel), 
		    scr_priv );

		gt_set_background_color(gtc, 
		    GT_BYTE_COLOR_TO_PIXEL_COLOR(attrs->bcol, channel),
		    scr_priv );

		gt_set_rop(gtc, (Sgn32)attrs->rop, scr_priv);
	    }
	    break;


	case ZBUF_PG_RT:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case ZBUF_PG:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO &&
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case ZBUF_PG_MONO:
#ifdef GT_SIM
	    /* pointers are modified during copying, fix them up */
	    scr->SCR_RAS_START = GT_SIM_FB_RAS_START;
	    ras->RAS_DATA = scr->SCR_RAS_START;
#endif /* GT_SIM */

	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 

#ifdef GT_WID_REPLACE_MODE
	    gt_set_wid_control(gtc, GT_WID_IGNORE);
#endif /* GT_WID_REPLACE_MODE */

	    gt_set_address_space(gtc, HKAS_DEPTH, scr_priv);

	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, stereo_select, scr_priv);

	    gt_set_image_write_mask(gtc, attrs->plane_enable, scr_priv);


	    if (GT_IS_FAST_CLEAR_INFOP(infop))
		sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv);
	    else
		gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);

	    /* NOTE: No ROPS to the depth planes */

	    gt_set_foreground_color(gtc, attrs->col, scr_priv);
	    gt_set_background_color(gtc, attrs->bcol, scr_priv);
	    break;
	
	case CURS_PG:
#ifdef GT_USE_MEM1_CURSOR
	    gtc = GT_CTRL_REGS_CD_MODE(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);
	    break;
#else
	    /* fall through, only difference is in mask */
#endif /* GT_USE_MEM1_CURSOR */

	case CURS_E_PG:
#ifdef GT_USE_MEM1_CURSOR
	    gtc = GT_CTRL_REGS_CE_MODE(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);
#else
	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_WINDOW, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);

	    gt_set_window_write_mask(gtc, attrs->plane_enable, scr_priv);

	    gt_set_foreground_color(gtc, attrs->col, scr_priv);
	    gt_set_background_color(gtc, attrs->bcol, scr_priv);

	    gt_set_rop(gtc, attrs->rop, scr_priv);

#ifdef GT_WID_REPLACE_MODE
	    gt_set_wid_control(gtc, GT_WID_IGNORE);
#endif /* GT_WID_REPLACE_MODE */

#endif /* GT_USE_MEM1_CURSOR */
	    break;


	case FCS_PG_RT_A:
	case FCS_PG_RT_B:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case FCS_PG_A:
	case FCS_PG_B:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO  && 
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case FCS_PG_A_MONO:
	case FCS_PG_B_MONO:
#ifdef GT_SIM
	    /* pointers are modified during copying, fix them up */
	    scr->SCR_RAS_START = GT_SIM_FB_RAS_START;
	    ras->RAS_DATA = scr->SCR_RAS_START;
#endif /* GT_SIM */

	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 

#ifdef GT_WID_REPLACE_MODE
	    gt_set_wid_control(gtc, GT_WID_IGNORE);
#endif /* GT_WID_REPLACE_MODE */

	    gt_set_address_space(gtc, HKAS_WINDOW, scr_priv);

	    gt_set_buffer_select(gtc, GT_WBUF_TO_DBUF(mpg, infop), scr_priv);
	    gt_set_stereo_control(gtc, stereo_select, scr_priv);

	    gt_set_window_write_mask(gtc, HKPP_WWM_FC, scr_priv);

	    gt_set_foreground_color(gtc, attrs->col, scr_priv);
	    gt_set_background_color(gtc, attrs->bcol, scr_priv);

	    /* 
	     * Note: no set_rop, 
	     * FB hard wires it as CTX_ROP_SRC for FCS planes. 
	     */

	    break;



	case SOFT_WID_PG:
	case HARD_WID_PG:
#ifdef GT_SIM
	    /* pointers are modified during copying, fix them up */
	    scr->SCR_RAS_START = GT_SIM_FB_RAS_START;
	    ras->RAS_DATA = scr->SCR_RAS_START;
#endif /* GT_SIM */

	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 

#ifdef GT_WID_REPLACE_MODE
	    gt_set_wid_control(gtc, GT_WID_IGNORE);
#endif /* GT_WID_REPLACE_MODE */

	    gt_set_address_space(gtc, HKAS_WINDOW, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);

	    gt_set_window_write_mask(gtc, attrs->plane_enable, scr_priv);

	    gt_set_foreground_color(gtc, attrs->col, scr_priv);
	    gt_set_background_color(gtc, attrs->bcol, scr_priv);

	    /* 
	     * Note: Though FB hard wires WID plane rops as CTX_ROP_SRC, the
	     * gt_set_rop is still required here.  SOFT_WID_PG is also used
	     * to clear the cursor enable plane which does implement rops.
	     */

	    gt_set_rop(gtc, CTX_ROP_SRC, scr_priv);

	    break;


	case IMAGE_OVER_PG_A:
	case IMAGE_OVER_PG_B:
	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 

#ifdef GT_WID_REPLACE_MODE
	    gt_set_wid_control(gtc, GT_WID_IGNORE);
#endif /* GT_WID_REPLACE_MODE */

	    gt_set_address_space(gtc, HKAS_IMAGE, scr_priv);
	    gt_set_buffer_select(gtc, GT_WBUF_TO_DBUF(mpg, infop), scr_priv);

	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);
	    gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);

	    gt_set_image_write_mask(gtc, attrs->plane_enable, scr_priv);
	    gt_set_rop(gtc, attrs->rop, scr_priv);
	    gt_set_foreground_color(gtc, attrs->col, scr_priv);
	    gt_set_background_color(gtc, attrs->bcol, scr_priv);
	    break;
	
	default:
	    /* an illegal value */
#ifdef DEBUG
	    fprintf(stderr, "\nInit_GT_for_Rendering: ");
	    fprintf(stderr, "illegal plane group %d\n", plane_group);
#endif
	    break;
	}

	gt_set_view_clip_bounds(gtc, 0, 0, scr->SCR_WIDTH-1, 
						scr->SCR_HEIGHT-1, scr_priv);


	return;
}

/*
 * Init_GT_for_Copying	
 * sets up the registers of the GT frame buffer for generic Shapes
 * code to copy from the GT frame buffer for a given plane group
 */
 	 
void
Init_GT_for_Copying(ras)

	RASTER	ras;
{
	GT_ctrl_regs	*gtc;
	SCREEN		scr;
	struct gt_scr_private* scr_priv;
	int		stereo_select = HKPP_SC_MONO;
	int		plane_group = Get_Raster(ras, RAS_PLNGRP);
	MPG		mpg = Get_Raster(ras, RAS_MPG);
	WXINFO 		*infop = GT_WX_INFO(ras);

#ifdef	SH_USER
	infop = NULL;
#endif	/* SH_USER */
	
	scr = ras->ras_screen;
	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;

	switch (plane_group) {

	case IMAGE_PG_RT_A:
	case IMAGE_PG_RT_B:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case IMAGE_PG_A:
	case IMAGE_PG_B:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO  && 
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case IMAGE_PG_A_MONO:
	case IMAGE_PG_B_MONO:

	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_IMAGE, scr_priv);

	    gt_set_read_buffer(gtc,GT_RBUF_TO_DBUF(mpg,infop), scr_priv);
	    gt_set_stereo_control(gtc, stereo_select, scr_priv);

	    if (GT_IS_FAST_CLEAR_INFOP(infop))
		sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv);
	    else
		gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);
	    break;


	case RED_PG_RT_A:
	case RED_PG_RT_B:
	case GREEN_PG_RT_A:
	case GREEN_PG_RT_B:
	case BLUE_PG_RT_A:
	case BLUE_PG_RT_B:
	case OVER_PG_RT_A:
	case OVER_PG_RT_B:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case RED_PG_A:
	case RED_PG_B:
	case GREEN_PG_A:
	case GREEN_PG_B:
	case BLUE_PG_A:
	case BLUE_PG_B:
	case OVER_PG_A:
	case OVER_PG_B:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO  && 
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case RED_PG_A_MONO:
	case RED_PG_B_MONO:
	case GREEN_PG_A_MONO:
	case GREEN_PG_B_MONO:
	case BLUE_PG_A_MONO:
	case BLUE_PG_B_MONO:
	case OVER_PG_A_MONO:
	case OVER_PG_B_MONO:
	    {
		int	channel = GT_RBUF_TO_CHAN(mpg, infop);
		
		gtc = GT_CTRL_REGS_BYTE_MODE(ras->RAS_DATA); 
		gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);

		gt_set_read_buffer( gtc, GT_RBUF_TO_DBUF(mpg, infop), scr_priv);
	        gt_set_stereo_control(gtc, stereo_select, scr_priv);

		gt_set_byte_mode_chan_select(gtc, channel, scr_priv);

		if (GT_IS_FAST_CLEAR_INFOP(infop))
		    sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv);
		else
		    gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);

		break;
	    }


	case ZBUF_PG_RT:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case ZBUF_PG:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO  && 
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case ZBUF_PG_MONO:
	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_DEPTH, scr_priv);

	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, stereo_select, scr_priv);

	    if (GT_IS_FAST_CLEAR_INFOP(infop))
		sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv);
	    else
		gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);
	    break;
	
	case CURS_PG:
#ifdef GT_USE_MEM1_CURSOR
	    gtc = GT_CTRL_REGS_CD_MODE(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);
	    break;
#endif /* GT_USE_MEM1_CURSOR */
	
	case CURS_E_PG:
#ifdef GT_USE_MEM1_CURSOR
	    gtc = GT_CTRL_REGS_CE_MODE(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);
	    break;
#endif /* GT_USE_MEM1_CURSOR */

	/* intentional fall through from Cursor planes */	

	case SOFT_WID_PG:
	case HARD_WID_PG:
	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_WINDOW, scr_priv);
	    gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);
	    gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);
	    break;


	case FCS_PG_RT_A:
	case FCS_PG_RT_B:
	    stereo_select = HKPP_SC_STEREO | HKPP_SC_RIGHT;

	/* intentional fall through */

	case FCS_PG_A:
	case FCS_PG_B:
	    if ( scr_priv->monitor == GT_MONITOR_TYPE_STEREO  && 
		 stereo_select == HKPP_SC_MONO )
	        stereo_select = HKPP_SC_STEREO | HKPP_SC_LEFT;

	/* intentional fall through */

	case FCS_PG_A_MONO:
	case FCS_PG_B_MONO:
	    gtc = GT_CTRL_REGS(ras->RAS_DATA); 
	    gt_set_address_space(gtc, HKAS_WINDOW, scr_priv);

	    gt_set_read_buffer( gtc, GT_RBUF_TO_DBUF(mpg, infop), scr_priv);
	    gt_set_stereo_control(gtc, stereo_select, scr_priv);
	    break;

	
	default:
	    /* an illegal value */
#ifdef DEBUG
	    fprintf(stderr, "\nInit_GT_for_Copying: ");
	    fprintf(stderr, "illegal plane group %d\n", ras-RAS_PLNGRP);
#endif
	    break;
	}


#ifdef GT_SIM
	/* Can't copy from the simulator directly, make a local copy */
	prepare_raster_data(ras);
#endif

	return;
}

#define MPG_IMAGE_ENABLE	0xE0
#define MPG_RED_ENABLE		0x80
#define MPG_GREEN_ENABLE	0x40
#define MPG_BLUE_ENABLE		0x20
#define MPG_OVER_ENABLE		0x10
#define MPG_ZBUF_ENABLE		0x08

/*
 * sh_gt_setup_fast_clear - examine the infop structures and setup
 *			    the fast clear color and fast clear set
 */
void
sh_gt_setup_fast_clear(gtc, ras, infop, scr_priv)
	GT_ctrl_regs	*gtc;
	RASTER		ras;
	WXINFO 		*infop;
	struct gt_scr_private* scr_priv;
{
	MPG	mpg = ras->RAS_MPG;
	struct	gt_mpg_info *mpg_priv = (struct gt_mpg_info*) mpg->private;
	int	write_buffer = infop->wx_dbuf.write_buffer;
	int	plane_group = Get_Raster(ras, RAS_PLNGRP);
	Unsgn32	fcs_value = HKPP_FCS_DISABLE;


	/* check the data we gt from the client for protection */
	if((write_buffer >= 0) && (write_buffer < (int) mpg->buffer_count)) {
	    int i;
	    int	fc_set;
	    
	    /* see which fcs the client wants us to use now (if any) */
	    fc_set = infop->wx_dbuf.device.hawk.gt_buf_fcs[write_buffer];

	    if (fc_set >= 0) {
		/* make sure that requested set is allocated to this RASTER */
		for (i=0; i < GT_NUM_FCS; i++) {
		    if (mpg_priv->fcs[i] == fc_set)
			break;	/* found it */
		}

		if (i < GT_NUM_FCS) { /* is requested set allocated? */
		    int		buf = GT_WBUF_TO_DBUF(mpg, infop); /* A/B */
		    Unsgn32 	color;

		    /* 
		     * fast clear set is legal, 
		     * select mpg plane group controled by fast clear.
		     */ 

		    switch(plane_group) {
		    
		    case IMAGE_PG_RT_A:
		    case IMAGE_PG_RT_B:
		    case IMAGE_PG_A:
		    case IMAGE_PG_B:
			fcs_value = fc_set | MPG_IMAGE_ENABLE; 
			break;

		    case RED_PG_RT_A:
		    case RED_PG_RT_B:
		    case RED_PG_A:
		    case RED_PG_B:
			fcs_value = fc_set | MPG_RED_ENABLE; 
			break;

		    case GREEN_PG_RT_A:
		    case GREEN_PG_RT_B:
		    case GREEN_PG_A:
		    case GREEN_PG_B:
			fcs_value = fc_set | MPG_GREEN_ENABLE; 
			break;

		    case BLUE_PG_RT_A:
		    case BLUE_PG_RT_B:
		    case BLUE_PG_A:
		    case BLUE_PG_B:
			fcs_value = fc_set | MPG_BLUE_ENABLE; 
			break;

		    case OVER_PG_RT_A:
		    case OVER_PG_RT_B:
		    case OVER_PG_A:
		    case OVER_PG_B:
			fcs_value = fc_set | MPG_OVER_ENABLE; 
			break;

		    case ZBUF_PG:
			fcs_value = fc_set | MPG_ZBUF_ENABLE; 
			break;

		    default:
			fcs_value = fc_set;
			break;
		    }

		    /* 
		     * If a Z-buffer is present, set its bit.  Even though 
		     * may not render directly to it, fcs needs this set to
		     * know it should init Z-buf when filling other planes. 
		     */

		    if (mpg_priv->z_buf)
			fcs_value |= MPG_ZBUF_ENABLE;


		    /* store the fast clear color */
		    color = infop->wx_dbuf.device.hawk.gt_fc_col.c_32[buf&1];
		    GT_FBI_ST(gtc->gt_fbi.regs.fbi_reg_wbc, color);

		} else {
		    /*
		     * client isn't using its allocated fast clear sets now
		     * in this buffer, so do nothing
		     */
		}
	    } else {
		/*
		 * fcs value in info page isn't valid or isn't allocated
		 * to this RASTER carry on - client error
		 */
#ifdef DEBUG
		fprintf(stderr, "DBUF grabbed client requested illegal ");
		fprintf(stderr, "fast clear set\n");
		fprintf(stderr, "   fcs set = %d  legal values=[", fc_set);
		for (i=0; i<infop->wx_dbuf.device.hawk.gt_nfcs; i++) {
		    fprintf(stderr, "%d ", 
			infop->wx_dbuf.device.hawk.gt_fcs[i]); 
		}
		fprintf(stderr, "]\n");
#endif
	    }
	} else {
#ifdef DEBUG
	    /* write buffer in info page isn't valid -client error */
	    fprintf(stderr,"DBUF grabbed client requested illegal buffer\n");
	    fprintf(stderr, "     write_buffer=%d  legal values=[0..%d]\n",
		write_buffer, infop->wx_dbuf.number_buffers);
#endif
	}

	gt_set_fast_clear_set(gtc, fcs_value, scr_priv);

	return;
}

#define INIT_VAL 0xAA55AA55

/*
 * gt_device_init
 *
 * Sets up certain GT registers that are written at initialization time
 * If the simulator is being used, it is initialized
 */
 
void
gt_device_init(scr)
	SCREEN 	scr;
{
	struct gt_scr_private* scr_priv;
	static int	initialized = 0;
	GT_ctrl_regs   *gtc;
	Unsgn32 temp;

	if (initialized)
	    return;

	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE; 

#ifdef GT_SIM
	{
	extern void	gt_simulator_init();
	gt_simulator_init(scr->SCR_WIDTH, scr->SCR_HEIGHT);
	}
#endif
    
	if (scr->SCR_DEPTH == 8)
	    gtc = GT_CTRL_REGS_BYTE_MODE(scr->SCR_RAS_START);
	else
	    gtc = GT_CTRL_REGS(scr->SCR_RAS_START);

	gt_wait_for_pixel_formatter(gtc, scr_priv);

	/* 
	 * Shapes/GT always operates in state set 0.
	 */

	gt_set_state_set(gtc, 0);

	/*
	 * Within the OW server, WID values are ignored during rendering.  
	 * DGA client's outside of server use WID's for hardware clipping.
	 * WID write masks will be set at rendering time based on current 
	 * WID plane group.
	 */

	gt_set_wid_control(gtc, GT_WID_IGNORE);


	/*
	 * Within the OW server, Z-buf values are ignored during rendering.
	 * DGA clients' outside of the server use it.  It is left writable
	 * for window copy and saveback needs.
	 */

	gt_set_depth_control(gtc, HKPP_ZC_WRITE_ENA);


	/* Initialize the cached frame buffer state 0 */

	scr_priv->gt_address_space = INIT_VAL;
	gt_set_address_space(gtc, HKAS_CURSOR_BYTE, scr_priv);

	scr_priv->gt_buffer_select = INIT_VAL;
	gt_set_buffer_select(gtc, GT_BUFFER_NONE, scr_priv);

	scr_priv->gt_stereo_control = INIT_VAL;
	gt_set_stereo_control(gtc, HKPP_SC_MONO, scr_priv);

        scr_priv->gt_fast_clear_set = INIT_VAL;
        gt_set_fast_clear_set(gtc, MPG_FCS_DISABLE, scr_priv);

        scr_priv->gt_byte_mode_chan_select = INIT_VAL;
        gt_set_byte_mode_chan_select(gtc, HKPP_BMCS_ALPHA_OV, scr_priv);

        scr_priv->gt_byte_mode_write_mask = INIT_VAL;
        gt_set_byte_mode_write_mask(gtc, HKPP_BMWM_MASK, scr_priv);

        scr_priv->gt_image_write_mask = INIT_VAL;
        gt_set_image_write_mask(gtc, 0xFFFFFFFF, scr_priv);

        scr_priv->gt_foreground_color = INIT_VAL;
        gt_set_foreground_color(gtc, 1, scr_priv);

        scr_priv->gt_background_color = INIT_VAL;
        gt_set_background_color(gtc, 0, scr_priv);

        scr_priv->gt_rop = INIT_VAL;
        gt_set_rop(gtc, HKPP_ROP_SRC, scr_priv);

        scr_priv->gt_window_write_mask = INIT_VAL;
        gt_set_window_write_mask(gtc, HKPP_WWM_MASK, scr_priv);

        scr_priv->gt_view_clip_bounds_x = INIT_VAL;
        scr_priv->gt_view_clip_bounds_y = INIT_VAL;
	gt_set_view_clip_bounds(gtc, 0, 0, scr->SCR_WIDTH-1, 
					   scr->SCR_HEIGHT-1, scr_priv);

        scr_priv->gt_stencil_write_mask = INIT_VAL;
        gt_set_stencil_write_mask(gtc, 0xFFFFFFFF, scr_priv);

        scr_priv->gt_stencil_transparancy_flag = INIT_VAL;
        gt_set_stencil_transparancy_flag(gtc, GT_OPAQUE_STENCIL, scr_priv);

	initialized = 1;
	return;
}

#ifdef SH_USER
/*
 * gt_stop(status)
 *
 * Shut down Dlx shapes, definition of this function is required to
 * allow User shapes programs to work properly whether or not
 * the GT simulator is being used.
 * If the simulator is used this function calls fb_exit() with the given status
 * If fb_exit() is not called, the simulator buffers are not flushed and
 * an incomplete picture may result
 */
int
gt_stop(status)
	int	status;
{
#ifdef GT_SIM
	fb_exit(status);	/* NOTE: fb_exit never returns */
#else
	return(status);
#endif
}
#endif /* SH_USER */

#endif /* ~SH_NO_GT */
