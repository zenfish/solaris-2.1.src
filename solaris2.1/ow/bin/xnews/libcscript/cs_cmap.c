#ident "@(#)cs_cmap.c	24.38 91/12/17 LIBCSCRIPT SMI"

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


/*
 * Cscript routines for handling colormap manipulation
 */

#include        <server/server.h>       /* Server configuration stuff */
#include        <portable/portable.h>
#include        <portable/c_varieties.h>
#include        <server/osi.h>

#include	<X11/X.h>		/* global defines & errors */
#include 	<X11/Xproto.h>
#include	<X11server/misc.h>	/* for MAXSCREENS */
#include 	<X11server/resource.h>	
#include	<cscript/cscript.h>	/* includes colormap info */
#include	"cv_common.h"
#include 	<graphics/sh_GLOBAL.h>	

extern void 	osi_update_colors();

extern int cube_small;				/* Set in nucleus/main.c */

void cs_cmap_cache_invalidate();

#ifdef DEBUG
/* for asserts */
#include	<stdio.h>
#endif


/*
** REMIND: many of the routines in this file assume
** that the output of the hardware LUT's is 8 bits per
** channel.  This is valid for all Sun devices past
** and planned, but may not be valid for stranger devices.
*/


/*
** Initializes the contents of a StaticGray colormap with
** a grayscale ramp from 0 to 255.
**
** If this is the default colormap, the Black and White
** fields of the screen structure get initialized also.
**
** IMPORTANT NOTE: this gray ramp is shifted downward by 1!
*/

static int
cs_cmap_init_StaticGray (cmap)
COLORMAP	cmap;

{
        int	    depth = visual_get_visDepth(cmap->pVisual);
        int	    size = cmap_size(cmap);
        int	    created_here = 0;

	if        (depth == 1) {	
	    unsigned short    zero = 0, ones = (unsigned short)~0;
	    Pixel 	      pixel = 0;

	    /* REMINDDDJ: BW2 only.  Must make device-independent!! */
	    /* 1-bit device */
	    if (AllocColor(cmap, &ones, &ones, &ones, &pixel, SERVER_ID) != Success)
		return 0;
	    assert(pixel == 0);
	    if (AllocColor(cmap, &zero, &zero, &zero, &pixel, SERVER_ID) != Success)
		return 0;
	    assert(pixel == 1);
#ifdef SMC
	} else if (depth >= 4 && depth <= 8) {	
#else /*SMC*/
	} else if (depth == 4 || depth == 8) {	
#endif /*SMC*/
            COLORMAP	smap;
            REF		ccref;

            /* 
	    ** Attach to the colormap a degenerate color cube which is a gray ramp.
	    **
	    ** 4-bit StaticGray: 0 to 15.
	    **
	    ** 8-bit StaticGray: 0 to 255, rotated by -1.
            */

	    /* 
	    ** share the cube of pre-defined rooted StaticGray colormap.  If it
	    ** doesn't exist then we are creating the rooted StaticGray colormap.
	    */
	    if ((smap = staticmaps_get(cmap->pScreen, cmap->pVisual))) {
		ccref = cs_cmap_colcube_ref(smap);
	    } else {
		
		/* create new cube */
		ccref = cs_colcube_create(0, 0, 0, size, size, CS_COLCUBE_BASE_VALUE, 0);
	        if (is_ref_zero(ccref))
	    	    return 0;
		created_here = 1;

		/* calculate tables */
	        if (!cs_colcube_instantiate(ccref)) {
	            decref(ccref);
		    return 0;
	        }

		/* only the one of depth 8 is rotated */
		if (depth == 8)
	            if (!cs_colcube_rotate_ramp(ccref, -1)) {
	                decref(ccref);
		        return 0;
	            }
	    }

	    /* attach ramp to colormap and allocate color cells */
	    if (!cs_cmap_colcube_bind(SERVER_ID, cmap, ccref)) {
		if (created_here) 
	            decref(ccref);
	        return 0;
	    }

        } else {

	    /* invalid depth */
	    return 0;
        }

    return 1;
}


/*
** Possible default StaticColor cube sizes.  Controlled with -cubesize.
*/

typedef struct cube_config {
    int	nred;
    int	ngreen;
    int	nblue;
    int	nagray;
} Cube_config;

static Cube_config cube_configs[] = {
    /* red     green	blue	additional grays */
        5,	 5,      5,          14,		/* small cube */
        5,	 9,      5,          14,		/* large cube */
};

#define CUBE_SMALL_CONFIG	0
#define CUBE_LARGE_CONFIG	1

/* A distinguishing feature of the orphan screen */
extern void    	cs_Noop();
#define screen_is_orphan(screen)\
    ((screen)->InstallColormap == cs_Noop)

/*
** Initializes the contents of a StaticColor colormap with
** allocated cells containing the NeWS color cube and 
** gray pallette.
**
** If this is the default colormap, the Black and White
** fields of the screen structure get initialized also.
**
** Returns 1 on success, 0 on failure.
**
** NOTE: this is called to initialize both rooted and orphan
** StaticColor maps.
*/

int
cs_cmap_init_StaticColor (cmap)
COLORMAP	cmap;

