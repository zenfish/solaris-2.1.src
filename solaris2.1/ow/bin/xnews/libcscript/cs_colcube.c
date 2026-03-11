#ident "@(#)cs_colcube.c	1.12 92/01/27 LIBCSCRIPT SMI"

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

/*
** Color Cube Utility Routines.
** 
** A color cube is a linear arrangement of a 3-dimensional, sampled RGB 
** color space which is in the shape of a cube.  In addition, there
** is an extra pallette of grays, in addition to those found on the
** diagonal of the color cube.  This gray pallette is (loosely) 
** referred to as the "gray ramp." even though it does not have
** a constant slope.   Together, the color cube and gray ramp colormap 
** entries comprise a "color cube/ramp."   They are also referred to as,
** simply, the "color cube."  Places where only the color portion is being 
** dealt with should be apparent from the context.
**
** The color cube may consist of a gray ramp only by specifying the
** number of red, green, and blue samples to all be 0.
**
** The main purpose of the
** There are some situations in which we want the 
**
** FIXME
*/

#include <stdio.h>
#include <X11/X.h>
#include <X11/Xproto.h>
#include "cv_common.h"
#include <cscript/cscript.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11server/misc.h>		/* for min and max */

/*
** Forward References 
*/

static void colcube_cube_update();
static void colcube_ramp_update();
static int colcube_inverse_update();
static int compute_diag_grays();


/*
** Color Cube Geometry Definitions.
**
** The color cube is arranged as follows:
**
**
**	+-----------------------+
**	|			|
**	|			|
**	|	Bottom		|
**	|	Unused		|
**	|			|
**	|			|
**	+-----------------------+
**	|			| <---	base		--+
**	|			|			  |
**	|      Gray Ramp	|			  |  nagray
**	|			|			  |
**	|			|			--+
**	+-----------------------+
**	|     color black	| <--   color_start     --+
**	+-----------------------+			  | 
**	|			| 			  |
**	|			| 			  |
**	|			| 			  |
**	|			|			  |
**	|      <colors>		| 			  |  nred * ngreen * nblue
**	|     	 		| 			  |
**	|      			|			  |
**	|			|			  |
**	+-----------------------+			  | 
**	|     color white	|			  |
**	+-----------------------+                       --+
**	|			|
**	|			|
**	|     Top Unused	|
**	|			|
**	|			|
**	+-----------------------+
**
**
** Black is always the first entry in the color portion, white is always the
** last.   The gray ramp never contains a white or a black.
**
** Note: these pixels are always present in the color portion regardless
** of whether they are overridden to be a pixel outside of the cube.
** This is necessary to be compatible with the format of an X11 Standard
** Colormap property.
**
** If the "top unused" portion is empty, the cube is said to be "top adjusted."
**
*/

#define cube_start(cc)\
    (cc)->base

#define gray_start(cc)\
    cube_start(cc)

#define color_start(cc)\
    (gray_start(cc) + (cc)->nagray)

#define color_black_pixel(cc)\
    color_start(cc)

#define color_white_pixel(cc)\
    (color_start(cc) + (cc)->color_size - 1)

#define cube_last(cc)\
    color_white_pixel(cc)

/* size of color cube "proper" (gray ramp + color portion only) */
#define cube_ramp_size(cc)\
    ((cc)->color_size + (cc)->nagray)


/*
** Miscellaneous Local Definitions.
*/

#define alloc_type(type)\
    ((type *)(snoopcalloc(NULL, 1, sizeof(type))))

#define alloc_ntype(n, type)\
    ((type *)(snoopcalloc(NULL, (n), sizeof(type))))

#define MAX_INTENSITY		255
#define NUM_INTENSITIES		(MAX_INTENSITY+1)

typedef struct gray_entry {
    Pixel	pixel;
    Intensity	level;
} Gray_entry;


/*
** Creates a color cube of the given size.
**
** If base_mode is CS_COLCUBE_BASE_VALUE, base is the base pixel at which to start
** the cube.
**
** If base_mode is CS_COLCUBE_BASE_TOPADJUST, the base is chosen so the cube
** is justified to the top of the colormap.
**
** If base_mode is CS_COLCUBE_BASE_OFFSET, base is taken to be an offset.
** 
** If the offset is non-negative, it is taken to be the offset base of the cube
** from the bottom of the colormap (0).
**
** If the offset is negative, it is taken to be the offset of the TOP of
** the cube from the top of the colormap.
*/

REF 
cs_colcube_create (nred, ngreen, nblue, nagray, colormap_size, base_mode, base)
int	nred, ngreen, nblue;
int	nagray;
int	colormap_size;
int	base_mode;
int	base;

