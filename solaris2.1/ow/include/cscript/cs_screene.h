/*
 * @(#)cs_screene.h 24.7 91/01/17
 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * cs_screene.h - screen data structure information.
 */


#ifndef _cs_screene_h
#define _cs_screene_h

#include <cscript/cs_visual.h>
#include <cscript/cs_canvas.h>
#include <cscript/cs_cmap.h>
#include <graphics/sh_mpg.h>

#define UNINITIALIZED (~0)		/* uninitialized resource IDs */
/* REMIND, stolen from X11/misc.h */
#ifndef MAXFORMATS
#define MAXFORMATS	8
#endif

struct pixmapFormat {
    unsigned char	depth;
    unsigned char	bitsPerPixel;
    unsigned char	scanlinePad;
};

typedef struct pixmapFormat *PIXMAPFORMAT;

/* Define access macros for all the pixmap format slots. */

#define pxmapfmt_get_depth(xxx) ((xxx)->depth)
#define pxmapfmt_set_depth(xxx,yyy) ((xxx)->depth = (yyy))

#define pxmapfmt_get_bitsPerPixel(xxx) ((xxx)->bitsPerPixel)
#define pxmapfmt_set_bitsPerPixel(xxx,yyy) ((xxx)->bitsPerPixel = (yyy))

#define pxmapfmt_get_scanlinePad(xxx) ((xxx)->scanlinePad)
#define pxmapfmt_set_scanlinePad(xxx,yyy) ((xxx)->scanlinePad = (yyy))


struct depth {
    int		depth;		/* external depth */
    int		rasDepth;	/* internal depth */
    int		numVids;
    VISUAL  	*vids;		/* array of visuals for this depth */
    int		minInstalledCmaps;	
    int		maxInstalledCmaps;
};

typedef struct depth *DEPTH;

/* Define access macros for all the depth slots. */

#define depth_get_depth(xxx) ((xxx)->depth)
#define depth_set_depth(xxx,yyy) ((xxx)->depth = (yyy))

#define depth_get_rasDepth(xxx) ((xxx)->rasDepth)
#define depth_set_rasDepth(xxx,yyy) ((xxx)->rasDepth = (yyy))

#define depth_get_numVids(xxx) ((xxx)->numVids)
#define depth_set_numVids(xxx,yyy) ((xxx)->numVids = (yyy))

#define depth_get_vids(xxx) ((xxx)->vids)
#define depth_set_vids(xxx,yyy) ((xxx)->vids = (yyy))


/* REMINDDDJ: device-dependent */
#define MAX_DEPTH			32
#define NUM_DEPTHS			(MAX_DEPTH+1)


/* A screene is a framebuffer */
struct screeninfo {

    int                 myNum;          /*  of this instance in */
					/*  screene[] */

    short		width, 		/* dimensions of this screen */
			height;

    short		mmWidth, 
			mmHeight;

    REF canvases;		/* Points to the root canvas of a */
				/* display.  This is the */
				/* "framebuffer." Its siblings will */ 
				/* be root canvases of other displays, */
				/* its children will be the usual */
				/* opaque windows. */

    RASTER display;		/* The device raster. */

    CONTEXT scratchgc;		/* A scratch Shapes context. */

    RMATRIX trans;

    SHAPE maxShape;		/* The initial and maximum shape */
				/* of the framebuffer */

#ifdef WINDOWGRABBER
    int	wgClientNum;		/* number of window-grabbed clients */
				/* on this screen */
#endif


    int			scrLeft,
			scrTop,
			scrWidth,
			scrHeight;

    short		numDepths;
    short       	rootDepth;
    DEPTH       	allowedDepths;

    short       	numVisuals;
    VISUAL		visuals;	/* the array of visuals that apply */
    VISUAL		pRootVisual;

    short		minInstalledCmaps, 
			maxInstalledCmaps;

    COLORMAP		defaultmap;	/* default builtin colormap */
    COLORMAP		*staticmaps;	/* array of predefined per-depth static
					   class colormaps */

    unsigned long	whitePixel,
			blackPixel;

    char		*fbname;
    char		*ospriv;	/* dependent on os */

    unsigned long	rgf;	/* array of flags; she's -- HUNGARIAN */

    REF			GCperDepth[MAXFORMATS+1];
			/* next field is a stipple to use as default in
			   a GC.  we don't build default tiles of all depths
			   because they are likely to be of a color
			   different from the default fg pixel, so
			   we don't win anything by building
			   a standard one.
			*/
    REF			PixmapPerDepth[1];

