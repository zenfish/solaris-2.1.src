#ifndef lint
static  char sccsid[] = "@(#)chksum.c 1.18 92/10/26 Copyr 1990-92 Sun Micro";
#endif

/*
 * Copyright (c) 1990-92 by Sun Microsystems, Inc.
 */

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

#include <string.h>
#include <sys/wait.h>
#include <sys/errno.h>
#include <signal.h>
#include <sys/fcntl.h>
#include <sys/time.h>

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
#include <sh_clrlst.h>
#include <gt.h>	/* includes c_varieties.h, server/osi.h, gtreg.h, gt planes */
#include <gtRas.h>
#include <gt_lut.h>

#include "rasterfile.h"

#include "sdrtns.h"     /* sdrtns.h should always be included */
#include "gttest.h"
#include "errmsg.h"

#define TAR		"tar"
#define TAR_ARG		"-xBef"
#define ICON_SIZE	8
#define TOLERANCE	4
#define MAX_TRIALS	10
#define FB_WIDTH	1024
#define FB_HEIGHT	900

#define NO_POOL                 ((struct pool_desc *)NULL)

#define ras_rowaddr(ras, Y) ( \
        Get_Raster((ras), RAS_DATA) + \
        Get_Raster((ras), RAS_LINEBYTES) * \
                  ((ras)->RAS_ORG.y - (ras)->ras_base.y + (Y)))

#define ras_xoffset(ras, X) ((ras)->RAS_ORG.x - (ras)->ras_base.x + (X))

extern RASTER		device_raster;
extern int		sys_nerr;
extern int		errno;
extern char		*sys_errlist[];
extern int		chksum_gen, test_debug;
extern char		*device_name;
extern char		*getfname();


/**********************************************************************/
char *
chksum_verify(test)
/**********************************************************************/
char *test;

