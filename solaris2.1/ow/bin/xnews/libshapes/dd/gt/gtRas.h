#ident "@(#)gtRas.h 1.32 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_GTRAS_H
#define _LIBSHAPES_DD_GT_GTRAS_H

#include "hk_fb_regs.h"

/* Definitions for GT device specific raster data.  */
/* GT plane groups, define order is also copy order*/


#define FCS_PG_A	 0	/* Fast Clear planes (norm or stereo left) */
#define FCS_PG_LF_A	 0

#define FCS_PG_B	 1	
#define FCS_PG_LF_B	 1

#define FCS_PG_RT_A	 2	/* Fast clear planes (stereo right) */
#define FCS_PG_RT_B	 3


#define ZBUF_PG		 4	/* Z-buffer (norm or stereo left) */
#define ZBUF_PG_LF	 4

#define ZBUF_PG_RT	 5	/* Z-buffer (stereo right) */

#define HARD_WID_PG	 6	/* DGA window id */
#define CURS_PG		 7	/* cursor plane, 1 bit */
				/* placed here to allow following RED_PG_A */
				/* plane to start on even number.  Required */
				/* for all Buf A planes macros in this file */


#define RED_PG_A	 8	/* rgb plane groups (norm or stereo left) */
#define RED_PG_LF_A	 8

#define RED_PG_B	 9	
#define RED_PG_LF_B	 9	

#define GREEN_PG_A	10
#define GREEN_PG_LF_A	10

#define GREEN_PG_B	11
#define GREEN_PG_LF_B	11

#define BLUE_PG_A	12
#define BLUE_PG_LF_A	12

#define BLUE_PG_B	13
#define BLUE_PG_LF_B	13

#define IMAGE_PG_A	14	
#define IMAGE_PG_LF_A	14	

#define IMAGE_PG_B	15	
#define IMAGE_PG_LF_B	15	


#define RED_PG_RT_A 	16	/* rgb plane groups (stereo right) */ 
#define RED_PG_RT_B	17

#define GREEN_PG_RT_A	18
#define GREEN_PG_RT_B	19

#define BLUE_PG_RT_A	20
#define BLUE_PG_RT_B	21

#define IMAGE_PG_RT_A   22	
#define IMAGE_PG_RT_B   23


#define SOFT_WID_PG	24	/* OW window id */
#define CURS_E_PG	25	/* cursor enable plane, 1 bit */
				/* placed here to allow following OVER_PG_A */
				/* plane to start on even number.  Required */
				/* for all Buf A planes macros in this file */


#define OVER_PG_A	26 	/* overlay plane grps (norm or stereo left) */
#define OVER_PG_LF_A	26 	

#define OVER_PG_B	27	
#define OVER_PG_LF_B	27	


#define OVER_PG_RT_A	28 	/* overlay plane grps (stereo right) */
#define OVER_PG_RT_B	29 	/* overlay plane grps (stereo right) */


#define IMAGE_OVER_PG_A	30	/* combined image/overlay plane groups */ 
#define IMAGE_OVER_PG_B	31


/* 
 * The following are virtual plane groups.  They are used for MONO 
 * planes on stereo GT's.  They draw both left and right stereo channels.
 * They attach the corresponding left/right physical plane groups. 
 */

#define FCS_PG_A_MONO	32	
#define FCS_PG_B_MONO	33	

#define RED_PG_A_MONO	34	
#define RED_PG_B_MONO	35	

#define GREEN_PG_A_MONO	36
#define GREEN_PG_B_MONO	37

#define BLUE_PG_A_MONO	38
#define BLUE_PG_B_MONO	39

#define IMAGE_PG_A_MONO	40	
#define IMAGE_PG_B_MONO	41	

#define OVER_PG_A_MONO	42
#define OVER_PG_B_MONO	43

#define ZBUF_PG_MONO	44	

#define NUM_PGS		45      /* number of plane groups */

#define NO_PG	        NUM_PGS /* no plane group */


/* Enumerate the GT screen objects */
#define CURS_SCR	0
#define CURS_E_SCR	1
#define BYTE_MODE_SCR	2
#define SOFT_WID_SCR	3
#define HARD_WID_SCR	4
#define IMAGE_SCR	5
#define PIXEL_MODE_SCR_A 6
#define PIXEL_MODE_SCR_B 7
#define FCS_SCR		8


/* Plane group to screen mapping table, depends on above plane group order */

