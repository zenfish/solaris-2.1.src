/*
 * @(#)cs_cmap.h %24.11 91/07/25
 */

/* 
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * cs_cmap.h
 */
#ifndef cmap_h
#define cmap_h 1

#ifndef COLORLIST_SIZE
#include <graphics/sh_color.h>
#include <graphics/sh_clrlst.h>
#include <graphics/sh_CT.h>	
#endif

/* these follow X.h's AllocNone and AllocAll */
#define CM_PSCREEN 2
#define CM_PWIN	   3
/* Passed internally in colormap.c */
#define REDMAP 0
#define GREENMAP 1
#define BLUEMAP 2
#define PSEUDOMAP 3
#define AllocPrivate (-1)
#define AllocTemporary (-2)
#define DynamicClass  1


/* Values for the flags field of a colormap. These should have 1 bit set
 * and not overlap */
#define IsDefault 		0x01
#define AllAllocated 		0x02
#define BeingCreated 		0x04
#define PredefinedColormap	0x08
#define IsInstalled		0x10
#define GrabSuspend		0x20

/* ID of server as client */
#define SERVER_ID	0

/* 0 is an invalid XID */
#define CMAP_MARK_ZOMBIE(cmap) \
    ((cmap)->mid = 0)

#define CMAP_IS_ZOMBIE(cmap) \
    ((cmap)->mid == 0)

#define cmap_size(cmap)\
	((cmap)->pVisual->ColormapEntries)

/* 
** Converts an 8-bit primary color value (R, G, or B)
** into an X11 16-bit color value by duplicating the LSB
** into the MSB.
*/
#define color_8to16(val)\
	((unsigned short)((unsigned int)(((unsigned char)(val))<<8) * 0xffff / 0xff00))

/* 
** Converts an X11 16-bit primary color value (R, G, or B)
** into an internal 8-bit color value by ignoring the LSB.
*/
#define color_16to8(val)\
	((unsigned char)(((unsigned int)(val)>>8) & 0xff))

/*
** Resolve contents of an indexed colormap entry, which may be shared
** or unshared.  Returns 16-bit color values.
*/
#define get_cmap_entry_indexed_16(cmap, i, rret, gret, bret) do {\
	(rret) = (unsigned short) ((cmap)->red[(i)].fShared) \
		? ((cmap)->red[(i)].co.shco.red->color) \
		: ((cmap)->red[(i)].co.local.red); \
	(gret) = (unsigned short) ((cmap)->red[(i)].fShared) \
		? ((cmap)->red[(i)].co.shco.green->color) \
		: ((cmap)->red[(i)].co.local.green); \
	(bret) = (unsigned short) ((cmap)->red[(i)].fShared) \
		? ((cmap)->red[(i)].co.shco.blue->color) \
		: ((cmap)->red[(i)].co.local.blue); \
} while (0)

/*
** Resolve contents of an indexed colormap entry, which may be shared
** or unshared.  Returns 8-bit color values.
*/
#define get_cmap_entry_indexed_8(cmap, i, rret, gret, bret) do {\
	(rret) = (unsigned char) ((cmap)->red[(i)].fShared) \
		? ((cmap)->red[(i)].co.shco.red->color >> 8) \
		: ((cmap)->red[(i)].co.local.red >> 8); \
	(gret) = (unsigned char) ((cmap)->red[(i)].fShared) \
		? ((cmap)->red[(i)].co.shco.green->color >> 8) \
		: ((cmap)->red[(i)].co.local.green) >> 8; \
	(bret) = (unsigned char) ((cmap)->red[(i)].fShared) \
		? ((cmap)->red[(i)].co.shco.blue->color >> 8) \
		: ((cmap)->red[(i)].co.local.blue >> 8); \
} while (0)

/*
** Resolve contents of the given channel of a direct colormap entry, 
** which is always unshared.  Returns 16-bit color values.
*/
#define get_cmap_entry_direct_16(cmap, i, chan, ret) {\
	(ret) = ((cmap)->/**/chan/**/[(i)].co.local./**/chan/**/); \
} while (0)

