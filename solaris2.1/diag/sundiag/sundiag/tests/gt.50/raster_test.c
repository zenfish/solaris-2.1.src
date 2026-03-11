#ifndef lint
static  char sccsid[] = "@(#)raster_test.c 1.27 92/09/15 Copyr 1992 Sun Micro";
#endif

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>

#ifdef SVR4
#define _NO_LONGLONG
#include <sys/fbio.h>
#include <sys/fcntl.h>
#include <sys/filio.h>
#include "/usr/ucbinclude/sys/ioctl.h"
#else
#include <sun/fbio.h>
#include <sys/ioctl.h>
#endif

#include <string.h>
#include <sys/types.h>

	/* Shapes stuff */
#include <di/shapes.h>
#include <sh_scr_dev.h>
#include <di/sh_SCR.h>
#include <di/fb_ctx.h>
#include <di/cmap.h>
#include <di/fb_render.h>
#include <di/mpg.h>
#include <sh_CURSOR.h>
#include <sh_RAS.h>
#include <sh_draw.h>
#include <sh_PATH.h>
#include <sh_CT.h>
#include <sh_WID.h>
#include <gt.h>	/* includes c_varieties.h, server/osi.h, gtreg.h, gt planes */
#include <gtRas.h>
#include <gt_lut.h>


	/* Sundiag stuff */
#include <sdrtns.h>  
#include <libonline.h>

	/* GT Sundiag */
#include "gttest.h"
#include "errmsg.h"

#define NUM_CLUTS			GT_NUM_INDEXED_CLUTS
#define NGROUPS				10
#define NBANK				5
#define CHUNK_WIDTH			64
#define CHUNK_HEIGHT			64
#define FOUR_BYTE_ACCESS		0xffffffff
#define TWO_BYTE_ACCESS			0xffff0000
#define ONE_BYTE_ACCESS			0xff000000
#define MAX_REGIONS			8
#define MIDDLE                          4        /* MAX_REGIONS/2 */
#define FRAME_BUFF_WIDTH                1280
#define FRAME_BUFF_HEIGHT               1024
#define R_WIDTH				(int)(FRAME_BUFF_WIDTH/MAX_REGIONS)
#define R_HEIGHT			128
#define NUMCOLS                         20   /* FRAME_BUFF_WIDTH/CHUNK_WIDTH */
#define NUMROWS                         16   /* FRAME_BUFF_HEIGHT/CHUNK_HEIGHT */
#define CLUT_SIZE                       256
#define XBGR(r,g,b)                     (((b)<<16) + ((g)<<8) + (r))
#define INHERIT(p)                      Set_Raster(child_raster, p, Get_Raster(device_raster, p))
#define RANDOM()                        (((rand() << 16) & 0xFFFF0000) + (rand() & 0xFFFF))

static gt_planegp[NGROUPS] = {
			             RED_PG_A,     /* 8 bit planes */
				     OVER_PG_A,
				     OVER_PG_B,
				     IMAGE_PG_A,   /* 24 bit planes */
				     IMAGE_PG_B,
				     CURS_PG,      /* 1 bit planes */
				     CURS_E_PG,
 				     ZBUF_PG,      /* 24 bit */
                                     HARD_WID_PG,  /* 8 bits */
                                     SOFT_WID_PG   /* 2 bits */
			     };

static char *groupnames[] = { 
                             "Red Plane Group A",
                             "Overlay Plane Group A",
                             "Overlay Plane Group B",
                             "Image Plane Group A",
                             "Image Plane Group B",
                             "Cursor Plane Group",
                             "Cursor Enable Plane group",
                             "Z Buffer Plane Group",
                             "Hardware Window ID Plane Group",
                             "Software Window ID Plane Group"
			    };

static int wids[NUM_CLUTS];

/* specify which plane groups should be exclude from memory test */
int exclude_pg[NGROUPS] = {FALSE, FALSE, FALSE, FALSE, FALSE, 
                                  FALSE, FALSE, FALSE, FALSE, FALSE};

extern int exclude_pg[];
extern WORD pattern;
extern Unsgn8 sh_is_initialized;
extern RASTER device_raster;
extern void get_clut();
extern void put_clut();
extern int use_random;

/**********************************************************************/
void raster_clear()
/**********************************************************************/
/* Clear current plane group */
{
    CONTEXT ctx = Create_Context(CTX_GENERIC, device_raster);

    if (ctx == NULL)
        send_message(HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CONTEXT);
    Clear_Raster(device_raster, ctx);
    Destroy_Context(ctx);
}

/**********************************************************************/
void raster_clear_all()
/**********************************************************************/
{
    CONTEXT ctx;
    int i;
    int current_plane = Get_Raster(device_raster, RAS_PLNGRP);

    for (i=0;i<NGROUPS;i++)
    {
        if (gt_planegp[i] != SOFT_WID_PG)
        {
            Set_Raster(device_raster, RAS_PLNGRP, gt_planegp[i]);
            ctx = Create_Context(CTX_GENERIC, device_raster);
            if (ctx == NULL)
                send_message(HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CONTEXT);
            Clear_Context(ctx);
            Destroy_Context(ctx);
        }
    }
    Set_Raster(device_raster, RAS_PLNGRP, current_plane);
}

/**********************************************************************/
WORD format(plane_group)
/**********************************************************************/
int plane_group;
/* This function takes a plane group and returns the format
   of the data stored by a raster of that plane group.  This value is
   used as a parameter to the Shapes Write_Raster function. */
{
    switch (plane_group)
    {
	case RED_PG_A:
        case RED_PG_B:
        case BLUE_PG_A:
        case BLUE_PG_B:
        case GREEN_PG_A:
        case GREEN_PG_B:
        case OVER_PG_A:
        case OVER_PG_B:
		return RAS_ALIGN_32 | RAS_DEPTH_8;
        default:
		return RAS_ALIGN_32 | RAS_DEPTH_32;
    }
}