{

#ifdef BUGID_1103766 /* [ */

    extern void setup_wid_plane();
    extern RASTER ras_load();
    extern int  ras_dump();

    static char errtxt[256];
    register RASTER mem_ras;
    int saved_width = (int)Get_Raster(device_raster, RAS_WIDTH);
    int saved_height = (int)Get_Raster(device_raster, RAS_HEIGHT);
    int reduced_width;
    int reduced_height;
    int icon_width = ICON_SIZE;
    int icon_height = ICON_SIZE;
    int red_err = 0;
    int green_err = 0;
    int blue_err = 0;
    int orig_pg;
    COORD_2D dim;
    COORD_2D org;

    CT ct;
    int widno;
    MPG mpg;

    func_name = "chksum_verify";
    TRACE_IN


    /* no matter what the screen size really is, we will work
     * only in a region of 1024x900 and at origin (0,0)
     */
    Set_Raster(device_raster, RAS_DIM, Coord_2D(&dim, FB_WIDTH, FB_HEIGHT));
    Set_Raster(device_raster, RAS_ORG, Coord_2D(&org, 0, 0));

    reduced_width = (int) Get_Raster(device_raster, RAS_WIDTH) / icon_width;
    reduced_height = (int) Get_Raster(device_raster, RAS_HEIGHT) / icon_height;

    /* set 24-bit plane group and attributes, read from buffer A */
    Set_Raster(device_raster, RAS_PLNGRP, IMAGE_PG_A);
    Set_Raster(device_raster, RAS_VISUAL_INDEX, VIS_24_BIT);

    /* Set up the correct color translation object */
    ct = Create_Ct(device_raster, VIS_24_BIT);
    if (ct == NULL)
    	send_message(HAWK_FATAL_ERROR, ERROR, DLXERR_CREATE_CT);
    Bind_Raster_Ct(ct, device_raster, NULL);
    Set_Raster(device_raster, RAS_ALLOC_WIDS, 1);

    Set_Raster(device_raster, RAS_BUFFER_DISPLAY, 0);
    Set_Raster(device_raster, RAS_BUFFER_WRITE, 0);
    Set_Raster(device_raster, RAS_BUFFER_READ, 0);
    setup_wid_plane(device_raster, org, dim);

    /* Create child raster to store icon image */
    if ((mem_ras = Create_Raster(RAS_CHILD, device_raster)) == NULL) {
	TRACE_OUT
	(void)send_message(HAWK_TEST_ERROR, ERROR, ERROR_CREATE_CHILD_RASTER);
    }

    /* Child raster doesn't inherit parents attributes below. */
    Set_Raster(mem_ras, RAS_VISUAL_INDEX, Get_Raster(device_raster, RAS_VISUAL_INDEX));
    ct = Create_Ct(mem_ras, Get_Raster(device_raster, RAS_VISUAL_INDEX));
    if (ct == NULL) {
	Destroy_Raster(mem_ras);
        send_message(HAWK_TEST_ERROR, ERROR, DLXERR_CREATE_CT);
    }

    Bind_Raster_Ct(ct, mem_ras, NULL);
    Set_Raster(mem_ras, RAS_HARDWARE_CLIP, TRUE);

    mpg = Get_Raster(device_raster, RAS_MPG);
    widno = mpg -> wid -> WID_VALUE;
    mpg = Get_Raster(mem_ras, RAS_MPG);
    mpg -> wid -> WID_VALUE = widno;
    Set_Raster(mem_ras, RAS_MPG, mpg);

    Set_Raster(mem_ras, RAS_PLNGRP, Get_Raster(device_raster, RAS_PLNGRP));
    Set_Raster(mem_ras, RAS_BUFFER_COUNT, Get_Raster(device_raster, RAS_BUFFER_COUNT));
    Set_Raster(mem_ras, RAS_BUFFER_DISPLAY, Get_Raster(device_raster, RAS_BUFFER_DISPLAY));
    Set_Raster(mem_ras, RAS_BUFFER_WRITE, Get_Raster(device_raster, RAS_BUFFER_WRITE));
    Set_Raster(mem_ras, RAS_BUFFER_READ, Get_Raster(device_raster, RAS_BUFFER_READ));

    /* Set the dimension of child raster */
    Set_Raster(mem_ras, RAS_DIM, Coord_2D(&dim, reduced_width, reduced_height));
    /* Set_Raster(mem_ras, RAS_DEPTH, 8); */

    if (reduce_output_image(device_raster, mem_ras, icon_width, icon_height,
 			    RED_CHK)) {
	(void)Destroy_Raster(mem_ras);
	TRACE_OUT
	return DLXERR_REDUCE_RED;
    }

    if (verify_with_file(getfname(test, RED_CHK), mem_ras, chksum_gen)) {
	red_err = 1;
    }

    if (reduce_output_image(device_raster, mem_ras, icon_width, icon_height,
							GREEN_CHK)) {
	(void)Destroy_Raster(mem_ras);
	TRACE_OUT
	return DLXERR_REDUCE_GREEN;
    }

    if (verify_with_file(getfname(test, GREEN_CHK), mem_ras, chksum_gen)) {
	green_err = 1;
    }

    if (reduce_output_image(device_raster, mem_ras, icon_width, icon_height,
							    BLUE_CHK)) {
	(void)Destroy_Raster(mem_ras);
	TRACE_OUT
	return DLXERR_REDUCE_BLUE;
    }

    if (verify_with_file(getfname(test, BLUE_CHK), mem_ras, chksum_gen)) {
	blue_err = 1;
    }

    (void)Destroy_Raster(mem_ras);

    /* Restored normal FB settings */
    Set_Raster(device_raster, RAS_PLNGRP, orig_pg);
    Set_Raster(device_raster, RAS_DIM, Coord_2D(&dim, saved_width, saved_height));

    if (red_err | green_err | blue_err) {
	(void)strcpy(errtxt, DLXERR_FOUND_IN);
	if (red_err) (void)strcat(errtxt, DLXERR_RED);
	if (green_err) (void)strcat(errtxt, DLXERR_GREEN);
	if (blue_err) (void)strcat(errtxt, DLXERR_BLUE);
	(void)strcat(errtxt, DLXERR_COMPONENTS);
	TRACE_OUT
	return errtxt;
    } else {
	TRACE_OUT
	return (char *)0;
    }

#else /* ][ */

    func_name = "chksum_verify";
    TRACE_IN

    TRACE_OUT
    return (char *)0;

#endif BUGID_1103766 /* ] */

}
	

