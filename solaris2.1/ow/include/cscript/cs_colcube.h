
#ident "@(#)cs_colcube.h	1.3 90/11/16 CSCRIPT SMI"

/*
** cs_colcube.h - Definitions for Color Cube/Ramp objects.
*/

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

#ifndef _cs_colcube_h
#define _cs_colcube_h


/*
** Symbols
*/

#define CS_COLCUBE_PIXEL_UNSPECIFIED	(-1)

#define CS_COLCUBE_BASE_VALUE		0
#define CS_COLCUBE_BASE_OFFSET		1
#define CS_COLCUBE_BASE_TOPADJUST	2


/*
** Types
*/

typedef unsigned short 	Intensity;

typedef struct cube_cmap_binding {
    COLORMAP			cmap;
    struct cube_cmap_binding	*next;
} Cube_cmap_binding;

typedef struct color_cube {

    /* Header and ref information */
    ENTITY_FIELDS		

    /* public attributes set on creation */
    int	    	    nred;		/* number of samples along red axis */
    int	    	    ngreen;		/* number of samples along green axis */
    int	    	    nblue;		/* number of samples along blue axis */
    int	    	    nagray;		/* number of additional grays */
    int	    	    colormap_size;	/* size of the colormap */

    /* public attributes calculated on creation */
    int	    	    color_size;		/* size of color portion of cube */
    int	    	    total_size;		/* size of cube and ramp (including ov b/w) */

    /* public attributes set after creation */
    Pixel    	    base;		/* offset of color cube in colormap */
    Pixel    	    boverride;		/* black override pixel (preferred) */
    Pixel    	    woverride;		/* white override pixel (preferred) */
    int		    rot_count;		/* gray ramps only */
    Cube_cmap_binding *bound_cmaps;	/* colormaps to which cube is bound */
    
    /* private attributes */
    int		    cube_grays;		/* number of grays on diagonal of cube */
    int	   	    total_grays;	/* number of total grays in cube/ramp */
    Intensity       *red_map;		/* red intensities */
    Intensity       *green_map;		/* green intensities */
    Intensity       *blue_map;		/* blue intensities */
    Pixel	    *red_inv;		/* red   -> pixel mapping table */
    Pixel	    *green_inv;		/* green -> pixel mapping table */
    Pixel	    *blue_inv;		/* blue  -> pixel mapping table */
    Pixel	    *gray_inv;		/* gray  -> pixel mapping table */
    unsigned int    boverridden : 1;    /* preferred black is outside of cube/ramp */
    unsigned int    woverridden : 1;	/* preferred white is outside of cube/ramp */

} Color_cube;

/*
** PROTOCOL DEPENDENCY
**
** This structure is the same as xColorItem in Xproto.h.
** DON'T CHANGE IT unless the protocol changes.
*/

typedef struct _citem {
    Pixel	       pixel;
    unsigned short     red;
    unsigned short     green;
    unsigned short     blue;
    unsigned char      flags;
    unsigned char      pad;
} CITEM;


/*
** Macros
*/

#define GRAY_COLOR(r, g, b)\
    ((r) == (g) && (g) == (b))

/* specify preferred black pixel */
#define cs_colcube_override_black(ccref, pix) \
    colcube_ref(ccref)->boverride = (pix)

/* specify preferred white pixel */
#define cs_colcube_override_white(ccref, pix) \
    colcube_ref(ccref)->woverride = (pix)

/* 
** Returns the total number of pixels for a color cube, including
** the color portion, gray ramp, and preferred black and white 
** pixels.
*/
#define cs_colcube_get_size(ccref)\
    (colcube_ref(ccref)->total_size)

/* Indexed RGB or gray => pixel */
#define	cs_colcube_color_to_pixel(cc, r, g, b) \
    (GRAY_COLOR(r, g, b) \
	? (cc)->gray_inv[r] \
	: (cc)->red_inv[r] + (cc)->green_inv[g] + (cc)->blue_inv[b])

/* 
** Indexed RGB => gray pixel
**
** Maps a color or gray value to a pixel in the given color cube that is gray.
** 
** If the input RGB is a hued color, it is converted to a gray level via
** the NTSC conversion formula and then mapped with the gray inverse table
** of the color cube.
**
** If the input RGB is a gray shade, then the result of the NTSC conversion
** is simply equal to R.
**
** This macro is useful for when a colormap does not contain any 
** hued colors but, rather, is completely grayscale (e.g. StaticGray).
*/
#define	cs_colcube_color_to_graypixel(cc, r, g, b)\
    ((cc)->gray_inv[NTSCgray((r), (g), (b))])


/*
** External References
*/

extern REF	cs_colcube_create();
extern void	cs_colcube_destroy();
extern int	cs_colcube_instantiate();
extern Pixel 	*cs_colcube_get_pixels();
extern CITEM 	*cs_colcube_get_citems();
extern Pixel	cs_colcube_get_black_pixel();
extern Pixel	cs_colcube_get_white_pixel();
extern int	cs_colcube_get_description();
extern int	cs_colcube_shift();
extern int	cs_colcube_rotate_ramp();
extern int	cs_colcube_bind();
extern void	cs_colcube_unbind();
extern Cube_cmap_binding
		*cs_colcube_get_bindings_and_forget();

#endif	/* _cs_colcube_h */