/**********************************************************************/
void set_wid_plane(widno, org, dim)
/**********************************************************************/
int widno;
COORD_2D org;
COORD_2D dim;
/* This function fills
   the hardware wid plane with a number, therefore activating the
   raster */
{
    CONTEXT ctx;
    int current_plane;
    COLOR color;
    RASTER widras;
    CT ct;
    PATH path;

    func_name = "set_wid_plane";
    TRACE_IN

    widras = Create_Raster(RAS_CHILD, device_raster);
    if (widras == NULL)
        send_message (HAWK_FATAL_ERROR, ERROR, ERROR_CREATE_CHILD_RASTER);
    Set_Raster(widras, RAS_VISUAL_INDEX, VIS_24_BIT);
    ct = Create_Ct(widras, VIS_24_BIT);
    if (ct == NULL)
    {
        Destroy_Raster(widras);
        send_message (HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CT);
    }
    Bind_Raster_Ct(ct, widras, NULL);
    Set_Raster(widras, RAS_HARDWARE_CLIP, TRUE);
    Set_Raster(widras, RAS_ALLOC_WIDS, 1);
    Set_Raster(widras, RAS_BUFFER_DISPLAY, 0);
    Set_Raster(widras, RAS_BUFFER_WRITE, 0);
    Set_Raster(widras, RAS_BUFFER_READ, 0);
    Set_Raster(widras, RAS_PLNGRP, HARD_WID_PG);
    ctx = Create_Context(CTX_GENERIC, widras);
    if (ctx == NULL)
    {
        Destroy_Ct(ct);
        Destroy_Raster(widras);
        send_message (HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CONTEXT);
    }
    Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
 
    /* Turn the number into a color */
    Color_Index(&color, widno);
 
    /* Set the color of this context to the wid entry number */
    Set_Context(ctx, CTX_COLOR, &color);
     
    path = Create_Path(PATH_GENERIC, NULL);
    if (path == NULL)
    {
        Unbind_Raster_Ct(ct, widras);
        Destroy_Ct(ct);
        Destroy_Raster(widras);
        Destroy_Context(ctx);
        send_message (HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_PATH);
    }
    Set_Context(ctx, CTX_PATH, path);
    Draw_I2D(ctx, PT_MOVE, org.x, org.y);
    Draw_I2D(ctx, PT_LINE, org.x+dim.x, org.y);
    Draw_I2D(ctx, PT_LINE, org.x+dim.x, org.y+dim.y);
    Draw_I2D(ctx, PT_LINE, org.x, org.y+dim.y);
    Close(ctx);
    Display_Context(ctx, CTX_RENDER_FLUSH);
    Destroy_Path(path);
    Destroy_Context(ctx);
    Unbind_Raster_Ct(ct, widras);
    Destroy_Ct(ct);
    Destroy_Raster(widras);

    TRACE_OUT
}    

/**********************************************************************/
void setup_wid_plane(ras, org, dim)
/**********************************************************************/
RASTER ras;
COORD_2D org;
COORD_2D dim;
/* This function finds the WID entry number used by the raster, and fills
   the hardware wid plane with that number, therefore activating the
   raster */
{
    int widno;
    MPG mpg;

    func_name = "setup_wid_plane";
    TRACE_IN

    /* Get Multiple Plane group info for the raster */
    mpg = Get_Raster(ras, RAS_MPG);
 
    /* Get the WID table entry number of the raster */
    widno = mpg -> wid -> WID_VALUE;

    set_wid_plane(widno, org, dim); 
}    

/**********************************************************************/
WORD *empty_chunk(width, height, depth)
/**********************************************************************/
WORD width;
WORD height;
BYTE depth;
/* This function allocates enough memory for a width x height
   bitmap with depth bits allocated for each pixel.  A pointer to the
   block of data is returned.  No error message need be returned because
   the program will terminate in case of error.  width x height x depth
   must be divisible by 32.  */
{
    extern char *malloc();
    BYTE *chunk;
    size_t num_bytes = ((width * height * depth - 1) >> 3) + 1;

    func_name = "empty_chunk";
    TRACE_IN

    chunk = (BYTE *)malloc(num_bytes);
    if (chunk == NULL) send_message(HAWK_FATAL_ERROR, FATAL, ERROR_MALLOC_FAILED);

    TRACE_OUT
    return (WORD *)chunk;
}

/**********************************************************************/
WORD *filled_chunk(width, height, depth, complement)
/**********************************************************************/
WORD width;
WORD height;
BYTE depth;
BYTE complement;
/* This function allocates and fills enough memory for a width x 
   height bitmap with depth bits allocated for each pixel.
   It fills the memory with either random data or a pattern, depending on 
   the value of the
   global variable use_random.  A pointer to the block of data is
   returned.  No error message needs to be returned because
   the program will terminate in case of error.  width x height x depth 
   must be divisible by 32.  */
{
    WORD *wordptr,i,*chunk;
    size_t num_bytes = ((width * height * depth - 1) >> 3) + 1;
    WORD num_words = num_bytes / sizeof(WORD);

    func_name = "filled_chunk";
    TRACE_IN

    chunk = wordptr = empty_chunk(width, height, depth);

    for (i=0 ; i < num_words ; i++)
    {
        if (complement) *wordptr++ = ~((use_random ? RANDOM() : pattern));
        else *wordptr++ = (use_random ? RANDOM() : pattern) ;
    }

    TRACE_OUT
    return chunk;
}

