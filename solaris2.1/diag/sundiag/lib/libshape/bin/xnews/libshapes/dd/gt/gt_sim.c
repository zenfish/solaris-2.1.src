#ifndef SH_NO_GT
#ifdef GT_SIM

#ident "@(#)gt_sim.c	1.6 91/01/08 LIBSHAPES_DD_GT SMI"

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */


/* Functions to support Shapes running on the Hawk simulator */

 
#include "di/shapes.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/mpg.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "gt.h"
#include "gtRas.h"
#include "sim/src/hk_fb_defs.h"
#include "sim/src/fb_globals.h"

#define GT_NO_CHANNEL (-1)

#ifndef	ADD_OOM_CHECKS
static void copy_simulator_fb();
#else
static int copy_simulator_fb();
#endif	ADD_OOM_CHECKS

static void chancpy();
 
/*
 * gt_simulator_init(width,height)
 *
 */
void
gt_simulator_init(width, height)
	int	width,height;	/* of simulated frame buffer */
{
	extern	float clut_gamma;

	clut_gamma = 1.0;
	display_opt = O_PIXRECT;

	fbsim_init(width, height);
	return;
}

/*
 * prepare_raster_data(ras)
 *
 * Examines the attributes of a raster and determines what part of the simulator
 * frame buffer memory to prepare for raster copy operations.
 * Calls the copy function.
 * This function prepares a copy of the data in the plane group in
 * a format suitable for access by the Shapes generic COPY_SHAPE code.
 * associated with a given raster in the simulated gt frame buffer.
 * This function is required because the simulator stores the data in a
 * format that is incompatible with Shapes: see copy_simulator_fb
 */

void
prepare_raster_data(ras)
	RASTER		ras;
{
	int		plane_group = Get_Raster(ras, RAS_PLNGRP);
	int		channel = GT_NO_CHANNEL;
	int		*source_data;
	MPG	mpg;

	switch (plane_group) {
	case IMAGE_PG_A:
	    source_data = (int *)image_a;
	    break;

	case IMAGE_PG_B:
	    source_data = (int *)image_b;
	    break;

	case RED_PG_A:
	case GREEN_PG_A:
	case BLUE_PG_A:
	case OVER_PG_A:
	    source_data = (int *)image_a;
	    mpg = Get_Raster(ras, RAS_MPG);
	    channel = GT_MPG_BUF_TO_CHAN(mpg, mpg->read_buffer);
	    break;

	case RED_PG_B:
	case GREEN_PG_B:
	case BLUE_PG_B:
	case OVER_PG_B:
	    source_data = (int *)image_b;
	    mpg = Get_Raster(ras, RAS_MPG);
	    channel = GT_MPG_BUF_TO_CHAN(mpg, mpg->read_buffer);
	    break;

	case ZBUF_PG:
	    source_data = (int *)depth;
	    break;
	case SOFT_WID_PG:
	case HARD_WID_PG:
	    source_data = (int *)window;
	    break;
	
	case CURS_PG:
	case CURS_E_PG:
	    return;	/* nothing to do */
	
	default:
	    /* an illegal value. WHAT should we really do if this happens? */
	    fprintf(stderr, "\nprepare_raster_data() finds ");
	    fprintf(stderr, "illegal plane group %d\n", ras-RAS_PLNGRP);
	    exit(1);

	}

	copy_simulator_fb(ras, source_data, channel);

	return;
}

/*
 * allocate copy_buffer()
 * 	Allocates memory for a frame buffer of given dimensions
 *	exiting on failure
 */
static Unsgn8 *
allocate_copy_buffer(linebytes, lines)
	int	linebytes, lines;
{
	int	bytes = linebytes * lines;
	Unsgn8  *buffer = (Unsgn8 *) malloc(bytes);

	if (buffer == NULL) {
	    fprintf(stderr,"allocate_copy buffer unable to allocate \n");
	    fprintf(stderr, "%d bytes for a copy of the frame buffer\n", bytes);
#ifndef	ADD_OOM_CHECKS
	    exit(1);
#else
	    return(NULL);
#endif	ADD_OOM_CHECKS
	}
	return buffer;
}

/*
 * copy_simulator_fb(ras,source,channel)
 *
 * Makes a copy of the data in the simulator frame buffer and stores a
 * pointer to the buffer in ras->RAS_DATA and ras->ras_screen->SCR_RAS_START
 * Buffers to pixel mode and byte mode frame buffers are allocated 
 * by this function the first time they are required
 *
 * This function is required for two reasons:
 *	1. The image planes of the simulator buffer are 32 bits so Byte mode
 *	   access can only be made through the standard interface read_pbm()
 *	2. The simulator buffer is arranged differently than Shapes requires
 *	   The dimensiions of the simulator buffer are width by height x 4 bytes
 * 	   Shapes expects the frame buffer to be ras->RAS_LINEBYTES by height 
 *	   bytes.  Linebytes for the GT frame buffer is not dependent on the
 *	   width but rather on the number of bits used for the Y field of 
 *	   a pixel address
 */
