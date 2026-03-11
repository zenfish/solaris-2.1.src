#ident "@(#)cs_oscr.c	1.21 92/01/27 LIBCSCRIPT SMI"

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
 * Cscript Orphan Screen, Visuals, and Colormaps.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <X11server/resource.h>		/* for CLIENT_ID */
#include "cv_common.h"
#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>
#include <graphics/sh_class.h>
#include <cscript/cs_transform.h>
#include <cscript/cs_cmapst.h>
#include <cscript/cs_canvas.h>
#include <X11/X.h>	


/*
** Orphan Screen of a Display
** 
** The purpose of the orphan screen is to provide consistent, homogenous
** treatment of orphan canvas colormaps by the rest of the server code;
** to avoid special casing the code to distinguish between normal
** colormaps and orphan colormaps.
** 
** An orphan colormap is one which belongs to a NeWS orphan canvas.  
** A unique attribute of a NeWS orphan canvas is that it is not associated
** with any screen of the display; it may be viewed by imaging it to any
** screen of the display.  NeWS orphan canvases are typically created
** using the `readcanvas` operator, which reads in pixel data and 
** an associated colormap from a file, but they can also be created
** using `buildimage`.
** 
** Even though the object data for X11 pixmap is also represented as an
** orphan canvas, it is not a true "orphan" because it's screen field
** is meaningful: it points to the screen on which the pixmap was created.
** Thus, in the colormap and visuals code, it is not necessary to treat an 
** X11 pixmap any different from a normal, mappable window (i.e. "rooted
** canvas").  An orphan screen, therefore, is the screen to which all NeWS 
** orphan canvases point.
** 
** In a previous version of the server, the screen field for orphan
** colormaps was NULL.  This caused a lot of problems for the main-line
** colormap code: it had to worry about checking for pScreen == NULL,
** which complicated the code.  Attaching orphan colormaps to an 
** orphan screen allows both types to be treated pretty much the
** same way.
** 
** If the NeWS client has a handle to an orphan canvas, it may extract
** from it the handle of the associated orphan colormap.  This colormap
** can then be used to set the colormap attribute of a rooted canvas.
** This results in interesting behavior, as described below.
**
** An orphan colormap has the unique characteristic in that while it
** is not associated with any rooted canvas, it has no concept of
** installation.  It cannot be installed or uninstalled.  Attempting
** to do so has no effect.  It is always considered to have a status
** of "uninstalled."
** 
** All orphan colormaps are static.  This means that their contents
** are fixed for the life of the colormap.  An orphan colormap
** can either be the default for a given depth, or one read in
** by 'readcanvas.'  In order to handle the latter type of colormap,
** we keep a cache of previously created orphan colormaps and only
** create a new one if it's not already in the cache.
**
** REMINDDDJ: currently, the orphan colormap cache grows without bound.
*/

extern void    	cs_Noop();
extern int	cs_equals_cmap();
extern int	cs_equals_cmap_colors();
extern COLORMAP	staticmaps_get_color();
extern void     cs_resolve_color();


/*
** REMINDDDJ: KLUDGE
**
** For orphan colormaps, we need to be able to pass a color list
** into the MIT CreateColormap code for use by the orphan screen-
** specific initialization routines.  Rather than changing the MIT
** argument sequences, we simply attach the colorlist to an
** unused field in the screen object during the creation.
*/

#define oscr_creation_colorlist(pScreen) \
    ((pScreen)->myNum)

/* REMIND: NON-PORTABLE */
#define set_oscr_creation_colorlist(pScreen, cl) \
    oscr_creation_colorlist(pScreen) = (int)(cl);
    
/*
** Note: aesthetically, this should probably be attached to the
** screen structure, rather than a global.    
*/

typedef struct oscr_cache_node {
    struct oscr_cache_node *next;
    COLORMAP    	   cmap;
} Oscr_cache_node;