/**********************************************************************/
WORD *save_wid_plane(Y)
/**********************************************************************/
int Y;
/* This function returns a pointer to memory where the first Y
   rows of the WID plane are stored.*/
{
    CONTEXT ctx;
    COLOR color;
    RASTER widras;
    CT ct;
    PATH path;
    WORD *data;
    COORD_2D org, dim;
 
    func_name = "save_wid_plane";
    TRACE_IN
 
    widras = Create_Raster(RAS_CHILD, device_raster);
    if (widras == NULL)
        send_message (HAWK_FATAL_ERROR, ERROR, ERROR_CREATE_CHILD_RASTER);
    Set_Raster(widras, RAS_VISUAL_INDEX, VIS_24_BIT);
    ct = Create_Ct(widras, VIS_24_BIT);
    if (ct == NULL)
    {
        Destroy_Raster(widras);
        send_message (HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CT);
    }
    Bind_Raster_Ct(ct, widras, NULL);
    Set_Raster(widras, RAS_HARDWARE_CLIP, TRUE);
    Set_Raster(widras, RAS_ALLOC_WIDS, 1);
    Set_Raster(widras, RAS_BUFFER_DISPLAY, 0);
    Set_Raster(widras, RAS_BUFFER_WRITE, 0);
    Set_Raster(widras, RAS_BUFFER_READ, 0);
    Set_Raster(widras, RAS_PLNGRP, HARD_WID_PG);
    org.x = 0; org.y = 0;
    Set_Raster(widras, RAS_ORG, &org);
    dim.x = FRAME_BUFF_WIDTH; dim.y = Y;
    Set_Raster(widras, RAS_DIM, &dim);
 
    data = empty_chunk(FRAME_BUFF_WIDTH, Y, 32);
    Read_Raster(widras, data, RAS_ALIGN_32 | RAS_DEPTH_32);
 
    Unbind_Raster_Ct(ct, widras);
    Destroy_Ct(ct);
    Destroy_Raster(widras);
 
    TRACE_OUT
    return data;
}

/**********************************************************************/
void restore_wid_plane(data, Y)
/**********************************************************************/
WORD *data;
int Y;
/* This function takes the pointer returned from save_wid_plane and
   restores the WID plane with the data that it points to. */
{
    CONTEXT ctx;
    COLOR color;
    RASTER widras;
    CT ct;
    PATH path;
    COORD_2D org, dim;
 
    func_name = "restore_wid_plane";
    TRACE_IN
 
    widras = Create_Raster(RAS_CHILD, device_raster);
    if (widras == NULL)
        send_message (HAWK_FATAL_ERROR, ERROR, ERROR_CREATE_CHILD_RASTER);
    Set_Raster(widras, RAS_VISUAL_INDEX, VIS_24_BIT);
    ct = Create_Ct(widras, VIS_24_BIT);
    if (ct == NULL)
    {
        Destroy_Raster(widras);
        send_message (HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CT);
    }
    Bind_Raster_Ct(ct, widras, NULL);
    Set_Raster(widras, RAS_HARDWARE_CLIP, TRUE);
    Set_Raster(widras, RAS_ALLOC_WIDS, 1);
    Set_Raster(widras, RAS_BUFFER_DISPLAY, 0);
    Set_Raster(widras, RAS_BUFFER_WRITE, 0);
    Set_Raster(widras, RAS_BUFFER_READ, 0);
    Set_Raster(widras, RAS_PLNGRP, HARD_WID_PG);
    org.x = 0; org.y = 0;
    Set_Raster(widras, RAS_ORG, &org);
    dim.x = FRAME_BUFF_WIDTH; dim.y = Y;
    Set_Raster(widras, RAS_DIM, &dim);

    Write_Raster(widras, data, RAS_ALIGN_32 | RAS_DEPTH_32);

    free(data);
    Unbind_Raster_Ct(ct, widras);
    Destroy_Ct(ct);
    Destroy_Raster(widras);

    TRACE_OUT
}

/**********************************************************************/
int compare_chunks(before,after,mask,errtxt,depth,row,column)
/**********************************************************************/
WORD *before;  /* Pointer to original block of memory */
WORD *after;   /* Pointer to block of memory read from screen */
WORD mask;     /* To mask off bits not needed bacause of alignment */
char *errtxt;  /* Location to write string in case of error */
BYTE depth;    /* Number of bits needed per pixel */
int row;       /* row of chunk (in chunks) (should be 0-19) */
int column;    /* column of chunk (in chunks) (should be 0-15) */
/* Compare what was written to what was read */
{
    size_t num_bytes;
    WORD num_words;
    WORD offset, screen_x, screen_y, xorigin, yorigin;

    func_name = "compare_chunks";
    TRACE_IN

    num_bytes = CHUNK_WIDTH * CHUNK_HEIGHT * depth - 1;
    num_bytes = (size_t)(num_bytes >> 3);
    num_bytes++;
    num_words = num_bytes / sizeof(WORD);
    for (offset = 0 ; offset < num_words ; offset++)
    {
#ifdef notdef
        screen_x = (column * CHUNK_WIDTH) + ((offset * (32 / depth)) % CHUNK_WIDTH);
        screen_y = (row* CHUNK_HEIGHT) + ((offset * (32 / depth)) / CHUNK_WIDTH);
        printf("(%d,%d) expected[0x%x]=0x%x observed[0x%x]=0x%x\n",
           screen_x, screen_y, before, *before & mask, after, *after & mask);
#endif

        if ((*before & mask) ^ (*after & mask))
        {
            screen_x = (column * CHUNK_WIDTH) + ((offset * (32 / depth)) % CHUNK_WIDTH);
            screen_y = (row * CHUNK_HEIGHT) + ((offset * (32 / depth)) / CHUNK_WIDTH);
            /* don't print bank number if in byte or stencil mode
               since the writes are packed into 4 bytes */
            if (mask != FOUR_BYTE_ACCESS)
                (void)sprintf(errtxt, DLXERR_PIXEL_MODE_AT, screen_x, screen_y,
                              (screen_x % NBANK),(*before & mask),
                              (*after & mask), ((*before ^ *after) & mask));
            else
                (void)sprintf(errtxt, DLXERR_BYTE_MODE_AT, screen_x, screen_y,
                              *before, *after, (*before ^ *after));
            return 1;
        }
        before++;
        after++;
    }

    TRACE_OUT
    return 0;
}

