#ident "@(#)gt.h 1.26 92/05/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_GT_H
#define _LIBSHAPES_DD_GT_GT_H

#ident "@(#)gt.h	1.26 92/05/07 LIBSHAPES_DD_GT SMI"

/* structures and macros to control the GT device */

#include <sys/types.h>
#ifdef SYSV
#ifdef FB_GRABHW
#undef FB_GRABHW /* gtreg.h redefines this */
#endif
#ifdef FB_UNGRABHW
#undef FB_UNGRABHW /* gtreg.h redefines this */
#endif
#include <pixrect/gtreg.h>
#include <pixrect/gtmcb.h>
#else
#include "gtreg.h" /* on 4.X use the copies in this directory */
#include "gtmcb.h"
#endif
#include "hk_fb_regs.h"
#include "gt_access.h"

#include <server/osi.h>


/* the GT frame buffer as presented by the direct port driver	*/

/* Control register section	 */
typedef struct  {
	union {
	    rp_host	regs;
	    u_char	rp_pad[RP_FE_CTRL_SZ];
	} gt_rp;			/* Rendering Processor Registers */
	union {
	    fbi_pfgo 	regs;
	    u_char	fbi_go_pad[FBI_PFGO_SZ];
	} gt_fbi_go;			/* copy/fill destination registers */
	union {
	    fbi_reg	regs;
	    u_char	fbi_pad[FBI_REG_SZ];
	} gt_fbi; 			/* The rest of the FBI regs   */
	union {
	    fe_i860_sp	regs;
	    u_char	fbi_pad[FE_I860_SZ];
	} gt_fe_i860; 			/* Front End I860 registers*/
} GT_ctrl_regs;

typedef struct  {
	GT_ctrl_regs	gt_cregs;	/* control registers		*/
	Unsgn8		gt_fb[FB_SZ];	/* The frame buffer memory	*/
} GT_device;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/* GT hardware timeout value (in seconds) */

#define GT_HW_TIMEOUT	15


/* The number of Bytes per scanline - 11 bits (not all populated)	*/
#define GT_SCR_LINEBYTES_32	8192
#define GT_SCR_LINEBYTES_8	2048
#define GT_SCR_LINEBYTES_1	256
#define GT_STENCIL_LINEBYTES	GT_SCR_LINEBYTES_32
#define GT_STENCIL_LINEWORDS	(GT_SCR_LINEBYTES_32 >> 2)

/*
 * Offsets of various frame buffers from the beggining of the frame buffer
 * section
 */
#define GT_PIXEL_MODE_OFFSET	(0)
#define GT_BYTE_MODE_OFFSET	(HKBA_BYTE_IMAGE)
#define GT_CD_OFFSET		(HKBA_MONO_CURSOR_DATA)
#define GT_CE_OFFSET		(HKBA_MONO_CURSOR_ENA)

#define GT_DEVICE_POINTER(ras) ((GT_device *) 	\
	  ((int)ras->RAS_DATA -					\
	  screen_to_raster_offset[gt_pg_to_screen[Get_Raster(ras, RAS_PLNGRP)]]))
/*
 * Find a pointer to the GT control registers 
 * Given a pointer to the frame buffer find a pointer to the control registers 
 */
#ifndef GT_SIM
#define GT_CTRL_REGS(fb) 	\
	    (& (((GT_device *)((int)(fb) - GT_FB_VOFFSET))->gt_cregs) )
#else
    /*
     * Simulator macros calculate addresses by assuming that the
     * GT_device begins at zero
     */
#define GT_CTRL_REGS(fb) (& (((GT_device *)0)->gt_cregs) )
#endif	/* GT_SIM */

/*
 * The offset of the control registers is different for the BYTE and 
 * Cursor Screen objects, So they need different macros
 */
#define GT_CTRL_REGS_BYTE_MODE(p) GT_CTRL_REGS((int)(p) - GT_BYTE_MODE_OFFSET)
#define GT_CTRL_REGS_CD_MODE(p)   GT_CTRL_REGS((int)(p) - GT_CD_OFFSET)
#define GT_CTRL_REGS_CE_MODE(p)   GT_CTRL_REGS((int)(p) - GT_CE_OFFSET)

/*
 * Find the stencil mode frame buffer given a raster's RAS_DATA attribute
 */