static struct {
    Oscr_cache_node	*ocmaps[NUM_DEPTHS];
} Oscr_cache;


/* ARGSUSED */
static void
cs_oscr_cache_init (oscr)
SCREENINFO	oscr;

{
	/* Currently a no-op; left for future use */
}


/*
** Creates a colormap initialized with the given colors.
**
** This function relies on using an otherwise unused field the orphan 
** screen  to pass the desired color list to the lower-level initialization
** routines.
*/

/* ARGSUSED */
static COLORMAP
cs_oscr_cache_instantiate (oscr, pVisual, colors)
SCREENINFO	oscr;
VISUAL		pVisual;
COLORLIST	*colors;

{
	int		i;
	COLORMAP		cmap;

	/* feed colorlist down to lower levels */
	set_oscr_creation_colorlist(oscr, colors);

	/* create the colormap with given colorlist */
	if (CreateColormap(FakeClientID(SERVER_ID), oscr, pVisual, &cmap, 
			   AllocNone, SERVER_ID) != Success) {
            set_oscr_creation_colorlist(oscr, NULL);
	    return NULL;
        }

        /* since this is a cmap created by NeWS, it's xrdb ref isn't counted */
	cmap->xrdb_counts_ref = 0;
        
        set_oscr_creation_colorlist(oscr, NULL);

	/* 
	** HEURISTIC: for orphan cmaps, this is good time to update 
	** color list cache 
	*/
	(void) cs_cmap_cache_current_colors(cmap);
	
	return cmap;
}


/*
** Add a colormap to the orphan colormap cache for the specified depth.
** The colormap must be an orphan colormap.
**
** If there already is an orphan colormap defined for that depth which
** has the same colors, it is returned.  If not, a new colormap is
** created with these colors.  This colormap is stuffed into the
** cache and returned.
**
** Note: for simplicity, this routine will always end up creating a 
** "color class" colormap, even if the color values are all gray.  
** Gray colormaps are not treated separately.
*/

static COLORMAP
cs_oscr_cache_add (oscr, depth, colors, new)
SCREENINFO	oscr;
int		depth;
COLORLIST	*colors;
int		*new;

{
	Oscr_cache_node		*p;
	int 				(*equals)() = oscr->EqualsColormapColors;
	COLORMAP			cmap;

	assert(depth <= MAX_DEPTH);
        *new = 0;

        /* get the predefined color colormap of the same depth */
        if (!(cmap = staticmaps_get_color(oscr, depth)))
	    return NULL;

	/* validate number of colors */
	if (colors->length > visual_get_ColormapEntries(cmap->pVisual))
	    return NULL;

	/* see if it's the predefined colormap */
	if (equals(cmap, colors))
	    return cmap;

	/* see if it's already defined */
	p = Oscr_cache.ocmaps[depth];
	while (p) {
	    if (equals(p->cmap, colors))
		return p->cmap;
	    p = p->next;
	}

	/* at this point, we know it's a new cmap */

	/* add new colormap to cache, using the same visual as it's predefined 
	   counterpart */
	if (!(cmap = cs_oscr_cache_instantiate(oscr, cmap->pVisual, colors)))
		return NULL;
	if (!(p = (Oscr_cache_node *) palloc(NO_POOL, sizeof(Oscr_cache_node)))) {
		/* Subtle: must use decref, not FreeResource! */
		REF ref;
		assign_ref(ref, cmap);
		decref(ref);
		return NULL;
        }
	p->cmap = cmap;
	p->next = Oscr_cache.ocmaps[depth];
	Oscr_cache.ocmaps[depth] = p;

	*new = 1;
	return cmap;
}


/*
** Deletes a colormap from the orphan colormap cache.
*/

static void
cs_oscr_cache_delete (cmap)
COLORMAP	cmap;