/**********************************************************************/
char *raster_test(mask)
/**********************************************************************/
register unsigned int mask;
/* This function tests the frame buffer memory.  It does this by
   individually testing 64x64 pixel blocks of the screen.  A random
   or supplied pattern is written to memory.  This memory is written
   to the screen and then read back into a different place in memory.
   Then the versions in memory are compared - they should be exactly the
   same.  Then the same test is performed using the one's complement
   of the patterns used originally.  This tests every bit that wasn't
   tested the first time. Different blocks of memory (different from the
   blocks used for the first test) are used for the complement pattern
   test.  A pointer to zero is returned on success (or user break) and a
   pointer to the error message text is returned on failure.  */
{
    static char errtxt1[256], errtxt2[128];
    WORD *normal_before = NULL, *normal_after = NULL;
    WORD *complement_before = NULL, *complement_after = NULL;
    WORD *save_data;
    COORD_2D dim, org;
    int ras_depth = Get_Raster(device_raster, RAS_DEPTH);
    WORD ras_data_format;
    BYTE row, column;
    RASTER child_raster;
    CT ct;
    int widno;
    MPG mpg;

    func_name = "raster_test";
    TRACE_IN

    /* create a child raster to move around on the screen */
    child_raster = Create_Raster(RAS_CHILD, device_raster);
    if (child_raster == NULL)
    { 
        sprintf(errtxt1, ERROR_CREATE_CHILD_RASTER);
        goto error_return;
    }
      
    /* A Child does not inherit his parent's multiple plane group stuff*/
    /* For a better description, see raster_all_test, below */
    INHERIT(RAS_VISUAL_INDEX);
    ct = Create_Ct(child_raster, Get_Raster(device_raster, RAS_VISUAL_INDEX));
    if (ct == NULL)
    {
        sprintf(errtxt1, DLXERR_CREATE_CT);
        goto error_return;
    }
    Bind_Raster_Ct(ct, child_raster, NULL);
    Set_Raster(child_raster, RAS_HARDWARE_CLIP, TRUE);

    /* Set the child's wid table entry to that of the parents.  That way we
       don't have to repaint the wid plane group */
    mpg = Get_Raster(device_raster, RAS_MPG);
    widno = mpg -> wid -> WID_VALUE;
    mpg = Get_Raster(child_raster, RAS_MPG);
    mpg -> wid -> WID_VALUE = widno;
    Set_Raster(child_raster, RAS_MPG, mpg);

    INHERIT(RAS_BUFFER_COUNT);
    INHERIT(RAS_PLNGRP);
    INHERIT(RAS_BUFFER_DISPLAY);
    INHERIT(RAS_BUFFER_WRITE);
    INHERIT(RAS_BUFFER_READ);

    /* Get the format of the data of this raster */
    ras_data_format = format(Get_Raster(child_raster, RAS_PLNGRP));
 
    /* Set dimensions of raster */
    dim.x = CHUNK_WIDTH;
    dim.y = CHUNK_HEIGHT;
    Set_Raster(child_raster, RAS_DIM, &dim);
 
    /* create memory area to save what is currently in the memory to be tested */
    save_data = empty_chunk(CHUNK_WIDTH, CHUNK_HEIGHT, ras_depth);
 
    /* create memory to read from and write to for normal pattern test */
    normal_before = filled_chunk(CHUNK_WIDTH, CHUNK_HEIGHT, ras_depth,FALSE);
    normal_after = empty_chunk(CHUNK_WIDTH, CHUNK_HEIGHT, ras_depth);
 
    /* create memory to read from and write to complement pattern test */
    complement_before = filled_chunk(CHUNK_WIDTH, CHUNK_HEIGHT, ras_depth,TRUE);
    complement_after = empty_chunk(CHUNK_WIDTH, CHUNK_HEIGHT, ras_depth);
 
    org.y = 0;
    for (row = 0 ; row < NUMROWS ; row++)
    {
        org.x = 0;
        for (column = 0 ; column < NUMCOLS ; column++)
        {
            Set_Raster(child_raster, RAS_ORG, &org);
 
            /* Save what is currently in frame buffer memory */
            Read_Raster(child_raster, save_data, ras_data_format);
 
            /* Write pattern to raster */
            Write_Raster(child_raster, normal_before, ras_data_format);
            Read_Raster(child_raster, normal_after, ras_data_format);
 
            /* test chunk with complement pattern*/
            Write_Raster(child_raster, complement_before, ras_data_format);
            Read_Raster(child_raster, complement_after, ras_data_format);
 
            /* Restore memory to original state */
            Write_Raster(child_raster, save_data, ras_data_format);
 
            /* Compare what was written to what was read */
            if ((compare_chunks(normal_before, normal_after, mask, errtxt1,
                               ras_depth, row, column)) ||
                (compare_chunks(complement_before, complement_after, mask, errtxt2,
                               ras_depth, row, column)))
            {
                (void)strcat(errtxt1, errtxt2);
                goto error_return;
            }
            /*if (check_key()) goto break_return ;*/
            org.x += CHUNK_WIDTH;
        }
        org.y += CHUNK_HEIGHT;
    }
 
break_return:
    (void)free(save_data);
    (void)free(normal_before);
    (void)free(normal_after);
    (void)free(complement_before);
    (void)free(complement_after);
    (void)Destroy_Raster(child_raster);
    TRACE_OUT
    return (char *)0;
 
error_return:
    if (save_data) (void)free(save_data);
    if (normal_before) (void)free(normal_before);
    if (normal_after) (void)free(normal_after);
    if (complement_before) (void)free(complement_before);
    if (complement_after) (void)free(complement_after);
    (void)Destroy_Raster(child_raster);
    TRACE_OUT
    return errtxt1;
}

