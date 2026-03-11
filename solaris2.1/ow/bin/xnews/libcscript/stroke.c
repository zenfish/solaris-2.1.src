#ident "@(#)stroke.c	24.12 91/07/06 LIBCSCRIPT SMI"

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
 * Deals with stroking and filling PostScript paths.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"
#include <cscript/cscript.h>
#include <cscript/cs_context.h>
#include <graphics/sh_class.h>

extern void cv_wipeoverlaydata();
extern void cv_drawtooverlay();

#define Display_PathOrShape(gc, ctx, fill) do {			\
    if (gc_get_pathisshape(gc)) {				\
	assert(fill);						\
	Display_Shape(gc_get_pathshape(gc), ctx, 0);		\
    } else							\
	Display_Context(ctx, CTX_RENDER_FLUSH);			\
} while (0)

/*
 * renderPath (gc, shade, fillrule)
 *
 * Renders the current path of *gc*.
 *
 * After validating the clip information for *gc*'s canvas, the path
 * is drawn into both the on-screen and retained parts of the canvas.
 * Finally, the path is cleared (PostScript semantics.)
 */

void
renderPath(gc, shade, fillrule)
    GRAPHICS_CONTEXT gc;
    CTX_shade shade;
    CTX_area_style fillrule;  
{
    register CONTEXT ctx;
    register RASTER screenRaster,
                    retainedRaster;
    register int fill = (shade == CTX_SHADE_SOLID);
    REF cvref;
    cvref = gc_get_canvas(gc);

    if (!fill && gc_get_pathisshape(gc)) {
	cv_convert_pathshape_to_geometry(gc);
    }

    if (cvref.type == xn_canvas_type) {
	register RCANVAS cv = rcanvas_of(cvref);

	/* handle overlay canvas' differently */
	if (canvas_get_overlay(cv)) {
	    /* if we're stroking do in on the overlay */
	    if (!fill) {
		cv_overlaysdown();
		cv_drawtooverlay(gc);
		cv_overlaysup();
	    }
	    cv_newpath(gc);
	    return;
        }
        cv_validate_clip(cv, gc->drawthrough, gc->paintouter, 0);
        screenRaster = canvas_get_screenpart(cv);
        cv_overlaysdown();
    } else {				/* orphan canvas */
	screenRaster = 0;
    }

    ctx = gc_get_context(gc);
    Set_Context(ctx, CTX_SHADE, shade);
    if (fill)
	Set_Context(ctx, CTX_AREA_STYLE, fillrule);

    if (gc_get_dropoutcontrol(gc) && fill
	&& (retainedRaster = canvas_get_retainedpart(ocanvas_of(cvref))) != 0
	&& canvas_get_depth(ocanvas_of(cvref)) == 1
	&& screenRaster == 0) {
	do_folio_fill(gc, ctx, retainedRaster, fillrule);
    }
    else if ((!gc_get_literalpixels(gc)) && 
		canvas_get_depth(ocanvas_of(cvref)) == 1) {

        /* Flush the colors through... */
	int fillPattern;
#ifdef NEWSPLATE
	if ( screenRaster &&
	    Get_Raster(screenRaster,RAS_TYPE)==RAS_RECORD) {
	    cv_setcurfgpixel(gc, gray_pattern_index(gc_get_fgpixel(gc)));
	    cv_setcurbgpixel(gc, gray_pattern_index(gc_get_bgpixel(gc)));
	} else {
#endif /* NEWSPLATE */
	    if (!( fillPattern = Set_Context(ctx, CTX_HALFTONE_PATTERN,
			     gray_pattern_index(gc_get_fgpixel(gc)) )))
	      {
		  if (is_black_pixel(gc_get_fgpixel(gc)))
		    cv_setcurfgpixel(gc, 1L);
		  else
		    cv_setcurfgpixel(gc, 0L);
	      }
#ifdef NEWSPLATE 
	}
#endif /* NEWSPLATE */
	if (screenRaster != 0) {
	    Set_Context(ctx, CTX_RASTER, screenRaster);
	    Display_PathOrShape(gc, ctx, fill);
	}
   	retainedRaster = canvas_get_retainedpart(ocanvas_of(cvref));
	if (retainedRaster != 0 &&
	    canvas_get_retainedclipnotempty(ocanvas_of(cvref))) {
	    Set_Context(ctx, CTX_RASTER, retainedRaster);
	    Display_PathOrShape(gc, ctx, fill);
	}
	if (fillPattern) {
	    Set_Context(ctx, CTX_FILL_RASTER, NULL);
	    Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID);
	}
    } else {
	cv_setcurfgpixel(gc, gc_get_fgpixel(gc));
	cv_setcurbgpixel(gc, gc_get_bgpixel(gc));
	if (screenRaster != 0) {
	    Set_Context(ctx, CTX_RASTER, screenRaster);
	    Display_PathOrShape(gc, ctx, fill);
	}
	retainedRaster = canvas_get_retainedpart(ocanvas_of(cvref));
	if (retainedRaster != 0 &&
	    canvas_get_retainedclipnotempty(ocanvas_of(cvref))) {
	    Set_Context(ctx, CTX_RASTER, retainedRaster);
	    Display_PathOrShape(gc, ctx, fill);
	}
    }
    cv_newpath(gc);
}