#define GT_STENCIL_FB_START(ras_data) ((Unsgn32 *) (ras_data))
/*
 * Byte mode rasters have RAS_DATA set to point to the beginning of
 * the Byte mode access frame buffer
 */
#define GT_STENCIL_FB_START_BYTE_MODE(ras_data)  	\
	    GT_STENCIL_FB_START((int)(ras_data) - GT_BYTE_MODE_OFFSET)

/*
 * Macros to read and set various GT registers
 */

/* General GT registers */

/* RP Host section */
#define gt_set_state_set(GTC, set) 			\
	  GT_RP_ST(GTC->gt_rp.regs.rp_host_csr_reg, HKPBM_HCS_HFBSS & (set))


#define gt_wait_for_pixel_formatter(GTC, GT_SCR_PRIV)			\
	do {								\
	    int spin;							\
	    int cnt = 0;					  	\
									\
	    while (GT_RP_RD(GTC->gt_rp.regs.rp_host_csr_reg) & HKPBM_HCS_PFB) \
	    { 								\
		/* spin a bit, give other bus accesses some space */    \
                                                                        \
                for (spin=0; spin < cnt; spin++) {                      \
                    /* 							\
		     * Some busy work using an external variable to 	\
                     * ensure optimizers will not take out loop.        \
		     */							\
                    gt_dummy_extern = spin;                             \
                }							\
									\
		if (cnt++ > 2000) {					\
		    /* 							\
		     * Only get here if major problem with GT system.   \
		     * Slow the loop, reduce CPU usage. 	        \
		     */							\
		    sleep(1);						\
									\
		    if (cnt > 2000 + GT_SCR_PRIV->gt_hw_timeout) {	\
			/* very dead, abort */				\
		        osi_server_shutdown(SHUTDOWN_ABORT,		\
			   "GT hardware timeout (pixel formatter)",     \
			   "gt_wait_for_pixel_formatter");		\
		    }							\
		}							\
	    }								\
	} while (0)

#define gt_set_address_space(GTC, VAL, SCR_PRIV)			\
	do {								\
	    Unsgn32 arg = (VAL);					\
	    if (arg != SCR_PRIV->gt_address_space) {			\
	       GT_RP_ST(GTC->gt_rp.regs.rp_host_as_reg, arg);		\
	       SCR_PRIV->gt_address_space = arg;			\
	    }								\
	} while (0)	

#define gt_get_address_space(GTC, SCR_PRIV) 				\
	    (HKPBM_HFBAS_MASK & SCR_PRIV->gt_address_space)

#define gt_stall_rp(GTC)						\
	do {								\
	    	Unsgn32	temp;						\
		GT_FBI_ST( GTC->gt_rp.regs.rp_host_csr_reg, 		\
			   HKPBM_HCS_HSRP );				\
		/* dummy read to ensure rp is stalled */		\
	        temp = GT_FBI_RD(GTC->gt_fbi.regs.fbi_reg_i_wmask);	\
	   } while (0)

#define gt_unstall_rp(GTC)						\
	do {								\
		GT_FBI_ST( GTC->gt_rp.regs.rp_host_csr_reg, 0); 	\
	   } while (0)


#define gt_fe_hold(GTC)							\
	do {								\
		GT_FBI_ST(GTC->gt_fe_i860.regs.fe_hold, FE_HOLD); 	\
	   } while (0)

#define gt_wait_fe_hold_ack(GTC, GT_SCR_PRIV)				\
	do {								\
	    int spin;							\
	    int cnt = 0;						\
									\
	    if ( GT_RP_RD(GTC->gt_fe_i860.regs.fe_hold)&FE_HLDA ) {     \
		/* Front end is alive */				\
		GT_SCR_PRIV->gt_fe_froozen = FALSE;			\
	    } else 							\
		while (!GT_SCR_PRIV->gt_fe_froozen &&			\
		       !(GT_RP_RD(GTC->gt_fe_i860.regs.fe_hold)&FE_HLDA)){ \
									\
		/* spin a bit, give other bus accesses some space */    \
                                                                        \
                for (spin=0; spin < cnt; spin++) {                      \
                    /* 							\
		     * Some busy work using an external variable to 	\
                     * ensure optimizers will not take out loop.        \
		     */							\
                    gt_dummy_extern = spin;                             \
                }							\
									\
		if (cnt++ > 2000) { 					\
		    /* 							\
		     * Get here if FE is having some problems.          \
		     * Slow the loop, reduce CPU usage. 		\ 
		     */							\
									\
		    sleep(1);						\
									\
		    if (cnt > 2000 + GT_SCR_PRIV->gt_hw_timeout) {	\
									\
			/* front end is froozen */			\
									\
			GT_SCR_PRIV->gt_fe_froozen = TRUE;	        \
									\
		        osi_server_message(MESSAGE_ERROR,		\
			   "GT hardware timeout (front end)", 		\
			   "gt_wait_fe_hold_ack");			\
		    }							\
		}	 						\
	    }								\
	} while (0)

