/*
 * @(#)cs_visual.h 1.4 90/11/09
 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * cs_visual.h - X11/NeWS visual structure and accessors.
 */


#ifndef _cs_visual_h
#define _cs_visual_h

#define DEFDEPTH_UNSPECIFIED	(-1)

/* NOTE: This should be updated if new visual classes are added to X11/X.h */
#define MAX_VISUAL_CLASS	DirectColor
#define NUM_VISUAL_CLASS	(MAX_VISUAL_CLASS+1)

struct visual {
    long	vid;
    short	screen;    
    short       class;
    unsigned long	redMask, greenMask, blueMask;
    int		offsetRed, offsetGreen, offsetBlue;
    short       bitsPerRGBValue;
    short	ColormapEntries;
    short	nplanes;	/* = log2 (ColormapEntries). This does not
				 * imply that the screen has this many planes.
				 * it may have more or fewer */

    /* internal fields */
    int		visDepth;	/* number of significant data bits */
    unsigned long pixMask;	/* mask for significant data in pixel */ 
    int		vindex;		/* VISUAL_INFO index, to find it again */
};

typedef struct visual *VISUAL;

/*
** Returns true if the given visual is static (not modifiable).
*/

#define static_visual(pVisual)\
	((pVisual)->class == StaticGray    || \
	 (pVisual)->class == StaticColor   || \
	 (pVisual)->class == TrueColor)

#define dynamic_visual(pVisual)\
	(!static_visual(pVisual))

#define gray_visual(pVisual)\
	((pVisual)->class == StaticGray    || \
	 (pVisual)->class == GrayScale)

#define indexed_color_visual(pVisual)\
	((pVisual)->class == StaticColor    || \
	 (pVisual)->class == PseudoColor)

#define direct_color_visual(pVisual)\
	((pVisual)->class == TrueColor    || \
	 (pVisual)->class == DirectColor)


/* Define access macros for all the visual slots. */

#define visual_get_vid(xxx) ((xxx)->vid)
#define visual_set_vid(xxx,yyy) ((xxx)->vid = (yyy))

#define visual_get_screen(xxx) ((xxx)->screen)
#define visual_set_screen(xxx,yyy) ((xxx)->screen = (yyy))

#define visual_get_class(xxx) ((xxx)->class)
#define visual_set_class(xxx,yyy) ((xxx)->class = (yyy))

#define visual_get_redMask(xxx) ((xxx)->redMask)
#define visual_set_redMask(xxx,yyy) ((xxx)->redMask = (yyy))

#define visual_get_greenMask(xxx) ((xxx)->greenMask)
#define visual_set_greenMask(xxx,yyy) ((xxx)->greenMask = (yyy))

#define visual_get_blueMask(xxx) ((xxx)->blueMask)
#define visual_set_blueMask(xxx,yyy) ((xxx)->blueMask = (yyy))

#define visual_get_offsetRed(xxx) ((xxx)->offsetRed)
#define visual_set_offsetRed(xxx,yyy) ((xxx)->offsetRed = (yyy))

#define visual_get_offsetGreen(xxx) ((xxx)->offsetGreen)
#define visual_set_offsetGreen(xxx,yyy) ((xxx)->offsetGreen = (yyy))

#define visual_get_offsetBlue(xxx) ((xxx)->offsetBlue)
#define visual_set_offsetBlue(xxx,yyy) ((xxx)->offsetBlue = (yyy))

#define visual_get_bitsPerRGBValue(xxx) ((xxx)->bitsPerRGBValue)
#define visual_set_bitsPerRGBValue(xxx,yyy) ((xxx)->bitsPerRGBValue = (yyy))

#define visual_get_ColormapEntries(xxx) ((xxx)->ColormapEntries)
#define visual_set_ColormapEntries(xxx,yyy) ((xxx)->ColormapEntries = (yyy))

#define visual_get_nplanes(xxx) ((xxx)->nplanes)
#define visual_set_nplanes(xxx,yyy) ((xxx)->nplanes = (yyy))

#define visual_get_visDepth(xxx) ((xxx)->visDepth)
#define visual_set_visDepth(xxx,yyy) ((xxx)->visDepth = (yyy))

#define visual_get_pixMask(xxx) ((xxx)->pixMask)
#define visual_set_pixMask(xxx,yyy) ((xxx)->pixMask = (yyy))

#define visual_get_vindex(xxx) ((xxx)->vindex)
#define visual_set_vindex(xxx,yyy) ((xxx)->vindex = (yyy))

#endif /* cs_visual_h */