void
cs_erasepage (gcref)
  REF gcref;
{
    register GRAPHICS_CONTEXT gc = gc_ref(gcref);
    register CONTEXT ctx = gc_get_context(gc);
    register RASTER screenRaster,
                retainedRaster;
    REF         cvref;

    cvref = gc_get_canvas(gc);
    if (cvref.type == xn_canvas_type) {
	register RCANVAS cv = rcanvas_of(cvref);
	if (canvas_get_overlay(cv)) {
	    cv_overlaysdown();
	    cv_wipeoverlaydata(cv);
	    return;
	}
	cv_validate_clip(cv, gc->drawthrough, gc->paintouter, 0);
	screenRaster = canvas_get_screenpart(cv);
	cv_overlaysdown();
    } else
	screenRaster = 0;
    if ((!gc_get_literalpixels(gc)) &&
	    canvas_get_depth(ocanvas_of(cvref)) == 1)
	if (is_black_pixel(gc_get_bgpixel(gc)))
	    cv_setcurbgpixel(gc, 1L);
	else
	    cv_setcurbgpixel(gc, 0L);
    else
	cv_setcurbgpixel(gc, gc_get_bgpixel(gc));
    if (screenRaster != 0) {
	Set_Context(ctx, CTX_RASTER, screenRaster);
	Clear_Context(ctx);
    }
    retainedRaster = canvas_get_retainedpart(ocanvas_of(cvref));
    if (retainedRaster != 0 &&
	canvas_get_retainedclipnotempty(ocanvas_of(cvref))) {
	Set_Context(ctx, CTX_RASTER, retainedRaster);
	Clear_Context(ctx);
    }
}


/*-----  folio filling stuff -----*/

/* I apologise in advance for all the global variables: the only way to get
   rid of them is to rewrite all of the folio filling code */

#undef abs
#undef min
#undef max

#include <folio/cdefs.h>
#include <folio.private/common.h>
#include <folio.private/path.h>
#include <folio.private/tile.h>
#include <folio.private/arc.h>
#include <folio/typesclr.h>

static	bool	lInitTraversal();
static	void	lRestartTraversal();
static	bool	lNextSubpath();
static	bool	lNextArc();
static	void	lSavePath();
static	void	lRestorePath();
static	void	lGetBBox();
static	void	lGetDisp();
static	void	lGetAutoRelative();
static	int32	lGetPathSize();
static	int32	lGetDustControl();
static	int32	lRetDustControl();
static	int32	lGetFillMode();