{
    int	    depth = visual_get_visDepth(cmap->pVisual);
    int	    size = cmap_size(cmap);
    int	    created_here = 0;

    if        (depth == 8) {
        COLORMAP	somap;
        SCREENINFO	pScreen = cmap->pScreen;
        REF		ccref;
	int            	i;
	Entry		*pent;

        /* 
	** 8-bit StaticColor 
	** 
        ** Use the cube format of the predefined StaticColor map.
	**
	** If this is the first StaticColor map we are creating, attach to the 
	** colormap a new color cube whose size is determined by the -cubesize 
        ** command line option.  Otherwise, use the same cube as the first
        ** that was created.
        */

	/* 
	** Try to share the cube of the predefined orphan StaticColor colormap.  
        **
	** REMINDDJ: this code relies on the fact that orphan colormaps are
	** initialized first.
	*/
        if (!screen_is_orphan(pScreen)) {
	    somap = staticmaps_get(cs_orphanscreen(), cmap->pVisual);
	    assert(somap);
	    ccref = cs_cmap_colcube_ref(somap);
	} else if (somap = staticmaps_get(pScreen, cmap->pVisual)) {
	    ccref = cs_cmap_colcube_ref(somap);
        } else {
            Cube_config		*cfg;  
	        
            /* determine which default configuration to use */
	    cfg = cube_configs + (cube_small ? CUBE_SMALL_CONFIG : CUBE_LARGE_CONFIG);

	    /* save room for black override at the top */
	    ccref = cs_colcube_create(cfg->nred, cfg->ngreen, cfg->nblue, 
				         cfg->nagray, size, CS_COLCUBE_BASE_OFFSET, -1); 
 	    if (is_ref_zero(ccref))
	       return 0;
	    created_here = 1;

	    cs_colcube_override_black(ccref, size-1);

	    /* calculate tables */
	    if (!cs_colcube_instantiate(ccref)) {
	        decref(ccref);
	        return 0;
	    }
	}

	/* attach cube to colormap and allocate color cells */
	if (!cs_cmap_colcube_bind(SERVER_ID, cmap, ccref)) {
	    if (created_here)
	        decref(ccref);
	    return 0;
	}
	
	/*
	** Optimization Note:
        **
        ** Initialize the contents of unallocated entries to be 
	** alternating black/white in order to preserve equality
	** comparison between this colormap and that of rasterfiles 
	** dumped under old servers.  This is necessary because the Sun 
	** rasterfile format doesn't contain colormap allocation 
        ** information.  
	**
        ** White is placed in even locations, Black is placed in odd locations.
	**
	** What we are doing here is merely an optimization.  The worst 
	** that  can happen is that the 'imagecanvas' will not use the 
	** slower imagescale() code instead of the faster copyarea(), in 
	** places where it doesn't have to.
	*/		    
	for (i = 0, pent = cmap->red; i < size; i++, pent++) {
	    if (cmap->red[i].refcnt == 0) {	/* unallocated */
		int	level = ((i & 0x1) == 0) ? color_8to16(0xff) : 0;

                pent->co.local.red     = level;
        	pent->co.local.green   = level;
        	pent->co.local.blue    = level;
	    }	    
	}

#ifdef SMC
    } else if (depth >= 4) {
#else /*SMC*/
    } else if (depth == 4) {
#endif /*SMC*/

	/* 
	** 4-bit StaticColor
	**
	** Use VGA-compatible palette of colors.
	**
	** Note: VGA only has 6-bit DACs.
	*/

#define BLACK	color_8to16(0)			/* pure black */
#define GRAY33	color_8to16(0x55)		/* 1/3 gray */
#define GRAY66	color_8to16(0xaa)		/* 2/3 gray */
#define WHITE	color_8to16(0xff)		/* pure white */

	unsigned short 	    red, green, blue;
	Pixel       	    pixel;

	static struct rgbcolor {
	    unsigned short	red, green, blue;
	} *pal, vga_palette [] = {
	    /* red	green	    blue */	
	    BLACK, 	BLACK, 	    BLACK,		/* black */
	    BLACK, 	BLACK, 	    GRAY66,		/* blue */
	    BLACK, 	GRAY66,     BLACK,		/* green */
	    BLACK, 	GRAY66,     GRAY66,		/* cyan */
	    GRAY66, 	BLACK, 	    BLACK,		/* red */
	    GRAY66, 	BLACK, 	    GRAY66,		/* magenta */
	    GRAY66, 	GRAY33,     BLACK,		/* brown */
	    GRAY66, 	GRAY66,     GRAY66,		/* lightgray */
	    GRAY33, 	GRAY33,     GRAY33,		/* darkgray */
	    GRAY33, 	GRAY33,     WHITE,		/* lightblue */
	    GRAY33, 	WHITE, 	    GRAY33,		/* lightgreen */
	    GRAY33, 	WHITE, 	    WHITE,		/* lightcyan */
	    WHITE, 	GRAY33,     GRAY33,		/* lightred */
	    WHITE, 	GRAY33,     WHITE,		/* lightmagenta */
	    WHITE, 	WHITE, 	    GRAY33,		/* yellow */
	    WHITE, 	WHITE, 	    WHITE,		/* white */
	};

#ifdef SMC
	assert(size >= sizeof(vga_palette) / sizeof(struct rgbcolor));
#else /*SMC*/
	assert(size == sizeof(vga_palette) / sizeof(struct rgbcolor));
#endif /*SMC*/

        for (pixel = 0, pal = vga_palette; pixel < size; pixel++, pal++) {
	    red   = pal->red;
	    green = pal->green;
	    blue  = pal->blue;
            if (AllocColor(cmap, &red, &green, &blue, &pixel, SERVER_ID) 
			!= Success)
	        return 0;
	}

    } else {
	/* invalid depth */
	return 0;
    }

    return 1;
}


/*
** Initializes the contents of a TrueColor colormap to 
** linear ramps from 0 to 255 in each primary.
**
** If this is the default colormap, the Black and White
** fields of the screen structure get initialized also.
*/

int
cs_cmap_init_TrueColor (cmap)
COLORMAP	cmap;

{
	int 	    i, size = cmap_size(cmap);
	unsigned short 	    red, green, blue;
	Pixel       	    pixel = 0;

	for (i = 0; i < size; i++) {
		red = green = blue = color_8to16(i);
	        if (AllocColor(cmap, &red, &green, &blue, &pixel, SERVER_ID) 
			!= Success)
		    return 0;
	}

        return 1;
}


#ifdef NOTYET
/*
**
** REMINDDJ: not currently being used.  It may be useful for
** implementing cube shifting in dynamic maps at a later time.
**
** Locates the first pixel allocated in the colormap by searching
** in the given direction.
**
** Returns 1 if found, 0 if no pixels are allocated.
**
** REMINDDDJ: not implementing direct cases because this is
** currently ony used by the color cube routines, which only
** use indexed colormaps.
*/

int
cs_cmap_find_first_allocated (cmap, pixel, upwards)
COLORMAP	cmap;
Pixel		*pixel;
int		upwards;

{
    EntryPtr	pent, last;

    if (direct_color_visual(cmap->pVisual))
	assert(0);

    if (!cmap->freeRed)    
        return (0);

    *pixel = upwards ? 0 : (cmap_size(cmap) - 1);
    pent  = cmap->red + *pixel;
    last  = cmap->red + (upwards ? (cmap_size(cmap) - 1) : 0);

    do {
	if (!pent->refcnt)
	    return (1);
    } while ((upwards && pent <= last) ||
	     (!upwards && pent >= last));

    /* should never get here */
    assert(0);
}
#endif NOTYET


Pixel
cs_cmap_find_pixel (cmap, rgb)
COLORMAP	cmap;
xrgb		*rgb;

{
    extern Pixel	FindBestPixel();
    VISUAL		pVisual	= cmap->pVisual;
    int			entries = pVisual->ColormapEntries;
    
    /* static colormap: white and black are already allocated */
    switch (cmap->class) {

    case StaticColor:
    case StaticGray:
        /* Look up all three components in the same cmap */
    	return FindBestPixel(cmap, cmap->red, entries, rgb, PSEUDOMAP);

    case TrueColor: {
	Pixel	pixR, pixG, pixB;

	/* Look up each component in its own map, then OR them together */
	pixR = FindBestPixel(cmap, cmap->red, entries, rgb, REDMAP);
	pixG = FindBestPixel(cmap, cmap->green, entries, rgb, GREENMAP);
	pixB = FindBestPixel(cmap, cmap->blue, entries, rgb, BLUEMAP);
	return  (pixR << pVisual->offsetRed)   |
		(pixG << pVisual->offsetGreen) |
		(pixB << pVisual->offsetBlue);
    }

    }
    
    /*NOTREACHED*/
    assert(0);
}