{
    REF	 	ccref;
    Color_cube	*cc;

    /*
    ** validate attributes.
    */

    /* if not gray only, then there must be at least one sample in 
       each direction. */
    if (nred != 0 || ngreen != 0 || nblue != 0)
        if (nred <= 1 || ngreen <= 1 || nblue <= 1)
	    return NULLREF;

    /* allocate object */
    ccref = pnew(NO_POOL, cs_color_cube_type, 0);
    if (is_ref_zero(ccref))
        return NULLREF;
    cc = colcube_ref(ccref);
    
    /* set public attributes */
    cc->nred 		= nred;
    cc->ngreen 		= ngreen;
    cc->nblue 		= nblue;
    cc->nagray 		= nagray;
    cc->colormap_size	= colormap_size;

    cc->color_size 	= nred * ngreen * nblue;
    if (cube_ramp_size(cc) > colormap_size) 
	goto Bad;
    cc->boverride    	= CS_COLCUBE_PIXEL_UNSPECIFIED;
    cc->woverride 	= CS_COLCUBE_PIXEL_UNSPECIFIED;

    /* calculate base */
    switch (base_mode) {

    case CS_COLCUBE_BASE_VALUE:
	cc->base = base;
        break;

    case CS_COLCUBE_BASE_TOPADJUST:
        cc->base = cc->colormap_size - cube_ramp_size(cc);
        break;

    case CS_COLCUBE_BASE_OFFSET:
        if (base >=  0)
	    cc->base = base;
        else 
	    cc->base = colormap_size - cube_ramp_size(cc) + base;
        break;

    default:
	goto Bad;
    }

    if (cube_start(cc) >= colormap_size || 
	cube_last(cc) >= colormap_size)
	    goto Bad;

    /* initialize some private attributes */
    cc->cube_grays 	= compute_diag_grays(nred, ngreen, nblue);
    cc->total_grays 	= nagray + cc->cube_grays;

    /* allocate private tables */

    if (!(cc->red_map   = alloc_ntype(colormap_size, Intensity)) ||
        !(cc->green_map = alloc_ntype(colormap_size, Intensity)) ||
        !(cc->blue_map  = alloc_ntype(colormap_size, Intensity)))
        goto Bad;

    if (cc->color_size) {
        if (!(cc->red_inv   = alloc_ntype(NUM_INTENSITIES, Pixel)) ||
            !(cc->green_inv = alloc_ntype(NUM_INTENSITIES, Pixel)) || 
            !(cc->blue_inv  = alloc_ntype(NUM_INTENSITIES, Pixel))) 
            goto Bad;
    }

    if (!(cc->gray_inv = alloc_ntype(NUM_INTENSITIES, Pixel)))
        goto Bad;

    return ccref;

Bad:
    decref(ccref);
    return NULLREF;        
}


void
cs_colcube_destroy (ccref)
REF ccref;

{
    if (!is_ref_zero(ccref)) {
	Color_cube		*cc = colcube_ref(ccref);
        Cube_cmap_binding	*b, *bnext;

        if (cc->red_map)     pfree(cc->red_map);
        if (cc->green_map)   pfree(cc->green_map);
        if (cc->blue_map)    pfree(cc->blue_map);
        if (cc->red_inv)     pfree(cc->red_inv);
        if (cc->green_inv)   pfree(cc->green_inv);
        if (cc->blue_inv)    pfree(cc->blue_inv);
        if (cc->gray_inv)    pfree(cc->gray_inv);

        /* destroy colormap bindings */
	b = cc->bound_cmaps;
	while (b) {
	    bnext = b->next;
	    pfree(b);		    
	    b = bnext;
	}

        pfree(cc);
    }
}

/*
** Changes the attributes of an existing color cube.  The black/white
** overrides are set to "unspecified."
**
** The cube should be reinstantiated after calling this routine
** in order to update it's tables.
**
** Note: the colormap size isn't allowed to be changed.
**
** The arguments have the same meaning as in cs_colcube_create().
**
** 0 is returned if the new attributes are invalid.  The original
** cube is not changed if this happens.
*/

int
cs_colcube_change (ccref, nred, ngreen, nblue, nagray, base_mode, base)
REF	ccref;
int	nred, ngreen, nblue;
int	nagray;
int	base_mode;
int	base;