#ifdef BUGID_1103766 /* [ */

/**********************************************************************/
static int
verify_with_file(testname, mras, gen)
/**********************************************************************/
char *testname;
RASTER mras;
int gen;

{
    FILE *file;
    register RASTER fpr;
    unsigned char *md;
    unsigned char *fd;
    register unsigned char *mp;
    register unsigned char *fp;
    int npixels;
    int i;
    int err;
    int trials;

    func_name = "verify_with_file";
    TRACE_IN

    (void)check_key();

    if (gen) {	/* generate test result file rather than checking */

	file = fopen(testname, "w");
	if (file == NULL) {
	    (void)send_message(SKIP_ERROR, WARNING, "%s: %s\n",
					testname, sys_errlist[errno]);
	    TRACE_OUT
	    return 1;
	}

	err = ras_dump(mras, file, NULL);
	(void)fclose(file);
	if (err) {
	    (void)send_message(SKIP_ERROR, WARNING, "%s: %s\n",
					testname, sys_errlist[errno]);
	    TRACE_OUT
	    return 1;
	} else {
	    TRACE_OUT
	    return 0;
	}

    } else {	/* verify content of result file against mras */

	trials = MAX_TRIALS;
	do {
	    file = fopen(testname, "r");
	    if (file) break;
	    sleep(1);
	} while (file == NULL && trials--);

	if (file == NULL) {
	    (void)send_message(SKIP_ERROR, WARNING, "%s: %s\n",
					testname, sys_errlist[errno]);
	    TRACE_OUT
	    return 1;
	}

	fpr = ras_load(file, NULL);
	(void)fclose(file);
	(void)unlink(testname);

	if (fpr == NULL) {
	    (void)send_message(SKIP_ERROR, WARNING, "%s: %s\n",
					testname, sys_errlist[errno]);
	    TRACE_OUT
	    return 1;
	}

	md = (unsigned char *) Get_Raster(mras, RAS_DATA);
	fd = (unsigned char *) Get_Raster(fpr, RAS_DATA);

	npixels = mras->RAS_DIM.x * mras->RAS_DIM.y;

	for (mp = md, fp = fd, i = 0 ; i < npixels ; fp++, mp++, i++) {

	    register fmax = *fp + TOLERANCE;
	    register fmin = *fp - TOLERANCE;

	    if (fmax > 255) fmax = 255;
	    if (fmin < 0) fmin = 0;

	    if (*mp > (unsigned char) fmax || *mp < (unsigned char) fmin) {

		if (test_debug) {
		    FILE *fdb;
		    char fname[256];

		    strcpy(fname, testname);
		    strcat(fname, ".dump");
		    fdb = fopen(fname, "w");
		    if (fdb == NULL) {
			send_message(SKIP_ERROR, CONSOLE, DLXERR_OPEN_FILE_TO_DUMP, fname);
		    } else {
			(void)ras_dump(mras, fdb, NULL);
			(void)fclose(fdb);
		    }
		}
		(void)Destroy_Raster(fpr);
		TRACE_OUT
		return 1;
	    }
	}
	(void)Destroy_Raster(fpr);
	TRACE_OUT
	return 0;
    }
}


/**********************************************************************/
get_format(depth)
/**********************************************************************/
int  depth;

/* This function takes a plane depth and returns the format
   of the data stored by a raster of that plane group.  This value is
   used as the format parameter to the Shapes Read/Write_Raster function. */
{

    switch (depth) {
	case 1:
		return(RAS_ALIGN_32|RAS_DEPTH_1);
	case 8:
		return(RAS_ALIGN_32|RAS_DEPTH_8);
	case 32:
		return(RAS_ALIGN_32|RAS_DEPTH_32);
	default:
		return(RAS_ALIGN_32);
    }
}