static PATHREADER pathreader;
static PATH path;
static pair_frXY lastpoint, lastmove;
static int32 firstelement;
static int32 dustcontrol = -1;
static int32 FillMode;
extern path_handler *type_path;

do_folio_fill(gc, ctx, ras, fillrule)
    GRAPHICS_CONTEXT gc;
    register CONTEXT ctx;
    register RASTER ras;
{
    type_memory mem;	/* bitmap */
    path_handler opv;
    path_handler *oldopv = type_path;
    extern bool tile_empty;
    extern int8		*WRKmptr[];

    if (WRKmptr[0] == 0)
	tile_BootInit();
    opv.InitTraversal = lInitTraversal;
    opv.RestartTraversal = lRestartTraversal;
    opv.NextSubpath = lNextSubpath;
    opv.NextArc = lNextArc;
    opv.SavePath = lSavePath;
    opv.RestorePath = lRestorePath;
    opv.GetBBox = lGetBBox;
    opv.GetDisp = lGetDisp;
    opv.GetAutoRelative = lGetAutoRelative;
    opv.GetPathSize = lGetPathSize;
    if (dustcontrol == -1)
	opv.GetDustControl = lGetDustControl;
    else
	opv.GetDustControl = lRetDustControl;
    opv.GetFillMode = lGetFillMode;
    opv.LShift = 0;

    type_path = &opv;		/* opvector */

    /* initialize traversal state */

    mem.bitmap = (uint32 *) ras->RAS_DATA;
    mem.origin.x = 0;
    mem.origin.y = -ras->RAS_DIM.y;
    mem.width = (ras->RAS_DIM.x + 31) & ~31;
    mem.height = ras->RAS_DIM.y;

    if (fillrule == CTX_FILL_NONZERO)
	FillMode = path_NZFILL;
    else
	FillMode = path_EOFILL;

    if (gc_get_pathisshape(gc))
	cv_convert_pathshape_to_geometry();
    path = ctx->CTX_PATH;
    Read_Path(path, &pathreader, PATH_READ_ALL);
    firstelement = 1;

    /* fill */
    type_MakeBitmap(&mem, 0);
    Read_Path(path, &pathreader, PATH_READ_ABORT);
    type_path = oldopv;
}
/*- Definition for the memory to be filled by type scaler
    <origin> is lower left hand corner of bitmap in GRID dimensions
    <width> is in pixels *** MUST BE A MULTIPLE OF 32 ***
    <height> is the number of rows in the bitmap
    <bitmap> is a pointer to the actual bitmap in bit/pixels
*/

#ifdef DEBUG
#define DBPRINT(x) psio_fprintf(psio_stderr, x);
#else
#define DBPRINT(x)
#endif

/*The actual traversal functions.*/

static      bool
lInitTraversal(trans, pixelratio, closePath)
    trans_dTrans *trans;	/* to be applied to the path */
    FLOAT       pixelratio;	/* ratio of real pixels to ideal ones */
    bool        closePath;	/* force closure for filling */
 /*
  * This function should be called before any path can be traversed. It is
  * assumed that the path has been created before this call is made. If the
  * existing path is not a valid one, the function will return false. If all
  * goes well, it will return true.
  */
{
    DBPRINT("lInitTraversal called\n");
}

static void
lRestartTraversal()
 /*
  * This function provides a quick way to traverse a path that has been
  * traversed before. It assumes that the transformation and closure of the
  * path are the same as the last traversal.
  */
{
    Read_Path(path, &pathreader, PATH_READ_ABORT);
    Read_Path(path, &pathreader, PATH_READ_ALL);
    type_path->NextArc = lNextArc;
    firstelement = 1;
}

static      bool
lNextSubpath()
 /*
  * This function should be called to go to the next subpath of the current
  * path. It has to be called to get the first subpath of a path, and for all
  * the subsequent ones. If it is called in the middle of a subpath, it will
  * ignore the rest of the subpath information and go to the next one. If the
  * end of a subpath is reached, the traversal will not go to the next subpath
  * automatically; there has to be an explicit call for a new subpath. It will
  * return false when there are no more subpaths.
  */
{
    if (!pathreader.prd_path.path_data)
	return (FALSE);
    if (pathreader.prd_path.path_cur >= pathreader.prd_path.path_end)
	return (FALSE);
    type_path->NextArc = lNextArc;
    firstelement = 1;
    return (TRUE);
}