{
    Color_cube *cc = colcube_ref(ccref);
    int	       thebase;
    int	       size;
    int	       color_size;
    Pixel      *red_inv, *green_inv, *blue_inv;
    int	       had_invs, want_invs;        

    /*
    ** validate attributes.
    */

    /* if not gray only, then there must be at least one sample in 
       each direction. */
    if (nred != 0 || ngreen != 0 || nblue != 0)
        if (nred <= 1 || ngreen <= 1 || nblue <= 1)
	    return (0);

    /* validate base and sizes */
    color_size = nred * ngreen * nblue;
    size = color_size + nagray;
    if (size > cc->colormap_size)
	return (0);
    switch (base_mode) {
    case CS_COLCUBE_BASE_VALUE:
	thebase = base;
        break;
    case CS_COLCUBE_BASE_TOPADJUST:
        thebase = cc->colormap_size - size;
        break;

    case CS_COLCUBE_BASE_OFFSET:
        if (base >=  0)
	    thebase = base;
        else 
	    thebase = cc->colormap_size - size + base;
        break;

    default:
	return (0);
    }

    if (thebase >= cc->colormap_size || 
	(thebase + size - 1) >= cc->colormap_size)
	    return (0);

    had_invs  = (cc->color_size > 0);
    want_invs = (color_size > 0);

    /* allocate private tables if not allocated before */
    if  (!had_invs && want_invs)  {
        if (!(red_inv   = alloc_ntype(NUM_INTENSITIES, Pixel)))
	    return (0);
	if (!(green_inv = alloc_ntype(NUM_INTENSITIES, Pixel))) {
	    pfree(red_inv);
	    return (0);
	}
	if (!(blue_inv = alloc_ntype(NUM_INTENSITIES, Pixel))) {
	    pfree(red_inv);
	    pfree(green_inv);
	    return (0);
	}
    }

    /*
    ** At this point, we can no longer fail.  Commit to changing attrs.
    */

    cc->nred 		= nred;
    cc->ngreen 		= ngreen;
    cc->nblue 		= nblue;
    cc->nagray 		= nagray;
    cc->base		= thebase;
    
    cc->color_size 	= color_size;
    cc->boverridden	= 0;
    cc->boverride    	= CS_COLCUBE_PIXEL_UNSPECIFIED;
    cc->woverridden	= 0;
    cc->woverride 	= CS_COLCUBE_PIXEL_UNSPECIFIED;

    /* initialize some private attributes */
    cc->cube_grays 	= compute_diag_grays(nred, ngreen, nblue);
    cc->total_grays 	= nagray + cc->cube_grays;

    if (!had_invs && want_invs) {

        cc->red_inv   = red_inv;
        cc->green_inv = green_inv;
        cc->blue_inv  = blue_inv;

    } else if (had_invs && !want_invs) {

        /* free private tables not needed anymore */
	pfree(cc->red_inv);
	cc->red_inv = NULL;
	pfree(cc->green_inv);
	cc->green_inv = NULL;
	pfree(cc->blue_inv);
	cc->blue_inv = NULL;

    } 

    return (1);
}


/*
** Recalculates the channel maps and inverse channel maps for
** a color cube based on the current attribute values.
** 
** 
** Returns 0 on failure, 1 otherwise.
*/

int
cs_colcube_instantiate (ccref)
REF ccref;

{
    Color_cube  *cc = colcube_ref(ccref);
    Pixel 	cb, cw;
    Pixel	bpix, wpix;
    Gray_entry  *cube_diag_grays = NULL;
    int		status;

    /* determine black and white locations in the cube */
    if (cc->color_size) {
        cb = color_black_pixel(cc);
        cw = color_white_pixel(cc);
        if (cw >= cc->colormap_size || cw < cb)
            return 0;
    } else {

        /* 
        ** gray only - values will be a form a linear, monotonically 
        ** increasing ramp.
        */
        cb = gray_start(cc);
	cw = gray_start(cc) + cc->nagray - 1;
    }

    cc->total_size = cube_ramp_size(cc);

    /* see if black pixel is overridden */
    if (cc->boverride == CS_COLCUBE_PIXEL_UNSPECIFIED)
        bpix = cb;
    else {
        bpix = cc->boverride;
        if (bpix != cb) {
	    /* make sure not in cube */
            if (bpix > cb && bpix <= cw)
		return 0;
	    /* make sure doesn't overlap white */
	    if (bpix == cc->woverride)
		return 0;
	    cc->total_size++;
	    cc->boverridden = 1;
	}
    }

    /* see if white pixel is overridden */
    if (cc->woverride == CS_COLCUBE_PIXEL_UNSPECIFIED)
        wpix = cw;
    else {
        wpix = cc->woverride;
        if (wpix != cw) {
	    /* make sure not in cube */
            if (wpix >= cb && wpix < cw)
		return 0;
	    /* make sure doesn't overlap white */
	    if (wpix == cc->boverride)
		return 0;
	    cc->total_size++;
	    cc->woverridden = 1;
	}
    }

    /* allocate temporary storage for grays which are in the color cube */
    if (cc->color_size) 
        if (!(cube_diag_grays = (Gray_entry *) ALLOCATE_LOCAL(cc->cube_grays * 
						sizeof(Gray_entry))))
            return 0;

    /* calculate color cube and gray ramp intensities */
    colcube_cube_update(cc, cube_diag_grays);
    colcube_ramp_update(cc, cube_diag_grays);

    /* calculate RGB -> pixel lookup tables */
    status = colcube_inverse_update(cc, cube_diag_grays);

    if (cc->color_size)
        DEALLOCATE_LOCAL(cube_diag_grays);

    return status;
}


/*
** Returns an array of the pixels instantiated for a color cube.
** The array should be freed when it is no longer needed.
**
** The size of the array is returned by cs_colcube_get_size().
*/

Pixel *
cs_colcube_get_pixels (ccref)
REF ccref;

{
    Color_cube  *cc = colcube_ref(ccref);
    int		size = cs_colcube_get_size(ccref);
    Pixel	*ppix, *pp, pixel;
    int		i = 0;

    if (!(ppix = alloc_ntype(size, Pixel))) 
	return NULL;

    /* collect grays in ramp and colors in cube */
    for (pixel = cc->base, pp = ppix; i < cube_ramp_size(cc); i++, pixel++)
        *pp++ = pixel;

    /* add in black and white (if overridden) */
    if (cc->boverridden)
	*pp++ = cc->boverride;
    if (cc->woverridden)
	*pp++ = cc->woverride;
	
    return ppix;
}