/**********************************************************************/
static int
reduce_output_image(sras, dras, icon_width, icon_height, type)
/**********************************************************************/
RASTER sras;
RASTER dras;
int icon_width;
int icon_height;
int type;

{

    extern format();

    RASTER icon_ras;
    CT ct;
    int widno;
    MPG mpg;
    unsigned int *dd, *id, *wd;
    int icon_depth, dest_depth;
    int id_format, dd_format;
    register int x;
    register int y;
    register int i;
    register int shift;
    int npixels;
    double total;
    int value;
    int mask;
    int depth;
    int xrun;
    int yrun;
    COORD_2D dim;
    COORD_2D org;

    func_name = "reduce_output_image";
    TRACE_IN

    /* Create child raster to store icon image */
    if ((icon_ras = Create_Raster(RAS_CHILD, device_raster)) == NULL) {
	TRACE_OUT
	(void)send_message(SKIP_ERROR, ERROR, ERROR_CREATE_CHILD_RASTER);
	goto error_return;
    }

    /* Child raster doesn't inherit parents attributes below. */
    Set_Raster(icon_ras, RAS_VISUAL_INDEX, Get_Raster(device_raster, RAS_VISUAL_INDEX));
    ct = Create_Ct(icon_ras, Get_Raster(device_raster, RAS_VISUAL_INDEX));
    if (ct == NULL) {
        send_message(SKIP_ERROR, ERROR, DLXERR_CREATE_CT);
	goto error_return;
    }

    Bind_Raster_Ct(ct, icon_ras, NULL);
    Set_Raster(icon_ras, RAS_HARDWARE_CLIP, TRUE);

    /* Set the child's wid table entry to that of the parents.  That way we
       don't have to repaint the wid plane group */
    mpg = Get_Raster(device_raster, RAS_MPG);
    widno = mpg -> wid -> WID_VALUE;
    mpg = Get_Raster(icon_ras, RAS_MPG);
    mpg -> wid -> WID_VALUE = widno;
    Set_Raster(icon_ras, RAS_MPG, mpg);

    Set_Raster(icon_ras, RAS_PLNGRP, Get_Raster(device_raster, RAS_PLNGRP));
    Set_Raster(icon_ras, RAS_BUFFER_COUNT, Get_Raster(device_raster, RAS_BUFFER_COUNT));
    Set_Raster(icon_ras, RAS_BUFFER_DISPLAY, Get_Raster(device_raster, RAS_BUFFER_DISPLAY));
    Set_Raster(icon_ras, RAS_BUFFER_WRITE, Get_Raster(device_raster, RAS_BUFFER_WRITE));
    Set_Raster(icon_ras, RAS_BUFFER_READ, Get_Raster(device_raster, RAS_BUFFER_READ));

    /* Set the dimension of child raster */
    Set_Raster(icon_ras, RAS_DIM, Coord_2D(&dim, icon_width, icon_height));

    icon_depth = sras->RAS_DEPTH;
    dest_depth = dras->RAS_DEPTH;
    id = (unsigned int *) empty_chunk(icon_width, icon_height, icon_depth);
    dd = (unsigned int *) empty_chunk(dras->RAS_DIM.x, dras->RAS_DIM.y, dest_depth);

    npixels = icon_width * icon_height;
    xrun = sras->RAS_DIM.x-icon_width;
    yrun = sras->RAS_DIM.y-icon_height;
    id_format = get_format(icon_depth);
    dd_format = get_format(dest_depth);

    if (type == RED_CHK) {
	mask = 0xff;
	shift = 0;
    } else if (type == GREEN_CHK) {
	mask = 0xff00;
	shift = 8;
    } else if (type == BLUE_CHK) {
	mask = 0xff0000;
	shift = 16;
    } else {
	mask = 0;
    }

    for (y = 0 ; y <= yrun ; y += icon_height) {

	(void)check_key();

	for (x = 0 ; x <= xrun ; x += icon_width) {
	
	    Set_Raster(icon_ras, RAS_ORG, Coord_2D(&org, x, y));
	    Read_Raster(icon_ras, id, id_format);

	    for (i = 0, total = 0.0 ; i < npixels ; i++) {
		total += (double)((unsigned int)(*id++ & mask) >> shift);
	    }

	    value = (unsigned int)(total / (double)npixels);
	    *dd++ = value;

	    Write_Raster(dras, dd, dd_format);

	    if (test_debug) {

    		wd = (unsigned int *) empty_chunk(icon_width, icon_height, icon_depth);
		wd = (unsigned int *) id;

		/*write back to the frame buffer*/
		for (i = 0 ; i < npixels ; i++) {
		    *wd &= ~mask;
		    *wd++ |= (value << shift);
		}
		
		Write_Raster(icon_ras, wd, id_format);
	    }
	}
    }

error_return:
    if (id) (void)free(id);
    if (dd) (void)free(dd);
    if (wd) (void)free(wd);
    (void)Destroy_Raster(icon_ras);

    TRACE_OUT
    return 0;
}