/*
** Locates a black and white pixel in the colormap.  If the
** colormap has a color cube, these pixels will be the
** special black and white for the color cube.
*/

void
cs_cmap_find_blackwhite (cmap, bpix, wpix)
COLORMAP    cmap;
Pixel	    *bpix;
Pixel	    *wpix;

{
    static xrgb black_rgb = { 0,  0,  0 };
    static xrgb white_rgb = {(CARD16) ~0, (CARD16) ~0, (CARD16) ~0};

    *bpix = cs_cmap_find_pixel(cmap, &black_rgb);
    *wpix = cs_cmap_find_pixel(cmap, &white_rgb);
}



/*
** Initializes the default colormap of the screen (creating
** if necessary).
*/

int
cs_cmap_init_default (pScreen)
SCREENINFO	pScreen;

{
    COLORMAP		cmap;
    
    if (dynamic_visual(pScreen->pRootVisual)) {
        /* dynamic case: create a new colormap */
        if (CreateColormap(FakeClientID(SERVER_ID), pScreen, pScreen->pRootVisual,
		&cmap,  AllocNone, SERVER_ID) != Success)
	    return 0;
        cmap->flags |= PredefinedColormap;
    } else {
        /* static case: use existing one from staticmap store */
	cmap = staticmaps_get(pScreen, pScreen->pRootVisual);
	assert(cmap);
    }

    /* designate it the default */
    cmap->flags |= IsDefault;

    if (dynamic_visual(pScreen->pRootVisual)) {
        unsigned short	zero = 0, ones = (unsigned short)~0;

	/* dynamic colormap: need to allocate predefined white and black pixels */
        cmap->flags |= BeingCreated;
        if ((AllocColor(cmap, &ones, &ones, &ones, &(pScreen->whitePixel), SERVER_ID) 
       	       != Success) ||
    	    (AllocColor(cmap, &zero, &zero, &zero, &(pScreen->blackPixel), SERVER_ID) 
       	       != Success)) {
	    FreeColormap(cmap, cmap->mid);
    	    return 0;
        }
        cmap->flags &= ~BeingCreated;

    } else {

	/* static colormap: black and white are already allocated */
	cs_cmap_find_blackwhite(cmap, &pScreen->blackPixel, &pScreen->whitePixel);
    }

    /*
    ** Install the default colormap
    **
    ** Note: this is only to set the install status of the colormap.
    ** No contents are actually loaded because screen->ospriv is
    ** still NULL.
    */
    (*pScreen->InstallColormap)(cmap);

    pScreen->defaultmap = cmap;

    return 1;
}


/*
** Callback procedure called by Shapes whenever the contents
** of a hardware colormap get loaded.  The 'colormap' argument
** is the value of the CT_COLORMAP attribute of the CT bound to 
** that HW colormap.  The 'cmap' argument is the Shapes
** object which corresponds to the loaded hardware colormap.
**
** This routine refreshes the cursor colors if the hardware
** colormap bound to the current cursor window has been loaded.
** This is necessary for devices with indexed color cursors.
** For these types of devices, the cursor color is represented
** by a pixel value which depends on the values in the hardware
** colormap.  Since the cursor color displayed is only the
** best approximation to the requested colors achievable
** within the hardware colormap, each time the hardware colormap 
** values change we have an opportunity to improve the 
** match between the requested and actual cursor colors.
**
** This will have no effect on non-indexed color cursor devices.
*/

/*ARGSUSED*/
void
cs_cmap_notify_load (ct, colormap, cmap)
CT	ct;
void 	*colormap;
CMAP	cmap;

{
    extern CURSOR	TheCursor;
    RASTER		ras;

    if (!TheCursor)
	return;

    if (!(ras = Get_Cursor(TheCursor->cursor, CURS_RASTER)))
	return;

    /* 
    ** If the colormap that got loaded was the same colormap
    ** as the raster that the cursor is currently in, then we 
    ** may need to refresh the cursor colors.
    */   	
    if (cmap == Get_Raster(ras, RAS_CMAP))
	cv_setTheCursorColor();
}


/*
** This function sends a colormap notify event for the appropriate
** canvas or canvases.  It is a call-back procedure called by Shapes 
** whenever the installation status of a colormap CT changes.   The 
** 'colormap' returned is the CT_CMAP attribute.  
**
** 'installed' indicates whether the colormap is newly installed or 
** not (i.e. newly uninstalled).
**
** For single hardware colormap devices, the are no rasters associated
** with the CT (for performance reasons), so we must recursively 
** traverse the entire window tree in order to determine which canvases
** to send out events for.  In this case, the cv argument is NULL.
**
** For multiple hardware colormap devices, this function is called once
** for every raster bound to the CT. The 'cv' returned is the canvas passed 
** to Bind_Raster_Ct() when the canvas raster is bound to the CT.
*/

static void
cs_cmap_notify_instchange (ct, cmap, cv)
CT		ct;
COLORMAP 	cmap;
RCANVAS		cv;


{
    extern void (*cv_enqueueColormapEvent)();
    extern int  TellGainedMap(), TellLostMap();
    int		installed = Get_Ct(ct, CT_INSTALLED);

    if (Get_Ct(ct, CT_RAS_NEEDS_BINDING)) {
        (*cv_enqueueColormapEvent) (cv, cmap->mid, FALSE, 
		    installed ? ColormapInstalled
			      : ColormapUninstalled);
    } else {
	(void)WalkTree(cmap->pScreen, 
		       installed ? TellGainedMap : TellLostMap, 
		       &cmap->mid);
    }
}


/*
** Server-dependent portion of colormap creation.
**
** The following is performed:
**
**	1. Creates the private data structure, in which X11/NeWS
** 	   server-specific information is stored.
**
**	2. Creates the colormap translation object.
**
** 	3. Initializes the colormap contents depending on 
**	   the visual class.  This may allocate some cells.
**
** This order is REQUIRED.
**
** Returns 0 if cannot initialize, 1 otherwise.
*/

int
cs_create_cmap (cmap)
COLORMAP	cmap;