static      bool
lLastArc(arc)
    arc_frSegment *arc;
{
    return FALSE;
}

static      bool
lNextArc(arc)
    arc_frSegment *arc;
 /*
  * This function should be called to get the next arc from the current
  * subpath. The structure for the arc has to be provided so that the data can
  * be put in it. The function will return true if it found an arc and false
  * otherwise.
  */
{
    register PATH_ITEM *i;
    register pair_frXY *pp;
    pair_frXY   pts[3];
    register    nvalues,
                proc_index;
next_path_item:
    i = Next_Path(&pathreader);
    if (i == 0)
	goto close_path;

    nvalues = 1;
    arc->sh = 0;
    switch (Path_Item_Type(i)) {
    case PT_CURVE_B2H:
    case PT_CURVE_F2H:
	proc_index = 3;
	nvalues = 2;
	break;
    case PT_CURVE_B2D:
    case PT_CURVE_F2D:
	proc_index = 2;
	nvalues = 3;
	break;
    case PATH_CLOSE:
    case PATH_CLOSE_SUB:
    close_path:
	proc_index = 1;
	type_path->NextArc = lLastArc;
	arc->a = lastpoint;
	pp = pts;
	*pp++ = lastmove;
	goto got_points;
    case PT_LINEREL_B2D:
    case PT_LINEREL_F2D:
    case PT_LINE_B2D:
    case PT_LINE_F2D:
	proc_index = 1;
	break;
    case PT_MOVEREL_B2D:
    case PT_MOVEREL_F2D:
    case PT_MOVE_B2D:
    case PT_MOVE_F2D:
	proc_index = 0;
	break;
    case PATH_CURVE:
	goto next_path_item;
    default:
	DBPRINT("\t\tdefault?\n");
	goto next_path_item;
    }
    pp = pts;
    arc->a = lastpoint;
    while (--nvalues >= 0) {
	switch (Point_Type(i)) {
	case PT_BIN2H:
	    arc->sh = i->point.b.w;
	case PT_BIN2D:
	    pp->x = i->point.b.x;
	    pp->y = i->point.b.y;
	    if (Path_Item_Type(i) & PT_REL) {
		pp->x += lastpoint.x;
		pp->y += lastpoint.y;
	    }
	    break;
	case PT_FLT2H:
	    arc->sh = fractf(i->point.f.w);
	case PT_FLT2D:
	    pp->x = fractf(i->point.f.x);
	    pp->y = fractf(i->point.f.y);
	    if (Path_Item_Type(i) & PT_REL) {
		pp->x += lastpoint.x;
		pp->y += lastpoint.y;
	    }
	    break;
	}
	if (arc->sh < 0 || arc->sh > (1<<25)) {
#ifdef DEBUG
psio_fprintf(psio_stderr, "\tbogus sharpness: %g\n", floatfr(arc->sh));
#endif
	    arc->sh = 0;
	}
	lastpoint = *pp;
	pp++;
	if (nvalues > 0)
	    i = Next_Path(&pathreader);
    }
    if (proc_index == 0) {
	pp[-1] = lastmove;
	lastmove = lastpoint;
	if (firstelement)
	    goto next_path_item;
	proc_index = 1;
	type_path->NextArc = lLastArc;
    }
 got_points:
    firstelement = 0;
    while (pp < pts + 3) {
	pp[0] = pp[-1];
	pp++;
    }
    arc->b = pts[0];
    arc->c = pts[1];
    arc->d = pts[2];
    arc->a.y = -arc->a.y;
    arc->b.y = -arc->b.y;
    arc->c.y = -arc->c.y;
    arc->d.y = -arc->d.y;
    switch (proc_index) {
    case 0:
    case 1:
	arc->type = arc_LINETYPE;
	break;
    case 2:
	arc->type = arc_BEZIERTYPE;
	break;
    case 3:
	arc->type = arc_CONICTYPE;
	break;
    }

    {
	register    A,
	            B;
	A = min(arc->a.x, arc->b.x);
	B = min(arc->c.x, arc->d.x);
	arc->bbox.lox = min(A, B);
	A = min(arc->a.y, arc->b.y);
	B = min(arc->c.y, arc->d.y);
	arc->bbox.loy = min(A, B);

	A = max(arc->a.x, arc->b.x);
	B = max(arc->c.x, arc->d.x);
	arc->bbox.hix = max(A, B);
	A = max(arc->a.y, arc->b.y);
	B = max(arc->c.y, arc->d.y);
	arc->bbox.hiy = max(A, B);
    }

    return 1;
}


 /*
  * Some functions that provide information about a general path.
  */