/*
 * ras_dump(raster, file, colormap)	-- dump image to rasterfile
 * ras_load(file, colormap)	-- load image from rasterfile
 * 
 * Lifted from libcscript (cranium:/home1/leo_ow/bin/xnews/libcscript/
 * rasterfile.c) since it is not in user's library.
 */

static RASTER
create_memory_raster(width, height, depth)
{
    COORD_2D   dim;
    register RASTER ras = (RASTER) Temp_Raster(RAS_MEMORY, 0);

    (void) Get_Error(); /* clear any error state. */
    Set_Raster(ras, RAS_DIM, Coord_2D(&dim, width, height));
    Set_Raster(ras, RAS_DEPTH, depth);
    if (Get_Error()) {
	Destroy_Raster(ras);
        send_message(HAWK_TEST_ERROR, ERROR, ERROR_CREATE_RASTER);
    }
    return ras;
}

/*
 * Dump a raster to the specified stream.
 */
int
ras_dump(input_ras, output, colormap)
    RASTER      input_ras;
    FILE      	*output;
    COLORLIST   *colormap;
{
    register RASTER	copy_ras = 0;
    register CONTEXT	ctx;
    int         type = RT_BYTE_ENCODED;
    int         unencoded_length;
    struct rasterfile rh;
    POINT_2D   pt;


    copy_ras = input_ras;

    rh.ras_magic = RAS_MAGIC;
    rh.ras_width = copy_ras->RAS_DIM.x;
    rh.ras_height = copy_ras->RAS_DIM.y;
    rh.ras_depth = copy_ras->RAS_DEPTH;
    unencoded_length = ( (int) (copy_ras->RAS_DIM.x * copy_ras->RAS_DEPTH + 15)
			>> 4 << 1) * copy_ras->RAS_DIM.y;
    rh.ras_length = encoded_length(copy_ras);
    if (unencoded_length <= rh.ras_length) {
	type = RT_STANDARD;
	rh.ras_length = unencoded_length;
    }
    rh.ras_type = type;
    if (colormap == 0 || colormap->length <= 2) {
	rh.ras_maptype = RMT_NONE;
	rh.ras_maplength = 0;
    }
    else {
	rh.ras_maptype = RMT_EQUAL_RGB;
	rh.ras_maplength = colormap->length * 3;
    }

    (void)ras_dump_header(output, &rh, colormap);

    if (type == RT_BYTE_ENCODED)
	write_encoded(copy_ras, output);
    else
	write_standard(copy_ras, output);

    fflush(output);

    if (copy_ras != input_ras)
	Set_Context(ctx, CTX_RASTER, 
		Create_Raster(RAS_MEMORY, (unsigned char *)NULL));

    return 0;
}

/*
 * Dump the header to the specified stream.
 */