    char                backingStoreSupport,
			saveUnderSupport;

    /* Random screen procedures */
    void (* QueryBestSize)();		/* class, pwidth, pheight */

    /* Colormap procedures */
    int  (* CreateColormap)();		/* pcmap */
    void (* DestroyColormap)();		/* pcmap */
    void (* InstallColormap)();		/* pcmap */
    void (* UninstallColormap)();	/* pcmap */
    int  (* ListInstalledColormaps) (); /* pScreen, pmaps */
    void (* StoreColors)();		/* pmap, ndef, pdef */
    void (* ResolveColor)();		/* pred, pgreen, pblue */
    int  (* EqualsColormap)();		/* pmap1, pmap2 */
    int  (* EqualsColormapColors)();	/* pmap, colors */

    /* For support of orphan colormaps */
    int  (* AttachCanvas)();		/* pwin, pScreen */

    VISUAL_INFO rasterVisuals;	/* All the possible visuals on this screen */
    int		default_vindex; /* Index of default per-visual info */
};

typedef struct screene *SCREENE;

/* 
** The following defines the standard layout of the screen visuals list.
** 
** The default visual is always contained in screen->visuals[0].
**
** If the default visual is dynamic, visuals[1] will contain the
** static counterpart of the default visual.
**
** On a multi-visual screen, if the default visual is static, 
** visuals[1] is its dynamic counterpart. 
*/

#define screen_first_visual(screen)\
	(&(screen)->visuals[0])

#define screen_default_visual(screen)\
	screen_first_visual(screen)

#define screen_set_default_visual(screen, newvis)\
	((screen)->visuals[0] = (newvis))


/* Old names for compatability */

typedef struct screene *SCENE;
typedef struct screene *SCREENDATA;

/* New Structure Name */
typedef struct screeninfo *SCREENINFO;

/* All Macros Below are for compatability */
 

/* Define access macros for screenes. */

#define screene_get_myNum(xxx) ((xxx)->myNum)
#define screene_set_myNum(xxx,yyy) ((xxx)->myNum = (yyy))

#define screene_get_width(xxx) ((xxx)->width)
#define screene_set_width(xxx,yyy) ((xxx)->width = (yyy))

#define screene_get_height(xxx) ((xxx)->height)
#define screene_set_height(xxx,yyy) ((xxx)->height = (yyy))

#define screene_get_mmWidth(xxx) ((xxx)->mmWidth)
#define screene_set_mmWidth(xxx,yyy) ((xxx)->mmWidth = (yyy))

#define screene_get_mmHeight(xxx) ((xxx)->mmHeight)
#define screene_set_mmHeight(xxx,yyy) ((xxx)->mmHeight = (yyy))

#define screene_get_scene(xxx) ((xxx))
#define screene_set_scene(xxx,yyy) ((xxx) = (yyy))

#define screene_get_scrLeft(xxx) ((xxx)->scrLeft)
#define screene_set_scrLeft(xxx,yyy) ((xxx)->scrLeft = (yyy))

#define screene_get_scrTop(xxx) ((xxx)->scrTop)
#define screene_set_scrTop(xxx,yyy) ((xxx)->scrTop = (yyy))

#define screene_get_scrWidth(xxx) ((xxx)->scrWidth)
#define screene_set_scrWidth(xxx,yyy) ((xxx)->scrWidth = (yyy))

#define screene_get_scrHeight(xxx) ((xxx)->scrHeight)
#define screene_set_scrHeight(xxx,yyy) ((xxx)->scrHeight = (yyy))

#define screene_get_numDepths(xxx) ((xxx)->numDepths)
#define screene_set_numDepths(xxx,yyy) ((xxx)->numDepths = (yyy))

#define screene_get_rootDepth(xxx) ((xxx)->rootDepth)
#define screene_set_rootDepth(xxx,yyy) ((xxx)->rootDepth = (yyy))

#define screene_get_allowedDepths(xxx) ((xxx)->allowedDepths)
#define screene_set_allowedDepths(xxx,yyy) ((xxx)->allowedDepths = (yyy))

#define screene_get_numVisuals(xxx) ((xxx)->numVisuals)
#define screene_set_numVisuals(xxx,yyy) ((xxx)->numVisuals = (yyy))

#define screene_get_visuals(xxx) ((xxx)->visuals)
#define screene_set_visuals(xxx,yyy) ((xxx)->visuals = (yyy))

