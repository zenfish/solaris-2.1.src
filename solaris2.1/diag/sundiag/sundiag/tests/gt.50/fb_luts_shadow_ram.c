
#ifndef lint
static  char sccsid[] = "@(#)fb_luts_shadow_ram.c 1.11 92/08/31 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#define CLUT_SIZE 256
#define NORMAL_CLUTS 15

#include <stdio.h>

#ifdef SVR4
#define _NO_LONGLONG
#include <sys/fbio.h>
#include <sys/filio.h>
#include "/usr/ucbinclude/sys/ioctl.h"
#else
#include <sun/fbio.h>
#include <sys/ioctl.h>
#endif

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/fcntl.h>
#include <sys/types.h>
#include <sys/timeb.h>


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
#include <gt.h> /* includes c_varieties.h  and server/osi.h */
#include <gtRas.h>
#include <gt_lut.h>

        /* Sundiag stuff */
#include <sdrtns.h>  
#include <libonline.h>

        /* GT Sundiag */
#include "gttest.h"
#include "errmsg.h"

extern char		*device_name;
extern WORD             pattern;
extern char             *sys_errlist[];
extern RASTER           device_raster;
extern void		rgb_stripes();

/**********************************************************************/
void get_clut(fd, clut_ptr)
/**********************************************************************/
int fd;
struct fb_clut *clut_ptr;
{
    struct fb_setgamma gamma, savegamma;

    if (ioctl(fd, FB_GETGAMMA, &savegamma) == -1)
    {
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_GETGAMMA);
    }

    gamma.fbs_flag = FB_NO_DEGAMMA;
    gamma.fbs_gamma = 0.0;
    if (ioctl(fd, FB_SETGAMMA, &gamma) == -1)
    {
       dump_status();
       send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_SETGAMMA);
    }

    if (ioctl(fd, FB_CLUTREAD, clut_ptr) == -1)
    {
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_CLUTREAD);
    }

    if (ioctl(fd, FB_SETGAMMA, &savegamma) == -1)
    {
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_SETGAMMA);
    }
}

/**********************************************************************/
void put_clut(fd, clut_ptr)
/**********************************************************************/
int fd;
struct fb_clut *clut_ptr;
{
    struct fb_setgamma gamma, savegamma; 
 
    if (ioctl(fd, FB_GETGAMMA, &savegamma) == -1) 
    { 
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_GETGAMMA); 
    } 
 
    gamma.fbs_flag = FB_NO_DEGAMMA; 
    gamma.fbs_gamma = 0.0; 
    if (ioctl(fd, FB_SETGAMMA, &gamma) == -1) 
    { 
       dump_status(); 
       send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_SETGAMMA); 
    }

    if (ioctl(fd, FB_CLUTPOST, clut_ptr) == -1)
    {
        dump_status();
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_CLUTPOST);
    }

    if (ioctl(fd, FB_SETGAMMA, &savegamma) == -1) 
    { 
        dump_status(); 
        send_message(HAWK_FATAL_ERROR, FATAL, DLXERR_SETGAMMA); 
    }
}

/**********************************************************************/
char *compare_cluts(fd, index, one, two)
/**********************************************************************/
int fd;
WORD index;
struct fb_clut one;
struct fb_clut two;
{
    static char errtxt[200];
    WORD i;

    /* Compare what was written to what was read */
    for(i=0;i<CLUT_SIZE;i++)
    {
        if (one.red[i] != two.red[i])
        {
            sprintf(errtxt, DLXERR_CLUT_TEST, index, i, "red",
                            one.red[i], two.red[i]);
            goto error_return;
        }
        if (one.green[i] != two.green[i])
        {
            sprintf(errtxt, DLXERR_CLUT_TEST, index, i, "green",
                            one.green[i], two.green[i]);
            goto error_return;
        }
        if (one.blue[i] != two.blue[i])
        {
            sprintf(errtxt, DLXERR_CLUT_TEST, index, i, "blue",
                            one.blue[i], two.blue[i]);
            goto error_return;
        }
    }
    return (char *)0;
error_return:
    return errtxt;
}