/*
** Returns an array of the pixels and colors which should be allocated 
** for the given color cube.  The array should be freed when it is no 
** longer needed.
**
** The size of the array is returned by cs_colcube_get_size().
*/

CITEM *
cs_colcube_get_citems (ccref)
REF ccref;

{
    Color_cube  *cc = colcube_ref(ccref);
    int		size = cs_colcube_get_size(ccref);
    int		i;
    Pixel	*ppix, *pp;
    CITEM	*citems, *pci;

    if (!(ppix = cs_colcube_get_pixels(ccref)))
	return NULL;
    
    if (!(citems = alloc_ntype(size, CITEM))) 
	return NULL;

    for (i = 0, pp = ppix, pci = citems; i < size; i++, pp++, pci++) {
        pci->pixel  = *pp;
	pci->red    = color_8to16(cc->red_map[*pp]);        
	pci->green  = color_8to16(cc->green_map[*pp]);
	pci->blue   = color_8to16(cc->blue_map[*pp]);        
        pci->flags = DoRed | DoGreen | DoBlue;
    }

    pfree(ppix);

    return citems;
}



/*
** Returns the black pixel defined in the given color cube.
** It may be the one in the color portion of the cube or, if
** overridden, the override black pixel.
*/

Pixel
cs_colcube_get_black_pixel (ccref)
REF ccref;

{
    Color_cube  *cc = colcube_ref(ccref);

    return cc->boverridden 
		? cc->boverride 
		: cc->gray_inv[0];
}


/*
** Returns the white pixel defined in the given color cube.
** It may be the one in the color portion of the cube or, if
** overridden, the override white pixel.
*/

Pixel
cs_colcube_get_white_pixel (ccref)
REF ccref;

{
    Color_cube  *cc = colcube_ref(ccref);

    return cc->woverridden 
		? cc->woverride 
		: cc->gray_inv[MAX_INTENSITY];
}


/*
** Fills and X11 standard colormap structure with the corresponding
** attributes from the given cube/ramp.
**
** Note: only the color part of the cube/ramp is described.  It is
** not possible to describe the gray ramp with an X11 standard colormap
** property.
**
** Note: There are some possible cubes which cannot be described
** by an X11 Standard Colormap property, namely, those which have
** an empty color portion.  In this case, 0 is returned.  Otherwise,
** 1 is returned.
*/

int
cs_colcube_get_X11_description (ccref, stdcmap)
REF 			ccref;
XStandardColormap	*stdcmap;

{
    Color_cube  *cc = colcube_ref(ccref);

    if (!cc->color_size)
        return 0;

    /* number of samples is guaranteed to be at least 1 */
    stdcmap->red_max	= cc->nred - 1;
    stdcmap->red_mult	= 1;
    stdcmap->green_max	= cc->ngreen - 1;
    stdcmap->green_mult	= cc->nred * cc->nblue;
    stdcmap->blue_max	= cc->nblue - 1;
    stdcmap->blue_mult	= cc->nred;
    stdcmap->base_pixel = color_start(cc);

    return 1;
}


#define	DOWN	0
#define UP	1

/*
** This routines shifts a color cube either up or down in a colormap
** by a given number of pixels.  If count is positive the shift is
** upward; if it is negative, the count is downward.
**
** Note: the requested shift may not be honored, there may be another
** allocated pixel in the colormap, not in the cube, which may be 
** in the way.  The shift will be up to, but not into or past, this
** pixel.  The black and white override pixels specified for a cube
** may also be a barrier to the shift.
**
** The cube is required to not be bound to the colormap.   This is
** necessary because the pixels will have to be reallocated as a 
** result of the shift.
**
** 0 is returned on failure, 1 on success.
**
** REMINDDDJ:
**
** This routine only handles the simpler case of shifting a color
** cube in a static map.  In this case, you don't have to check
** for collisions with other non-cube pixels, because the only
** allocations that exist in a static map are cube pixels.
** Later on it might be desirable to make this work for dynamic
** maps as well, but this is a lot more work.  It would require
** calculating the fences for ALL colormaps to which the cube is
** bound and calculating the maximum shift count based on their
** union.
*/

int
cs_colcube_shift (ccref, count)
REF 		ccref;
int		count;

{
    Color_cube  *cc = colcube_ref(ccref);
    int	        direction;
    int	        fence;
    int	        ccfirst, cclast;
    int	        maxshift;

    /* this condition permits us to use signed integer arithmetic for pixels */
    assert(cc->colormap_size <= MAX_CMAP_SIZE);

    if (count == 0)
	return 1;

    direction = (count > 0) ? UP : DOWN;
    if (direction == DOWN)
	count = - count;

    /* 
    ** REMINDDDJ: Assume cube is unbound, has no overrides, 
    ** and it's colormaps are empty.
    */
    fence = (direction == UP) ? cc->colormap_size : -1;
    ccfirst = cube_start(cc);
    cclast  = cube_last(cc);

    /* the maximum we can shift is up to the fence */
    maxshift = (direction == UP) 
		    ? fence - cclast - 1
		    : ccfirst - fence - 1;

    /* shift until we bump into something */
    count = min(count, maxshift);

    /* apply the shift */
    if (direction == UP)
	cc->base += count;
    else    
        cc->base -= count;

    return 1;
}