static void
lGetBBox(trans, box)
 /* trans_frTrans	*trans; */
    bbox_iBBox *box;
 /*
  * Puts the path's bounding box, after the current path's transformation has
  * been applied, in the given structure.
  */
{
    DBPRINT("lGetBBox called\n");
}

static void
lGetDisp(disp)
    pair_frXY  *disp;
 /*
  * Puts the path's displacement, after the current path's transformation has
  * been applied, in the given structure.
  */
{
    DBPRINT("lGetDisp called\n");
}

static void
lGetAutoRelative(autorel)
    trans_frTrans *autorel;
 /*
  * Puts the path's autorelative transformation in the given structure.
  */
{
    DBPRINT("lGetAutoRelative called\n");
}

static      int32
lGetPathSize()
 /*
  * Returns the path's size.
  */
{
    DBPRINT("lGetPathSize called\n");
}

static      int32
lRetDustControl()
{
    return dustcontrol;
}

void
lSetDustControl(value)
    int value;
{
    switch (value) {
    case 0:
	dustcontrol = path_LEFTFDUST;
	break;
    case 1:
	dustcontrol = path_RIGHTFDUST;
	break;
    case 2:
	dustcontrol = tile_STROKE1;
	break;
    case 3:
	dustcontrol = path_NOFDUST;
	break;
    default:
	dustcontrol = -1;
	break;
    }
    if (dustcontrol == -1) {
	if (type_path->GetDustControl == lRetDustControl)
	    type_path->GetDustControl = lGetDustControl;
    } else {
	if (type_path->GetDustControl == lGetDustControl)
	    type_path->GetDustControl = lRetDustControl;
    }
}

#define xxx_FRBIG	(FRHUGE/2)

static      int32
lReallyGetDustControl(prev, ext, next, xxtrema, max)
pair_frXY	*prev,
    		*ext,
    		*next;
bool		xxtrema,	/* TRUE iif ext is an x-extrema */
    		max;		/* TRUE iff a maxima */
{
    /* move origin to ext */
    fract	px = prev->x - ext->x,
		py = prev->y - ext->y,
		nx = next->x - ext->x,
		ny = next->y - ext->y,
		tst;

    /* scale things to avoid frmul overflows */
    while ((px >= xxx_FRBIG) || (py >= xxx_FRBIG)) {
	px /= 2;
	py /= 2;
    }
    while ((nx >= xxx_FRBIG) || (ny >= xxx_FRBIG)) {
	nx /= 2;
	ny /= 2;
    }

    /* test to see on which side of the line prev-min lies next */
    tst = frmul(py, nx) - frmul(px, ny);
    if (tst > 0)
	return (path_LEFTFDUST);
    if (tst < 0)
	return (path_RIGHTFDUST);

    /* if we get here we are hosed.... the three points are colinear */
    /* last ditch efforts... */
    if (xxtrema && (px == 0) && (nx == 0)) {
	if ((py > 0) && (ny < 0)) {
	    if (max)
		return (path_RIGHTFDUST);
	    else
		return (path_LEFTFDUST);
	} else if ((py < 0) && (ny > 0)) {
	    if (max)
		return (path_LEFTFDUST);
	    else
		return (path_RIGHTFDUST);
	}
    } else if (!xxtrema && (py == 0) && (ny == 0)) {
	if ((px > 0) && (nx < 0)) {
	    if (max)
		return (path_LEFTFDUST);
	    else
		return (path_RIGHTFDUST);
	} else if ((px < 0) && (nx > 0)) {
	    if (max)
		return (path_RIGHTFDUST);
	    else
		return (path_LEFTFDUST);
	}
    }

    return (path_NOFDUST);
}

