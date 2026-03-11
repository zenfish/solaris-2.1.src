/*
 * @(#)cs_cmapst.h %24.9 91/07/25
 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * cs_cmapst.h - colormap structures
 */

#ifndef cmapst_h
#define cmapst_h 1

#include	<cscript/cs_cmap.h>
#include	<cscript/cs_colcube.h>
#include	<cscript/cs_screene.h>


#include <graphics/sh_cmap_grab.h>

/* Shared color -- the color is used by AllocColorPlanes */
typedef struct
{
    unsigned short color;
    short  refcnt;
} SHAREDCOLOR;

/* LOCO -- a local color for a PseudoColor cell. DirectColor maps always
 * use the first value (called red) in the structure.  What channel they
 * are really talking about depends on which map they are in. */
typedef struct
{
    unsigned short	red, green, blue;
} LOCO;

/* SHCO -- a shared color for a PseudoColor cell. Used with AllocColorPlanes.
 * DirectColor maps always use the first value (called red) in the structure.
 * What channel they are really talking about depends on which map they
 * are in. */
typedef struct 
{
    SHAREDCOLOR *red, *green, *blue;
} SHCO;

/* color map entry */
typedef struct _CMEntry
{
    union
    {
	LOCO	local;
	SHCO	shco;
    } co;
    short	refcnt;
    int		fShared;
} Entry;

/*
 * COLORMAPs can be used for either Direct or Pseudo color.  PseudoColor only
 * needs one cell table, we arbitrarily pick red.  We keep track of that table
 * with freeRed, numPixelsRed, and clientPixelsRed
 */

typedef struct _ColormapRec {
#ifdef XNEWS
    ENTITY_FIELDS		/* header and ref info */
#endif /*XNEWS*/
    VISUAL      pVisual;
    short	class;		/* The class of the colormap's visual */
    long        mid;		/* client's name for colormap */
    SCREENINFO  pScreen;	/* screen map is associated with */
    short       flags;		/* 1 = IsDefault 2 = AllAllocated */
    int		freeRed;
    int		freeGreen;
    int		freeBlue;
    int		*numPixelsRed;	
    int		*numPixelsGreen;	
    int		*numPixelsBlue;	
    Pixel	**clientPixelsRed;
    Pixel	**clientPixelsGreen;
    Pixel	**clientPixelsBlue;
    Entry	*red;
    Entry 	*green;
    Entry	*blue;
    unsigned char *devPriv;
#ifdef XNEWS
    unsigned int xrdb_counts_ref : 1;   /* If 1, the ref. to this cmap is counted in 
				           the X resource database (X11 colormaps only) */
#endif /*XNEWS*/
}           ColormapRec;

/* Xnews-specific data */
typedef struct xnews_cmap_priv {
    CT		ct;		    /* Colormap Translation Object -- each 
				       sw colormap has a unique one */
    COLORLIST	 *color_cache;	    /* NULL means colors should be recomputed */
    REF		 colcube;	    /* Cmap has allocated color cube if non-null */
} Xnews_cmap_priv;


/* same as above for this struct - xrgb */
typedef struct _rgb {
    unsigned short red,
                green,
                blue,
                pad;
}           RGB;



#endif				/* cmapst_h */