/**********************************************************************/
char *clut_test(fd)
/**********************************************************************/
int fd;
/* This function tests the first 15 color look up tables in the GT.  The
   16th is especially for the color of the fast clear planes, and is not
   accessible through normal system calls.  This function does not use
   the Shapes libraries.  It does use the GT driver extensibly and will
   probably have to be changed during the move to SVR4 and the new
   driver.  It stops on the first error and reports it.  All errors
   besides errors with the color look up tables (device errors, 
   errors with degamma or diag mode, etc.) are fatal. The process is 
   repeated twice for every color look up table:  once with the normal
   pattern, and again with that pattern's one's complement.  */
{
    BYTE before_r[CLUT_SIZE], before_g[CLUT_SIZE], before_b[CLUT_SIZE];
    BYTE after_r[CLUT_SIZE], after_g[CLUT_SIZE], after_b[CLUT_SIZE];
    BYTE before_cr[CLUT_SIZE], before_cg[CLUT_SIZE], before_cb[CLUT_SIZE];
    BYTE after_cr[CLUT_SIZE], after_cg[CLUT_SIZE], after_cb[CLUT_SIZE];
    BYTE savred[CLUT_SIZE], savgreen[CLUT_SIZE], savblue[CLUT_SIZE];
    struct fb_clut clut_before, clut_after, c_clut_before, c_clut_after, saved_clut;
    WORD i, index;
    int use_random = 0, dummy;
    char *errtxt;

    func_name = "clut_test";
    TRACE_IN

    /* Initialize random number generator */
    srand(4);

    /* Some values are the same with all CLUTs */
    clut_before.flags = clut_after.flags = saved_clut.flags = FB_BLOCK;
    c_clut_before.flags = c_clut_after.flags = FB_BLOCK;
    clut_before.offset = clut_after.offset = saved_clut.offset = 0;
    c_clut_before.offset = c_clut_after.offset = 0;
    clut_before.count = clut_after.count = saved_clut.count = CLUT_SIZE;
    c_clut_before.count = c_clut_after.count = CLUT_SIZE;

    /* Assign arrays for CLUTs to store table values */
    saved_clut.red = savred;
    saved_clut.green = savgreen;
    saved_clut.blue = savblue;

    clut_before.red = before_r;
    clut_before.green = before_g;
    clut_before.blue = before_b;

    clut_after.red = after_r;
    clut_after.green = after_g;
    clut_after.blue = after_b;

    c_clut_before.red = before_cr;
    c_clut_before.green = before_cg;
    c_clut_before.blue = before_cb;

    c_clut_after.red = after_cr;
    c_clut_after.green = after_cg;
    c_clut_after.blue = after_cb;

    /* Set a color table with known values */
    for (i=0;i<CLUT_SIZE;i++)
    {
        before_r[i] = use_random ? (BYTE)rand() : (BYTE)pattern;
        before_g[i] = use_random ? (BYTE)rand() : (BYTE)pattern;
        before_b[i] = use_random ? (BYTE)rand() : (BYTE)pattern;
        
        before_cr[i] = ~before_r[i];
        before_cg[i] = ~before_g[i];
        before_cb[i] = ~before_b[i];
    }

    for(index = 1;index < NORMAL_CLUTS;index++)
    {

#ifdef DEBUG
        printf("Testing clut %d.\n",index);
#endif

        saved_clut.index = index;
        clut_before.index = clut_after.index = index;
        c_clut_before.index = c_clut_after.index = index;

        get_clut(fd, &saved_clut);

        put_clut(fd, &clut_before);
        get_clut(fd, &clut_after);
        errtxt = compare_cluts(fd, index, clut_before, clut_after);
        if (errtxt) return errtxt;

        put_clut(fd, &c_clut_before);
        get_clut(fd, &c_clut_after);
        errtxt = compare_cluts(fd, index, c_clut_before, c_clut_after);
        if (errtxt) return errtxt;

        put_clut(fd, &saved_clut);
    }

    TRACE_OUT;
    return (char *)0;
}

/**********************************************************************/
char *fb_luts_shadow_ram()
/**********************************************************************/
/* This test checks the the 15 color
   look up tables.  This function is listed in subtest_list.c and is
   called as a Sundiag menu item.  It was converted from Pixrect to
   using only driver calls.  */
{
    static char errtxt[256];
    char *errmsg;
    int fd;
    int current_plane;

    func_name = "fb_luts_shadow_ram";
    TRACE_IN

    /* save current settings */
    current_plane = Get_Raster(device_raster, RAS_PLNGRP);

    fd = open(device_name, O_RDWR);
    if (fd < 0)
    {
        dump_status();
        sprintf(errtxt, DLXERR_OPEN_DEVICE, device_name);
        (void)send_message(HAWK_FATAL_ERROR, FATAL, errtxt);
    }

    rgb_stripes(fd);
    errmsg = clut_test(fd);

    Set_Raster(device_raster, RAS_PLNGRP, current_plane);

    close(fd);
    TRACE_OUT

    if (errmsg) return errmsg;
    return (char *)0;
}