static char gt_pg_to_screen[] = {

	FCS_SCR,	/* 0 == FCS_PG_A, FCS_PG_LF_A  */
	FCS_SCR,	/* 1 == FCS_PG_B, FCS_PG_LF_B  */

	FCS_SCR,	/* 2 == FCS_PG_RT_A */
	FCS_SCR,	/* 3 == FCS_PG_RT_B */

	IMAGE_SCR,	/* 4 == ZBUF_PG, ZBUF_PG_LF */
	IMAGE_SCR,	/* 5 == ZBUF_PG_RT */

	HARD_WID_SCR,	/* 6 == HARD_WID_PG  */
	CURS_SCR,	/* 7 == CURS_PG	*/

	BYTE_MODE_SCR,	/* 8 == RED_PG_A, RED_PG_LF_A */
	BYTE_MODE_SCR,  /* 9 == RED_PG_B, RED_PG_LF_B */
	BYTE_MODE_SCR,  /* 10 == GREEN_PG_A, GREEN_PG_LF_A */
	BYTE_MODE_SCR,  /* 11 == GREEN_PG_B, GREEN_PG_LF_B */
	BYTE_MODE_SCR,  /* 12 == BLUE_PG_A, BLUE_PG_LF_A */
	BYTE_MODE_SCR,  /* 13 == BLUE_PG_B, BLUE_PG_LF_B */

	IMAGE_SCR,	/* 14 == IMAGE_A, IMAGE_PG_A */
	IMAGE_SCR,	/* 15 == IMAGE_B, IMAGE_PG_LF_B	*/	

	BYTE_MODE_SCR,	/* 16 == RED_PG_RT_A 	*/
	BYTE_MODE_SCR,  /* 17 == RED_PG_RT_B 	*/
	BYTE_MODE_SCR,  /* 18 == GREEN_PG_RT_A */
	BYTE_MODE_SCR,  /* 19 == GREEN_PG_RT_B */
	BYTE_MODE_SCR,  /* 20 == BLUE_PG_RT_A */
	BYTE_MODE_SCR,  /* 21 == BLUE_PG_RT_B */

	IMAGE_SCR,	/* 22 == IMAGE_RT_A 	*/
	IMAGE_SCR,	/* 23 == IMAGE_RT_B	*/	

	SOFT_WID_SCR,	/* 24 == SOFT_WID_PG	*/
	CURS_E_SCR,	/* 25 == CURS_E_PG	*/

	BYTE_MODE_SCR,  /* 26 == OVER_PG_A, OVER_PG_LF_A */
	BYTE_MODE_SCR,  /* 27 == OVER_PG_B, OVER_PG_LF_B */
	BYTE_MODE_SCR,  /* 28 == OVER_PG_RT_A */
	BYTE_MODE_SCR,  /* 29 == OVER_PG_RT_B */

	PIXEL_MODE_SCR_A, /* 30 == IMAGE_OVER_PG_A */
	PIXEL_MODE_SCR_B, /* 31 == IMAGE_OVER_PG_B */

	FCS_SCR,	/* 32 == FCS_PG_A_MONO */
	FCS_SCR,	/* 33 == FCS_PG_B_MONO */

	BYTE_MODE_SCR,  /* 34 == RED_PG_A_MONO */
	BYTE_MODE_SCR,  /* 35 == RED_PG_B_MONO */

	BYTE_MODE_SCR,  /* 36 == GREEN_PG_A_MONO */
	BYTE_MODE_SCR,  /* 37 == GREEN_PG_B_MONO */

	BYTE_MODE_SCR,  /* 38 == BLUE_PG_A_MONO */
	BYTE_MODE_SCR,  /* 39 == BLUE_PG_B_MONO */

	IMAGE_SCR,  	/* 40 == IMAGE_PG_A_MONO */
	IMAGE_SCR,  	/* 41 == IMAGE_PG_B_MONO */

	BYTE_MODE_SCR,  /* 42 == OVER_PG_A_MONO */
	BYTE_MODE_SCR,  /* 43 == OVER_PG_B_MONO */

	IMAGE_SCR	/* 44 == ZBUF_PG_MONO */
};


