#ident "@(#)screene.c	24.37 92/07/31 LIBCSCRIPT SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <stdio.h>
#include <stdlib.h>
#include <X11/X.h>
#include <cscript/cscript.h>
#include <cscript/cs_screene.h>
#include <cscript/servermd.h>
#include <cscript/cs_cmap.h>
#include <cscript/cs_cmapst.h>
#include "cv_common.h"

extern void 	cs_query_best_size();
extern int	cs_cmap_init_default();
extern int	cs_create_cmap();
extern void	cs_destroy_cmap();
extern void	cs_install_cmap();
extern void	cs_uninstall_cmap();
extern int	cs_list_installed_cmaps();
extern void	cs_store_colors();
extern int	cs_equals_cmap();
extern int	cs_equals_cmap_colors();

extern SCREENINFO cs_create_orphanScreen();

extern char *getenv();

/* forward declarations */
void        cs_Noop();
void        cs_NotImplemented();
void        cv_FatalError();
void        cv_Fatal_Arg();
static int  cs_rooted_attach_canvas();
void cs_resolve_color();

DisplayInfo  displayInfo;
PaddingInfo PixmapWidthPaddingInfo[33];

/*
 * REMIND The following declarations are hacks to get the build to go
 * together properly.  They should eventually be cleaned up.
 */
/*
 * This array contains all possible pixmap formats supported 
 * on any framebuffer that the server knows about.
 * This serves as a base of possible values, and once all the
 * screens are added, we can figure the actual formats we've
 * got, and export those in the Connexion block.
 * Note: This is a hack . ensure NUMFORMATS <= MAXFORMATS
*/

static struct pixmapFormat possiblePixmapFormats[] = {
     1,  1, BITMAP_SCANLINE_PAD,	/* 1-bit deep */
     4,  8, BITMAP_SCANLINE_PAD,	/* 4-bit deep */
     8,  8, BITMAP_SCANLINE_PAD,	/* 8-bit deep */
    24, 32, BITMAP_SCANLINE_PAD,	/* 24-bit deep */
#ifdef SMC
     5,  8, BITMAP_SCANLINE_PAD,	/* 5-bit deep */
     6,  8, BITMAP_SCANLINE_PAD,	/* 6-bit deep */
     7,  8, BITMAP_SCANLINE_PAD		/* 7-bit deep */
#endif /*SMC*/
};

#define NUMFORMATS	(sizeof possiblePixmapFormats)/(sizeof possiblePixmapFormats[0])


/*
 * This array encodes the answer to the question "what is the log base 2
 * of the number of pixels that fit in a scanline pad unit?"
 * Note that ~0 is an invalid entry (mostly for the benefit of the reader).
 */