/*
** Applies only to color cubes which are degenerate (gray ramps).
**
** Rotates the ramp by the offset amount.  If offset is positive,
** the ramp is rotated upward (toward the end of the colormap).
** If the offset is negative, the ramp is rotated downward
** (toward 0).
**
** The red, green, and blue map tables and the gray inverse table 
** are all updated.  The base of the ramp remains the same.
**
** 0 is returned if the color cube is not degenerate or if temporary
** local memory cannot be allocated.
*/

int
cs_colcube_rotate_ramp (ccref, count)
REF     ccref;
int	count;

{
    Color_cube      *cc = colcube_ref(ccref);
    Intensity       *save_red;	
    Intensity       *save_green;
    Intensity       *save_blue;	
    Pixel	    base, pixel, pfence;
    int		    ngray;
    int		    save_size;
    int		    abscount = count >= 0 ? count : -count;

    /* only applies to degenerate color cubes (gray ramps) */
    if (cc->color_size)
	return 0;

    /* test for trivial no-op */
    if (abscount == 0 ||
	abscount == cc->nagray)
	return 1;

    if (abscount > cc->nagray) 
	abscount = abscount % cc->nagray;

    /* allocate temporary storage */
    save_size = abscount * sizeof(Intensity);
    if (!(save_red = (Intensity *) ALLOCATE_LOCAL(3 * save_size)))
	return 0;
    save_green = save_red + abscount;
    save_blue  = save_green + abscount;

    base = gray_start(cc);
    ngray = cc->nagray;

    cc->rot_count = count;
    
    if (count > 0) {

	/* 
	** Shift Upward.
	*/

	xnewscopy(save_red,   &cc->red_map[base + ngray - count],   save_size);
	xnewscopy(save_green, &cc->green_map[base + ngray - count], save_size);
	xnewscopy(save_blue,  &cc->blue_map[base + ngray - count],  save_size);

	pfence = base + count;
	for (pixel = base + ngray - 1; pixel >= pfence; pixel--) {
	    cc->red_map[pixel]   = cc->red_map[pixel - count];
	    cc->green_map[pixel] = cc->green_map[pixel - count];
	    cc->blue_map[pixel]  = cc->blue_map[pixel - count];
	}

	xnewscopy(&cc->red_map[base],   save_red,   save_size);
	xnewscopy(&cc->green_map[base], save_green, save_size);
	xnewscopy(&cc->blue_map[base],  save_blue,  save_size);
			
    } else {

	/* 
	** Shift Downward.
	*/
	
	count = abscount;

	xnewscopy(save_red,   &cc->red_map[base],   save_size);
	xnewscopy(save_green, &cc->green_map[base], save_size);
	xnewscopy(save_blue,  &cc->blue_map[base],  save_size);

	count = abscount;
	pfence = base + ngray - count;
	for (pixel = base; pixel <= pfence; pixel++) {
	    cc->red_map[pixel]   = cc->red_map[pixel + count];
	    cc->green_map[pixel] = cc->green_map[pixel + count];
	    cc->blue_map[pixel]  = cc->blue_map[pixel + count];
	}

	xnewscopy(&cc->red_map[base + ngray - count],   save_red,   save_size);
	xnewscopy(&cc->green_map[base + ngray - count], save_green, save_size);
	xnewscopy(&cc->blue_map[base + ngray - count],  save_blue,  save_size);

    }

    if (!colcube_inverse_update(cc, NULL))
	return 0;

    return 1;
}


/*
** Record given colormap as being bound to this color cube.
*/

int
cs_colcube_record_bind (ccref, cmap)
REF     	ccref;
COLORMAP	cmap;

{
    Color_cube      	*cc = colcube_ref(ccref);
    Cube_cmap_binding	*b;

    if (!(b = alloc_type(Cube_cmap_binding)))
        return 0;
    b->cmap = cmap;

    /* add to front of list */
    b->next = cc->bound_cmaps;
    cc->bound_cmaps = b;    

    return (1);
}


/*
** Forget binding between given cube and given colormap.
**
** Does nothing if binding
*/

void
cs_colcube_record_unbind (ccref, cmap)
REF     	ccref;
COLORMAP	cmap;

{
    Color_cube      	*cc = colcube_ref(ccref);
    Cube_cmap_binding	*b, *blast;

    b = cc->bound_cmaps;
    blast = NULL;
    while (b) {
	if (b->cmap == cmap) {
	    if (blast == NULL) 
		/* first in list */
		cc->bound_cmaps = b->next;		
	    else 
		blast->next = b->next;		
	    pfree(b);
	    return;	
	}
        blast = b;
	b = b->next;
    }
}


/*
** Returns the list of colormaps which are bound to the given
** cube and then detaches the list from the cube.  The list
** is expected to be freed by the caller.
**
** This function is used in unbinding a cube from several colormaps
** and then later rebinding.  The caller should do the following:
**
**	1) Call this routine to get the list of bound colormaps.
**
**	2) For each colormap in this list, call cs_cmap_colcube_unbind().
** 	   Note: since the cube no longer thinks any colormap is bound, the
**	   calls to cs_colcube_record_unbind() are no-ops.
** 
** 	3) Modify the color cube as needed.
** 
** 	4) For each colormap in the bound list, call cs_cmap_colcube_record_bind().
**	   This will create a new bound list attached to the cube.
** 
** 	5) Destroy the original bound list.  It is no longe needed.
** 
** The caller is expected to do these steps in order to maintain consistency.
*/