static unsigned int gt_pg_to_phys_planes[] = {

	1 << FCS_PG_A,		/* 0 */
	1 << FCS_PG_B,		/* 1 */

	1 << FCS_PG_RT_A, 	/* 2 */
	1 << FCS_PG_RT_B,	/* 3 */

	1 << ZBUF_PG, 		/* 4 */
	1 << ZBUF_PG_RT,	/* 5 */

	1 << HARD_WID_PG,	/* 6 */
	1 << CURS_PG,		/* 7 */

	1 << RED_PG_A, 		/* 8 */
	1 << RED_PG_B, 		/* 9 */
	1 << GREEN_PG_A, 	/* 10 */
	1 << GREEN_PG_B, 	/* 11 */
	1 << BLUE_PG_A, 	/* 12 */
	1 << BLUE_PG_B, 	/* 13 */

	1 << IMAGE_PG_A, 	/* 14 */
	1 << IMAGE_PG_B, 	/* 15 */

	1 << RED_PG_RT_A,	/* 16 */
	1 << RED_PG_RT_B, 	/* 17 */
	1 << GREEN_PG_RT_A, 	/* 18 */
	1 << GREEN_PG_RT_B,	/* 19 */
	1 << BLUE_PG_RT_A,	/* 20 */
	1 << BLUE_PG_RT_B,	/* 21 */

	1 << IMAGE_PG_RT_A, 	/* 22 */
	1 << IMAGE_PG_RT_B,	/* 23 */	

	1 << SOFT_WID_PG,	/* 24 */
	1 << CURS_E_PG,		/* 25 */

	1 << OVER_PG_A, 	/* 26 */
	1 << OVER_PG_B, 	/* 27 */
	1 << OVER_PG_RT_A,	/* 28 */
	1 << OVER_PG_RT_B, 	/* 29 */

	1 << IMAGE_OVER_PG_A,	/* 30 */
	(unsigned int) 1<< IMAGE_OVER_PG_B,	/* 31 */

	1<< FCS_PG_LF_A | 1<< FCS_PG_RT_A,	/* 32 == FCS_PG_A_MONO */
	1<< FCS_PG_LF_B | 1<< FCS_PG_RT_B,	/* 33 == FCS_PG_B_MONO */

	1<< RED_PG_LF_A | 1<< RED_PG_RT_A,  	/* 34 == RED_PG_A_MONO */
	1<< RED_PG_LF_B | 1<< RED_PG_RT_B,  	/* 35 == RED_PG_B_MONO */

	1<< GREEN_PG_LF_A | 1<< GREEN_PG_RT_A,	/* 36 == GREEN_PG_A_MONO */
	1<< GREEN_PG_LF_B | 1<< GREEN_PG_RT_B, /* 37 == GREEN_PG_B_MONO */

	1<< BLUE_PG_LF_A | 1<< BLUE_PG_RT_A,  	/* 38 == BLUE_PG_A_MONO */
	1<< BLUE_PG_LF_B | 1<< BLUE_PG_RT_B,  	/* 39 == BLUE_PG_B_MONO */

	1<< IMAGE_PG_LF_A | 1<< IMAGE_PG_RT_A, /* 40 == IMAGE_PG_A_MONO */
	1<< IMAGE_PG_LF_B | 1<< IMAGE_PG_RT_B, /* 41 == IMAGE_PG_B_MONO */

	1<< OVER_PG_LF_A | 1<< OVER_PG_RT_A,   /* 42 == OVER_PG_A_MONO */
	1<< OVER_PG_LF_B | 1<< OVER_PG_RT_B,   /* 43 == OVER_PG_B_MONO */

	1<< ZBUF_PG_LF | ZBUF_PG_RT		/* 44 == ZBUF_PG_MONO */
};


/* 
 * Byte Mode plane group to Channel Select value depends on 
 * the ordering of the above  plane groups.
 */