/*
** Resolve contents of the given channel of a direct colormap entry, 
** which is always unshared.  Returns 8-bit color values.
*/
#define get_cmap_entry_direct_8(cmap, i, chan, ret) do {\
	(ret) = ((cmap)->/**/chan/**/[(i)].co.local./**/chan/**/ >> 8); \
} while (0)


/* Direct RGB => pixel */
#define	CMAPdirect(vis, r, g, b)\
	(((r) << (vis)->offsetRed)   | \
	 ((g) << (vis)->offsetGreen) | \
	 ((b) << (vis)->offsetBlue))

/* is the pixel 'black'? */
#define	is_black_pixel(pix)	(gray_ramp[pix] < 127)

/* is the pixel completely 'white'? */
#define is_white_tornado_pixel(pix)	(gray_ramp[pix] == 255)

#define cs_cmap_priv(cmap)\
	(((Xnews_cmap_priv *)((cmap)->devPriv)))

#define cs_cmap_ct(cmap)\
	(cs_cmap_priv(cmap)->ct)

#define cs_cmap_colcube_ref(cmap)\
	(cs_cmap_priv(cmap)->colcube)

#define cs_cmap_colcube(cmap)\
	(is_ref_zero(cs_cmap_colcube_ref(cmap)) ? 0 \
		: colcube_ref(cs_cmap_colcube_ref(cmap)))


/* 
** Return the colors in the color cache, evaluating if necessary.
*/
#define cs_cmap_get_colorlist(cmap) \
	((cs_cmap_priv(cmap)->color_cache != NULL) \
		? cs_cmap_priv(cmap)->color_cache \
		: cs_cmap_cache_current_colors(cmap))

/* use to index into gray pattern table */
#define	gray_pattern_index(pix)	(gray_ramp[pix])


/*
** Colormap Grabber Macros
*/

/* colormap is not considered to be grabbed when suspended */
#define cs_cmap_is_grabbed(cmap) \
    (cs_cmap_ct(cmap) && \
     Get_Ct(cs_cmap_ct(cmap), CT_CMAP_GRAB) && \
     !((cmap)->flags & GrabSuspend))

/* 
** Make sure colormap contents are synchronized with the Colormap Grabber.
** This is a no-op if the grab is suspended.
*/
#define colormap_grab_sync(cmap) { \
    if (cs_cmap_is_grabbed(cmap)) \
        cs_cmapgrab_sync(cmap); \
}

/* This is a no-op if the grab is suspended */
#define colormap_grab_lock(cmap) { \
    if (cs_cmap_is_grabbed(cmap)) \
	cs_cmapgrab_lock(cmap); \
}

/* 
** Lock followed by a sync.  This should used if the caller is
** going to make subsequent updates to the hardware colormap.
** This prevents client updates which happen between the
** sync and the update from being lost.
**
** The shared memory is still locked at the end of this routine,
** so it must be followed by an unlock after the store completes.
**
** This is a no-op if the grab is suspended.
*/
#define colormap_grab_locksync(cmap) { \
    if (cs_cmap_is_grabbed(cmap)) {\
	cs_cmapgrab_lock(cmap); \
	cs_cmapgrab_sync(cmap); \
    } \
}

/* This is a no-op if the grab is suspended */
#define colormap_grab_unlock(cmap) { \
    if (cs_cmap_is_grabbed(cmap)) \
	cs_cmapgrab_unlock(cmap); \
}


typedef unsigned long	Pixel;
typedef struct PixelCorpus *PIXELCORPUS;
typedef struct _ColormapRec *COLORMAP;

typedef struct _CMEntry *EntryPtr;

extern Pixel findcolor();
extern int TellNewMap();
extern int IsMapInstalled();

extern unsigned char gray_ramp[MAX_CMAP_SIZE];
extern unsigned char gray_ramp_inverse[MAX_CMAP_SIZE];
extern RASTER *graypattern_map[MAX_CMAP_SIZE];

extern COLORLIST *cs_cmap_cache_current_colors();
extern COLORMAP staticmaps_get();
extern COLORMAP staticmaps_get_default();

extern void     cs_cmapgrab_sync();
extern void     cs_cmapgrab_lock();
extern void     cs_cmapgrab_unlock();


#endif /* cmap_h */