{
	/* initialize implementation private data */
	{ Xnews_cmap_priv *priv;

	  if (!(priv = (Xnews_cmap_priv *) palloc(NO_POOL, sizeof(Xnews_cmap_priv))))
		return 0;
	  memset(priv, (char)0, sizeof(Xnews_cmap_priv));
	  cmap->devPriv = (unsigned char *) priv;
	}

        /*
        ** Initialize colormap translation (CT) object.  This object acts as a binder
	** between this software colormap and a hardware colormap.   There
	** is a unique CT object for every software colormap.
        **
        ** FIXME: OPTIMIZATION: if cmap class is static, share ct of any 
	** equivalent static map which may be defined.  This can be done
	** because the contents of static maps are fixed, and it reduces
	** colormap flashing between static map windows by forcing them
	** to always use the same hardware colormap.
	*/
        if (!(cs_cmap_ct(cmap) = Create_Ct(cmap->pScreen->display, 
					cmap->pVisual->vindex))) {
           pfree(cs_cmap_priv(cmap));
	   return 0;
        }
        Set_Ct(cs_cmap_ct(cmap), CT_COLORMAP, (void *)cmap);

	/* put in the initial contents */
	switch (visual_get_class(cmap->pVisual)) {

	case StaticGray:
		return cs_cmap_init_StaticGray(cmap);
	
	case StaticColor:
		return cs_cmap_init_StaticColor(cmap);

	case TrueColor:
		return cs_cmap_init_TrueColor(cmap);

	case GrayScale:
	case PseudoColor:
	case DirectColor:
		/* no initialization necessary */
		break;
	}

	return 1;
}


/*
** Server-dependent portion of colormap destruction.
*/

void
cs_destroy_cmap (cmap)
COLORMAP	cmap;

{
    /* free any cached colors */
    if (cs_cmap_priv(cmap)->color_cache)
	pfree(cs_cmap_priv(cmap)->color_cache);

    /* if colormap was grabbed, Destroy_Ct will ungrab it. */

    if (cs_cmap_ct(cmap))
        Destroy_Ct(cs_cmap_ct(cmap));

    /* free private data */
    pfree(cs_cmap_priv(cmap));
}


/*
** Server-dependent colormap installation.
*/

void
cs_install_cmap (cmap)
    COLORMAP    cmap;
{
    CT      ct = cs_cmap_ct(cmap);
    int	    was_installed = Get_Ct(ct, CT_INSTALLED);

    /* 
    ** If the colormap is installed, then the values in the ct
    ** are guaranteed to be correct.  This is because any request
    ** which changes the values in the software colormap also 
    ** updates the ct when it is installed.
    */
    if (!was_installed) {

        /* NOTE: THE LOCK MUST BE RELEASED BELOW */
        colormap_grab_locksync(cmap);

        /* refresh ct with latest colormap contents */
        osi_update_colors(cmap);

    }
      
    /* 
    ** Make cmap the most recently installed by moving it to the head of the 
    ** installed list.  If not already installed, assign a new hw cmap and 
    ** load the values into it.
    */
    Install_Ct(ct);

    /*
    ** Note: if the installed status changes as a result of the above 
    ** Install_Ct, cs_cmap_notify_instchange() will be automatically 
    ** invoked, which will cause the appropriate ColormapNotify event(s) 
    ** to be sent out.
    */

    /* NOTE: HERE IS WHERE THE LOCK IS RELEASED */
    if (!was_installed)
        colormap_grab_unlock(cmap);
}


/* 
** Reload into hardware if installed, but don't alter
** the installation status.  This routine works both
** with rooted and orphan colormaps.  For orphan colormaps
** it is a no-op.
**
** REMINDDDJ: this routine doesn't have do worry about
** the colormap grabber because it presently is only
** called from the color cube operators, which cannot be
** applied to a grabbed colormap.  Should a new caller
** be created, the design should be revisited.
*/

void
cs_reload_cmap (cmap)
    COLORMAP    cmap;

{
    CT	ct = cs_cmap_ct(cmap);

    /* do nothing if map is already installed */
    if (!ct || !Get_Ct(ct, CT_INSTALLED))
	return;

    /* load new hardware colormap contents */
    osi_update_colors(cmap);
}


/*
** Server-dependent colormap deinstallation.
*/

void
cs_uninstall_cmap(cmap)
    COLORMAP    cmap;
{
    CT ct = cs_cmap_ct(cmap);

    /* do nothing if map is already not installed */
    if (!Get_Ct(ct, CT_INSTALLED))
	return;

    /* 
    ** Remove from installed list.  Note: this may implicitly
    ** install ("unbump") a colormap which was previously implicitly
    ** installed ("bumped").
    */
    Uninstall_Ct(ct);

    /*
    ** Note: the Uninstall_Ct above will automatically invoke 
    ** cs_cmap_notify_instchange() which will cause the appropriate 
    ** ColormapNotify events to be sent out.
    */
}



/*
** Maps the given direct color to a pixel using the given colormap.
** The pixel chosen is the one which has the color closest to
** the given color 
**
** For colormaps which have a color cube in them, the color cube
** inverse tables are used to map the RGB to a pixel.
** 
** For colormaps which do not have a color cube, or if 'use_cube' is false,
** a linear search ** for the closest is performed, using linear distance in a 
** uniform complete, color space as the measure of closeness.
*/

static REF    OneBit_StaticGray_Ramp;

Pixel
cs_cmap_color_to_pixel (cmap, red, green, blue)
COLORMAP 	   cmap;
int		   red, green, blue;