static int
ras_dump_header(output, rh, colormap)
    FILE     *output;
    register struct rasterfile *rh;
    register COLORLIST *colormap;
{

    if (fwrite((unsigned char *) rh, sizeof(*rh), 1, output) != 1)
	return -1;

    if (colormap == NULL) 
	return -1;

    if (colormap->length * 3 != rh->ras_maplength) 
	return -1;

    if (rh->ras_maptype == RMT_EQUAL_RGB
	    && colormap != 0) {
	register    i;

	for (i = 0; (i < (int) colormap->length); i++)
	    putc(colormap->color[i].red, output);
	for (i = 0; (i < (int) colormap->length); i++)
	    putc(colormap->color[i].green, output);
	for (i = 0; (i < (int) colormap->length); i++)
	    putc(colormap->color[i].blue, output);
    }

    return 0;
}


/*
 * Load the color map from the specified stream.
 */
static int
ras_load_colormap(input, rh, colormap)
    FILE     *input;
    register struct rasterfile *rh;
    register COLORLIST **colormap;
{
    static COLORLIST *tempcmap;
    static      tempsize;
    if (colormap == 0) {
	/*
	 * The client is assuming that it already has the correct color map.
	 * we don't use fseek in case input is a pipe.
	 */
	register int bytes_to_discard = rh->ras_maplength;
	while (bytes_to_discard--) {
	    (void) getc(input);
	}
	return 0;
    }
    if (rh->ras_maptype == RMT_NONE) {
	*colormap = 0;
	return 0;
    }
    if (rh->ras_maplength > tempsize * 3) {
	if (tempcmap)
	    qfree((char *)tempcmap);
	tempsize = rh->ras_maplength / 3;
	tempcmap = (COLORLIST *) palloc(NO_POOL, COLORLIST_SIZE(tempsize));
    }
    tempcmap->length = rh->ras_maplength / 3;
    {
	register    i;
	for (i = 0; i < (int) tempcmap->length; i++)
	    tempcmap->color[i].red = getc(input);
	for (i = 0; i < (int) tempcmap->length; i++)
	    tempcmap->color[i].green = getc(input);
	for (i = 0; i < (int) tempcmap->length; i++)
	    tempcmap->color[i].blue = getc(input);
    }
    *colormap = tempcmap;
    return 0;
}


/*
 * Load a raster from the specified stream.
 */
RASTER
ras_load(input, colormap)
    FILE     *input;
    COLORLIST **colormap;
{
    struct rasterfile rh;
    register RASTER result;

    {
	register    c;
	while ((c = getc(input)) != EOF && (c == ' ' || c == '\n' || c == '\t'));
	ungetc(c, input);
    }

    if (read((unsigned char *) &rh, sizeof(rh), 1, input) != 1)
	return 0;

    if (rh.ras_magic != RAS_MAGIC)
	return 0;
    if (ras_load_colormap(input, &rh, colormap) < 0)
	return 0;
    result = create_memory_raster(rh.ras_width, rh.ras_height,
				  rh.ras_depth == 24 ? 32 : rh.ras_depth);
    if (result == 0)
	return (RASTER) 1;		/* cause VMerror */
    if (rh.ras_type == RT_BYTE_ENCODED)
	read_encoded(result, input, rh.ras_depth);
    else
	read_standard(result, input, rh.ras_depth);
    return result;
}


/*
 * The "run-length encoding" is defined as:
 * 
 * <byte><byte>...<ESC><0>...<byte><ESC><count><byte>...
 * 
 * where the same definition of <count> applies.  One- or two-character sequences
 * are left unencoded; three-or-more character sequences are encoded as
 * <ESC><count><byte>.  <ESC> is one special character code, not necessarily
 * the ASCII character ESC.  Each single <ESC> in the input data stream is
 * encoded as <ESC><0>, because the <count> in this scheme can never be 0
 * (actual count can never be 1).
 */

#define BUF_SIZ		1024
#define ESCAPE		128