#define gt_fe_release(GTC, SCR_PRIV)					\
	do {								\
		if (!SCR_PRIV->gt_fe_froozen)				\
		    GT_FBI_ST( GTC->gt_fe_i860.regs.fe_hold, 0);	\
	} while (0)

/* Frame buffer input and Pixel Formatter Go sections */

#define gt_set_view_clip_x_bounds(GTC, XMIN, XMAX, SCR_PRIV) 		\
	    do {							\
	    	Unsgn32 temp;						\
	    	temp  = (XMIN & HKPP_VCXY_MASK) << HKPP_VCX_LEFT_SHIFT; \
	    	temp |= (XMAX & HKPP_VCXY_MASK) << HKPP_VCX_RIGHT_SHIFT;\
		if (SCR_PRIV->gt_view_clip_bounds_x != temp) {		\
		   GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_vwclp_x, temp);	\
		   SCR_PRIV->gt_view_clip_bounds_x = temp;		\
		}							\
	    } while (0)
	    	
#define gt_set_view_clip_y_bounds(GTC, YMIN, YMAX, SCR_PRIV)		\
	    do { 							\
	    	Unsgn32	temp;						\
	    	temp =  (YMIN & HKPP_VCXY_MASK) << HKPP_VCY_TOP_SHIFT;   \
	    	temp |= (YMAX & HKPP_VCXY_MASK) << HKPP_VCY_BOTTOM_SHIFT;\
		if (SCR_PRIV->gt_view_clip_bounds_y != temp) {		\
		   GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_vwclp_y, temp);	\
		   SCR_PRIV->gt_view_clip_bounds_y = temp;		\
		}							\
	    } while (0)

#define gt_set_view_clip_bounds(GTC, XMIN, YMIN, XMAX, YMAX, SCR_PRIV)  \
	    do { 							\
	    	Unsgn32 temp;						\
	    	temp  = ((XMIN) & HKPP_VCXY_MASK) << HKPP_VCX_LEFT_SHIFT; \
	    	temp |= ((XMAX) & HKPP_VCXY_MASK) << HKPP_VCX_RIGHT_SHIFT;\
		if (SCR_PRIV->gt_view_clip_bounds_x != temp) {		\
		    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_vwclp_x, temp);	\
		    SCR_PRIV->gt_view_clip_bounds_x = temp;		\
		}							\
	    	temp = ((YMIN) & HKPP_VCXY_MASK) << HKPP_VCY_TOP_SHIFT; \
	    	temp |= ((YMAX) & HKPP_VCXY_MASK)<< HKPP_VCY_BOTTOM_SHIFT;\
		if (SCR_PRIV->gt_view_clip_bounds_y != temp) {		\
		    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_vwclp_y, temp);	\
		    SCR_PRIV->gt_view_clip_bounds_y = temp;		\
		}							\
	    } while (0)


#define GT_BUFFER_NONE -1

/* 
 * Buffer select:  Set read and write buffer to A, B, or None
 */

#define gt_set_buffer_select(GTC, VAL, SCR_PRIV)		\
	    do {						\
	        Unsgn32 arg = (VAL);					\
		Unsgn32	temp;					\
								\
		if (arg == GT_BUFFER_B)				\
		    temp = HKPP_BS_WRITE_B | HKPP_BS_READ_B;	\
		else if (arg == GT_BUFFER_A)			\
		    temp = HKPP_BS_WRITE_A;			\
		else						\
		    temp = 0;					\
								\
		if (temp != SCR_PRIV->gt_buffer_select) {	\
		    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_buf_sel, temp);	\
		    SCR_PRIV->gt_buffer_select = temp;			\
		}							\
	    } while (0)

/* 
 * Read buffer select: set the read buffer select to A or B 
 *			NOTE: write select is not changed
 */