{
    extern Pixel FindBestPixel();
    short    	class;
    Pixel    	pixel;
    xrgb     	rgb;
    Color_cube	*cc = NULL;

    /* if no cmap, choose arbitrary pixel value */
    if (!cmap) 
	return (Pixel) 0;

    class = cmap->class;
    cc = cs_cmap_colcube(cmap);

    /* 
    ** Halftoning on 1-bit (bitonal) devices is implemented by storing the value
    ** passed to 'setgray' as an 8-bit gray level in the context.   At
    ** render time, this level is then used to halftone to bitonal.
    **
    ** To make this compatible with the rest of the color cube code, the
    ** 1-bit StaticGray colormap is bound to an 8-bit linear grayscale ramp.
    **
    ** There are probably better ways to implement this, but this is the
    ** most expeditious.
    */
    if (class == StaticGray &&
        visual_get_visDepth(cmap->pVisual) == 1)
	    cc = colcube_ref(OneBit_StaticGray_Ramp);
    
    /* use color cube for optimization, if one exists */
    if (cc) {
	if (gray_visual(cmap->pVisual) || (cc->color_size == 0))
	    pixel = cs_colcube_color_to_graypixel(cc, red, green, blue);
	else {
	    Pixel       graypixel;
	    float	dr,
	                dg,
	                db;
	    double	diffgray,
	                diffcolor;

	    pixel = cs_colcube_color_to_pixel(cc, red, green, blue);
	    dr = (float) color_8to16(red) - cmap->red[pixel].co.local.red;
	    diffcolor = dr * dr;
	    dg = (float) color_8to16(green) - cmap->red[pixel].co.local.green;
	    diffcolor += dg * dg;
	    db = (float) color_8to16(blue) - cmap->red[pixel].co.local.blue;
	    diffcolor += db * db;
	    if (diffcolor != 0.0) {
	    	graypixel = cs_colcube_color_to_graypixel(cc, red, green, blue);
		dr = (float) color_8to16(red) -
		    cmap->red[graypixel].co.local.red;
	        diffgray = dr * dr;
		dg = (float) color_8to16(green) -
		    cmap->red[graypixel].co.local.green;
	        diffgray += dg * dg;
		db = (float) color_8to16(blue) -
		    cmap->red[graypixel].co.local.blue;
	        diffgray += db * db;
		if (diffgray < diffcolor)
		    pixel = graypixel;
	    }
	}
    } else {

	/* otherwise, perform a search */
	switch (class) {

	case StaticGray:
	case StaticColor:
	    rgb.red = color_8to16(red);
	    rgb.green = color_8to16(green);
	    rgb.blue = color_8to16(blue);
	    pixel = FindBestPixel(cmap, cmap->red, cmap_size(cmap), &rgb, PSEUDOMAP);
	    break;

	case GrayScale:
	case PseudoColor:
	    rgb.red = color_8to16(red);
	    rgb.green = color_8to16(green);
	    rgb.blue = color_8to16(blue);
	    if (!FindBestROPixel(cmap, cmap->red, cmap_size(cmap), &rgb, PSEUDOMAP,
				 &pixel))
		/*
		 * REMINDDDJ: for now, choose an arbitrary pixel value on
		 * failure
		 */
		pixel = 0;

	    break;

	case TrueColor:
	    pixel = CMAPdirect(cmap->pVisual, red, green, blue);
	    break;

	case DirectColor:{
		Pixel       pixR,
		            pixG,
		            pixB;

		rgb.red = color_8to16(red);
		rgb.green = color_8to16(green);
		rgb.blue = color_8to16(blue);
		/*
		 * REMINDDDJ: for now choose an arbitrary pixel value if can't
		 * find a read-only pixel
		 */
		if (!FindBestROPixel(cmap, cmap->red, cmap_size(cmap), &rgb, REDMAP, &pixR))
		    pixR = 0;
		if (!FindBestROPixel(cmap, cmap->green, cmap_size(cmap), &rgb, GREENMAP, &pixG))
		    pixG = 0;
		if (!FindBestROPixel(cmap, cmap->blue, cmap_size(cmap), &rgb, BLUEMAP, &pixB))
		    pixB = 0;
		pixel = CMAPdirect(cmap->pVisual, pixR, pixG, pixB);
		break;
	    }
	}
    }
    return pixel;
}


/*
** Returns a list and count of the software colormaps which
** are currently installed in a hardware colormap.
*/

int
cs_cmap_find_installed (pScreen, ncmaps, cmaps)
SCREENINFO	pScreen;
int		*ncmaps;
COLORMAP	*cmaps;


{
    RASTER		scrras = pScreen->display;
    VISUAL_INFO 	vinfo;
    CT			ct;
    int			i;
    PER_VISUAL_INFO	pvi;

    vinfo = (VISUAL_INFO)Get_Raster(scrras, RAS_VISUAL_INFO);
    assert(vinfo);

    if (vinfo->nvinfo == 1) {

        /* 
	** A single plane group device should only have one installed 
	** colormap at a time.
	*/
	assert(vinfo->vinfo->number_hwcmaps <= 1);

        ct = vinfo->vinfo->mri;
        if (!ct || !Get_Ct(ct, CT_INSTALLED)) {
            *ncmaps = 0;
	    return (0);
	}    

        *ncmaps = 1;
	*cmaps = (COLORMAP) Get_Ct(ct, CT_COLORMAP);
	assert(*cmaps);
        
	return (1);
    }    

    /*
    ** For multiple plane group devices, we must run through
    ** the installed list for each plane group.
    **
    ** Note: one subtlety of the CT installation is that a
    ** CT may be on the installed list and not be actually
    ** be installed.  Thus, we must check the CT_INSTALLED
    ** status to make sure.
    */
    { int maxmaps = pScreen->maxInstalledCmaps;

      *ncmaps = 0;
      for (i = 0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
	for (ct = pvi->mri; ct; ct = ct->CT_lri) {
            if (Get_Ct(ct, CT_INSTALLED)) {
		if (++(*ncmaps) > maxmaps)
			assert(0); /* should never happen */
	        *cmaps = (COLORMAP) Get_Ct(ct, CT_COLORMAP);
	        assert(*cmaps);
		cmaps++;
	    }
	}
      }    
    }

    return (1);
}



/*
** Server-dependent function to return list of installed colormap XIDs 
** for given screen.  
**
** 'maps' is a pointer to an array with enough space to hold
** screen->maxInstalledCmaps XIDs.  
**
** The return value of this function is the number of colormaps
** which are actually installed into hardware colormaps.
*/

int
cs_list_installed_cmaps (pScreen, mids)
SCREENINFO 	pScreen;
Colormap 	*mids;	/* XID */

{
    int		ncmaps, i;
    Colormap	*mid;
    COLORMAP	*pcmap;
    COLORMAP	*cmaps = (COLORMAP *) ALLOCATE_LOCAL(pScreen->maxInstalledCmaps *
					 sizeof(COLORMAP));

    if (!cmaps)
	return 0;

    if (!cs_cmap_find_installed(pScreen, &ncmaps, cmaps)) {
	DEALLOCATE_LOCAL(cmaps);
	return 0;
    }

    assert(ncmaps <= pScreen->maxInstalledCmaps);
    for (i = 0, pcmap = cmaps, mid = mids; i < ncmaps; i++, pcmap++, mid++)
	*mid = (*pcmap)->mid;

    DEALLOCATE_LOCAL(cmaps);

    return ncmaps;
}


/*
** Server-dependent portion of storing colors into a colormap.
** This routine makes sure the hardware colormap reflects 
** this change if the colormap is currently installed.
**
** REMINDDDJ: this routine is currently inefficient.  It
** updates all of the colormap entries even if only one
** changed.
*/

/* ARGSUSED */
void
cs_store_colors(cmap, count, items)
    COLORMAP	cmap;
    int         	count;
    CITEM      		*items;
{
    /* 
    ** Inform hardware and lower software levels of updates to colormap.
    **
    ** OPTIMIZATION: We don't bother updating the CT and hardware colormap
    ** during colormap creation because the CT cannot be installed at that
    ** point.  
    */
    if (!(cmap->flags & BeingCreated))
        osi_update_colors(cmap);

    /* 
    ** cmap contents may have changed -- invalidate current 
    ** colors cache.
    */
    cs_cmap_cache_invalidate(cmap);	
}


/* implicitly load static map entries for unallocated default map entries */
int favor_news_cube = 0;


