#ident "@(#)gt_lut.c 1.25 92/05/07 LIBSHAPES_DD_GT SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986-1992 Sun Microsystems, Inc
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

/* Functions to control Color and window look up tables */

#include <sys/ioctl.h>
#include "di/shapes.h"
#include "di/mpg.h"
#include "gt.h"
#include "gtRas.h"
#include "sh_RAS.h"
#include "sh_CT.h"
#include "sh_CMAP.h"
#include "di/sh_SCR.h"
#include "di/sh_WID.h"
#include "sh_mpg.h"
#include "gt_lut.h"
#ifdef	SYSV
#include <sys/fbio.h>
#else
#include "fbio.h"
#endif


#ifdef GT_SIM

/* 
 * These defines are for simulator use only.
 */

typedef union  {
    int	wd;
    struct {
	Unsgn8	undefined;
	Unsgn8	b;
	Unsgn8	g;
	Unsgn8	r;
    } 	reg;
} gt_clut_entry;

typedef union
    {
    int		wd;
    struct {
	unsigned	:17;
	unsigned	alpha_mode:2;
	unsigned	indexed_stereo:1;
	unsigned	fcs_select:3;
	unsigned	clut:4;
	unsigned	overlay_buffer:1;
	unsigned	image_buffer:1;
	unsigned	color_mode:3;
    }		reg;
} gt_wlut_entry;


/* For simulator use only, hand crafted macros for setting up the LUTS */

#define GT_CLUT_START_ADDR PHYSICAL(HKFBO_CLUT_ADDR)
#define GT_CLUT_ADDR(table, i) (GT_CLUT_START_ADDR+(table*1024)+(i*4))
#define gt_set_clut_entry(table, i, val)	\
	GT_ST(GT_CLUT_ADDR(table,i), val)

/* The following two macros work for cluts and wluts */
/* post luts to all interleaves */
#define GT_POST_LUT_CMD 0x71
#define GT_POST_CLUT_CMD (HKFBO_CLUTCS_INTRLV_ENA|HKFBO_CLUTCS_COPY_REQ)
/* read back interleave 0 lut tables */
#define GT_READ_LUT_CMD 0x09
#define GT_READ_CLUT_CMD (HKFBO_CLUTCS_READ_TO_SHADOW|HKFBO_CLUTCS_COPY_REQ)

#define GT_CLUT_CTRL_ADDR PHYSICAL(HKFBO_CLUTCS_ADDR)
#define gt_read_cluts() GT_ST(GT_CLUT_CTRL_ADDR, GT_READ_CLUT_CMD)
#define gt_post_cluts() GT_ST(GT_CLUT_CTRL_ADDR, GT_POST_CLUT_CMD)

#define GT_POST_WLUT_CMD (HKFBO_WLUTCS_INTRLV_ENA|HKFBO_WLUTCS_COPY_REQ)
#define GT_READ_WLUT_CMD (HKFBO_WLUTCS_READ_TO_SHADOW|HKFBO_WLUTCS_COPY_REQ)

#define GT_WLUT_START_ADDR PHYSICAL(HKFBO_WLUT_0_ADDR)
#define GT_WLUT_ADDR(i) (GT_WLUT_START_ADDR+(i*4))
#define gt_get_wlut_entry(i) GT_RD(GT_WLUT_ADDR(i))

#define GT_WLUT_CTRL_ADDR PHYSICAL(HKFBO_WLUTCS_ADDR)
#define gt_read_wluts() do {						\
				if (!wlut_delay_post) 			\
				   GT_ST(GT_WLUT_CTRL_ADDR, 		\
						GT_READ_WLUT_CMD);	\
			 } while (0)

#define gt_post_wluts() do {						\
			    if (!wlut_delay_post)			\
				GT_ST(GT_WLUT_CTRL_ADDR, 		\
					GT_POST_WLUT_CMD);		\
			} while (0)

static int wlut_delay_post = FALSE;

/* 
 * gt_delay_wlut_posting
 *	Posting window look up tables is extremely expensive on the simulator
 *	This function controls the setting of the flag wlut_delay_post
 *
 *	If this flag is TRUE gt_read_wluts() does not update the shadow
 *	wlut table and gt_post_wluts() do not immediatly write the GT wluts 
 *	When this function is called to clear the flag, the wluts are posted
 *	This allows several wluts to be updated without the simulator having
 *	to unecessarily modify the simulated screen
 */

void
gt_delay_wlut_posting( delay_flag )
	int	delay_flag;
{
	if (delay_flag) {
	    gt_read_wluts();
	    wlut_delay_post = TRUE;	/* set flag after reading */
	} else {
	    wlut_delay_post = FALSE;	/* clear flag before posting */
	    gt_post_wluts();
	}
	return;
}