#define gt_set_read_buffer(GTC, VAL, SCR_PRIV)		\
	    do {					\
	        Unsgn32 arg = (VAL);			\
	        Unsgn32	temp;				\
							\
		temp = SCR_PRIV->gt_buffer_select; 	\
							\
		if (arg == GT_BUFFER_B)   		\
		    temp |= HKPP_BS_READ_B;		\
		else					\
		    temp &= ~HKPP_BS_READ_B;		\
							\
		if (temp != SCR_PRIV->gt_buffer_select) {		\
		    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_buf_sel, temp);	\
		    SCR_PRIV->gt_buffer_select = temp;			\
	        }							\
	    } while (0)


/* Stereo Control */

#define gt_set_stereo_control(GTC, VAL, SCR_PRIV)  		\
	do {							\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_stereo_control) {		\
		GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_stereo_cl, arg);	\
	        SCR_PRIV->gt_stereo_control = arg;		\
	    }							\
	} while (0)

#define gt_get_stereo_control(GTC, SCR_PRIV) 				\
	    (HKPP_SC_MASK & SCR_PRIV->gt_stereo_control)


/* 
 * Window Id control
 * Use the following flags to ignore window ids or to replace the
 * values in the wid planes with the current window id value when
 * rendering
 */

#define GT_WID_IGNORE	(0 & HKPP_WIDC_MASK)
#define GT_WID_REPLACE ((HKPP_WIDC_REPLACE_WID) & HKPP_WIDC_MASK)

#define gt_set_wid_control(GTC, VAL) 	\
	    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_wid_ctrl, VAL)

#define gt_set_current_wid(GTC, VAL) 	\
	    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_cur_wid, VAL)

/*
 * Depth Plane control
 * Setting the depth control register to the following value causes
 * the depth planes to be ignored when rendering.
 * That is, no constant Z fill, no Z clipping
 */
#define GT_DEPTH_IGNORE (~(HKPP_ZC_WID_EXT | HKPP_ZC_CONST_Z |	\
	    HKPP_ZC_WRITE_ENA | HKPP_ZC_COMPARE) & HKPP_ZC_MASK)
#define gt_set_depth_control(GTC, VAL)				\
	    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_z_ctrl, VAL)


/*
 * Write Masks
 */
#define gt_set_image_write_mask(GTC, VAL, SCR_PRIV)			\
	do {								\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_image_write_mask) {			\
		GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_i_wmask, arg);	\
	        SCR_PRIV->gt_image_write_mask = arg;			\
	    }								\
	} while (0)

#define gt_get_image_write_mask(GTC)		\
	    GT_FBI_RD(GTC->gt_fbi.regs.fbi_reg_i_wmask)

#define gt_set_window_write_mask(GTC, VAL, SCR_PRIV)			\
	do {								\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_window_write_mask) {		\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_w_wmask, arg);	\
	        SCR_PRIV->gt_window_write_mask = arg;			\
	    }								\
	} while (0)

/*
 * Byte Access Mode Control
 */

/*
 * GT_BYTE_COLOR_TO_PIXEL_COLOR
 *
 *	Converts a byte mode color value to a pixel mode value
 *	by shifting it into a given channel
 *	0,1,2,3   overlay, blue, green, red
 *
 *	algorithm: shift count = 8*(3-channel)
 */
#define GT_BYTE_COLOR_TO_PIXEL_COLOR(color,channel)	\
	    ((Unsgn32) ((color) & 255) << ((3-(channel)) << 3))
	    
#define gt_set_byte_mode_write_mask(GTC, VAL, SCR_PRIV)			\
	do {								\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_byte_mode_write_mask) {		\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_b_wmask, arg);	\
	        SCR_PRIV->gt_byte_mode_write_mask = arg;		\
	    }								\
	} while (0)
		
#define gt_get_byte_mode_write_mask(GTC)		\
	    (HKPP_BMWM_MASK & GT_FBI_RD(GTC->gt_fbi.regs.fbi_reg_b_wmask))
		
#define gt_set_byte_mode_chan_select(GTC, VAL, SCR_PRIV)		\
	do {								\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_byte_mode_chan_select) {		\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_b_mode, arg);	\
	        SCR_PRIV->gt_byte_mode_chan_select = arg;		\
	    }								\
	} while (0)

#define gt_get_byte_mode_chan_select(GTC)		\
	    GT_FBI_RD(GTC->gt_fbi.regs.fbi_reg_b_mode)