Cube_cmap_binding *
cs_colcube_get_bindings_and_forget (ccref)
REF     	ccref;

{
    Color_cube      	*cc = colcube_ref(ccref);
    Cube_cmap_binding   *b;

    b = cc->bound_cmaps;    
    cc->bound_cmaps = NULL;

    return b;
}



/*******************************************************
**						      **
**		Internal Routines		      **
**						      **
*******************************************************/

/*
** Same as colcube_cube_update() except doesn't actually calculate
** the maps.  It only calculates how many gray values are on the
** diagonal of the given color cube configuration.
*/

static int
compute_diag_grays (nred, ngreen, nblue)
int	nred, ngreen, nblue;

{
    int		r, g, b;
    int		red, green, blue;
    int		diag_grays = 0;

    for (g = 0; g < ngreen; g++)
	for (b = 0; b < nblue; b++)
	    for (r = 0; r < nred; r++) {
		red   = (r * MAX_INTENSITY) / (nred - 1);
		green = (g * MAX_INTENSITY) / (ngreen - 1);
		blue  = (b * MAX_INTENSITY) / (nblue - 1);
		if (GRAY_COLOR(red, green, blue))
		    diag_grays++;
	    }

    return diag_grays;
}


static void
colcube_cube_update (cc, cube_diag_grays)
Color_cube	*cc;
Gray_entry	*cube_diag_grays;

{
    Intensity	*pr, *pg, *pb;
    int		r, g, b;
    int		ncgl = 0;
    Pixel	pix;

    /* check for gray only */
    if (!cc->color_size)
        return;
        
    /* initialize unused with white/black */
    for (r = 0; r < 255; r+=2) {
	cc->red_map[r]     = 255;
	cc->green_map[r]   = 255;
	cc->blue_map[r]    = 255;
	cc->red_map[r+1]   = 0;
	cc->green_map[r+1] = 0;
	cc->blue_map[r+1]  = 0;
    }

    /* generate color cube */
    pix = color_start(cc);
    pr = cc->red_map + pix;
    pg = cc->green_map + pix;
    pb = cc->blue_map + pix;
    for (g = 0; g < cc->ngreen; g++)
	for (b = 0; b < cc->nblue; b++)
	    for (r = 0; r < cc->nred; r++, pix++) {
		*pr++ = (r * MAX_INTENSITY) / (cc->nred - 1);
		*pg++ = (g * MAX_INTENSITY) / (cc->ngreen - 1);
		*pb++ = (b * MAX_INTENSITY) / (cc->nblue - 1);
		if (GRAY_COLOR(*(pr-1), *(pg-1), *(pb-1))) {
		    cube_diag_grays[ncgl].pixel = pix;
		    cube_diag_grays[ncgl++].level = *(pr-1);
		}
	    }

    assert(ncgl == cc->cube_grays);
}


static void
colcube_ramp_update (cc, cube_diag_grays)
Color_cube	*cc;
Gray_entry	*cube_diag_grays;

{
    Intensity	*pr, *pg, *pb;
    int    	i;

    pr = cc->red_map + gray_start(cc);
    pg = cc->green_map + gray_start(cc);
    pb = cc->blue_map + gray_start(cc);

    if (!cc->color_size) {
        float    slope;

        /* 
        ** gray only - generate gray values to form a linear, monotonically 
        ** increasing ramp.
        */
        slope = MAX_INTENSITY / (cc->nagray - 1);
        for (i = 0; i < cc->nagray; i++)
	    *pr++ = *pg++ = *pb++ = i * slope;

    } else {
        int    this_gray;
        int    placed;
        int    r, g;
        int    size = cc->colormap_size;
    
        /* 
        ** generate gray values not in color portion so that, taken
        ** together, a linear, monotonically increasing ramp is formed.
        */

        this_gray = 0;
        placed = 0;
        for (g = 0; g < cc->cube_grays; g++) {
    	    if ((r = (int)cube_diag_grays[g].level * cc->total_grays / size 
				- placed + 1) > 1) {
    	        register    k;
    	        register    delta = cube_diag_grays[g].level - this_gray;
    
    	        for (k = 1; k < r; k++) {
    		    *pr++ = *pg++ = *pb++ = this_gray + k * delta / r;
		    placed++;
	        }
	    }
	    this_gray = cube_diag_grays[g].level;
	    placed++;
        }
    }
}


static void
compute_inverse (N, stride, offset, inverse, invtabsize)
int		N;
int		stride;
int    		offset;
Pixel	 	*inverse;
int		invtabsize;

{
    register short ipos;
    register    halfslot = invtabsize / N / 2;

    for (ipos = 0; ipos < invtabsize; ipos++) {
	inverse[ipos] = (ipos * N - halfslot) / invtabsize * stride + offset;
    }
}