#ifndef	ADD_OOM_CHECKS
static void
#else
static int
#endif	ADD_OOM_CHECKS
copy_simulator_fb(ras, source, channel)
	RASTER	ras;
	int	*source;
	int	channel;
{
	SCREEN	screen = ras->ras_screen;
	int	dst_linebytes = ras->RAS_LINEBYTES;
	Unsgn8	*src = (Unsgn8 *)source;
	Unsgn8	*dst;
	int	y;
	static	Unsgn8 *byte_mode_buf  = NULL;
	static  Unsgn8 *pixel_mode_buf = NULL;

	if (screen->SCR_RAS_START == GT_SIM_FB_BACCESS_RAS_START) {
	    if (byte_mode_buf == NULL)
#ifndef	ADD_OOM_CHECKS
		byte_mode_buf = allocate_copy_buffer(screen->SCR_LINEBYTES,
			screen->SCR_HEIGHT);
#else
		if (!(byte_mode_buf = allocate_copy_buffer(screen->SCR_LINEBYTES,
			screen->SCR_HEIGHT))) return(NULL);
#endif	ADD_OOM_CHECKS
	    screen->SCR_RAS_START = byte_mode_buf;
	} else if (screen->SCR_RAS_START == GT_SIM_FB_RAS_START) {
	    if (pixel_mode_buf == NULL)
#ifndef	ADD_OOM_CHECKS
		pixel_mode_buf = allocate_copy_buffer(screen->SCR_LINEBYTES,
			screen->SCR_HEIGHT);
#else
		if (!(pixel_mode_buf = allocate_copy_buffer(screen->SCR_LINEBYTES,
			screen->SCR_HEIGHT))) return(NULL);
#endif	ADD_OOM_CHECKS
	    screen->SCR_RAS_START = pixel_mode_buf;
	}

	ras->RAS_DATA = screen->SCR_RAS_START;

	dst = ras->RAS_DATA;

	if (channel== GT_NO_CHANNEL) {  /* copy 32 bit pixels */
	    int src_linebytes = screen->SCR_WIDTH*4; /* 4 bytes per pixel */

	    for(y=0; y < (int)screen->SCR_HEIGHT; y++)
		memcpy(dst + (y * dst_linebytes), src + (y * src_linebytes),
			src_linebytes);
	    
	} else { 		/* just copy one channel of the image */
	    int src_linebytes = screen->SCR_WIDTH*4;

	    for(y=0; y < (int)screen->SCR_HEIGHT; y++)
		chancpy(dst + (y * dst_linebytes), 
			(int *)(src + (y * src_linebytes)), screen->SCR_WIDTH,
			channel);
	}

#ifndef	ADD_OOM_CHECKS
    return;
#else
    return(1);
#endif	ADD_OOM_CHECKS
}


/*
 * chancpy(dest,src,num,channel)
 *
 * given an src array of num ints, copies one byte from each int to
 * the given dest array. The particular byte is indicated by channel [0..3]
 */
static void
chancpy(dest, src, num, channel)
        char   *dest;
        int    *src;
        int	num;
        int	channel;	/* only 2 lsbs are used [0..3] */
{
        char    *pD; /* working desination pointer */
        char    *pS; /* working source pointer, offset to desired channel */
        int     i;
	
	pD = dest;
        pS = (char *)src + (channel & 3);

	for (i=0; i < num; i++) {
	    *pD++ = *pS;
	    pS += sizeof(int);
	}

        return;
}

#ifdef GT_DEBUG_SIM
int gt_flush = 0;	/* if true flush simulator buffers after every write */

void
gt_store_32(address, data)
	Unsgn32	address;
	Unsgn32 data;
{

	write_pbm(address, data);
	if (gt_flush)
	    HKIO_flush(0);
	return;
}
void
gt_store_16(address, data)
	Unsgn32	address;
	Unsgn16 data;
{

	write_pbm_16(address, data);
	if (gt_flush)
	    HKIO_flush(0);
	return;
}
void
gt_store_8(address, data)
	Unsgn32	address;
	Unsgn8 data;
{

	write_pbm_8(address, data);
	if (gt_flush)
	    HKIO_flush(0);
	return;
}
#endif /* GT_DEBUG_SIM */

#endif /* GT_SIM */
#endif /* ~SH_NO_GT */