#define screene_get_pRootVisual(xxx) ((xxx)->pRootVisual)
#define screene_set_pRootVisual(xxx,yyy) ((xxx)->pRootVisual = (yyy))

#define screene_get_minInstalledCmaps(xxx) ((xxx)->minInstalledCmaps)
#define screene_set_minInstalledCmaps(xxx,yyy) ((xxx)->minInstalledCmaps = (yyy))

#define screene_get_maxInstalledCmaps(xxx) ((xxx)->maxInstalledCmaps)
#define screene_set_maxInstalledCmaps(xxx,yyy) ((xxx)->maxInstalledCmaps = (yyy))

#define screene_get_defaultmap(xxx) ((xxx)->defaultmap)
#define screene_set_defaultmap(xxx,yyy) ((xxx)->defaultmap = (yyy))

#define screene_get_whitePixel(xxx) ((xxx)->whitePixel)
#define screene_set_whitePixel(xxx,yyy) ((xxx)->whitePixel = (yyy))

#define screene_get_blackPixel(xxx) ((xxx)->blackPixel)
#define screene_set_blackPixel(xxx,yyy) ((xxx)->blackPixel = (yyy))

#define screene_get_fbname(xxx) ((xxx)->fbname)
#define screene_set_fbname(xxx,yyy) ((xxx)->fbname = (yyy))

#define screene_get_ospriv(xxx) ((xxx)->ospriv)
#define screene_set_ospriv(xxx,yyy) ((xxx)->ospriv = (yyy))

#define canvas_get_scene(xxx)		((xxx)->screene)
#define canvas_set_scene(xxx, yyy)	((xxx)->screene = (yyy))

#define canvas_get_canvas(xxx)		((xxx)->canvases)
#define canvas_set_canvas(xxx, yyy)	((xxx)->canvases = (yyy))


typedef struct _DisplayInfo {
    int		imageByteOrder;
    int		bitmapScanlineUnit;
    int		bitmapScanlinePad;
    int		bitmapBitOrder;
    int		numPixmapFormats;
    struct pixmapFormat
		formats[MAXFORMATS];
    int		numScreens;

    SCREENINFO	*screens;

    /* dummy screen to which all orphan canvases are attached */
    SCREENINFO  orphanScreen;	

} DisplayInfo;

typedef struct _DisplayInfo *DISPLAYINFO;

/* some number not used by displayed screens */
#define ORPHAN_SCREEN_INDEX	(-1)	

/* Define access macros for screeninfo. */

#define displayinfo_get_imageByteOrder(xxx) ((xxx)->imageByteOrder)
#define displayinfo_set_imageByteOrder(xxx,yyy) ((xxx)->imageByteOrder = (yyy))

#define displayinfo_get_bitmapScanlineUnit(xxx) ((xxx)->bitmapScanlineUnit)
#define displayinfo_set_bitmapScanlineUnit(xxx,yyy) ((xxx)->bitmapScanlineUnit = (yyy))

#define displayinfo_get_bitmapScanlinePad(xxx) ((xxx)->bitmapScanlinePad)
#define displayinfo_set_bitmapScanlinePad(xxx,yyy) ((xxx)->bitmapScanlinePad = (yyy))

#define displayinfo_get_bitmapBitOrder(xxx) ((xxx)->bitmapBitOrder)
#define displayinfo_set_bitmapBitOrder(xxx,yyy) ((xxx)->bitmapBitOrder = (yyy))

#define displayinfo_get_numPixmapFormats(xxx) ((xxx)->numPixmapFormats)
#define displayinfo_set_numPixmapFormats(xxx,yyy) ((xxx)->numPixmapFormats = (yyy))

#define displayinfo_get_formats(xxx) ((xxx)->formats)
#define displayinfo_set_formats(xxx,yyy) ((xxx)->formats = (yyy))

#define displayinfo_get_numScreenes(xxx) ((xxx)->numScreens)
#define displayinfo_set_numScreenes(xxx,yyy) ((xxx)->numScreens = (yyy))

#define displayinfo_get_orphanScreen(xxx) ((xxx)->orphanScreen)
#define displayinfo_set_orphanScreen(xxx,yyy) ((xxx)->orphanScreen = (yyy))

extern DisplayInfo displayInfo;
#define cs_displayinfo()                                                   \
	(&displayInfo)

#define cs_orphanscreen() \
	(displayinfo_get_orphanScreen(cs_displayinfo()))


#endif /* cs_screene_h */