static int
grcomp(a, b)
    unsigned short *a,
               *b;
{
    return *a - *b;
}


static int
colcube_inverse_update (cc, cube_diag_grays)
Color_cube	*cc;
Gray_entry	*cube_diag_grays;

{
    int			i, level;
    int			g = 0;
    Intensity		*pg;
    unsigned short      *graytable;

    /* 
    ** calculate inverse of cube
    */

    if (cc->color_size) { 
        compute_inverse(cc->nred, 1, 0, cc->red_inv, NUM_INTENSITIES);
        compute_inverse(cc->ngreen, cc->nred * cc->nblue, 0, cc->green_inv,
			NUM_INTENSITIES);
        compute_inverse(cc->nblue, cc->nred, color_start(cc), cc->blue_inv,
			NUM_INTENSITIES);
    }

    /* 
    ** calculate inverse of gray ramp 
    */ 

    if (!(graytable = (unsigned short *) ALLOCATE_LOCAL(cc->colormap_size * 
						      sizeof(unsigned short))))
	return 0;

    /* collect ramp grays into table */
    { int gstart = gray_start(cc);
    
      for (i = 0, pg = cc->red_map + gstart; i < cc->nagray; i++, pg++)
	graytable[g++] = (*pg << 8) | (i+gstart);
    }

    if (cc->color_size) {

        /* collect cube grays into table */
        for (i = 0; i < cc->cube_grays; i++)
	    graytable[g++] = (cube_diag_grays[i].level << 8) | 
			     (cube_diag_grays[i].pixel);

	/* sort the table */
	qsort(graytable, g, sizeof graytable[0], grcomp);

	/* Warning: this loop doesn't handle 0 in the graytable very well */
        level = 0;
        for (i = 1; i < g; i++) {
	    register int   mid = ((int)(graytable[i - 1] >> 8) + ((int)graytable[i] >> 8)) >> 1;
	    while (level < mid)
	        cc->gray_inv[level++] = graytable[i - 1] & 0xff;
	}
	while (level < NUM_INTENSITIES)
	    cc->gray_inv[level++] = graytable[g - 1] & 0xff;

    } else {
        int	size = cc->colormap_size;

        /* 
        ** gray only - values are a linear, monotonically increasing ramp,
	** which may be rotated.
	** 
	** FIXME: does not deal with ramps that are subsets of the map.
        */
	if (size == NUM_INTENSITIES) {
	  for (i = 0; i < size; i++) 
	      cc->gray_inv[cc->red_map[i]] = i;
	}
	else { /* FIXME */
	  /* Quick fix for the 4bit StaticGray ramp, but this 
	     needs to be revisited for a more general fix */
	  unsigned int j;
	  for (i = 0, j = 0; i < size-1; i++) {
	    while (j < cc->red_map[i+1]) {
	      cc->gray_inv[j++] = i;
	    }
	  }
	  cc->gray_inv[j] = i;
	}
    }

    DEALLOCATE_LOCAL(graytable);

    /* 
    ** handle black override by replacing all occurences of the color
    ** cube pixel with the black override pixel value.
    */
    if (cc->boverridden) {
        Pixel 	cb = color_black_pixel(cc);
        for (i = 0; i < NUM_INTENSITIES; i++)
	    if (cc->gray_inv[i] == cb)
		cc->gray_inv[i] = cc->boverride;
    }

    /* 
    ** handle white override by replacing all occurences of the color
    ** cube pixel with the white override pixel value.
    */
    if (cc->woverridden) {
        Pixel 	cw = color_white_pixel(cc);
        for (i = 0; i < NUM_INTENSITIES; i++)
	    if (cc->gray_inv[i] == cw)
		cc->gray_inv[i] = cc->woverride;
    }

    return 1;
}



#ifdef DEBUG

/*
** For Debug Purposes.
*/

/*
** Prints the fields of a color cube object which cannot easily be
** printed with dbx (e.g. inverse tables).
*/

#define VALUES_PER_LINE	16

void
Describe_Colcube (cc)
Color_cube	*cc;

{
    int		i;
    Intensity	*pi;
    Pixel	*pp;

    Printf("\nred_map   = ");
    pi = cc->red_map;
    for (i = 1; i <= cc->colormap_size; i++, pi++) {
        Printf("%3d ", *pi);
        if (i % VALUES_PER_LINE == 0)
    	    Printf("\n            ");
    }
    Printf("\n");

    Printf("\ngreen_map = ");
    pi = cc->green_map;
    for (i = 1; i <= cc->colormap_size; i++, pi++) {
	Printf("%3d ", *pi);
        if (i % VALUES_PER_LINE == 0)
		Printf("\n            ");
    }
    Printf("\n");

    Printf("\nblue_map  = ");
    pi = cc->blue_map;
    for (i = 1; i <= cc->colormap_size; i++, pi++) {
	Printf("%3d ", *pi);
        if (i % VALUES_PER_LINE == 0)
		Printf("\n            ");
    }
    Printf("\n");

    if (cc->color_size) {

        Printf("\nred_inv   = ");
        pp = cc->red_inv;
        for (i = 1; i <= cc->colormap_size; i++, pp++) {
            Printf("%3d ", *pp);
            if (i % VALUES_PER_LINE == 0)
    	        Printf("\n            ");
        }
        Printf("\n");

        Printf("\ngreen_inv = ");
        pp = cc->green_inv;
        for (i = 1; i <= cc->colormap_size; i++, pp++) {
	    Printf("%3d ", *pp);
            if (i % VALUES_PER_LINE == 0)
		    Printf("\n            ");
        }
        Printf("\n");

        Printf("\nblue_inv  = ");
        pp = cc->blue_inv;
        for (i = 1; i <= cc->colormap_size; i++, pp++) {
	    Printf("%3d ", *pp);
            if (i % VALUES_PER_LINE == 0)
		    Printf("\n            ");
        }
        Printf("\n");

    }
	
    Printf("\ngray_inv  = ");
    pp = cc->gray_inv;
    for (i = 1; i <= cc->colormap_size; i++, pp++) {
	Printf("%3d ", *pp);
        if (i % VALUES_PER_LINE == 0)
	    Printf("\n            ");
    }
    Printf("\n");
}