/* Calculate the number of bytes needed to run length encode ras */
static int
encoded_length(ras)
    register RASTER ras;
{
    short       width = (short) (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    register    prevc = -1;
    register    prevcount = 0;
    register    count = 0;
    register    thiscount;

    for (y = 0; y < ras->RAS_DIM.y; y++) {

	register unsigned char *data = ras_rowaddr(ras, y);
	register unsigned char *datalimit = data + width;
	while (data < datalimit) {
	    register    thisc = *data++;
	    if (thisc == prevc)
		prevcount++;
	    else {
		while (prevcount > 0) {
		    thiscount = prevcount;
		    if (thiscount > 256)
			thiscount = 256;
		    if (prevc == ESCAPE || thiscount >= 3) {
			count += 2;
			if (thiscount >= 2)
			    count++;
			prevcount -= thiscount;
		    }
		    else {
			while (--thiscount >= 0)
			    count++;
			break;
		    }
		}
		prevc = thisc;
		prevcount = 1;
	    }
	}
    }
    while (prevcount > 0) {
	thiscount = prevcount;
	if (thiscount > 256)
	    thiscount = 256;
	if (prevc == ESCAPE || thiscount >= 3) {
	    count += 2;
	    if (thiscount >= 2)
		count++;
	    prevcount -= thiscount;
	}
	else {
	    while (--thiscount >= 0)
		count++;
	    break;
	}
    }
    return count;
}

static int
write_encoded(ras, f)
    register RASTER ras;
    register FILE *f;
{
    short       width = (short) ((ras->RAS_DIM.x * ras->RAS_DEPTH + 15)) >> 4 << 1;
    register    y;
    register    prevc = -1;
    register    prevcount = 0;
    register    thiscount;
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y);
	register unsigned char *datalimit = data + width;
	while (data < datalimit) {
	    register    thisc = *data++;
	    if (thisc == prevc)
		prevcount++;
	    else {
		while (prevcount > 0) {
		    thiscount = prevcount;
		    if (thiscount > 256)
			thiscount = 256;
		    if (prevc == ESCAPE || thiscount >= 3) {
			putc(ESCAPE, f);
			putc((unsigned char)(thiscount - 1), f);
			if (thiscount >= 2)
			    putc((unsigned char)(prevc), f);
			prevcount -= thiscount;
		    }
		    else {
			while (--thiscount >= 0)
			    putc((unsigned char)(prevc), f);
			break;
		    }
		}
		prevc = thisc;
		prevcount = 1;
	    }
	}
    }
    while (prevcount > 0) {
	thiscount = prevcount;
	if (thiscount > 256)
	    thiscount = 256;
	if (prevc == ESCAPE || thiscount >= 3) {
	    putc(ESCAPE, f);
	    putc((unsigned char)(thiscount - 1), f);
	    if (thiscount >= 2)
		putc((unsigned char)(prevc), f);
	    prevcount -= thiscount;
	}
	else {
	    while (--thiscount >= 0)
		putc((unsigned char)(prevc), f);
	    break;
	}
    }
}

static int
read_encoded(ras, f, true_depth)
    register RASTER ras;
    register FILE *f;
{
    short       width = (short) (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    register    prevc = -1;
    register    prevcount = 0;

    for (y = 0; y < ras->RAS_DIM.y; y++) {

	register unsigned char *data = ras_rowaddr(ras, y)
					+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;

	if (true_depth == 24) {

	    while (data < datalimit) {
		if (--prevcount < 0) {
		    prevc = getc(f);
		    if (prevc == EOF)
			return;
		    if (prevc == ESCAPE) {
			prevcount = getc(f);
			if (prevcount >= 1)
			    prevc = getc(f);
		    }
		}
		if (((int) data & 3) == 0)
		    *data++ = 0;/* insert pad byte */
		*data++ = prevc;
	    }
	} else {

	    while (data < datalimit) {
		if (--prevcount < 0) {
		    prevc = getc(f);
		    if (prevc == EOF)
			return;
		    if (prevc == ESCAPE) {
			prevcount = getc(f);
			if (prevcount >= 1)
			    prevc = getc(f);
		    }
		}
		*data++ = prevc;
	    }
	}
    }
}

static int
write_standard(ras, f)
    register RASTER ras;
    register FILE *f;
{
    short       width = (short) (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;
    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y);
	register unsigned char *datalimit = data + width;
	while (data < datalimit)
	    putc(*data++, f);
    }
}