/**********************************************************************/
char * raster_all_test()
/**********************************************************************/
/* This function cycles through all plane groups, calling raster_test
   for each one. */
{
    static char errtxt[512];
 
    BYTE i;
    int mask;
    int current_plane;
    int current_attr, current_vi;
    char *errmsg = (char *) NULL;
    int err = 0;
    static CT ct;
    unsigned int temp, high = 0;
    BYTE r[256],g[256],b[256];
    CMAP cmap, current_cmap;
    CMAP_RGB_UNPACKED_DATA data;
    COORD_2D org, dim;
    WORD *saved_wid;

    func_name = "raster_all_test";
    TRACE_IN

    /* initialize state of the random generator */
    srand(4);

    /* save current settings */
    saved_wid = save_wid_plane(FRAME_BUFF_HEIGHT);
    current_plane = Get_Raster(device_raster, RAS_PLNGRP);
    current_vi = Get_Raster(device_raster, RAS_VISUAL_INDEX);
 
    for (i=0;i<255;i++) r[i]=g[i]=b[i]=i;
    data.red=r;data.green=g;data.blue=b;
    data.index=0;data.count=256;
    current_cmap = cmap =Get_Raster(device_raster, RAS_CMAP);
    Write_Cmap(cmap,&data,CMAP_UNPACKED_RGB);
    Install_Cmap(cmap);

    /* Cycle through each plane group */
    for (i = 0 ; i < NGROUPS ; i++)
    {
            /* These plane groups are listed in order */
            switch (gt_planegp[i])
            {
		case RED_PG_A:
                    mask = FOUR_BYTE_ACCESS;

                    /* Put device in 8-bit plane mode */
                    Set_Raster(device_raster, RAS_VISUAL_INDEX, VIS_8_BIT);

                    /* Set up correct color translation object */
                    ct = Create_Ct(device_raster, VIS_8_BIT);
                    if (ct == NULL)
                        send_message(HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CT);
                    Bind_Raster_Ct(ct, device_raster, NULL);

                    /* Hardware clipping makes gt use hard WID plane */
                    if (!exclude_pg[i])
                    {
                        Set_Raster(device_raster, RAS_HARDWARE_CLIP, TRUE);
                        /* This also sets the raster to the default plane
                           group, RED_PG_A */
                    }

                    /* Allocate one WID table entry for the raster */
                    Set_Raster(device_raster, RAS_ALLOC_WIDS, 1);
                    

                    /* Tell raster to use all 8 8-bit plane groups */
                    Set_Raster(device_raster, RAS_BUFFER_COUNT, 8);

                    /* Write wlut number to wid plane group */
                    org.x = org.y = 0;
                    dim.x = FRAME_BUFF_WIDTH;
                    dim.y = FRAME_BUFF_HEIGHT;
                    if (!exclude_pg[i]) setup_wid_plane(device_raster, org, dim);

                    /* Set current buffer to 0 (RED_PG_A) */
                    if (!exclude_pg[i]) Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 0);
                    Set_Raster(device_raster, RAS_BUFFER_WRITE, 0);
                    Set_Raster(device_raster, RAS_BUFFER_READ, 0);
                    break;
                case OVER_PG_A:
                    if (!exclude_pg[i]) Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 6);
                    Set_Raster(device_raster, RAS_BUFFER_WRITE, 6);
                    Set_Raster(device_raster, RAS_BUFFER_READ, 6);
                    break;
                case OVER_PG_B:
                    if (!exclude_pg[i]) Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 7);
                    Set_Raster(device_raster, RAS_BUFFER_WRITE, 7);
                    Set_Raster(device_raster, RAS_BUFFER_READ, 7);
                    break;
                case IMAGE_PG_A:
                    mask = 0xffffff; /* 24-bit color XRGB format */

                    /* Put device in 24 bit plane mode */
                    Set_Raster(device_raster, RAS_VISUAL_INDEX, VIS_24_BIT);

                    /* Set up the correct color translation object */
                    Set_Raster(device_raster, RAS_ALLOC_WIDS, 0);
                    Unbind_Raster_Ct(ct, device_raster);
                    Destroy_Ct(ct);
                    ct = Create_Ct(device_raster, VIS_24_BIT);
                    if (ct == NULL)
                        send_message(HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CT);
                    Bind_Raster_Ct(ct, device_raster, NULL);

                    Set_Raster(device_raster, RAS_ALLOC_WIDS, 1);
                    /* Defaults to 2 buffers, IMAGE_PG_A */

                    /* Set current buffer to 0 (IMAGE_PG_A) */
                    if (!exclude_pg[0]) Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 0);
                    Set_Raster(device_raster, RAS_BUFFER_WRITE, 0);
                    Set_Raster(device_raster, RAS_BUFFER_READ, 0);
                    if (!exclude_pg[i]) setup_wid_plane(device_raster, org, dim);

                    break;
                case IMAGE_PG_B:
                    if (!exclude_pg[0]) Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 1);
                    Set_Raster(device_raster, RAS_BUFFER_WRITE, 1);
                    Set_Raster(device_raster, RAS_BUFFER_READ, 1);
                    break;
                case CURS_PG:
                    Unbind_Raster_Ct(ct, device_raster);
                    Destroy_Ct(ct);
                    if (!exclude_pg[0]) Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 0);
                    Set_Raster(device_raster, RAS_BUFFER_WRITE, 0);
                    Set_Raster(device_raster, RAS_BUFFER_READ, 0);
                    Set_Raster(device_raster, RAS_PLNGRP, CURS_PG);
                    mask = 0x800;
                    break;
                case CURS_E_PG:
                    Set_Raster(device_raster, RAS_PLNGRP, CURS_E_PG);
		    mask = 0x400;
                    break;
                case ZBUF_PG:
                    Set_Raster(device_raster, RAS_PLNGRP, ZBUF_PG);
                    mask = 0xffffff; /* 24-bit color XRGB format */
                    break;
                case HARD_WID_PG:
                    Set_Raster(device_raster, RAS_PLNGRP, HARD_WID_PG);
                    mask = 0x1F;
                    break;
                case SOFT_WID_PG:
                    Set_Raster(device_raster, RAS_PLNGRP, SOFT_WID_PG);
                    mask = 0x3E0;
                    break;
            }
 