{
	Oscr_cache_node  	  *p, *last;
	int 			  (*equals)();
	int			  depth = cmap->pVisual->visDepth;

    	if (!cmap)
	    return;

        equals = cmap->pScreen->EqualsColormap;

	p = Oscr_cache.ocmaps[depth];
	last = NULL;
	while (p) {
	    if ((p->cmap->mid == cmap->mid) && (equals(p->cmap, cmap))) {
		if (last == NULL) 
			Oscr_cache.ocmaps[depth] = p->next;
		else
			last->next = p->next;
	        pfree(p);
		break;
	    }
	    last = p;
	    p = p->next;
	}
}


static int
cs_orphan_cmap_init_from_cl (cmap, cl)
COLORMAP	cmap;
COLORLIST	*cl;

{
    COLORLIST_ENT 	*ce;
    int		i;
    int	 graymap 	= gray_visual(cmap->pVisual);
    Pixel pixel;

    /* put the specified colors in the colormap */
    for (i = 0, ce = cl->color; i < cl->length; i++, ce++) {
	unsigned short  red, green, blue;
    
        red   = color_8to16(ce->red);
        green = color_8to16(ce->green);
       	blue  = color_8to16(ce->blue);

	/* if color is not gray and this is a gray colormap, convert */
	if (graymap && (red != green || green != blue))
	    red = green = blue = NTSCgray(red, green, blue);
	
	pixel = i;
        if (AllocColor(cmap, &red, &green, &blue, &pixel, SERVER_ID) != Success) 
            return 0;
	assert(pixel == i);
    }

    return 1;
}


/*
** Initializes the contents of a StaticGray orphan colormap with
** a monotonically increasing, linear grayscale ramp from 0 to cmap_size-1.
**
** First see if this colormap is in the cache.  If it is, it
** needn't be created again.
**
** IMPORTANT NOTE: unlike 8-bit rooted StaticGray colormaps associated 
** with display screens, the 8-bit orphan StaticGray is NOT shifted.   
** It is truly monotonically linear.  
**
** Conversely, for 1-bit colormaps, the orphan StaticGray is the
** same format as the rooted StaticGray.   This is because
** 1-bit orphan canvases are internally stored in the server and
** externally stored in raster files in BW2 (inverted) format. 
** buildimage is responsible for taking data in standard PostScript
** format (uninverted) and inverting it into internal format.
*/

static int
cs_orphan_cmap_init_StaticGray (cmap)
COLORMAP	cmap;

{
	int 	    i;
	Pixel       pixel = 0;

	if (cmap_size(cmap) == 2) {	
	    unsigned short	zero = 0, ones = ~0;

            /* 
	    ** 1-bit Orphan StaticGray (Monochrome)
	    ** 
	    ** No cube is attached for this case.  The colors are simply
	    ** allocated directly.
            */

	    if (AllocColor(cmap, &ones, &ones, &ones, &pixel, SERVER_ID) != Success)
		return 0;
	    assert(pixel == 0);
	    if (AllocColor(cmap, &zero, &zero, &zero, &pixel, SERVER_ID) != Success)
		return 0;
	    assert(pixel == 1);

	} else	{
            REF	    ccref;
            int	    size = cmap_size(cmap);

            /* 
	    ** n-bit orphan StaticGray, n != 1
	    ** 
	    ** Attach to the colormap a degenerate color cube which is a gray ramp
	    ** from 0 to 2^n-1 (UNSHIFTED).
            */

	    ccref = cs_colcube_create(0, 0, 0, size, size, CS_COLCUBE_BASE_VALUE, 0);
	    if (is_ref_zero(ccref))
	    	return 0;

	    if (!cs_colcube_instantiate(ccref)) {
		decref(ccref);
		return 0;
	    }

	    /* attach ramp to colormap and allocate color cells */
	    if (!cs_cmap_colcube_bind(CLIENT_ID(cmap->mid), cmap, ccref)) {
		decref(ccref);
	        return 0;
	    }
	}

    return 1;
}