/*
 * Set a window lookup table entry, account for wid being in 
 * hardware clip (wid < gt_num_hard_wid) or software clip wid planes.
 */

gt_set_wlut_entry(scr, wid, entry) 
	SCREEN scr;
	int wid;
	gt_wlut_entry *entry;
{
	int i;
	struct gt_scr_private* scr_priv;

	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;

	if (wid < scr_priv->gt_num_hard_wid) 
	    GT_ST(GT_WLUT_ADDR(wid), entry->wd);
	else for (i=0; i<gt_num_hard_wid; i++) 
	    GT_ST(GT_WLUT_ADDR(wid+i), entry->wd);
}

#endif /* GT_SIM */


/*
 *	gt_load_clut
 *
 *	Load color lookup table specified by "index" 
 */

void
gt_load_clut(fd, index, offset, count, r, g, b)
    int		fd;
    int		index;
    int		offset;
    int		count;
    Unsgn8	*r, *g, *b;	/* arrays must be offset+count long */
{
	struct fb_clut clut; 
	int rval;

#ifdef GT_SIM
	int i;

	/* Simulator doesn't worry about cursor color */

	if (index == GT_CLUT_INDEX_CURSOR)
	   return;


	gt_read_cluts();

	for (i=offset; i<(offset+count); i++) {
	    gt_clut_entry	entry;
	    entry.reg.b = b[i];
	    entry.reg.g = g[i];
	    entry.reg.r = r[i];
	    entry.reg.undefined = 0;
	    gt_set_clut_entry(index, offset+i, entry.wd);
	}

	gt_post_cluts();

#else

	clut.flags = 0;
	clut.index = index;
	clut.offset = offset;
	clut.count = count;
	clut.red = r;
	clut.green = g;
	clut.blue = b;

	rval = ioctl(fd, FB_CLUTPOST, &clut);

#ifdef DEBUG
	if (rval < 0) {
	    fprintf(stderr, "gt_load_clut: failed, clut = %d\n",index);
	}
#endif /* DEBUG */

#endif /* GT_SIM */
}


/*
 *	gt_select_buffer
 *		Modify the display buffer in the window look up table.  
 * 		Other fields are left unchanged
 */

int
gt_select_buffer(scr, mpg, buffer)
	SCREEN  scr;
	MPG	mpg;
	int	buffer;
{
	int rval, pg;
	struct fb_wid_list wid_list;
	struct fb_wid_item wid_item;
	struct gt_scr_private* scr_priv;

#ifdef GT_SIM

	gt_wlut_entry entry;

	gt_read_wluts();
	entry.wd = gt_get_wlut_entry(Get_Wid(mpg->wid,WID_VALUE));

	entry.reg.overlay_buffer = GT_MPG_BUF_TO_DBUF(mpg, buffer);
	entry.reg.image_buffer = entry.reg.overlay_buffer;

	switch (mpg->visual_index) {
	case VIS_8_BIT:
	    entry.reg.color_mode = GT_MPG_BUF_TO_CHAN(mpg, buffer);
	    break;

	case VIS_24_BIT:
	    entry.reg.color_mode = GT_WLUT_CM_24_BIT;
	    break;

	default:
#ifdef DEBUG
	    fprintf(stderr, "gt_select_buffer: visual = %d\n", 
							mpg->visual_index);
#endif /* DEBUG */
	    return(FALSE);
	}

	gt_set_wlut_entry(scr, Get_Wid(mpg->wid,WID_VALUE), &entry);
	gt_post_wluts();

	return(TRUE);

#else /* GT_SIM */

	/*
	 * have ioctl block until the operation is completed.
	 * This prevents drawing in the new back buffer from
	 * being displayed if the swap takes too long
	 */
	wid_list.wl_flags = FB_BLOCK;
	wid_list.wl_count = 1;
	wid_list.wl_list = &wid_item;

	wid_item.wi_index = Get_Wid(mpg->wid,WID_VALUE);
	wid_item.wi_attrs = GT_WID_ATTR_MASK_IB + 
			    GT_WID_ATTR_MASK_OB +
			    GT_WID_ATTR_MASK_PG;

	wid_item.wi_values[GT_WID_ATTR_IMAGE_BUFFER] = 
		GT_MPG_BUF_TO_DBUF(mpg, buffer);

	wid_item.wi_values[GT_WID_ATTR_OVERLAY_BUFFER] = 
		GT_MPG_BUF_TO_DBUF(mpg, buffer);

	wid_item.wi_values[GT_WID_ATTR_PLANE_GROUP] =
	    (mpg->visual_index == VIS_8_BIT ? 
	        3 - GT_MPG_BUF_TO_CHAN(mpg, buffer) : GT_WLUT_CM_24_BIT);


	if ( mpg->flavor == VIS_SOFT ) {
	    scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;
	    wid_item.wi_type = FB_WID_DBL_8;
	    wid_item.wi_index >>= scr_priv->gt_nbits_hard_wid;
	}
	else 
	    wid_item.wi_type = FB_WID_DBL_24;

	rval = ioctl(Get_Screen(scr,SCR_DEV_FD), FBIO_WID_PUT, &wid_list);

	if (rval == -1) {
#ifdef DEBUG
	    fprintf(stderr, "gt_select_buffer: FBIO_WID_PUT failed\n");
#endif /* DEBUG */
	    return(FALSE);
	}
	else
	    return(TRUE);

#endif /* GT_SIM */
}