#ifdef notdef
	    send_message(SKIP_ERROR, VERBOSE, "Testing %s...  Mask is 0x%lx\n", groupnames[i], mask);
#endif

            if (!exclude_pg[i]) errmsg = raster_test(mask);
 
            if (errmsg) {
                /* restore original settings */
                Set_Raster(device_raster, RAS_ALLOC_WIDS, 0);
    		Install_Cmap(current_cmap);
    		Set_Raster(device_raster, RAS_VISUAL_INDEX, current_vi);
    		Set_Raster(device_raster, RAS_PLNGRP, current_plane);
                (void)strcpy(errtxt, groupnames[i]);
                (void)strcat(errtxt, ", ");
                (void)strcat(errtxt, errmsg);
                (void)strcat(errtxt, ".\n");
                TRACE_OUT
                return ((char *)errtxt);
            }
    }
      
    /* restore original settings */
    Install_Cmap(current_cmap);
    Set_Raster(device_raster, RAS_VISUAL_INDEX, current_vi);
    Set_Raster(device_raster, RAS_PLNGRP, current_plane);
    restore_wid_plane(saved_wid,FRAME_BUFF_HEIGHT);
 
    TRACE_OUT
    return (char *)0;
}

/**********************************************************************/
char *raster_complete_test()
/**********************************************************************/
{
    char *raster_all_test();
    static char errtxt[256];
    char *errmsg;
    int current_state;
    int err=0;
    RASTER ras;

    func_name = "raster_complete_test";
    TRACE_IN

    errmsg = (char *)raster_all_test();
    if (errmsg) {
        (void)strcpy(errtxt, DLXERR_DIRECT_PORT);
        (void)strcat(errtxt, errmsg);
        error_report(errtxt);
        err++;
    } 

    if (err)
    { 
        sprintf(errtxt, DLXERR_VIDEO_MEMORY_FAILED);
        TRACE_OUT
        return(errtxt);
    }  
    TRACE_OUT
    return (char *)0;
}

/**********************************************************************/
rgb_stripes(fd)
/**********************************************************************/
/* generates three rows of red, green and blues bars on screen */
int fd;
{
    unsigned char red[CLUT_SIZE];
    unsigned char green[CLUT_SIZE];
    unsigned char blue[CLUT_SIZE];
    int state, temp, level, cr, i;
    WORD color;
    RASTER child_raster;
    WORD mwrite[36*32];
    COORD_2D dim;
    COORD_2D org;
    struct fb_clut clut;
    int current_plane;

    func_name = "rgb_stripes";
    TRACE_IN

    clut.flags = FB_BLOCK;
    clut.index = 14;
    clut.offset = 0;
    clut.count = CLUT_SIZE;
    clut.red = red;
    clut.green = green;
    clut.blue = blue;
    /* load 1-1 color map */
    for (i=0 ; i < CLUT_SIZE ; i++) {
        red[i] = green[i] = blue[i] = i;
    }
    (void)put_clut(fd, &clut);
     
    org.x = 0;
    org.y = 0;
    dim.x = 36;
    dim.y = 32;
 
    /* create a child raster to display rgb stripes */
    child_raster = Create_Raster(RAS_CHILD, device_raster);
    if (child_raster == NULL) {
        (void)Destroy_Raster(child_raster);
        send_message(HAWK_FATAL_ERROR, ERROR, ERROR_CREATE_CHILD_RASTER);
    }
       
    Set_Raster(child_raster, RAS_DIM, &dim);

    /* set 24-bit plane group and attributes */
    Set_Raster(child_raster, RAS_PLNGRP, IMAGE_PG_A);
 
    for (state = 0; state < 3; state++) {
        for (level = 0; level < 8; level++) {
            for (cr = 0; cr < 32; cr++) {
                temp = cr + level * 32;
                switch (state) {
                case 0:
                    color = XBGR(temp, 0, 0);
                    break;
                case 1:
                    color = XBGR(0, temp, 0);
                    break;
                case 2:
                    color = XBGR(0, 0, temp);
                    break;
                }
                org.x = cr * 36;
                org.y = state * 256 + level * 32;
                if (color == 0xff) color = 0xfe;
                if (color == 0xff00) color = 0xfe00;
                if (color == 0xff0000) color = 0xfe0000;
                Set_Raster(child_raster, RAS_ORG, &org);
                for (i=0;i<(36*32);i++) mwrite[i]=color;
                /* display to screen */
                Write_Raster(child_raster, mwrite, format(IMAGE_PG_A));
            }
        }
    }

    Destroy_Raster(child_raster);
    TRACE_OUT
}
 