static char gt_pg_to_chan[] = {

	0, 			/* 0 == FCS_PG_A, FCS_PG_LF_A */
	0,			/* 1 == FCS_PG_B, FCS_PG_LF_B */
	0,			/* 2 == FCS_PG_RT_A */
	0,			/* 3 == FCS_PG_RT_B */
	0,			/* 4 == ZBUF_PG */
	0,			/* 5 == ZBUF_PG_RT */
	0, 			/* 6 == HARD_WID_PG */
	0, 			/* 7 == CURS_PG */
	HKPP_BMCS_RED,		/* 8 == RED_PG_A, RED_PG_LF_A */
	HKPP_BMCS_RED,		/* 9 == RED_PG_B, RED_PG_LF_B */
	HKPP_BMCS_GREEN,	/* 10 == GREEN_PG_A, GREEN_PG_LF_A */
	HKPP_BMCS_GREEN,	/* 11 == GREEN_PG_B, GREEN_PG_LF_B */
	HKPP_BMCS_BLUE,		/* 12 == BLUE_PG_A, BLUE_PG_LF_A */
	HKPP_BMCS_BLUE,		/* 13 == BLUE_PG_B, BLUE_PG_LF_B */
	0, 			/* 14 == IMAGE_PG_A, IMAGE_PG_LF_A */
	0,			/* 15 == IMAGE_PG_B, IMAGE_PG_LF_B */
	HKPP_BMCS_RED,		/* 16 =  RED_PG_RT_A */
	HKPP_BMCS_RED, 		/* 17 == RED_PG_RT_B */
	HKPP_BMCS_GREEN,	/* 18 == GREEN_PG_RT_A */
	HKPP_BMCS_GREEN, 	/* 19 == GREEN_PG_RT_B */
	HKPP_BMCS_BLUE,		/* 20 == BLUE_PG_RT_A	*/
	HKPP_BMCS_BLUE,		/* 21 == BLUE_PG_RT_B	*/
	0, 			/* 22 == IMAGE_PG_RT_A */ 
	0,			/* 23 == IMAGE_PG_RT_B */
	0, 			/* 24 == SOFT_WID_PG */
	0,			/* 25 == CURS_E_PG */
	HKPP_BMCS_ALPHA_OV, 	/* 26 == OVER_PG_A, OVER_PG_LF_A */
	HKPP_BMCS_ALPHA_OV, 	/* 27 == OVER_PG_B, OVER_PG_LF_B */
	HKPP_BMCS_ALPHA_OV,	/* 28 == OVER_PG_RT_A */
	HKPP_BMCS_ALPHA_OV, 	/* 29 == OVER_PG_RT_B */
	0,			/* 30 == IMAGE_OVER_PG_A */
	0, 			/* 31 == IMAGE_OVER_PG_B */
	0,			/* 32 == FCS_PG_A_MONO */
	0,			/* 33 == FCS_PG_B_MONO */
	HKPP_BMCS_RED,		/* 34 =  RED_PG_A_MONO */
	HKPP_BMCS_RED,		/* 35 =  RED_PG_B_MONO */
	HKPP_BMCS_GREEN,	/* 36 =  GREEN_PG_B_MONO */
	HKPP_BMCS_GREEN,	/* 37 =  GREEN_PG_B_MONO */
	HKPP_BMCS_BLUE,		/* 38 =  BLUE_PG_B_MONO */
	HKPP_BMCS_BLUE,		/* 39 =  BLUE_PG_B_MONO */
	0, 			/* 40 == IMAGE_PG_A_MONO */
	0,			/* 41 == IMAGE_PG_B_MONO */
	HKPP_BMCS_ALPHA_OV, 	/* 42 == OVER_PG_A_MONO */
	HKPP_BMCS_ALPHA_OV, 	/* 43 == OVER_PG_B_MONO */
	0			/* 44 == ZBUF_PG_MONO */
};

/* WID info */ 

#define	GT_NBITS_WID		10
#define GT_NBITS_HARD_WID	 6

#define GT_NUM_SOFT_WID	16
#define GT_NUM_HARD_WID	64


/*
 * Define 8-bit and 24-bit default plane groups for software or 
 * hardware clipping. 
 */ 

#define GT_SOFT_8_PG		OVER_PG_B
#define GT_HARD_8_PG		RED_PG_A

#define GT_SOFT_8_PG_MONO	OVER_PG_B_MONO
#define GT_HARD_8_PG_MONO	RED_PG_A_MONO

#define GT_SOFT_24_PG		IMAGE_PG_B
#define GT_HARD_24_PG		IMAGE_PG_A

#define GT_SOFT_24_PG_MONO	IMAGE_PG_B_MONO
#define GT_HARD_24_PG_MONO	IMAGE_PG_A_MONO


/* visual info indexes */
#define NUM_VISUALS	4

#define VIS_8_BIT 	0   /* default */
#define VIS_24_BIT 	1	
#define VIS_32_BIT_A 	2	
#define VIS_32_BIT_B 	3	

#define NO_VISUAL_INFO	-1

#define VIS_SOFT	0
#define VIS_HARD	1


/* 
 * Default depth and plane group at startup time is 
 * 8-bit visual with software clip 
 */

#define DEFAULT_PG 	GT_SOFT_8_PG
#define DEFAULT_PG_MONO GT_SOFT_8_PG_MONO
#define DEFAULT_VIS	VIS_8_BIT 
#define DEFAULT_DEPTH	8 


#define roundup(val, gran)      ((val) + (gran) - 1 & ~((gran) - 1))

#define GT_WX_INFO(RAS) (WXINFO *) ( wg_check_grab(RAS) ? wg_winfop(RAS) : 0 )



#define GT_MPG_BUF_TO_CHAN(MPG, MBUF)  			\
	(						\
	    !MBUF ?					\
		gt_pg_to_chan[MPG->plane_group] :	\
							\
	    MPG->flavor == VIS_SOFT ?			\
		MBUF/2 :				\
							\
	    3 - MBUF/2					\
	)