void
Describe_Colcube_ref (ccref)
REF	*ccref;

{
    if (is_ref_zero(ccref))
	Printf("Null\n");
    else
	Describe_Colcube(colcube_ref(ccref));
}



/*
** For Testing Purposes Only.
*/

extern unsigned char red_map[];
extern unsigned char green_map[];
extern unsigned char blue_map[];
extern unsigned char red_inverse[];
extern unsigned char green_inverse[];
extern unsigned char blue_inverse[];
extern unsigned char gray_inverse[];

static int
colcube_matches (cc)
Color_cube    *cc;

{
    int	i;

    /* compare maps */
    for (i = 0; i < cc->colormap_size; i++) 
        if (cc->red_map[i]   != red_map[i]   ||
            cc->green_map[i] != green_map[i] ||
            cc->blue_map[i]  != blue_map[i])
	    return 0;

    /* compare inverses */
    for (i = 0; i < cc->colormap_size; i++) 
        if (cc->red_inv[i]   != red_inverse[i]   ||
            cc->green_inv[i] != green_inverse[i] ||
            cc->blue_inv[i]  != blue_inverse[i]  ||
            cc->gray_inv[i]  != gray_inverse[i])
	    return 0;
}


/*
** Test the cube in the 8-bit StaticColor visual against what would
** be produced by the old logic.
**
** Returns 1 on pass, 0 on fail.
*/

int
cs_colcube_staticcolor_test ()

{
    SCREENINFO		scr = cs_orphanscreen();
    Color_cube		*cc;
    int			pass;
    COLORMAP		smap;
    int			old_base, old_size;
    
    smap = (COLORMAP) staticmaps_get_color(scr, 8);
    if (!smap || smap->class != StaticColor)
	return 0;
    if (!(cc = cs_cmap_colcube(smap)))
	return 0;

    /* create cube in global tables using old logic */
    make_cube(cc->nred, cc->ngreen, cc->nblue, cc->total_grays, &old_base, &old_size);

    /* compare for equality with global tables */
    return colcube_matches(cc);
}

/*
** Test all legal axis sample sizes of the color cube.
**
** Only compares configurations where the old cube has black 
** overridden at the top and the cube is immediately below it.
** Base is always Top-adjust.
**
** Returns 1 on pass, 0 on fail.
*/

int
cs_colcube_samples_test ()

{
    REF			ccref;
    Color_cube		*cc;
    int			nr, ng, nb, nagray;
    int			colormap_size = MAX_CMAP_SIZE;
    int			size;
    int			pass;
    int			total_grays;
    int			base;

    for (nr = 1;     nr < size;     nr++)
    for (ng = 1;     ng < size;     ng++)
    for (nb = 1;     nb < size;     nb++) 
    for (nagray = 0; nagray < colormap_size; nagray++) {
        size = nr * ng * nb + nagray;

	/* only test configs that fit into the colormap */
	if (size + 1 > colormap_size)
	    continue;

	/* create color cube */
	ccref = cs_colcube_create(nr, ng, nb, nagray, colormap_size, -1);
	if (is_ref_zero(ccref))
	    return 0;
        cs_colcube_override_black(ccref, colormap_size-1);
        if (cs_colcube_instantiate(ccref)) {
	    decref(ccref);
            return 0;
	}

	/* figure out parameters for old cube logic */
        total_grays = nagray + compute_diag_grays(nr, ng, nb);

	/* create cube in global tables using old logic */
        { int	old_base, old_size;
	   
          make_cube(nr, ng, nb, total_grays, &old_base, &old_size);
        }

	/* compare for equality with global tables */
        pass = colcube_matches(cc);

	/* destroy this cube */
	decref(ccref);

        /* exit immediately on failure */
	if (!pass)
	    return 0;
    }

    return 1;
}


/*
**
** Full test the color cube logic.
**
** Returns 1 on pass, 0 on fail.
*/

int
cs_colcube_test ()

{
    if (!cs_colcube_staticcolor_test())
        return 0;

#ifdef NOTYET
    if (!cs_colcube_samples_test())
        return 0;
#endif /*NOTYET*/

    return 1;
}

#endif /*DEBUG*/