/**********************************************************************/
int wid_alloc(ras, attrb)
/**********************************************************************/
RASTER ras;
int attrb;
{
    struct fb_wid_alloc winfo;
    int fd;

    func_name = "wid_alloc";
    TRACE_IN

    fd = open(device_name, O_RDWR);
    if (fd < 0)
    {
        dump_status();
        (void)send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_OPEN);
    }
 
    winfo.wa_type = attrb;
    winfo.wa_count = 1;
    if (ioctl(fd, FBIO_WID_ALLOC, &winfo) == -1)
    {
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_UNIQUE_WID);
    }

    close(fd);

    TRACE_OUT
    return winfo.wa_index;
}

/**********************************************************************/
int wid_free(ras, ind, attrib)
/**********************************************************************/
RASTER ras;
int ind;
int attrib;
{
    struct fb_wid_alloc winfo;
    int fd;
 
    func_name = "wid_free";
    TRACE_IN
 
    fd = open(device_name, O_RDWR);
    if (fd < 0) 
    { 
        dump_status(); 
        (void)send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_OPEN); 
    } 

    winfo.wa_index = ind;
    winfo.wa_count = 1;
    winfo.wa_type = attrib;
    if (ioctl(fd, FBIO_WID_FREE, &winfo) < 0)
        (void)send_message(SKIP_ERROR, WARNING, DLXERR_WIDFREE);
       
    close(fd);

    TRACE_OUT
    return 0;
}