#define gt_set_rop(GTC, VAL, SCR_PRIV) 				\
	do {							\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_rop) {			\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_rop, arg);	\
	        SCR_PRIV->gt_rop = arg;			\
	    }							\
	} while (0)

#define gt_set_fast_clear_set(GTC, VAL, SCR_PRIV) 		\
	do {							\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_fast_clear_set) {		\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_mpg, arg);	\
	        SCR_PRIV->gt_fast_clear_set = arg;		\
	    }							\
	} while (0)
/*
 * Stencil Access Mode Control	
 */

/*
 * gt_stencil_mask()
 * macro to calculate stencil mask value as a function of the number of
 * bits to be written
 * NOTE: only works for 1 <= bits <= 32
 */

#define gt_stencil_mask(bits) ((long)0x80000000 >> ((int)(bits)-1))

#define gt_set_stencil_write_mask(GTC, VAL, SCR_PRIV)		\
	do {							\
	    Unsgn32 arg=(VAL);						\
	    if ( arg != SCR_PRIV->gt_stencil_write_mask) {	\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_s_mask, arg);\
	        SCR_PRIV->gt_stencil_write_mask = arg;	\
	    }							\
	} while (0)

#define gt_get_stencil_write_mask(GTC) 	\
	    GT_FBI_RD(GTC->gt_fbi.regs.fbi_reg_s_mask)

#define gt_set_foreground_color(GTC, VAL, SCR_PRIV)		\
	do {							\
	    Unsgn32 arg=(VAL);					\
	    if (arg != SCR_PRIV->gt_foreground_color) {		\
		GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_fg_col, arg);\
	        SCR_PRIV->gt_foreground_color = arg;		\
	    }							\
	} while (0)
	
#define gt_set_background_color(GTC, VAL, SCR_PRIV)		\
	do {							\
	    Unsgn32 arg=(VAL);					\
	    if (arg != SCR_PRIV->gt_background_color) { 	\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_bg_col, arg);\
	        SCR_PRIV->gt_background_color = arg;		\
	    }							\
	} while (0)

#define GT_TRANSPARENT_STENCIL (HKPF_STF_TRANSPARENT)
#define GT_OPAQUE_STENCIL (HKPF_STF_USE_BG)

#define gt_set_stencil_transparancy_flag(GTC, VAL, SCR_PRIV)		\
	do {								\
	    Unsgn32 arg=(VAL);						\
	    if (arg != SCR_PRIV->gt_stencil_transparancy_flag) {  	\
	        GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_s_trans, arg);	\
	        SCR_PRIV->gt_stencil_transparancy_flag = arg;		\
	    }							        \
	} while (0)

/*
 * GT__Y_OFFSET_32(y)
 * calculate word offset into the frame buffer of a given scanline
 * in PIXEL and STENCIL modes (32 bit modes)
 * More conventional way to calcuate this is (GT_STENCIL_LINEBYTES/4)*y
 * Since GT_*_LINEBYTES are powers of 2, we avoid multiplys by
 * using a shift
 */
#define GT_Y_OFFSET_32(y) ((y) << (HKPP_Y_SHIFT-2))

/*
 * GT_Y_OFFSET_8(y)
 * Byte offset into the frame buffer of a given scanline in 
 * Byte access mode
 */
#define GT_Y_OFFSET_8(y) ((y) << (HKPP_Y_SHIFT-2))

/* 
 * Block Fill Control
 * 	    direction is implicitly set to top to bottom (ie 0)
 */
#define gt_set_fill_size(GTC, width, height)			\
	do {							\
	    Unsgn32	temp;					\
	    temp = (height) << HKPF_CFDS_COPY_HEIGHT_SHIFT;	\
	    temp &= HKPF_CFDS_COPY_HEIGHT_MASK;			\
	    temp |= (width) & HKPF_CFDS_COPY_WIDTH_MASK;	\
	    GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_dir_size, temp);\
	} while (0)

#define gt_fill_rectangle(GTC, plane_group, dst_x, dst_y)  	\
	    /* 							\
	     * Fill begins when this register is written	\
	     */ 						\
	    do {						\
		Unsgn32	temp;					\
		temp = (dst_y) << HKPF_FDA_Y_SHIFT;		\
		temp &= HKPF_FDA_Y_MASK;			\
		temp |= (dst_x) & HKPF_FDA_X_MASK;		\
		temp |= ((plane_group) << HKPF_FDA_PG_SHIFT) &	\
			HKPF_FDA_PG_MASK;			\
		GT_FBI_GO_ST(GTC->gt_fbi_go.regs.fbi_pfgo_fill_dest_addr, \
							 temp); \
	    } while (0)