/*
 *	gt_set_wlut
 *		copy a set of values to a given window look up table
 */
int
gt_set_wlut(scr, wid, buffer, clut, byte_mode, channel, soft_wid, fcs)
	SCREEN  scr;
	WID	wid;
	int	buffer;
	int	clut;
	int	byte_mode;	/* if true the last arguments are used	*/
	int	channel;	/* display red, green, blue, or over channel */
	int	soft_wid;	/* a software clip WID */
	int	fcs;		/* fast clear set */
{
	int rval;
	struct fb_wid_list wid_list;
	struct fb_wid_item wid_item;
	struct gt_scr_private* scr_priv;

#ifdef GT_SIM
	gt_wlut_entry	entry;

	entry.wd = 0;
	entry.reg.overlay_buffer = buffer;
	entry.reg.image_buffer = buffer;

	if (byte_mode)
	    entry.reg.color_mode = channel;
	else
	    entry.reg.color_mode = GT_WLUT_CM_24_BIT;

	entry.reg.clut = clut;
	entry.reg.fcs_select = fcs;

	gt_read_wluts();
	gt_set_wlut_entry(scr, Get_Wid(wid,WID_VALUE), &entry);
	gt_post_wluts();

	return(TRUE);

#else /* GT_SIM */

	wid_list.wl_flags = 0;
	wid_list.wl_count = 1;
	wid_list.wl_list = &wid_item;

	wid_item.wi_index = Get_Wid(wid,WID_VALUE);
	wid_item.wi_attrs = GT_WID_ATTR_MASK_IB +
			    GT_WID_ATTR_MASK_OB +
			    GT_WID_ATTR_MASK_PG +
			    GT_WID_ATTR_MASK_CI +
			    GT_WID_ATTR_MASK_FCS;

	wid_item.wi_values[GT_WID_ATTR_IMAGE_BUFFER] = buffer;
	wid_item.wi_values[GT_WID_ATTR_OVERLAY_BUFFER] = buffer;

	if (byte_mode) 
	    wid_item.wi_values[GT_WID_ATTR_PLANE_GROUP] = 3 - channel;
	else 
	    wid_item.wi_values[GT_WID_ATTR_PLANE_GROUP] = GT_24BIT;

	if (soft_wid) {
	    scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;
	    wid_item.wi_type = FB_WID_DBL_8;
	    wid_item.wi_index >>= scr_priv->gt_nbits_hard_wid;
	}
	else 
	    wid_item.wi_type = FB_WID_DBL_24;

	wid_item.wi_values[GT_WID_ATTR_CLUT_INDEX] = clut;
	wid_item.wi_values[GT_WID_ATTR_FCS] = fcs;

	
	rval = ioctl(Get_Screen(scr, SCR_DEV_FD), FBIO_WID_PUT, &wid_list);

	if (rval < 0) {
#ifdef DEBUG
	    fprintf(stderr, "gt_set_wlut : FBIO_WID_PUT failed\n");
#endif /* DEBUG */
	    return(FALSE);
	}
	else 
	    return(TRUE);

#endif /* GT_SIM */
}


/* Initialize a wid table entry with values from the suppiled raster */

int
gt_init_wlut_entry(ras, wid)
	RASTER ras;
	WID wid;
{
	int pg;
	SCREEN scr = ras->ras_screen;
	struct gt_mpg_info* mpg_priv;
	MPG mpg = Get_Raster(ras, RAS_MPG);
	int byte_mode = mpg->visual_index == VIS_8_BIT;

	mpg_priv = (struct gt_mpg_info*) mpg->private;	
	pg = ((struct mpg_info*) mpg->mpg_info)->mpg_drawing_planegroup;

	return( gt_set_wlut( scr, wid,
			GT_MPG_BUF_TO_DBUF(mpg, mpg->display_buffer), 
			byte_mode ? 
			    ras->RAS_CMAP->cmap_hwindex : GT_CLUT_INDEX_24BIT,
			byte_mode,
			GT_MPG_BUF_TO_CHAN(mpg, mpg->display_buffer),
			mpg->flavor == VIS_SOFT,
			mpg_priv->fcs[0]) );
}

#endif /* ~SH_NO_GT */