#ifdef SMC
static int  answer[][3] = {
#else /*SMC*/
static int  answer[6][3] = {
#endif /*SMC*/
    /* pad   pad   pad */
    /* 8     16    32 */

    {3, 4, 5},			/* 1 bit per pixel */
    {1, 2, 3},			/* 4 bits per pixel */
    {0, 1, 2},			/* 8 bits per pixel */
    {~0, 0, 1},			/* 16 bits per pixel */
    {~0, ~0, 0},		/* 24 bits per pixel */
    {~0, ~0, 0}			/* 32 bits per pixel */
#ifdef SMC
    ,{1, 2, 3},			/* 5 bits per pixel */
    {1, 2, 3},			/* 6 bits per pixel */
    {1, 2, 3}			/* 7 bits per pixel */
#endif /*SMC*/
};

/*
 * This array gives the answer to the question "what is the first index for
 * the answer array above given the number of bits per pixel?"
 * Note that ~0 is an invalid entry (mostly for the benefit of the reader).
 */
static int  indexForBitsPerPixel[33] = {
    ~0, 0, ~0, ~0,		/* 1 bit per pixel */
#ifdef SMC
    1, 6, 7, 8,			/* 4, 5, 6, 7 bits per pixel */
#else /*SMC*/
    1, ~0, ~0, ~0,		/* 4 bits per pixel */
#endif /*SMC*/
    2, ~0, ~0, ~0,		/* 8 bits per pixel */
    ~0, ~0, ~0, ~0,
    3, ~0, ~0, ~0,		/* 16 bits per pixel */
    ~0, ~0, ~0, ~0,
    4, ~0, ~0, ~0,		/* 24 bits per pixel */
    ~0, ~0, ~0, ~0,
    5				/* 32 bits per pixel */
};

/*
 * This array gives the answer to the question "what is the second index for
 * the answer array above given the number of bits per scanline pad unit?"
 * Note that ~0 is an invalid entry (mostly for the benefit of the reader).
 */
static int  indexForScanlinePad[33] = {
    ~0, ~0, ~0, ~0,
    ~0, ~0, ~0, ~0,
    0, ~0, ~0, ~0,		/* 8 bits per scanline pad unit */
    ~0, ~0, ~0, ~0,
    1, ~0, ~0, ~0,		/* 16 bits per scanline pad unit */
    ~0, ~0, ~0, ~0,
    ~0, ~0, ~0, ~0,
    ~0, ~0, ~0, ~0,
    2				/* 32 bits per scanline pad unit */
};

/* 
** set by -cubesize option.
**
** NOTE: small cube is now the default! 
*/
int cube_small = 1;		

/* 
** set by staticvis device modifier.
**
** NOTE: dynamic visual is now the default for color!
*/
extern int static_defvis[];
extern int direct_defvis[];

/* set by the grayvis device modifier.  Causes only gray visuals to be exported */
extern int grayscale[];

int
cv_addscreen(cv)
    RCANVAS     cv;
{

    SCREENINFO screen;
    int scanlinepad, format, depth, bitsPerPixel, j, k;

#ifdef DEBUG
    void        (**jNI) ();

#endif				/* DEBUG */


    /* look in the device database for info on this display */

    /*
     * This loop gets run once for every Screen that gets added, but thats ok.
     * If formats are initialized one at a time calling AddScreen() after
     * each, then each iteration will make it a little more accurate.  Worst
     * case we do this loop N * numPixmapFormats where N is # of screens.
     * Anyway, this must be called after cs_initoutput and before the screen
     * init routine is called.
     */

    for (format = 0; format < displayInfo.numPixmapFormats; format++) {
	depth = displayInfo.formats[format].depth;
	bitsPerPixel = displayInfo.formats[format].bitsPerPixel;
	scanlinepad = displayInfo.formats[format].scanlinePad;
	j = indexForBitsPerPixel[bitsPerPixel];
	k = indexForScanlinePad[scanlinepad];
	PixmapWidthPaddingInfo[depth].padPixelsLog2 = answer[j][k];
	PixmapWidthPaddingInfo[depth].padRoundUp =
	    (scanlinepad/bitsPerPixel) - 1;
	j = indexForBitsPerPixel[8]; /* bits per byte */
	PixmapWidthPaddingInfo[depth].padBytesLog2 = answer[j][k];
    }
    screen = cv->screeninfo;
    cv_screeninit(displayInfo.numScreens, screen, (OCANVAS)cv);
    displayInfo.numScreens++;
    if (displayInfo.screens) {
	displayInfo.screens = prealloc(displayInfo.screens,
		displayInfo.numScreens * sizeof(SCREENINFO));
    } else {
	displayInfo.screens = palloc(NO_POOL, sizeof(SCREENINFO));
    }
    displayInfo.screens[displayInfo.numScreens - 1] = screen;
    return displayInfo.numScreens;
}


static void
visual_init_from_info (pVisual, pvi)
FAST VISUAL		pVisual;
FAST PER_VISUAL_INFO 	pvi;

{
	pVisual->vid = FakeClientID(SERVER_ID);
	pVisual->ColormapEntries = pvi->colormap_entries;
	pVisual->visDepth = pvi->visual_depth;
	if (pvi->direct) {
	      pVisual->bitsPerRGBValue = pvi->bits_per_rgb;
	      pVisual->nplanes = pvi->nplanes;
	      pVisual->redMask   = pvi->red_mask;
	      pVisual->greenMask = pvi->green_mask;
	      pVisual->blueMask  = pvi->blue_mask;
	      pVisual->offsetRed   = pvi->red_offset;
	      pVisual->offsetGreen = pvi->green_offset;
	      pVisual->offsetBlue  = pvi->blue_offset;
	      pVisual->pixMask = pVisual->redMask   |
		  pVisual->greenMask |
		  pVisual->blueMask;
	  } else {
	      pVisual->bitsPerRGBValue = pvi->bits_per_rgb;
	      pVisual->nplanes = pvi->visual_depth;
	      pVisual->redMask = 0;
	      pVisual->greenMask = 0;
	      pVisual->blueMask = 0;
	      pVisual->offsetRed   = 0;
	      pVisual->offsetGreen = 0;
	      pVisual->offsetBlue  = 0;
	      pVisual->pixMask = (1 << pVisual->nplanes) - 1;
	 }
}

/*
** This routine produces a list of X11 visuals based on the type
** of raster visual.  The following basic visuals are generated
** based on whether the raster visual supports direct color:
**	
**	Direct color supported:		TrueColor, DirectColor
**
**	Direct color not supported:	PseudoColor, StaticColor,
**					GrayScale, StaticGray
**
** Note: gray visuals are never produced for direct color devices
** because there is little utility to them.
**
** This basic list of visuals is weeded by other raster visual
** characteristics and input arguments according to the following 
** rules to come up with the actual list of visuals returned.
**
**	1) Dynamic class visuals are not generated if
**	   pvi->dynamic == 0 (i.e. the device does not have a modifiable
**	   colormap).
**	
**	2) Dynamic class visuals are not generated if the argument
**	   'no_dynamic' is 1.  This allows the correct set of
**	   visuals to be generated for the Orphan Screen.
**	
**	3) Non-direct-color color visuals for are discarded if `gray_only` 
**	   is 1.  Note: this has no effect on direct color devices.
**	
**	4) PseudoColor and StaticColor are generated only if depth > 1.
**	   (Note: this is device-dependent).
**
** NOTE: the visuals array should be deallocated with pfree() by the client.
**
** In addition, to selecting the list of visuals, a pointer to the default
** visual within the list is returned.  The rules for this are:
**
**	1) If direct color, TrueColor is ALWAYS the default.
**
**	2) A color visual is always selected over a gray visual as
**	   the default, if one is available.
**
**	3) if 'static_default' is true, the static counterpart of
**	   the visual selected by rule #2 is used.  If it is not
**	   set, the dynamic counterpart is used.
*/

void
cs_choose_visuals (pvi, no_dynamic, gray_only, static_default, direct_default,
		   nvis, 
		   visuals, defvisidx)
FAST PER_VISUAL_INFO 	pvi;
int			no_dynamic,
			gray_only,
			static_default;
int			*nvis;
VISUAL			*visuals;
int			*defvisidx;

{
	static int	use_class[NUM_VISUAL_CLASS];
	FAST int	i, k;
	FAST VISUAL	pVisual;
	FAST int	default_class;
	int		have_color = 0;
	
	/* initially assume none */
	(void)memset(use_class, 0, NUM_VISUAL_CLASS * sizeof(int));
	*nvis = 0;

	if (pvi->direct) {

	    /* we always have TrueColor when we're direct */	
	    use_class[TrueColor]   = 1;				    
	    (*nvis)++;

	    if (pvi->dynamic && !no_dynamic) {
	        use_class[DirectColor] = 1;    
		(*nvis)++;
	    }

	} else {

	    /* we always have StaticGray when we're not direct */	
	    use_class[StaticGray]  = 1;				    
	    (*nvis)++;

	    if (pvi->dynamic && !no_dynamic) {
	        use_class[GrayScale]  = 1;
		(*nvis)++;
	    }

	    /* REMINDDDJ: device-dependent */
	    if (pvi->visual_depth > 1 && !gray_only) {
	    	use_class[StaticColor] = 1;
		(*nvis)++;
		have_color = 1;
	    }

	    if ((pvi->visual_depth > 1) && pvi->dynamic && !no_dynamic && !gray_only) {
	    	use_class[PseudoColor] = 1;
		(*nvis)++;
		have_color = 1;
	    }
	}

	/* REMINDDJ: device dependent */
	if (no_dynamic || pvi->visual_depth == 1)
		static_default = 1;

	/* determine desired default class for this list */
	if (pvi->direct) 
		default_class = direct_default ? 
				(use_class[DirectColor] ? DirectColor : TrueColor)
				:
				TrueColor;
	else {
	    if (have_color) 
		default_class = static_default ? 
				(use_class[StaticColor] ? StaticColor : PseudoColor)
				: 
				(use_class[PseudoColor] ? PseudoColor : StaticColor);
	    else
		default_class = static_default ? 
				(use_class[StaticGray] ? StaticGray : GrayScale)
				: 
				(use_class[GrayScale] ? GrayScale : StaticGray);
				
	}
	
	if (!(*visuals=
		(VISUAL)palloc(NO_POOL,(*nvis * sizeof(struct visual))))) {
    	   osi_server_message(MESSAGE_ERROR,"cs_choose_visuals: out of memory");
	   abort();
	}


	/* initialize visual information for selected visuals */
	for (i = 0, k = 0, pVisual = *visuals; i < NUM_VISUAL_CLASS; i++) {
	    if (!use_class[i])
		continue;
	    pVisual->class  = i;			
	    visual_init_from_info(pVisual, pvi);
	    if (i == default_class)
		*defvisidx = k;
	    pVisual++;
	    k++;
	}
}


typedef struct _vislist {
	int	depth;
	int	rasDepth;
	int	nvis;
	VISUAL	visuals;
	VISUAL	*scrvis;
	int	defvisidx;
	int	preferred;
} Vislist;


/*
** Creates per-depth lists of the visuals defined for a screen.
*/

static void
cv_screen_init_depths (screen, vinfo, vlist, nvlist)
SCREENINFO	screen;
VISUAL_INFO 	vinfo;
Vislist		*vlist;
int		nvlist;

{
	FAST int	d, nd;
	FAST Vislist	*vl;
	     Vislist	*depth_start[MAX_DEPTH+1];
	     int	vis_per_depth[MAX_DEPTH+1];
	     int	vinfo_per_depth[MAX_DEPTH+1];
	FAST DEPTH	pDepth;
	
	/* 
	** NOTE: raster visual list entries are required to be
	** sorted by increasing visual depth.
	*/
	
	/* 
	** find the number of depths, the start of each depth list 
	** and the number of visuals per depth.
	*/
	{ FAST int	last_depth;

	  nd = -1;
	  last_depth = -1;
	  for (d=0, vl = vlist; d < nvlist; d++, vl++) {
		if (vl->depth != last_depth) {
			depth_start[++nd] = vl;			
			vis_per_depth[nd] = 0;
			vinfo_per_depth[nd] = 0;
			last_depth = vl->depth;
		}
		vinfo_per_depth[nd]++;
		vis_per_depth[nd] += vl->nvis;
	  }
	  nd++;
	}

	/*
	 * A depth of 1 is always listed to indicate
	 * that pixmaps of depth 1 are supported.
	 * However, windows of depth 1 are supported only if
	 * we list at least 1 visual type of depth 1 
	*/
#ifndef SYSV
	/* jw - svr4 debug build seems to be dying on asserts just in this
	 * file.  why?... ???  Let's just get the builds going!
	 */
	assert(nvlist);
#endif  SYSV
	/* assume vlist is sorted on depth */
        if (vlist->depth != 1) { /* windows of this depth not supported */
	  screen->numDepths = nd + 1;
        }
	else {
	  screen->numDepths = nd;
	}

	if (!(screen->allowedDepths = pDepth = (DEPTH)
		palloc(NO_POOL, sizeof(struct depth) * screen->numDepths))) {
    	    osi_server_message(MESSAGE_ERROR, "cv_screen_init_depths: out of memory\n");
	    abort();
	}

	if (vlist->depth != 1) { /* List an entry anyways */
	  pDepth->depth = 1;
	  pDepth->rasDepth = 1;
	  pDepth->numVids = 0;
	  pDepth->vids = (VISUAL *)NULL;
	  pDepth++;
	}

	/* Transfer the visual pointers into the per-depth lists */
	{ FAST int 	i, v;
	  FAST VISUAL	*ppVisual, *vis;
	  FAST PER_VISUAL_INFO 	pvi;
	  FAST Vislist	**dl;

	  for (d = 0, pvi = vinfo->vinfo, dl = depth_start; 
		d < nd; d++, pvi++, dl++, pDepth++) {

	    /* 
	    ** REMINDDJ: bug: this only works if each raster visual has a
	    ** unique depth.  Since, for now, this holds true for all 
	    ** supported devices, it will work.
            */		
	    if (!pvi->exported)
		continue;

	    pDepth->depth = (*dl)->depth;

	    /* REMINDDDJ: assumes unique bits-per-pixel for each depth */
	    pDepth->rasDepth = (*dl)->rasDepth;
			
	    /* Note: "vids" is a misnomer.  These really are Visual pointers */
	    pDepth->numVids = vis_per_depth[d];
	    if (!(pDepth->vids = (VISUAL *) palloc(NO_POOL, sizeof(VISUAL)*
					     pDepth->numVids))) {
    	        osi_server_message(MESSAGE_ERROR,"cv_screen_init_depths: out of memory\n");
		abort();
	    }
	   
	    /* run through consecutive depth raster visuals */
	    vis = pDepth->vids;
	    for (i = 0, vl = depth_start[d]; i < vinfo_per_depth[d]; i++, vl++)
		for (v = 0, ppVisual = vl->scrvis; v < vl->nvis; v++, vis++, ppVisual++)
		    *vis = *ppVisual;			
	  }
	}
}
	
/*
** Determines the minimum and maximum number of installed colormaps
** per depth supported by the screen.
**
** Note: this currently only works when each exported PER_VISUAL_INFO
** has a unique depth.
*/

static void
cv_screen_init_numcmaps (screen, vinfo)
SCREENINFO	screen;
VISUAL_INFO 	vinfo;

{
    FAST PER_VISUAL_INFO	pvi;
    FAST unsigned int		i;
    FAST DEPTH			pDepth;
    int  			ncmaps_per_depth[MAX_DEPTH+1];

	
    /* determine number of hw cmaps per depth */
    (void)memset(ncmaps_per_depth, 0, sizeof(ncmaps_per_depth));
    for (i = 0, pvi = vinfo->vinfo; i < vinfo->nvinfo; i++, pvi++) {
        if (pvi->exported) {
		ncmaps_per_depth[pvi->visual_depth] = pvi->number_hwcmaps;
    	}
    }

    /* put into depth information */
    for (i = 0, pDepth = screen->allowedDepths; i < screen->numDepths; i++, pDepth++) {
        pDepth->minInstalledCmaps = ncmaps_per_depth[pDepth->depth];
        pDepth->maxInstalledCmaps = pDepth->minInstalledCmaps;
    }
}


/* The max size of a line in the /etc/monitors database */
#define MAXLINE 128

static void
cv_screen_init_visuals (screen)
SCREENINFO	screen;

{
	FAST int		k, visidx;
	FAST unsigned int	i;
	FAST int		num_visuals;
	FAST PER_VISUAL_INFO	pvi;
	FAST VISUAL		pVisual;
	FAST Vislist		*vl;
    	FAST VISUAL_INFO 	vinfo;
	     Vislist		*vlist;
	     int	 	index = screen->myNum;
	     int		defvisidx, nvlist;
 	     VISUAL		*fixup_root, 
				*fixup_nonroot;
	char gammaspec[MAXLINE];
	extern int osi_getMonitorInfo();

	vinfo = (VISUAL_INFO)Get_Raster(screen->display, RAS_VISUAL_INFO);
	screen->rasterVisuals = vinfo;

	/* REMINDMMP -- this is where we need to verify if a
	   monitor dimensions database has been specified by the
	   user. If yes, we return that info, else
	   we take whatever shapes gives us, and dish that out.
	   Whenever the Device Database is implemented in Shapes,
	   this will need to be revisited.
	*/
	if (!osi_getMonitorInfo(screen->fbname,
			   &screen->mmWidth,
			   &screen->mmHeight,
			   gammaspec)) {
	  /* OK, we'll take whatever shapes gives us */
	  screen->mmWidth  = vinfo->scrsize_mm.width;
	  screen->mmHeight = vinfo->scrsize_mm.height;
	}
	else { /* If any of them is 0, use Shapes defaults */
	  if (!screen->mmWidth)
	    screen->mmWidth  = vinfo->scrsize_mm.width;
	  if (!screen->mmHeight)
	    screen->mmHeight = vinfo->scrsize_mm.height;
	}

	if (!(vlist=(Vislist *)ALLOCATE_LOCAL(vinfo->nvinfo * sizeof(Vislist)))) {
	    osi_server_message(MESSAGE_ERROR, "cv_screen_init_visuals: out of stack space");
	    abort();
	}
	num_visuals = 0;

	/* determine the different visual classes for each raster visual */
	for (i=0, pvi = vinfo->vinfo, vl = vlist, nvlist = 0; 
	     i < vinfo->nvinfo; 
	     i++, pvi++) {
                if (!pvi->exported)
		    continue;
	    	cs_choose_visuals(pvi, 0, grayscale[index], static_defvis[index], 
							    direct_defvis[index],
			       &vl->nvis, &vl->visuals, &vl->defvisidx);
		num_visuals += vl->nvis;
		vl->depth     = pvi->visual_depth;
	    	vl->rasDepth  = pvi->bits_per_pixel;

		/* point visuals back to screen and raster visual info */
		for (k = 0, pVisual = vl->visuals;
		     k < vl->nvis;
		     k++, pVisual++) {
		        pVisual->screen = index;
			pVisual->vindex = i; 
		}

		/* 
		** allocate memory for pointers into the screen visual list.
		** these pointers will be used to construct the per-depth
		** lists.
		*/
		if (!(vl->scrvis = (VISUAL *) palloc(NO_POOL, 
						vl->nvis * sizeof(VISUAL)))) {
		    osi_server_message(MESSAGE_ERROR, "cv_screen_init_visuals: out of stack space");
		    abort();
		}

		/* advance to next visList */
		vl++;
		nvlist++;
	}
	
	/* allocate space for single per-screen list of visuals */
	screen->pRootVisual = NULL;
	screen->numVisuals = num_visuals;
	if (!(screen->visuals = (VISUAL) palloc(NO_POOL, (num_visuals * 
						sizeof(struct visual))))) {
	    osi_server_message(MESSAGE_ERROR, "cv_screen_init_visuals: out of memory");
	    abort();
	}
	for (i=0, pvi = vinfo->vinfo, vl = vlist, 
		pVisual = screen_first_visual(screen), visidx = 0;
	     	i < vinfo->nvinfo; i++, pvi++, vl++) {

		if (!pvi->exported)
		    continue;
		if (i == screen->default_vindex) 
		    defvisidx = visidx + vl->defvisidx;
		for (k = 0; k < vl->nvis; k++, pVisual++, visidx++) {
		    *pVisual = vl->visuals[k];
	            vl->scrvis[k] = pVisual;

		    /* 
		    ** A Wee Bit O' Hair: 
		    ** 
		    ** Each vislist structure contains pointers to where
		    ** we put its visuals in the screen array.  Because
		    ** we swap location 0 in the screen array with the
		    ** default, we need to come back and clean up these
		    ** pointers.  To do this, we record pointers to
		    ** the vislist locations which point to the screen 
		    ** array.
		    */
		    if (pVisual == screen_first_visual(screen))
			fixup_nonroot = &vl->scrvis[k];
		    if (i == screen->default_vindex && k == vl->defvisidx)
			fixup_root = &vl->scrvis[k];
		}
	}

	/* 
	** Server tradition requires the default visual to reside in 
	** screen->visuals[0].    Musn't forget to correct scrvis ptrs!
	*/
	{ struct visual	save_vis;

	  save_vis = screen->visuals[0];	/* 0 is always default */
	  screen->visuals[0] = screen->visuals[defvisidx];
	  screen->visuals[defvisidx] = save_vis;
	  screen->pRootVisual = screen->visuals;
	  screen->rootDepth = screen->pRootVisual->visDepth;

	  /* 
	  ** Hair: now that we've swapped them, we must make previously
	  ** recorded ptrs agree with the swap.
	  */
	  if (fixup_root != fixup_nonroot) {
	      *fixup_root = screen->pRootVisual;
	      *fixup_nonroot = screen->visuals + defvisidx;
	  }
	}

	/* create per-depth lists */
	cv_screen_init_depths(screen, vinfo, vlist, nvlist);

	/* determine number of installed colormaps per depth */
	cv_screen_init_numcmaps(screen, vinfo);

	/* free temporary memory */
	for (i=0, pvi = vinfo->vinfo, vl = vlist; 
		i < vinfo->nvinfo; i++, pvi++) {
            if (!pvi->exported)
	      continue;
	    pfree(vl->visuals);
	    pfree(vl->scrvis);
	    /* vl doesn't correspond to pvi since it sikps
	       the non-exported ones */
	    vl++; 
	}
	DEALLOCATE_LOCAL(vlist);
}

/*
 * cs_resolve_color(pred, pgreen, pblue, pVisual)
 * For gray visuals, calculate the effective luminance
 * Using the NTSC RGB-YIQ matrix. (Only the Y component is displayed).
 * For all visuals, resolve the color to hardware space
 * as defined by bitsPerRGBValue, and then stutter
 * back to protocol (16bit) space. Note that the
 * effective multiplication by 257 when bitsPerRGBValue is 8
 * results in an input value of the form 0xd300 being resolved to
 * the form 0xd3d3
*/

void
cs_resolve_color(pred, pgreen, pblue, pVisual)
    unsigned short *pred, *pgreen, *pblue;
    VISUAL pVisual;
{
    int shift = 16 - pVisual->bitsPerRGBValue;
    unsigned lim = (1 << pVisual->bitsPerRGBValue) - 1;

    if (gray_visual(pVisual)) {
	/* rescale to gray then rgb bits */
	*pred = (30L * *pred + 59L * *pgreen + 11L * *pblue) / (unsigned)100;
	*pblue = *pgreen = *pred = ((*pred >> shift) * 65535) / lim;
    }
    else {
	/* rescale to rgb bits */
	*pred = ((*pred >> shift) * 65535) / lim;
	*pgreen = ((*pgreen >> shift) * 65535) / lim;
	*pblue = ((*pblue >> shift) * 65535) / lim;
    }
}

/*
** Initialize screen information data relating to colormaps.
*/

static void 
cv_screen_init_colormaps (screen)
SCREENINFO	screen;

{
    FAST unsigned int 		i;
    FAST PER_VISUAL_INFO	pvi;

    screen->CreateColormap 	   = cs_create_cmap;
    screen->DestroyColormap	   = cs_destroy_cmap;
    screen->InstallColormap 	   = cs_install_cmap;
    screen->UninstallColormap 	   = cs_uninstall_cmap;
    screen->ListInstalledColormaps = cs_list_installed_cmaps;
    screen->StoreColors 	   = cs_store_colors;
    screen->EqualsColormap	   = cs_equals_cmap;
    screen->EqualsColormapColors   = cs_equals_cmap_colors;
    screen->AttachCanvas	   = cs_rooted_attach_canvas;
    screen->ResolveColor 	   = cs_resolve_color;

    screen->minInstalledCmaps = 1;

    /*
    ** REMINDDDJ: until there is a way to express the max number of
    ** hw cmaps PER VISUAL through the X11 protocol, the value
    ** that we provid for the entire screen is the SUM of the
    ** maximums for each of the visuals.
    */
    screen->maxInstalledCmaps = 0;
    for (i = 0, pvi = screen->rasterVisuals->vinfo; 
	 i < screen->rasterVisuals->nvinfo; 
         i++, pvi++) 
            if (pvi->exported)
	        screen->maxInstalledCmaps += pvi->number_hwcmaps;

    /*
    ** All static class colormaps are pre-defined by the server and placed
    ** in a store on the screen structure.  In CreateColormap(), when creating 
    ** a static class colormap, this store is consulted first.  This ensures
    ** that for any static class, there is only one colormap which exists
    ** for that class.
    **
    ** Note: we must do this BEFORE creating the default map, so it's creation
    ** can also take advantage of the static map store.
    */
    if (!staticmaps_create(screen, 0)) {
	osi_server_message(MESSAGE_ERROR, "cv_screen_init_colormaps: cannot create static class colormaps");
	abort();
    }

    /* Initialize and install the default colormap */
    if (!cs_cmap_init_default(screen)) {
	osi_server_message(MESSAGE_ERROR, "cv_screen_init_colormaps: cannot initialize default colormap");
	abort();
    }
}


/*
 * cv_screeninit
 *	derived from sunBW2Init
 *
 * Results:
 *	None
 *
 * Side Effects:
 *	Most of the elements of the screene are filled in.  The
 *	video is enabled for the frame buffer...
 *
 */
cv_screeninit (index, screen, cv)
    int         index;
    SCREENINFO  screen;		/* the screene to initialize */
    OCANVAS     cv;		/* the screen canvas */
{
    screen->myNum = index;
#ifdef WINDOWGRABBER
    screen->wgClientNum = 0;
#endif

    screen->width = canvas_get_width(cv);
    screen->height = canvas_get_height(cv);

    screen->QueryBestSize = cs_query_best_size;

    cv_screen_init_visuals(screen);
    cv_screen_init_colormaps(screen);
}


COLORMAP staticmaps_get_default();

/*
** Sets up a canvas (which is known to be an orphan canvas) with the default 
** colormap and visual for its depth. This is only used during X11 pixmap 
** creation.
**
** Note: X11 pixmaps do not have any concept of a colormap associated 
** with them; they are just buckets of bits.  However, in the merged server,
** it is possible to perform on X11 pixmaps NeWS operations requiring a 
** colormap.  Thus, some colormap must be assigned to the pixmap.  
** We choose the default static orphan colormap of the appropriate
** depth.  For a fuller explanation of why this is not only okay but
** actually required, refer to the document 
** $(SOURCEDIR)/doc/internals/graphics/pixmaps_and_ocvs.
*/

/* ARGSUSED*/
static int
cs_rooted_attach_canvas (rcv, screen, notused)
RCANVAS		rcv;
SCREENINFO	screen;
COLORLIST	*notused;	/* NOTUSED */

{
    /* Note: the cv screen need not match the cmap screen */
    rcv->screeninfo = screen;

    if (!cv_set_colormap(rcv, staticmaps_get_default(cs_orphanscreen(), 
				canvas_get_visDepth(rcv))))
        return(0);

    /* bind the visual to the canvas */
    rcv->pVisual = rcv->colormap->pVisual;

    return(1);
}


void
cs_Noop()
{
}

void
cs_NotImplemented()
{
    osi_server_message(MESSAGE_ERROR, "Fatal server bug!\nNot Implemented");
    fflush(stderr);
    abort();
}

void

cv_FatalError(msg)
    char       *msg;
{
    osi_server_message(MESSAGE_ERROR, "Fatal server bug!");
    osi_server_message(MESSAGE_ERROR, "Error: %s", msg);
    abort();
}


void
cv_Fatal_Arg (msg, arg)
    char       *msg;
    int         arg;
{
    osi_server_message(MESSAGE_ERROR, "Fatal server bug!");
    osi_server_message(MESSAGE_ERROR, msg, arg);
    abort();
}


/*
 * Return the 'index' screen.  The orphan screen has a special index,
 * ORPHAN_SCREEN_INDEX, that isn't used by any real screen.
 */
SCREENINFO
cs_get_screen_from_myNum(index)
int index;
{
      SCREENINFO screen;

      if (index == ORPHAN_SCREEN_INDEX)
	screen = displayInfo.orphanScreen;
    else
	screen = displayInfo.screens[index];

              if (screen->myNum == index)
	return screen;
    else
	return NULL;
}


initialize_displayinfo()
{
    FAST int i;

    displayInfo.numScreens = 0;
    displayInfo.imageByteOrder = IMAGE_BYTE_ORDER;
    displayInfo.bitmapScanlineUnit = BITMAP_SCANLINE_UNIT;
    displayInfo.bitmapScanlinePad = BITMAP_SCANLINE_PAD;
    displayInfo.bitmapBitOrder = BITMAP_BIT_ORDER;

    displayInfo.numPixmapFormats = NUMFORMATS;
    for (i = 0; i < NUMFORMATS; i++) {
	displayInfo.formats[i] = possiblePixmapFormats[i];
    }

    /*
     * Just in case no screen has depth 1 ....
    */
    {
	int j, k;

	j = indexForBitsPerPixel[1];
	k = indexForScanlinePad[BITMAP_SCANLINE_PAD];
	PixmapWidthPaddingInfo[1].padRoundUp = BITMAP_SCANLINE_PAD - 1;
	PixmapWidthPaddingInfo[1].padPixelsLog2 = answer[j][k];
	j = indexForBitsPerPixel[8]; /* bits per byte */
	PixmapWidthPaddingInfo[1].padBytesLog2 = answer[j][k];
    }
     
    displayInfo.orphanScreen = cs_create_orphanScreen(&displayInfo);
    displayInfo.screens = (SCREENINFO *) NULL;
}


#define STATICMAPS_COLOR_NUM	(MAX_DEPTH+1)
#define STATICMAPS_GRAY_NUM	STATICMAPS_COLOR_NUM
#define STATICMAPS_NUM		(STATICMAPS_COLOR_NUM + STATICMAPS_GRAY_NUM)
#define STATICMAPS_SIZE		(STATICMAPS_NUM * sizeof(COLORMAP))

#define STATICMAPS_OFFSET(gray)	((gray) ? STATICMAPS_COLOR_NUM : 0)

/*
** Creates a store of static class colormaps for the screen.  This is 
** used to ensure uniqueness of static colormaps.
**
** For every static class visual (StaticGray, StaticColor, TrueColor)
** supported by the screen, we create a new colormap for the supported
** visual depth of the visual and stash it.  Where we stash it depends
** on whether the visual is a gray visual.
*/

int
staticmaps_create (screen, orphan)
SCREENINFO	screen;
int		orphan;

{
    FAST int		i;
    FAST COLORMAP	*sm;
    FAST VISUAL		pVisual;

    /* allocate space for gray and color static maps */
    if (!(screen->staticmaps = (COLORMAP *) palloc(NO_POOL, STATICMAPS_SIZE)))
	return 0;

    /* make sure that they are initially zero to cause first-time creation
       in CreateColormap() below */
    for (i = 0, sm = screen->staticmaps; i < STATICMAPS_NUM; i++, sm++)
	*sm = NULL;

    for (i = 0, pVisual = screen_first_visual(screen); 
	 i < screen->numVisuals; 
	 i++, pVisual++) {
	    if (static_visual(pVisual)) {
	        sm = screen->staticmaps + STATICMAPS_OFFSET(gray_visual(pVisual)) +
			pVisual->visDepth;






    	    	if (CreateColormap(FakeClientID(0), screen, pVisual,
	  		   sm,  AllocNone, SERVER_ID) != Success) 
		    goto Bad;			
	        (*sm)->flags |= PredefinedColormap;

		/* 
		** HEURISTIC: for orphan cmaps, creation is good time to update 
		** color list cache because chances are good that an 'imagecanvas'
		** is about to happen.
		*/
		if (orphan)
		    (void) cs_cmap_cache_current_colors(*sm);
	    }
    }

    return 1;

Bad:
    pfree(screen->staticmaps);
    return 0;
}


/*
** Returns the static class colormap corresponding to the "grayness"
** and visual depth of the given visual.
**
** Returns NULL if the colormap has not been pre-defined.
*/

COLORMAP 
staticmaps_get (screen, pVisual)
SCREENINFO	screen;
VISUAL		pVisual;

{
    COLORMAP	*sm;

#ifndef SYSV
    assert(screen->staticmaps);
#endif  SYSV

    sm = screen->staticmaps + STATICMAPS_OFFSET(gray_visual(pVisual)) +
			pVisual->visDepth;

    return *sm;
}


/*
** Returns the static class colormap for the given visual depth.
** If the color class has a corresponding gray class, and 
** the 'grayvis' device modifier has been selected for this screen,
** the gray visual is returned instead of the color one.
**
** Note: this logic is necessary because there is no gray counterpart to 
** the TrueColor visual.  
**
** Returns NULL if the colormap has not been pre-defined.
**
** This is primarily used to implement the NeWS visual inheritence
** rule.
*/

COLORMAP 
staticmaps_get_default (screen, visDepth)
SCREENINFO	screen;
int		visDepth;

{
    COLORMAP	*sm;
    int		gray;

#ifndef SYSV
    assert(screen->staticmaps);
#endif  SYSV

    gray = (visDepth == 1) || grayscale[screen->myNum];

    sm = screen->staticmaps + STATICMAPS_OFFSET(gray) + visDepth;
    if (!*sm)
	 sm = screen->staticmaps + STATICMAPS_OFFSET(0) + visDepth;

    return *sm;
}


/*
** Returns the static and color class colormap for the given visual depth.
** 
** Returns NULL if the colormap has not been pre-defined.
**
** This is primarily used to implement the Orphan Colormap static map store,
** which treats all-gray color lists as color maps for simplicity.
**
** Special note: there is no color colormap for a 1-bit visual, so the gray
** colormap is returned.
*/

COLORMAP 
staticmaps_get_color (screen, visDepth)
SCREENINFO	screen;
int		visDepth;

{
    COLORMAP	*sm;
    int		gray;

#ifndef SYSV
    assert(screen->staticmaps);
#endif  SYSV

    gray = (visDepth == 1);

    sm = screen->staticmaps + STATICMAPS_OFFSET(gray) + visDepth;

    return *sm;
}



/*
** Returns the static and gray class colormap for the given visual depth.
** 
** Returns NULL if the colormap has not been pre-defined.
**
** Note: there is no gray colormap for a 24-bit visual, so the TrueColor
** colormap is returned. 
**
** This is primarily used to assign a colormap to a buildimage canvas, which
** requires linear ramps in each of its channels.
*/

COLORMAP 
staticmaps_get_gray (screen, visDepth)
SCREENINFO	screen;
int		visDepth;

{
    COLORMAP	*sm;

#ifndef SYSV
    assert(screen->staticmaps);
#endif  SYSV

    sm = screen->staticmaps + STATICMAPS_OFFSET(1) + visDepth;
    if (!*sm)
	 sm = screen->staticmaps + STATICMAPS_OFFSET(0) + visDepth;

    return *sm;
}


#ifdef NOTYET
/*
** Currently unused because a screen is never destroyed.
*/

void
staticmaps_destroy (screen)
SCREENINFO	screen;

{
    if (screen->staticmaps);
	pfree(screen->staticmaps);
}
#endif /*NOTYET*/

/*
 * Iterate thru all screens, find the
 * supported depths, and create
 * exactly one entry for each depth 
 * that is supported.
 * Always create an entry for depth 1.
 * Note that before this routine is called, displayInfo contained
 * the list of all possible Formats.
 * After this routine returns, displayInfo is updated
 * to contain only those formats that really are supported on
 * the screens that we've added.
*/
void
initialize_displayinfo_pixmapFormats()
{
  DISPLAYINFO pDisplay = cs_displayinfo();
  SCREENINFO pScreen;
  int nScreens = pDisplay->numScreens;
  int i, j;
  int did_depth[NUM_DEPTHS]; 	/* Records depths we've already added */
  int nFormats = 0; 		/* Count of valid formats */
  struct pixmapFormat *pFormat;
  DEPTH pDepth;
  extern struct pixmapFormat *getFormat();
  
  /* Clear out did_depth array */
  memset(did_depth, 0, sizeof(did_depth));

  did_depth[0] = 1;			/* Depth of zero is never listed */

  pFormat = getFormat(1);
#ifndef SYSV
  assert(pFormat != NULL);
#endif  SYSV
  xnewscopy((char *)&pDisplay->formats[nFormats++], (char *)pFormat,
	 sizeof(struct pixmapFormat));
  did_depth[1] = 1;    	     		/* Depth of 1 is always listed */

  for (i = 0; i < nScreens; i++) { /* each screen */
    pScreen = cs_get_screen_from_myNum(i);
    pDepth = pScreen->allowedDepths;
    for (j = 0; j < pScreen->numDepths; j++, pDepth++) { /* Each depth */
      if (did_depth[cs_depth_depth(pDepth)])
	continue;
      pFormat = getFormat(cs_depth_depth(pDepth));
#ifndef SYSV
      assert(pFormat != NULL);
#endif  SYSV
      xnewscopy((char *)&pDisplay->formats[nFormats++], (char *)pFormat,
	      sizeof(struct pixmapFormat));
      did_depth[cs_depth_depth(pDepth)] = 1;
    }
  }
#ifndef SYSV
  assert(nFormats <= MAXFORMATS); /* else we've smashed some memory */
#endif  SYSV
  pDisplay->numPixmapFormats = nFormats;
}

/*
 * Given a visual depth, returns a pointer to the
 * possible pixmap format for that depth.
*/
struct pixmapFormat *
getFormat(depth)
  int depth; /* The visual depth */
{
  struct pixmapFormat *pFormat = possiblePixmapFormats;
  int i;

  for (i = 0; i < NUMFORMATS; i++, pFormat++) {
    if (depth == cs_pxmapfmt_depth(pFormat))
      return pFormat;
  }
  return (struct pixmapFormat *)NULL;
}