/*
 * Block Copy Control
 */

#define GT_COPY_LEFT_TO_RIGHT 0
#define GT_COPY_RIGHT_TO_LEFT HKPF_CFDS_COPY_LEFT

#define gt_set_copy_dir_size(GTC, width, height, direction) 	\
	    do {						\
		Unsgn32 temp;					\
		temp = (height) << HKPF_CFDS_COPY_HEIGHT_SHIFT;	\
		temp &= HKPF_CFDS_COPY_HEIGHT_MASK;		\
		temp |= (width) & HKPF_CFDS_COPY_WIDTH_MASK;	\
		temp |= (direction) & HKPF_CFDS_COPY_LEFT;	\
		GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_dir_size, temp);\
	    } while (0)

#define gt_set_copy_source(GTC, plane_group, src_x, src_y) 	\
	    do {						\
		Unsgn32	temp;					\
		temp = (src_y) << HKPF_CSA_Y_SHIFT;		\
		temp &= HKPF_CSA_Y_MASK;			\
		temp |= (src_x) & HKPF_CSA_X_MASK;		\
		temp |= ((plane_group) << HKPF_CSA_PG_SHIFT) &	\
			HKPF_CSA_PG_MASK;			\
		GT_FBI_ST(GTC->gt_fbi.regs.fbi_reg_copy_src, temp);	\
	    } while (0)

#ifndef GT_DEBUG_BLOCK_COPY

#define gt_copy_rectangle(GTC, plane_group, dst_x, dst_y) 	\
	    do {						\
		Unsgn32	temp;					\
		temp = (dst_y) << HKPF_CDA_Y_SHIFT;		\
		temp &= HKPF_CDA_Y_MASK;			\
		temp |= (dst_x) & HKPF_CDA_X_MASK;		\
		temp |= ((plane_group) << HKPF_CDA_PG_SHIFT) &	\
			HKPF_CDA_PG_MASK;			\
	    	/* Copy begins when this register is written */	\
		GT_FBI_GO_ST(GTC->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr,  \
							temp);	\
	    } while (0)

#else
#define gt_copy_rectangle(GTC, plane_group, dst_x, dst_y) 	\
	    do {						\
		Unsgn32	temp;					\
		temp = (dst_y) << HKPF_CDA_Y_SHIFT;		\
		temp &= HKPF_CDA_Y_MASK;			\
		temp |= (dst_x) & HKPF_CDA_X_MASK;		\
		temp |= ((plane_group) << HKPF_CDA_PG_SHIFT) &	\
			HKPF_CDA_PG_MASK;			\
	    	/* Copy begins when this register is written */	\
		GT_FBI_GO_ST(GTC->gt_fbi_go.regs.fbi_pfgo_copy_dest_addr,  \
							temp);	\
		copy_dest_reg = temp; 				\
	    } while (0)
#endif	/* GT_DEBUG_BLOCK_COPY */

/*
 * Pixel and Stencil mode Frame Buffer Access Macros
 * GT_FB_ST_32_INCREMENT(), GT_FB_ST_16_INCREMENT() GT_FB_ST_8_INCREMENT
 * store values in the frame buffer and increment the destination
 * pointer by a given number of words
 *	Requires: dst_p is Unsgn32 *
 */
#define GT_FB_ST_32_INCREMENT(dst_p, src, num_words)			\
	    do {							\
		GT_FB_ST_32(dst_p, (src));				\
		dst_p += num_words;					\
	    } while (0)

#define GT_FB_ST_16_INCREMENT(dst_p, src, num_words)			\
	    do {							\
		GT_FB_ST_16(dst_p, (src));				\
		dst_p += num_words;					\
	    } while (0)

#define GT_FB_ST_8_INCREMENT(dst_p, src, num_words)			\
	    do {							\
		GT_FB_ST_8(dst_p, (src));				\
		dst_p += num_words;					\
	    } while (0)

/* External declarations */

extern Unsgn32 gt_dummy_extern;
extern int screen_to_raster_offset[];

#endif  /* _LIBSHAPES_DD_GT_GT_H */