/**********************************************************************/
char *fb_output_test()
/**********************************************************************/
/* This function writes eight square blocks accross the top of the GT
   screen.  The blocks are filled with random data and the color tables
   used are random also.  The left four blocks are 24-bit color, the
   right four are eight bit color.  Numbering the blocks from left (0)
   to right (7), blocks 0 and 2 use buffer 0 (IMAGE_PG_A), blocks 1 and
   3 use buffer 1 (IMAGE_PG_B), blocks 4 and 6 use buffer 0 (RED_PG_A),
   and blocks 5 and 7 use buffer 1 (RED_PG_B).  Remember that the 
   buffer is used by shapes as an offset from the current plane group.
   For example, the current plane group of the left four blocks is
   IMAGE_PG_A for all four.  The buffer (1) for blocks 1 and 3 shifts
   those blocks up one plane group to IMAGE_PG_B.
*/
{
    RASTER ras[MAX_REGIONS]; /* Each block is a separate raster */
    CT ct[MAX_REGIONS]; /* Each raster has a color translation object */
    CMAP cmap[2],old_cmap[2]; /* One cmap for 24-bit, one for 8 bit */
    COORD_2D dim, org;
    CMAP_RGB_UNPACKED_DATA data, old_data[2];
    BYTE r[2][256], g[2][256], b[2][256], i; /* used to set color tables */
    BYTE old_r[2][256], old_g[2][256], old_b[2][256]; /* to restore cmaps */
    WORD j, *chunk[MAX_REGIONS], *saved_wid;
    static char errtxt[256];
    char *errmsg = errtxt;
    int vi;
    static int pg[MAX_REGIONS] = {IMAGE_PG_A, IMAGE_PG_A, IMAGE_PG_A, IMAGE_PG_A,
                                  RED_PG_A, RED_PG_A, RED_PG_A, RED_PG_A};

    func_name = "fb_output_test";
    TRACE_IN

    /* Initialize random number generator */
    srand(4);

    /* All 8 rasters have the same dimensions and Y origin */
    dim.x = R_WIDTH;
    dim.y = R_HEIGHT;
    org.y = 0;

    /* Initialize objects so error_return section will work properly */
    for (i=0;i<MAX_REGIONS;i++)
    {
        ras[i] = NULL;
        ct[i] = NULL;
        chunk[i] = NULL;
    }

    /* Save wid plane to restore at end of test */
    saved_wid = save_wid_plane(R_HEIGHT);

    /* Repeat for each block */
    for (i = 0; i < MAX_REGIONS ; i++)
    {
        if ((ras[i] = Create_Raster(RAS_CHILD, device_raster)) == NULL)
        {
            (void) sprintf(errtxt, ERROR_CREATE_RASTER, device_raster);
            goto error_return;
        }
        
        /* Initialize color translation objects */
          /* Only 8-bit rasters use VIS_8_BIT as their visual index.  All
             other rasters use VIS_24_BIT.  8-bit rasters are those who
             are on 8-bit planes.  Rasters on a 1 bit plane, for example,
             would use VIS_24_BIT.  There are two other visual indexes:
             VIS_32_BIT_A and VIS_32_BIT_B.  I have never encountered
             these.  The RAS_PLNGRP of the rasters default to IMAGE_PG_A
             for 24-bit rasters and RED_PG_A for 8-bit.*/
        if (i < MIDDLE) vi = VIS_24_BIT;
        else vi = VIS_8_BIT;
        Set_Raster(ras[i], RAS_VISUAL_INDEX, vi);
          /* Each raster has an associated color translation object that
             is bound to it, and then unbound from it before the raster 
             is destroyed.  Each raster needs a unique ct object (as
             opposed to sharing) because each raster has its own wid
             table entry (because we call RAS_ALLOC_WIDS on it).  For
             more info contact Tony Wyant or Deron Johnson (the author
             of the CT object).  */
        if ((ct[i] = Create_Ct(ras[i], vi)) == NULL)
        {
            (void) sprintf(errtxt, DLXERR_CREATE_CT);
            goto error_return;
        }
        Bind_Raster_Ct(ct[i], ras[i], NULL);

        /* Hardware clipping tells the raster to use the hardware wid plane
           instead of the software wid plane.  Therefore, what is in the 
           software wid plane will not effect this raster.  This raster will
           only show up on the screen in bits where its wid table entry number
           appear in the hardware wid plane group.  */
        Set_Raster(ras[i], RAS_HARDWARE_CLIP, TRUE);

        /* This allocates one wid table entry for the raster. */
        Set_Raster(ras[i], RAS_ALLOC_WIDS, 1);

        /* This tells shapes that we are going to be using buffers zero and
           one of the raster.  In the 24-bit blocks these two buffers are
           all of them, but in the 8-bit blocks we could've used up to eight
           buffers. */
        Set_Raster(ras[i], RAS_BUFFER_COUNT, 2);

        /* Set the dimensions and origin of each raster */
        Set_Raster(ras[i], RAS_DIM, &dim);
        org.x = i * R_WIDTH;
        Set_Raster(ras[i], RAS_ORG, &org);

        /* Randomly set raster's color map table */
        /* Only need to do this twice - once for the first raster (block 0) 
           and once for the fifth (block 4).  The first four blocks all use 
           the same color map, and the second four use a different one.  
           Note that the quantity "i/MIDDLE" is 0 the for the first cmap
           and 1 for the second.  */
        if ((i == 0) || (i == MIDDLE))
        {
            /* Save old cmap to restore later */
              /* This gets a pointer to the raster's cmap */
            cmap[i/MIDDLE] = Get_Raster(ras[i], RAS_CMAP);

              /* Set up pointers in structure to point to the arrays where
                 we want to store the old data */
            old_data[i/MIDDLE].red = old_r[i/MIDDLE];
            old_data[i/MIDDLE].green = old_g[i/MIDDLE];
            old_data[i/MIDDLE].blue = old_b[i/MIDDLE];
            old_data[i/MIDDLE].index = 0;
            old_data[i/MIDDLE].count = 256;

              /* Read in data from raster's cmap to arrays prepared above */
            Read_Cmap(cmap[i/MIDDLE], &old_data[i/MIDDLE], CMAP_UNPACKED_RGB);

            /* Set raster's cmap randomly (or with pattern) */
              /* Fill three arrays with random numbers (or pattern) */
            for (j = 0 ; j < 256 ; j++)
            {
                r[i/MIDDLE][j] = use_random ? (BYTE)RANDOM() : (BYTE)pattern;
                b[i/MIDDLE][j] = use_random ? (BYTE)RANDOM() : (BYTE)pattern;
                g[i/MIDDLE][j] = use_random ? (BYTE)RANDOM() : (BYTE)pattern;
            }
              /* Set up object to point to data */
            data.red = r[i/MIDDLE];
            data.blue = b[i/MIDDLE];
            data.green = g[i/MIDDLE];
            data.index = 0;
            data.count = 256;
              /* Write data to a cmap object */
            Write_Cmap(cmap[i/MIDDLE], &data, CMAP_UNPACKED_RGB);
              /* Write cmap object to actual hardware cmap (we don't know
                 which one) */
            Install_Cmap(cmap[i/MIDDLE]);
        }

        /* Associate a cmap with the raster */
        if (i < MIDDLE) Set_Raster(ras[i], RAS_CMAP, &cmap[0]);
        else Set_Raster(ras[i], RAS_CMAP, &cmap[1]);

        /* Write the raster's wid table entry number to the corresponding
           block in the hardware wid plane group */
        setup_wid_plane(ras[i], org, dim);

        /* The commands set which buffer rasters will be rendered into. 
           The mod 2 is what switches buffers every other block.  Remember
           that these buffers are an offset from the current plane group.
           For the first four blocks the current PG is IMAGE_PG_A and for
           the second four it is RED_PG_A.  Therefore, from left to right,
           the sequence of plane groups displayed is IMAGE_PG_A, IMAGE_PG_B,
           IMAGE_PG_A, IMAGE_PG_B, RED_PG_A, RED_PG_B, RED_PG_A, RED_PG_B. */
        Set_Raster(ras[i], RAS_BUFFER_DISPLAY, i%2);
        Set_Raster(ras[i], RAS_BUFFER_WRITE, i%2);
        Set_Raster(ras[i], RAS_BUFFER_READ, i%2);

        /* Get a block of memory filled with random data */
        chunk[i] = filled_chunk(dim.x, dim.y, Get_Raster(ras[i], RAS_DEPTH), FALSE);
        /* Write the data to the screen */
        Write_Raster(ras[i], chunk[i], format(pg[i]));
    }

    /* HDL code runs test on displayed data */
    xtract_hdl(FB_OUTPUT_SECTION);
    errmsg = exec_dl(getfname(FB_OUTPUT_SECTION, HDL_CHK));

error_return:

    /* Restore state of machine */

    restore_wid_plane(saved_wid, R_HEIGHT);

    /* restore color tables */
    for (i=0 ; i<2 ; i++)
    {
        /* Create cmap object from saved data */
        Write_Cmap(cmap[i], &old_data[i], CMAP_UNPACKED_RGB);
        /* Write cmap object to hardwrae */
        Install_Cmap(cmap[i]);
        /* Assign raster to cmap */
        Set_Raster(ras[i*MIDDLE], RAS_CMAP, &cmap[i]);
    }

    /* Destroy rasters and associated objects */
    for (i = 0 ; i < MAX_REGIONS ; i++)
    {
        if (ct[i])
        {
            Unbind_Raster_Ct(ct[i], ras[i]);
            Destroy_Ct(ct[i]);
        }
        if (chunk[i]) free(chunk[i]);
        if (ras[i]) Destroy_Raster(ras[i]);
    }

    TRACE_OUT
    return errmsg;
}