#define GT_WBUF_TO_CHAN(MPG, INFOP) 			\
	(						\
	    INFOP ? 					\
		3 - INFOP->wx_dbuf.write_buffer/2 :	\
							\
	    !MPG->write_buffer ?			\
		gt_pg_to_chan[MPG->plane_group] :	\
							\
	    MPG->flavor == VIS_SOFT ?			\
		MPG->write_buffer/2 :			\
							\
	    3 - MPG->write_buffer/2			\
	)



#define GT_RBUF_TO_CHAN(MPG, INFOP) 			\
	(						\
	    INFOP ?					\
		3 - INFOP->wx_dbuf.read_buffer/2 :	\
							\
	    !MPG->read_buffer ?				\
		gt_pg_to_chan[MPG->plane_group] :	\
							\
	    MPG->flavor == VIS_SOFT ?			\
		MPG->read_buffer/2 :			\
							\
	    3 - MPG->read_buffer/2			\
	)


/* Buffer Id from plane group depends on the fact that
 * even "Image" plane groups are in buffer A and odd plane groups
 * are in buffer B
 */
#define GT_PG_TO_DBUF(pg) (pg&1)

#define GT_MPG_BUF_TO_DBUF(MPG, MBUF) ((MPG->plane_group + MBUF) & 1)

#define GT_WBUF_TO_DBUF(MPG, INFOP) ((MPG->plane_group + \
	(INFOP ? INFOP->wx_dbuf.write_buffer : MPG->write_buffer)) & 1)

#define GT_RBUF_TO_DBUF(MPG, INFOP) ((MPG->plane_group + \
	(INFOP ? INFOP->wx_dbuf.read_buffer : MPG->read_buffer)) & 1)

#define GT_NUM_SCREENS	(FCS_SCR+1)

/* gt private data within mpg_info */

struct gt_mpg_info {
	unsigned int	hw_clip : 1;		/* hardware clip flag */
	unsigned int	z_buf : 1;		/* using z-buffer */
	unsigned int	unique_mpg_info : 1;	/* =1 for unique mpg_info */
	unsigned int	number_fcs : 3;		/* number fast clear sets */
	unsigned int	stereo : 1;		/* stereo raster */
	char 		fcs[4];			/* fast clear set values */
};


/* gt private screen data */

struct gt_scr_private {

	short 	monitor;	/* monitor type */

	/* mpg_info tables for this framebuffer-monitor combination */

	struct mpg_info gt_8_soft_info[8];
	struct mpg_info gt_8_hard_info[8];

	struct mpg_info gt_24_soft_info[2];
	struct mpg_info gt_24_hard_info[2];

	struct mpg_info gt_32_A_info[1];
	struct mpg_info gt_32_B_info[1];

	WID	wid_8_soft;  /* shared Wid's for above mpg_info tables */ 
	WID	wid_8_hard;
	WID	wid_24_soft;
	WID	wid_24_hard; 

	short   gt_nbits_hard_wid;  /* Wid plane configuration */
	short   gt_num_hard_wid;
	short   gt_num_soft_wid;

	short	server_only;	/* if 0,  mpg frame buffer is sharable */ 
				/* if >0 (nestable count),  server use only */
	Unsgn32	mb_ras_count;	/* number of multibuffered RASTERS */

	short	gt_hw_timeout;	/* GT hardware timeout in seconds */ 
	short	gt_fe_froozen;  /* true if GT front end times out */  

	/* Cached FB state values */

	Unsgn32 gt_address_space;
	Unsgn32 gt_buffer_select;
	Unsgn32 gt_stereo_control;
	Unsgn32 gt_fast_clear_set;
	Unsgn32 gt_byte_mode_chan_select;
	Unsgn32 gt_byte_mode_write_mask;
	Unsgn32 gt_image_write_mask;
	Unsgn32 gt_foreground_color;
	Unsgn32 gt_background_color;
	Unsgn32 gt_rop;
	Unsgn32 gt_window_write_mask;
	Unsgn32 gt_view_clip_bounds_x;
	Unsgn32 gt_view_clip_bounds_y;
	Unsgn32 gt_stencil_write_mask;
	Unsgn32 gt_stencil_transparancy_flag;
};

#define GT_MB_RAS_COUNT(RAS) \
	((struct gt_scr_private*) (RAS)->ras_screen->SCR_PRIVATE)->mb_ras_count

#endif	/* _LIBSHAPES_DD_GT_GTRAS_H */
