#ident "@(#)sh_mpg.h	1.11 91/07/07 LIBSHAPES/INCLUDE SMI"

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



#ifndef	_SH_MPG

#define NO_PLANE_GROUP ((Unsgn16)0xffff)

typedef struct {
    Unsgn16 width;
    Unsgn16 height;
} DIMS;

typedef struct per_visual_info {
    Unsgn8 	number_hwcmaps;
    Unsgn8 	visual_depth;
    Unsgn8 	bits_per_pixel;
    Unsgn8 	dynamic;
    Unsgn8 	direct;
    Unsgn32 	red_mask;
    Unsgn32 	green_mask;
    Unsgn32 	blue_mask;
    int	 	red_offset;
    int	 	green_offset;
    int	 	blue_offset;
    short	bits_per_rgb;
    short 	colormap_entries;
    Unsgn8  	nplanes;
    Unsgn8	number_buffers;
    Unsgn8	allowable_default;
    Unsgn8	exported;

    /* 
    ** If non-zero, the plane group of this visual is one of those 
    ** which  needs to be drawn to in order for a full-screen rendering 
    ** to be guaranteed to be visible.
    */
    Unsgn8	allplanes_member;

    CT	 	lri;		/* Least recently installed cmap */
    CT	 	mri;		/* Most recently installed cmap */
    WID_TABLE	wtable; 	/* Window id management */
    Unsgn16	overload_count;	/* Number of overloaded ct's in the lri list */
} *PER_VISUAL_INFO;


/*
** There are three possible levels of Sunview support provided by the devices of
** OpenWindows.   Which level a device provides depends on the device driver support
** which has been implemented for it and the ability of Sunview binary programs to
** run correctly on the device.   The support may be different for different versions
** of the OS (4.1 and SVR4).  The server uses this information to decide whether
** (through svenv) to permit Sunview binary apps to run, and also to decide whether
** to use the input services of the Sunwindows driver (as opposed to the EVQ driver).
**
** Note: Ideally, this information should be provided by a driver ioctl.   We may want
** to do this in a future release if Sunview Binary Compatibility is still supported
** at that time.
**
** 1) SUNVIEW_INPUT_AND_APPS: Sunview binary programs are allowed to share the desktop
**    with OpenWindows apps within the rules defined by Sunview compatibility mode.
**    In addition, the Sunwindows driver, if asked, will provide input polling for
**    this device.
**
** 2) SUNVIEW_INPUT_ONLY: Sunview binary programs are not allowed to run on the desktop.
**    This is usually because there is a bug or some other condition which would cause
**    undesired behavior which cannot be corrected.   In this case, rather than allowing
**    the programs to run and screw up, we just disallow them.
**    
** 3) SUNVIEW_NOT_SUPPORTED: The Sunwindows driver will not provide input polling
**    for this device.   This is usually because the device driver doesn't supply
**    a kernel pixrect.   Because of this, the Sunwindows driver will refuse to
**    run on that device.   It follows that, because input is not supported, Sunview
**    apps will not run either.
**
** Unless the support level indicates that input may be provided by the Sunwindows driver
** (SUNVIEW_INPUT_AND_APPS or SUNVIEW_INPUT_ONLY) the server will be forced to use 
** the EVQ driver for its input.   This is tantamount to providing -nosunview on the
** command line, but it happens automatically as a result of the limitation of the
** device.   This will impose two (possible) undesirable constraints on the configuration:
**
**	- In this configuration, NONE of devices on a multi-headed desktop will
**	  permit Sunview binary apps to run.   This happens even if a device
**	  (by itself) does allow it.    In other words, with respect to Sunview
**	  input, all devices are constrained by the least capable device.
**
**	- You will still be able to run two desktops using two separate servers,
**	  but you will not be able to connect them using adjacentscreens.
*/

#define SUNVIEW_INPUT_AND_APPS	0
#define SUNVIEW_INPUT_ONLY	1
#define SUNVIEW_NOT_SUPPORTED	2

struct visual_info {
    DIMS	scrsize_pix;
    DIMS	scrsize_mm;
    DIMS	cursor_best_size;
    DIMS	stipple_best_size;
    DIMS 	tile_best_size;
    char	*colorname_path;
    Unsgn8 	preferred_visual;
    Unsgn8	sv_support_level;
    Unsgn8 	nvinfo;
    struct 	per_visual_info *vinfo;
};

/* We put as many attributes as are commonly found on mpg devices in order to
   exploit commonality in the code. Specific devices could always place
   additional data in the private field.
   */

struct sh_mpg {
    unsigned int	buffer_count :4; /* Number of buffers in use */
    WID			wid;		/* The wid object */
    Unsgn8		read_buffer;
    Unsgn8		write_buffer;
    Unsgn8		display_buffer;
    Unsgn8		visual_index;	/* Visual info index into screen vi */
    Unsgn8		flavor;		/* Device specific value */
    Unsgn16		plane_group;	/* the current planegroup */
    int			phys_planegroups; /* current physical planegroups  */
    CT			ct;		/* colormap translation object */
    char		*mpg_info; 	/* MPG info struct for this raster */
    char		*private; 	/* More junk for specific devices */
} ;

#define _SH_MPG
#endif /* _SH_MPG */