static int
read_standard(ras, f, true_depth)
    register RASTER ras;
    register FILE *f;
{
    short       width = (short) (ras->RAS_DIM.x * ras->RAS_DEPTH + 15) >> 4 << 1;
    register    y;

    for (y = 0; y < ras->RAS_DIM.y; y++) {
	register unsigned char *data = ras_rowaddr(ras, y)
	+ ras_xoffset(ras, 0);
	register unsigned char *datalimit = data + width;
	if (true_depth == 24) {
	    while (data < datalimit) {
		/* expand 24 to 32 bits by padding the K field with 0 */
		*data++ = 0;
		*data++ = getc(f);
		*data++ = getc(f);
		*data++ = getc(f);
	    }
	    /* rasterfiles with odd number of columns have a pad byte
	       at the end of row to get even number of bytes per row.
	       Skip this byte */
	    if (((int) ras->RAS_DIM.x & 1) != 0)
		getc(f); 
		
	} else {
		while (data < datalimit)
		    *data++ = getc(f);
	}
    }
}


#endif BUGID_1103766 /* ] */


/**********************************************************************/
xtract_chk(file)
/**********************************************************************/
char *file;

{

#ifdef BUGID_1103766 /* [ */

    char file_1[128], file_2[128], file_3[128], file_4[128];

    func_name = "xtract";
    TRACE_IN

    strcpy(file_1, getfname(file, RED_CHK));
    strcpy(file_2, getfname(file, GREEN_CHK));
    strcpy(file_3, getfname(file, BLUE_CHK));

    (void)tarxf(file_1, file_2, file_3, (char *)0);

    TRACE_OUT

#endif BUGID_1103766 /* ] */

}


/**********************************************************************/
xtract_hdl(file)
/**********************************************************************/
char *file;

{

    char file_1[128];

    func_name = "xtract";
    TRACE_IN

    strcpy(file_1, getfname(file, HDL_CHK));

    (void)tarxf(file_1, (char *)0, (char *)0, (char *)0);

    TRACE_OUT
}


/**********************************************************************/
tarxf(testname_1, testname_2, testname_3, testname_4)
/**********************************************************************/
char *testname_1;
char *testname_2;
char *testname_3;
char *testname_4;

{
    extern int sys_nerr;
    extern int errno;
    extern char *sys_errlist[];
    extern char testdata_filename[];

    int child_pid;
    int count;
    int status;


    func_name = "tarxf";
    TRACE_IN

    (void)check_key();

    child_pid = vfork();
    if (child_pid == 0) {
	execlp(TAR, TAR, TAR_ARG, testdata_filename, testname_1,
		testname_2, testname_3, testname_4, (char *)0);
	(void)send_message(SKIP_ERROR, WARNING, DLXERR_TAR,
						    sys_errlist[errno]);
	_exit(0);
    } else if (child_pid < 0) {
	(void)send_message(SKIP_ERROR, WARNING, DLXERR_VFORK,
						    sys_errlist[errno]);
	return 0;
    }

    /* wait for the tar program to complete */
    /********
    count = 0x3ffffff;
    while ((wait4(child_pid, &status, WNOHANG | WUNTRACED,
					NULL) != child_pid) && count--);

    if (count <= 0) {
	(void)send_message(SKIP_ERROR, WARNING, DLXERR_TAR_NEVER_FINISHED);
    } else
    *********/

    if (wait(&status) != child_pid) {
	(void)send_message(SKIP_ERROR, WARNING, DLXERR_TAR_NEVER_FINISHED);
    }

    if (status & 0xff) {
	(void)send_message(SKIP_ERROR, WARNING, DLXERR_TAR_KILLED,
					(int)((status & 0xff00) >> 8));
    } else if (status & 0xff00) {
	/* tar fail */
	(void)send_message(SKIP_ERROR, WARNING, DLXERR_TAR_ERROR);
	(void)unlink(testname_1);
	if (testname_2) {
	    (void)unlink(testname_2);
	}
	if (testname_3) {
	    (void)unlink(testname_3);
	}
	if (testname_4) {
	    (void)unlink(testname_4);
	}
    }

    TRACE_OUT
}