/*
** Server-dependent portion of orphan colormap creation.
**
** Similar as normal server-dependent colormap creation,
** except:
**
**	1) An orphan colormap always has a static class
**
**	2) Orphan colormaps can never be grabbed.
**	
**	3) A StaticGray orphan colormap is unshifted.
**
**	4) If 'initial_contents' non-null, these override
** 	   the default static contents.
*/

static int
cs_orphan_create_cmap (cmap)
COLORMAP	cmap;

{
	COLORLIST	*cl;

	/* initialize implementation private data */
	{ Xnews_cmap_priv *priv;

	  if (!(priv = (Xnews_cmap_priv *) palloc(NO_POOL, sizeof(Xnews_cmap_priv))))
		return 0;
	  memset(priv, (char)0, sizeof(Xnews_cmap_priv));
	  cmap->devPriv = (unsigned char *) priv;
	}

	/* if a non-null colorlist specified, initialize with this list */
	if (cl = (COLORLIST *)oscr_creation_colorlist(cmap->pScreen))
	    return cs_orphan_cmap_init_from_cl(cmap, cl);	
	
	/* otherwise use default initial contents */
	switch (visual_get_class(cmap->pVisual)) {

	/*
	** Note: the pre-defined orphan StaticGray may be different
	** from the rooted one, depending on the depth.
	*/
	case StaticGray:
	    return cs_orphan_cmap_init_StaticGray(cmap);
	
	case StaticColor:
	    /* inherit from superclass */
	    return cs_cmap_init_StaticColor(cmap);

	case TrueColor:
	    /* inherit from superclass */
	    return cs_cmap_init_TrueColor(cmap);

	case GrayScale:
	case PseudoColor:
	case DirectColor:
	default:
	    osi_server_message(MESSAGE_ERROR, "cs_orphan_create_cmap: invalid visual class %d",
		visual_get_class(cmap->pVisual));
	    abort();

	}

	/* NOTREACHED */
}


/*
** Server-dependent portion of orphan colormap destruction.
*/

static void
cs_orphan_destroy_cmap (cmap)
COLORMAP	cmap;

{
    /* pull the node for this one out of the orphan cmap cache */
    cs_oscr_cache_delete(cmap);

    /* free any cached colors */
    if (cs_cmap_priv(cmap)->color_cache)
	pfree(cs_cmap_priv(cmap)->color_cache);

    /* free private data */
    pfree(cs_cmap_priv(cmap));
}


/*
** Orphan-specific function.  This is a no-op because orphan 
** colormaps can never be installed.
*/

/*ARGSUSED*/
static int
cs_orphan_list_installed_cmaps (screen, maps)
SCREENINFO 	screen;
Colormap 	*maps;

{
	return(0);
}


/*
** Server-dependent portion of storing colors into an orphan
** colormap.  Since an orphan colormap can never be installed,
** the only thing we need to do is to invalidate the cache.
*/

/* ARGSUSED */
void
cs_orphan_store_colors(cmap, count, items)
    COLORMAP	cmap;
    int         count;
    CITEM      	*items;
{
	cs_cmap_cache_invalidate(cmap);	
}


/*
** Sets up a canvas (which is known to be an orphan canvas) 
** with a colormap and a visual corresponding to that colormap
**
** If 'clist' is null, the default colormap for the canvas depth
** is assigned. 
**
** If 'clist' is not null, a static class colormap containing 
** these colors is assigned.  If this particular colormap 
** already exists, the existing one is used.  Otherwise, a
** new colormap is created.
**
** Returns 0 if the number of colors is not appropriate for the
** depth (as defined by the default visual of the depth).
**
** Also returns 0 if any memory allocations fail.
*/

static int
cs_orphan_attach_canvas (ocv, oscr, colors)
OCANVAS		ocv;
SCREENINFO	oscr;
COLORLIST	*colors;

