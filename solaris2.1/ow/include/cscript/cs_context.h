/*
 * @(#)cs_context.h 24.11 92/02/25 CSCRIPT SMI
 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * cs_context.h - Graphics context data structure and information.
 */

#ifndef _cs_context_h_
#define _cs_context_h_

#include <graphics/shapes.h>
#include <Core/core.h>
#include <cscript/cs_canvas.h>
#include <cscript/cs_psfont.h>

struct cs_transfers {
    ENTITY_FIELDS		/* header and ref information */
    unsigned char red[256],
                green[256],
                blue[256],
                gray[256];
    struct object functions[4];
};

struct cs_halftone {
    ENTITY_FIELDS		/* header and ref information */
    float angle;		/* angle parameter to setscreen */
    float frequency;		/* frequency parameter to setscreen */
    struct object SpotFunction;	/* screen spot function
				 * or sethalftone dictionary */
    void *env;			/* halftone environment during execution
				   of setscreen */
    HALFTN	sht;
};

typedef struct cs_transfers *TRANSFERS;
typedef struct cs_halftone *HALFTONE;

#define CS_GC_FIELDS							      \
    ENTITY_FIELDS		/* head and ref information */		      \
    REF canvas;			/* Our canvas. */			      \
    Static_Obj(context, struct class_CTX); /* A shapes context. */	      \
    REF font;			/* The current text font (struct psfont). */  \
    struct								      \
    graphics_context *gsaved;	/* a pointer to a saved context.	      \
				 * the chain of pointers form a linked list.  \
				 */					      \
									      \
    long fgpixel;		/* desired foreground pixel value */	      \
    long bgpixel;		/* desired background pixel value */	      \
									      \
    FLAG unused:8;		/* used to be visDepth */		      \
    struct packedcolor fgcolor;	/* NEWS ONLY: frgd color set by 'setcolor' */ \
    struct packedcolor bgcolor;	/* NEWS ONLY: bkgd color set by 'setcolor' */ \
									      \
    FLAG paintouter : 1;	/* allow painting to area between outerclip   \
				 * and innerclip if it exists		      \
				 */					      \
									      \
    FLAG drawthrough : 1;	/* allow painting through canvas children */  \
									      \
    FLAG literalpixels : 1;     /* If true, paint only with the pixel values  \
				 * in the context--never use a fill pattern   \
				 * to approximate a color.		      \
				 */					      \
									      \
    FLAG printermatch : 1;	/* True if printer matching is requested for  \
				 * the current font.			      \
				 */					      \
									      \
    FLAG pathisshape : 1;	/* True if context->CTX_PATH is invalid and   \
				 * gc->pathshape should be used instead	      \
				 */					      \
									      \
    FLAG pathisclosed : 1;	/* True if path has been closed		      \
				 * since it was created.		      \
				 */					      \
									      \
    FLAG dropoutcontrol : 1;	/* True if path should be filled using	      \
				 * a dropout control algorithm.		      \
				 */					      \
    FLAG pad2:1;							      \
									      \
    SHAPE pathshape;		/* currentpath if gc->pathisshape is set */   \
    REF transfers; 		/* pointer to transfer function results */    \
    REF halftone; 		/* pointer to halftone matrix */


struct graphics_context {
    CS_GC_FIELDS
};

typedef struct graphics_context* GRAPHICS_CONTEXT;

#define gc_get_canvas(xxx) ((xxx)->canvas)
#define gc_set_canvas(xxx,yyy) ((xxx)->canvas = (yyy))

#define gc_get_context(xxx) (&((xxx)->context))
#define gc_get_context_hdr(xxx) (&((xxx)->context_hdr))

#define gc_get_gsaved(xxx) ((xxx)->gsaved)
#define gc_set_gsaved(xxx,yyy) ((xxx)->gsaved = (yyy))

#define gc_get_font(xxx) ((xxx)->font)
#define gc_set_font(xxx,yyy) ((xxx)->font = (yyy))

#define gc_get_paintouter(xxx) ((xxx)->paintouter)
#define gc_set_paintouter(xxx,yyy) ((xxx)->paintouter = (yyy))

#define gc_get_drawthrough(xxx) ((xxx)->drawthrough)
#define gc_set_drawthrough(xxx,yyy) ((xxx)->drawthrough = (yyy))

#define gc_get_literalpixels(xxx) ((xxx)->literalpixels)
#define gc_set_literalpixels(xxx,yyy) ((xxx)->literalpixels = (yyy))

#define gc_get_printermatch(xxx) ((xxx)->printermatch)
#define gc_set_printermatch(xxx,yyy) ((xxx)->printermatch = (yyy))

#define gc_get_pathisshape(xxx) ((xxx)->pathisshape)
#define gc_set_pathisshape(xxx,yyy) ((xxx)->pathisshape = (yyy))

#define gc_get_pathisclosed(xxx) ((xxx)->pathisclosed)
#define gc_set_pathisclosed(xxx,yyy) ((xxx)->pathisclosed = (yyy))

#define gc_get_dropoutcontrol(xxx) ((xxx)->dropoutcontrol)
#define gc_set_dropoutcontrol(xxx,yyy) ((xxx)->dropoutcontrol = (yyy))

#define gc_get_fgpixel(xxx) ((xxx)->fgpixel)
#define gc_set_fgpixel(xxx,yyy) ((xxx)->fgpixel = (yyy))

#define gc_get_bgpixel(xxx) ((xxx)->bgpixel)
#define gc_set_bgpixel(xxx,yyy) ((xxx)->bgpixel = (yyy))

#define gc_get_visDepth(xxx) ((xxx)->visDepth)
#define gc_set_visDepth(xxx,yyy) ((xxx)->visDepth = (yyy))

#define gc_get_pathshape(xxx) ((xxx)->pathshape)
#define gc_set_pathshape(xxx,yyy) ((xxx)->pathshape = (yyy))

#define gc_get_transfers(xxx) ((xxx)->transfers)
#define gc_set_transfers(xxx,yyy) ((xxx)->transfers = (yyy))

#define gc_get_halftone(xxx) ((xxx)->halftone)
#define gc_set_halftone(xxx,yyy) ((xxx)->halftone = (yyy))

#define gc_get_transform(xxx)				\
    (Get_Context(&((xxx)->context), CTX_VIEW_TRANSFORM))

enum cs_linejoin {
    cs_miterjoin,
    cs_roundjoin,
    cs_beveljoin
};

enum cs_linecap {
    cs_buttcap,
    cs_roundcap,
    cs_squarecap,
    cs_notlast
};

#define cs_currentprintermatch(gc)					\
    gc_get_printermatch(gc_ref(gc))
#define cs_setprintermatch(gc, value)					\
    gc_set_printermatch(gc_ref(gc), (value))

#define cs_currentdropoutcontrol(gc)					\
    gc_get_dropoutcontrol(gc_ref(gc))
#define cs_setdropoutcontrol(gc, value)					\
    gc_set_dropoutcontrol(gc_ref(gc), (value))

extern void cv_paintinner();
#define cs_paintinner(gc)						\
	cv_paintinner(gc_ref(gc))

extern void cv_dontpaintthrough();
#define cs_dontpaintthrough(gc)						\
	cv_dontpaintthrough(gc_ref(gc))

extern void cv_setplanemask();
#define cs_setplanemask(gc, mask)					\
	cv_setplanemask(gc_ref(gc), mask)

extern void cs_abortpathread();

#endif /* _cs_context_h_ */