/*
** Two colormaps are "compatible" if they have the same visual depth
** number of colormap entries, and are both either direct or not direct.
*/
#define CMAPS_COMPATIBLE(cmap1, cmap2)\
    (((cmap1)->pVisual->ColormapEntries == (cmap2)->pVisual->ColormapEntries) && \
     ((cmap1)->pVisual->visDepth == (cmap2)->pVisual->visDepth) && \
     (direct_color_visual((cmap1)->pVisual) == direct_color_visual((cmap2)->pVisual)))

/*
** Determines what colors should be stuffed into the hardware colormap.
** The basis for the decision is the given software colormap.
** For every unallocated cell in this colormap, an attempt is
** made to find an allocated cell in some other colormap (default and
** or possibly the static map).  If an allocated cell is found in
** one of these maps, the allocated flag for it is set to true.
** If no appropriate allocated cell is found, the allocated flag is
** set to false.  The intention is that the contents of the hardware
** colormap remain the same (i.e. remain "stale") for unallocated cells
** so as not not gratuitously replace colormap cells with garbage.
**
** For indexed color maps (StaticGray, GrayScale, StaticColor,
** PseudoColor), the length of the 'allocated' array is expected
** to be cmap_size(cmap).  This is because allocations are recorded
** on a per-pixel basis for these types of colormaps.
**
** For direct color maps (TrueColor, DirectColor), the length of
** 'allocated' is expected to be 3 * cmap_size(cmap).  This
** is because, for these types of colormaps, allocates are recorded
** on a per-pixel AND per-channel basis.
**
** In addition to resolving unallocated cells, the color values in
** the software colormap are transformed from X11 16-bit intensity space
** into 8-bit hardware intensity space.  This transformation simply
** throws away the LSB.
*/

int
cs_cmap_resolve_contents (screen, cmap, red, green, blue, allocated)
SCREENINFO screen;
COLORMAP   	cmap;
unsigned char 	*red, *green, *blue;
unsigned char	*allocated;

{
	int    		i, size=cmap_size(cmap);
	unsigned char 	*r = red;
	unsigned char 	*g = green;
	unsigned char 	*b = blue;
        unsigned char	*a;
	COLORMAP 		dmap = cmap->pScreen->defaultmap;

	/*
        ** If an entry in the map-to-load is not allocated,
        ** search the following (in order) to find an allocated
	** entry which can be loaded:
	** 
	**	1) the default colormap
	**	2) the static colormap  (if -favorstatic)
	**	3) the static global tables (always allocated)
	*/
	
	if ((cmap->class | DynamicClass) == DirectColor) {
	
	    /* For TrueColor and DirectColor */
	    for (i = 3 * size, a = allocated; --i >= 0; *a++ = 0 );
	    a = allocated;

	    /* red channel */
	    for (i = 0; i < size; i++, r++, a++) {
		if (cmap->red[i].refcnt) {
			get_cmap_entry_direct_8(cmap, i, red, *r);		
			*a = 1;
			continue;
		} 
	
		/* next, try to get from the default map */
		if (dmap && (dmap->class == cmap->class) && dmap->red[i].refcnt) {
			get_cmap_entry_direct_8(dmap, i, red, *r);		
			*a = 1;
			continue;
		} 
	
		/* Note: no static map entries favored */
		/* NOTREACHED */
	    }

	    /* green channel */
	    for (i = 0; i < size; i++, g++, a++) {
		if (cmap->green[i].refcnt) {
			get_cmap_entry_direct_8(cmap, i, green, *g);		
			*a = 1;
			continue;
		} 
	
		/* next, try to get from the default map */
		if (dmap && (dmap->class == cmap->class) && dmap->red[i].refcnt) {
			get_cmap_entry_direct_8(dmap, i, green, *g);		
			*a = 1;
			continue;
		} 
	
		/* Note: no static map entries favored */
		/* NOTREACHED */
	    }


	    /* blue channel */
	    for (i = 0; i < size; i++, b++, a++) {
		if (cmap->blue[i].refcnt) {
			get_cmap_entry_direct_8(cmap, i, blue, *b);		
			*a = 1;
			continue;
		} 
	
		/* next, try to get from the default map */
		if (dmap && (dmap->class == cmap->class) && dmap->red[i].refcnt) {
			get_cmap_entry_direct_8(dmap, i, blue, *b);		
			*a = 1;
			continue;
		} 
	
		/* Note: no static map entries favored */
		/* NOTREACHED */
	    }

	} else {
	    COLORMAP 	smap;
	    int			dmap_compat = 0;

	    /* For StaticGray, StaticColor, GrayScale, PseudoColor */
	    for (i = size, a = allocated; --i >= 0; *a++ = 0 );
    	    a = allocated;

	    if (dmap)
                dmap_compat = CMAPS_COMPATIBLE(cmap, dmap);

	    if (favor_news_cube) 
		smap = staticmaps_get_default(screen, cmap->pVisual->visDepth);

	    for (i = 0; i < size; i++, r++, g++, b++, a++) {

		/* 
		** first try to get from the map we are trying to load 
		*/
		if (cmap->red[i].refcnt) {
			get_cmap_entry_indexed_8(cmap, i, *r, *g, *b);		
			*a = 1;
			continue;
		} 
	
		/* next, try to get from the default map */
		if (dmap && dmap_compat && dmap->red[i].refcnt) {
			get_cmap_entry_indexed_8(dmap, i, *r, *g, *b);		
			*a = 1;
			continue;
		} 
	
		/* next, possibly try to get from the static map */
		if (favor_news_cube && smap && smap->red[i].refcnt) {
			get_cmap_entry_indexed_8(smap, i, *r, *g, *b);		
			*a = 1;
			continue;
		}
	    }	   
	}
}


/*
** Invalidate contents of colormap current colors cache.
*/

void
cs_cmap_cache_invalidate (cmap)
COLORMAP	cmap;

{
	Xnews_cmap_priv 	*priv = cs_cmap_priv(cmap);
	
	assert(priv);
	if (!priv->color_cache)
	    return;

	pfree(priv->color_cache);
	priv->color_cache = NULL;
}


/*
** Now that XNeWS colormaps support "shared colors" (i.e. DirectColor
** emulation using an indexed colormap), the basic repository for the
** color information in a colormap can now potentially be very complicated.
** To prepare the color lists used in NeWS imaging, we should technically
** always use QueryColors().  This routine handles the complexities of
** shared colors.
**
** Unfortunately, QueryColors() is slower than simply grabbing the color list 
** and running with it.  To make this more acceptable, we notice that
** the colormaps typically involved in NeWS imaging operations are fairly
** static--they don't change much over time.  There is rarely any color cell
** allocation or deallocation going on for these colormaps.
**
** This suggests that we can keep from losing performance by caching the
** results of QueryColors() in a format suitable for NeWS imaging.
** Whenever we make a change to the colormap which changes it's values,
** we need to update the cache.
**
** To save on space, we lazily evaluate the cache.  That is to say, we
** avoid updating it until we need the information for an imaging operation.
** Thus, if a colormap is never involved in an imaging operation, we
** don't pay for the extra space.
**
** For orphan colormaps (e.g. created by 'readcanvas') we evaluate the
** cache at creation time, because this type of canvas is typically
** used as the source of an imaging operation anyway, so it's worth
** the extra space.
*/