{
    int	        depth = canvas_get_visDepth(ocv);
    COLORMAP    cmap;

    /* attach to screen */
    ocv->screeninfo = oscr;

    if (colors) {
        int	new;
        int     set_worked;

        /* get colormap from cache, using specified colors */
	if (!(cmap = cs_oscr_cache_add(oscr, depth, colors, &new)))
	    return 0;

        set_worked = cv_set_colormap(ocv, cmap);

	/*
	** Success case:
	**
	** Because the xrdb ref of a new cmap isn't counted, the ref count
	** for the object is now incorrect.  It should be 1 but
	** it is now actually two.   This decref fixes this.
	**
        ** Failure case:
	**
	** We must destroy the cmap if it was newly created.
	*/
	if (new) {
	  REF ref;
	  assign_ref(ref, cmap);
	  decref(ref);    /* Subtle: not FreeResource! */
	}

        if (!set_worked)
	    return 0;


    } else {

        /* get the predefined color colormap which corresponds to the depth */

	if (!cv_set_colormap(ocv, 	
			     staticmaps_get_color(oscr, canvas_get_visDepth(ocv))))
	    return 0;
    }

    if (!ocv->colormap)
	return 0;

    /* bind the visual to the canvas */
    ocv->pVisual = ocv->colormap->pVisual;

    return 1;
}


SCREENINFO
cs_create_orphanScreen (dpyinfo)
DISPLAYINFO	dpyinfo;