static      int32
lGetDustControl()
 /*
  * Returns the path's floobie dust control; always path_NOFDUST for general
  * paths.  To determine whether we are left (counterclockwise) or right
  * (clockwise) we find a point where x is at its global minimum, and
  * look at the direction of the vectors on either side of it.  This may
  * fail if the three points are collinear; if this happens we use
  * path_NOFDUST, but it would be possible either to try another extreme,
  * or to use a more robust (but more computationally expensive) algorithm.
  */
{
    register PATH_ITEM *i;
    pair_frXY   p,
		pp,
		pts[3];
    fract       minx = (1 << 30);
    int		newminx = 0,
		first = 1,
		nofirstpoint = 0;
    PATHREADER	dustreader;

    Read_Path(path, &dustreader, PATH_READ_ALL);
    while (i = Next_Path(&dustreader)) {
	switch (Point_Type(i)) {
	case PT_BIN2H:
	case PT_BIN2D:
	    p.x = i->point.b.x;
	    p.y = -i->point.b.y;
	got_point:
	    if (Path_Item_Type(i) & PT_REL) {
		p.x += pp.x;
		p.y += pp.y;
	    }
	    if (first)
		pts[2] = p;

	    if (p.x < minx) {
		minx = p.x;
		if (first)
		    nofirstpoint = 1;
		else {
		    pts[0] = pp;
		    nofirstpoint = 0;
		}
		pts[1] = p;
		newminx = 1;
	    } else if (newminx) {
		pts[2] = p;
		newminx = 0;
	    } else if (nofirstpoint) {
		pts[0] = p;
	    }
	    pp = p;
	    first = 0;
	    break;
	case PT_FLT2H:
	case PT_FLT2D:
	    p.x = fractf(i->point.f.x);
	    p.y = -fractf(i->point.f.y);
	    goto got_point;
	}
    }
    Read_Path(path, &dustreader, PATH_READ_ABORT);

    /* call routine to determine direction */
    dustcontrol = lReallyGetDustControl(pts + 0, pts + 1, pts + 2,
					TRUE, FALSE);

    type_path->GetDustControl = lRetDustControl;
    return dustcontrol;
}

static      int32
lGetFillMode()
 /*
  * Returns the path's filling rule;
  * path_NZFILL for non-zero winding rule
  * path_EOFILL for even-odd winding rule
  */
{
    return FillMode;
}

 /*
  * Functions to manipulate the position of a general path in memory.
  */



static void
lSavePath(memorybegin)
    int32      *memorybegin;
 /*
  * This function will save the path that has been defined in the path
  * handler's memory into the memory provided by the caller. It assumes that
  * there will be enough memory available for the whole path; that is to say,
  * the caller has called <gpath_GetPathsize> prior to this call to determine
  * the size of the path he wants to store.
  */
{
    DBPRINT("lSavePath called\n");
}

static void
lRestorePath(startpath)
    int32      *startpath;
 /*
  * This function will restore the path beginning at 'startpath' into the path
  * handler's own memory. The next call has to be a <gpath_InitTraversal> ;
  * the caller cannot resume traversal of the path in mid-path.
  */
{
    DBPRINT("lRestorePath called\n");
}