COLORLIST *
cs_cmap_cache_current_colors (cmap)
COLORMAP	cmap;

{
	Xnews_cmap_priv	*priv = cs_cmap_priv(cmap);
	int			i, size = cmap_size(cmap);
	Pixel			*pixels, *p;
	COLORLIST_ENT		*cle;
	xrgb			*rgb, *cp;

	/* invalidate any existing cache */
	cs_cmap_cache_invalidate(cmap);

	rgb = (xrgb *) ALLOCATE_LOCAL(size * sizeof(xrgb));
	pixels = (Pixel *) ALLOCATE_LOCAL(size * sizeof(Pixel));

	/* fetch the current colors for the entire colormap */
        if ((cmap->class | DynamicClass) == DirectColor) {
	    VISUAL pVisual = cmap->pVisual;

	    /* direct colormap */
	    for (i = 0, p = pixels; i < size; i++, p++)
		*p = (i<<pVisual->offsetBlue)  |
		     (i<<pVisual->offsetGreen) |
		     (i<<pVisual->offsetRed);

        } else {

	    /* indexed colormap */
	    for (i = 0, p = pixels; i < size; i++, p++)
		*p = i;

	}
	QueryColors(cmap, size, pixels, rgb);

	/* create a new cache */
	priv->color_cache = (COLORLIST *) palloc(NO_POOL, COLORLIST_SIZE(size));
	priv->color_cache->length = size;

	/* put the colors in the cache */
	cle = priv->color_cache->color;
	for (i = 0, cp = rgb; i < size; i++, cp++, cle++) {
		cle->red   = color_16to8(cp->red);
		cle->green = color_16to8(cp->green);
		cle->blue  = color_16to8(cp->blue);
	}		

	DEALLOCATE_LOCAL(pixels);
	DEALLOCATE_LOCAL(rgb);

	/* return the colors just cached */
	return priv->color_cache;
}


/*
** Compares two colormaps for equality.  1 is returned
** if they are equal, 0 otherwise.
*/

int
cs_equals_cmap (cmap1, cmap2)
COLORMAP    cmap1, cmap2;

{
    COLORLIST     *clist1, *clist2;
    COLORLIST_ENT *ce1, *ce2;
    int           n;

    /* Trivial cases */
    if (cmap1 == cmap2)
	return 1;
    if (!cmap1 || !cmap2)
	return 1;
    
    /* Cache current colors into simpler form */
    clist1 = cs_cmap_get_colorlist(cmap1);
    clist2 = cs_cmap_get_colorlist(cmap2);

    if (clist1->length != clist2->length)
	return 0;

    ce1 = clist1->color;
    ce2 = clist2->color;
    n = clist1->length;
    while (--n >= 0) {
        if (ce1->red != ce2->red 	|| 
	    ce1->green != ce2->green	||
	    ce1->blue != ce2->blue)
		break;
        ce1++;
        ce2++;
    }

    return (n < 0);
}


/*
** Same as cs_equals_cmap, except compares a colormap
** and a color list.  1 is returned if they are equal, 
** 0 otherwise.
*/

int
cs_equals_cmap_colors (cmap, colors)
COLORMAP    cmap;
COLORLIST   *colors;

{
    COLORLIST     *clist;
    COLORLIST_ENT *ce1, *ce2;
    int           n;

    /* Cache current colors into simpler form */
    clist = cs_cmap_get_colorlist(cmap);

    if (clist->length != colors->length)
	return 0;

    ce1 = clist->color;
    ce2 = colors->color;
    n = clist->length;
    while (--n >= 0) {
        if (ce1->red != ce2->red 	|| 
	    ce1->green != ce2->green	||
	    ce1->blue != ce2->blue)
		break;
        ce1++;
        ce2++;
    }

    return (n < 0);
}



/*
** Bind a new color cube to this colormap.
**
** First unbinds any existing cube which might be already bound.
** Then, allocates the pixels of the new color cube as read-only
** cells.
**
** 0 is returned if any problems are encountered, 1 otherwise.
*/

int
cs_cmap_colcube_bind (client, cmap, ccref)
int		client;
COLORMAP	cmap;
REF		ccref;

{
    CITEM	*citems, *pci;
    int		npix;
    int    	i;
    int		status;

    /* 
    ** unbind any currently bound color cube.
    ** destroy the old color cube no matter what.
    */
    status = cs_cmap_colcube_unbind(client, cmap);
    if (!status)
	return 0;

    /* attach the new color cube */
    cs_cmap_colcube_ref(cmap) = ccref;
    incref(ccref);

    /* allocate all the pixels of the color cube */
    npix = cs_colcube_get_size(ccref);
    if (npix) {
        short	save_flags;

        if (!(citems = cs_colcube_get_citems(ccref)))
	    return 0;

	save_flags = cmap->flags;
        cmap->flags |= BeingCreated;
        for (i = 0, pci = citems; i < npix; i++, pci++) {
	    Pixel	pixel = pci->pixel;

	    if (AllocColor(cmap, &pci->red, &pci->green, &pci->blue, 
				&pixel, client) != Success 	||
                pixel != pci->pixel) {

		/* clean up */
		free(citems);
		(void)cs_cmap_colcube_unbind(client, cmap);

		/* return failure */
                cmap->flags = save_flags;
		return 0;
	    }
        }
        cmap->flags = save_flags;

        free(citems);
    }

    if (!cs_colcube_record_bind(ccref, cmap))
	return 0;

    /* return success */
    return 1;
}


/*
** Unbind any color cube which may be allocated in this colormap.
** The allocated pixels of the color cube are freed.
** 0 is returned if any problems are encountered, 1 otherwise.
*/

int
cs_cmap_colcube_unbind (client, cmap)
int		client;
COLORMAP	cmap;

{
    REF		ccref;
    int		status = 1;
    Pixel	*ppix;
    int		npix;

    /* see if there is a color cube */
    ccref = cs_cmap_colcube_ref(cmap);
    if (is_ref_zero(ccref)) 
        return 1;

    /* free all pixels in the color cube */
    npix = cs_colcube_get_size(ccref);
    if (npix) {
        short	save_class;

        if (!(ppix = cs_colcube_get_pixels(ccref)))
	    return 0;

        save_class = cmap->class;
	cmap->class |= DynamicClass;
	if (FreeColors(cmap, client, npix, ppix, 0) != Success)
            status = 0;
        cmap->class = save_class;

        free(ppix);
    }

    decref(ccref);
    zero_ref(cs_cmap_colcube_ref(cmap));

    cs_colcube_record_unbind(ccref, cmap);

    return status;
}