{
	static struct screeninfo 	oscr;	
	static int			did_depth[NUM_DEPTHS];
        struct visual_info vi;
        struct per_visual_info pvi;

	extern	void		cs_Noop();
	VISUAL			visuals_per_depth[NUM_DEPTHS];
	VISUAL			defvis_per_depth[NUM_DEPTHS];
	int			defvisidx_per_depth[NUM_DEPTHS];
	int 			nvis_per_depth[NUM_DEPTHS];
	VISUAL			pVisual, vis;
	int			i, k, nvis;
	struct pixmapFormat 	*format;
					
	/* initialize everything to zero.
	**
	** only the values of the fields defined below matter for 
	** an orphan screen.  The rest are never supposed to be used.
	*/
	memset(&oscr, 0, sizeof(SCREENINFO));

	/* init orphan colormap cache */
	cs_oscr_cache_init(&oscr);

	/*
	** For each display pixmap format, get the static visuals for
	** that memory format.
	*/
	format = dpyinfo->formats;
	nvis = 0;
	for (i = 0; i < dpyinfo->numPixmapFormats; i++, format++) {
	    VISUAL_INFO 	vinfo;
	    int		visDepth = pxmapfmt_get_depth(format);
	    int		rasDepth = pxmapfmt_get_bitsPerPixel(format);

	    if (did_depth[visDepth])
	    	continue;

	    /* 
	    ** open temporary memory raster of appropriate depth 
	    ** in order to get the visual info about it.
	    */

	    { RASTER tmpras;
	             tmpras = Create_Raster(RAS_MEMORY, NULL);
	      Set_Raster(tmpras, RAS_DEPTH, rasDepth);
	      vinfo = (VISUAL_INFO)Get_Raster(tmpras, RAS_VISUAL_INFO);
	      Destroy_Raster(tmpras);
	    }

	    assert(vinfo->nvinfo == 1);

	    /* WARNING: Severe hack. As we don't have the 
	     * real screens yet, we can't get the actual
	     * visualinfo from the screens. We get it from
	     * the memory raster, instead. But this creates
	     * problems for 4bit visuals, so we hack in the
	     * information, as if it were given us by Shapes.
	     */

	    /* close your eyes, this is *really* going to hurt */
#ifdef SMC
	    if (visDepth >= 4 && visDepth < 8) { /* synthesise vinfo */
#else /*SMC*/
	    if (visDepth == 4) { /* synthesise vinfo */
#endif /*SMC*/
	      assert(vinfo != NULL);
	      /* OOPs, we got the 8bit one, doctor it
	      to look exactly like the 4bit pvi */
	      xnewscopy((char *)&vi, (char*)vinfo,
		     sizeof(struct visual_info));
	      xnewscopy((char *)&pvi, (char*)vinfo->vinfo,
		     sizeof(struct per_visual_info));
	      vinfo = &vi;
	      vinfo->vinfo = &pvi;
	      /* only those that differ from 8bit are filled in */
	      pvi.number_hwcmaps = 1;
#ifdef SMC
	      pvi.visual_depth = visDepth;
	      pvi.colormap_entries = 1<<visDepth;
	      pvi.nplanes = visDepth;
#else /*SMC*/
	      pvi.visual_depth = 4;
	      pvi.colormap_entries = 16;
	      pvi.nplanes = 4;
#endif /*SMC*/
	      pvi.bits_per_rgb = 8;
	      pvi.allplanes_member = 1;

	      /* I didn't do it. No one saw me do it.
		 You can't prove a thing */
	    }

	    /* select only static visuals; allow gray visuals */
            if (!vinfo->vinfo->exported)
		    continue;
	    cs_choose_visuals(vinfo->vinfo, 1, 0, 0, 0,
				&nvis_per_depth[visDepth], 
	    		        &visuals_per_depth[visDepth], 
				&defvisidx_per_depth[visDepth]);
	    nvis += nvis_per_depth[visDepth];

	    did_depth[visDepth] = 1;
	}

	oscr.numVisuals = nvis;
	oscr.visuals 	 = (VISUAL) palloc(NO_POOL, (nvis * sizeof(struct visual)));

	vis = screen_first_visual(&oscr);
	for (i = 0; i <= MAX_DEPTH; i++) {
	    if (!did_depth[i])
		continue;

	    /* transfer copies of the visuals onto the single screen list */
	    for (k = 0, pVisual = visuals_per_depth[i];
	         k < nvis_per_depth[i];
	         k++, pVisual++, vis++) {
		    *vis = *pVisual;
		    if (k == defvisidx_per_depth[i])
		        defvis_per_depth[i] = vis;
	    }

	   /* free memory we're done with */
	   pfree(visuals_per_depth[i]);
	}

	oscr.CreateColormap 	     = cs_orphan_create_cmap;
	oscr.DestroyColormap	     = cs_orphan_destroy_cmap;
	oscr.InstallColormap 	     = cs_Noop;
	oscr.UninstallColormap       = cs_Noop;
	oscr.ListInstalledColormaps  = cs_orphan_list_installed_cmaps;
	oscr.StoreColors 	     = cs_orphan_store_colors;
	oscr.EqualsColormap	     = cs_equals_cmap;
	oscr.EqualsColormapColors    = cs_equals_cmap_colors;

	/* Added specifically to support orphan colormaps */
	oscr.AttachCanvas	     = cs_orphan_attach_canvas;

        oscr.ResolveColor 	     = cs_resolve_color;

	/* 
	** pre-defined orphan colormaps will be same as rooted ones 
	** (except for StaticGray).
	*/
        set_oscr_creation_colorlist(&oscr, NULL);

        /* create pre-defined colormaps for all orphan visuals */
        if (!staticmaps_create(&oscr, 1)) {
	   osi_server_message(MESSAGE_ERROR, "cs_create_orphanScreen: cannot create static class colormaps\n");
	   abort();
	}

	return &oscr;
}



/*
** Search the visual list of the given screen for the FIRST
** visual of the given class and visual depth.  Return NULL 
** if not found.
*/

VISUAL
cs_visual_find (screen, class, visDepth)
SCREENINFO	screen;
int		class;
int		visDepth;

{
	int	i;
	VISUAL	pVisual = screen_first_visual(screen);

	for (i = 0; i < screen->numVisuals; i++, pVisual++)
		if (pVisual->class == class &&
		    pVisual->visDepth == visDepth)
			return pVisual;

	return NULL;
}