/*
** Grabs a colormap if not already grabbed.
**
** The grab filesuffix is returned on success, 0 on failure.
**
** Flag indicates old-style (0) vs. new-style (1) grab
**
** Fails if colormap cannot be grabbed.
**
*/

unsigned long
cs_cmapgrab_grab (cmap,flag)
COLORMAP	cmap ;
int		flag;

{
    Grabbedcmap	*cgi ;
    RCANVAS			rootcv ;
    void			osi_get_seg_info() ;

    if( cs_cmap_ct(cmap) == NULL )
      return 0 ;

    if ((cmap->class != PseudoColor) && (cmap->class != GrayScale))
	return 0;

    cgi = Cmap_Grab_Ct(cs_cmap_ct(cmap), flag, 1) ;

    if( cgi == NULL )
      return 0 ;

    if (cgi->cm_clientcnt > 1)
	return sh_cmapgrab_filesuffix(cgi) ;

    if( cmap->flags & IsDefault == IsDefault )
    {
	cgi->cm_default = TRUE ;
	osi_get_seg_info(cmap->pScreen, FALSE,
	    cgi->cm_sunwindows_def_devname,
	    cgi->cm_sunwindows_def_cmapname,
	    &cgi->cm_sunwindows_def_cmapsize) ;
    }
    else
    {
	cgi->cm_default = FALSE ;
	cgi->cm_sunwindows_def_devname[0] = '\0' ;
	cgi->cm_sunwindows_def_cmapname[0] = '\0' ;
	cgi->cm_sunwindows_def_cmapsize = 0 ;
    }
    osi_get_seg_info(cmap->pScreen, TRUE,
	cgi->cm_sunwindows_inst_devname,
	cgi->cm_sunwindows_inst_cmapname,
	&cgi->cm_sunwindows_inst_cmapsize) ;

    rootcv = rcanvas_of(cmap->pScreen->canvases);

    if( cgi->cm_sunwindows_inst_devname[0] != '\0'  &&
	cgi->cm_cmapnum == 0  &&
	cgi->cm_ioctlbits == 0 &&
	cv_rootisreshaped(rootcv) )
	cgi->cm_load_method = SUNWINDOWS_IOCTL ;

    return sh_cmapgrab_filesuffix(cgi) ;
}



/*
** Releases a grabbed colormap
**
** Flag indicates old-style (0) vs. new-style (1) grab
**
** Returns -1 on success, 0 on failure.
*/

int
cs_cmapgrab_release (cmap, flag)
COLORMAP	cmap ;
int		flag;

{
    if( cs_cmap_ct(cmap) == NULL )
      return 0 ;

    return (int) Cmap_Grab_Ct(cs_cmap_ct(cmap), flag, 0) ;
}

/*
** This function "buys back" from the colormap grabber shared
** memory any color values which have been changed by the
** grabbing client, and places them into the software colormap.
**
** To keep from proliferating code which knows about the 
** internal structure of the colormap, it calls StoreColors().
** However, since StoreColors() itself can potentially call
** this routine, it is necessary to prevent a recursion loop.
** This is the purpose of the colormap flag 'GrabSuspend.'
*/

void
cs_cmapgrab_sync (cmap)
COLORMAP    cmap;

{
    unsigned short *red, *green, *blue;
    unsigned short *r, *g, *b;
    unsigned char  *changed, *c;
    int		   i, nchanged = 0;
    int		   errVal ;
    int		   size=cmap_size(cmap) ;

    /* fetch new color values from the shared memory */
    if (Sync_Ct(cs_cmap_ct(cmap), &red, &green, &blue, &changed)) {
        xColorItem    citems[MAX_CMAP_SIZE], *pci;
	short	      save_flags;

	size = cmap_size(cmap) ;
	/* convert to 16-bit form compatible with StoreColors */
	for (i = 0, r = red, g = green, b = blue, c = changed, pci = citems; 
	     i < size; 
	     i++, r++, g++, b++, c++) {
	        if (*c) {
		    pci->pixel = i ;
		    pci->red   = *r;
		    pci->green = *g;
		    pci->blue  = *b;
		    *c = 0;
		    pci->flags = DoRed | DoGreen | DoBlue;
		    nchanged++;
		    pci++;
	        }
	}

	/* 
	** indicate that we are entering StoreColors. 
	**
	** We must set the GrabSuspend flag in case our caller is 
	** StoreColors.  This prevents us from incorrectly recursing
	** back into this routine.
	**
	** And we don't want StoreColors to touch the hardware with these
	** values, because these values are in the hardware already.
	** So we set BeingCreated (Note: the name of this flag is 
	** a misnomer).
	*/
	save_flags = cmap->flags;
	cmap->flags |= (BeingCreated | GrabSuspend);

	/* update the colormap with values from the shared memory */
	errVal = StoreColors(cmap, nchanged, citems);
#ifdef	DEBUG
	if( errVal != 0 )
	  Printf("yak! errVal = %d [%s, %d]\n", errVal, __FILE__,__LINE__);
#endif	/* DEBUG */

	/* restore */
	cmap->flags = save_flags;
    }
}


/*
** Prevent client access to shared memory.
** The lock is reference counted.
*/

void
cs_cmapgrab_lock (cmap)
COLORMAP    cmap;

{
    sh_cm_lock(((Grabbedcmap *) Get_Ct(cs_cmap_ct(cmap), CT_CMAP_GRAB)));
}


/*
** Allow client access to shared memory if this is
** the last lock.
*/

void
cs_cmapgrab_unlock (cmap)
COLORMAP    cmap;

{
    sh_cm_unlock(((Grabbedcmap *) Get_Ct(cs_cmap_ct(cmap), CT_CMAP_GRAB)));
}


int
cs_cmapgrab_sunwindows(cmap)
COLORMAP    cmap;

{
    RCANVAS	rootcv;

    rootcv =  rcanvas_of(cmap->pScreen->canvases);
    return (cv_rootisreshaped(rootcv));
}


void
initialize_cs_cmap ()

{
    /* register callbacks with Shapes */
    Set_Global(GLOBAL_CT_LOAD_NOTIFY, cs_cmap_notify_load);
    Set_Global(GLOBAL_CT_CANVAS_NOTIFY, cs_cmap_notify_instchange);

    OneBit_StaticGray_Ramp = cs_colcube_create(0, 0, 0, 256, 256, 
					       CS_COLCUBE_BASE_VALUE, 0);
    if (is_ref_zero(OneBit_StaticGray_Ramp)		     ||
        !cs_colcube_instantiate(OneBit_StaticGray_Ramp)	     ||
	!cs_colcube_rotate_ramp(OneBit_StaticGray_Ramp, -1)) {
    	    osi_server_shutdown(SHUTDOWN_ABORT,
			"Cannot create ramp for 1-bit StaticGray colormap",
			"cs_cmap.c:initialize_cs_cmap()");
    }
}
