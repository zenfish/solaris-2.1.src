#ident "@(#)ps_grcache.c	24.31 92/02/14 LIBNEWS SMI"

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

#include <math.h>
#include <NeWS/PostScript.h>
#include <cscript/cscript.h>
#include <palloc/memaccount.h>


/* Communication with udf_buildchar() */

extern FONT		targetfont;
extern PSFONT		rootfont;
extern GLYPH		thisglyph;
extern struct wglyph	*thiswglyph;
extern int		compute_size_only;
extern struct fpoint	charwidth;
extern void		setcachedevice();
extern void		lSetDustControl();


int			cachelimit;
static RASTER		renderraster;
static REF		rendercanvas;
static struct object	LeftFDust;
static struct object	RightFDust;
static struct object	StrokeFDust;
static struct object	NoFDust;


static
int setcachedevice_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *wx;
    register struct object *wy;
    register struct object *llx;
    register struct object *lly;
    register struct object *urx;
    register struct object *ury;
    register enum error_type err;

    /* wx wy llx lly urx ury => - */

    check_ostackunderflow(6);

    wx = ee->ostack_ptr-6;
    wy = ee->ostack_ptr-5;
    llx = ee->ostack_ptr-4;
    lly = ee->ostack_ptr-3;
    urx = ee->ostack_ptr-2;
    ury = ee->ostack_ptr-1;

    if ((err = coerce_to_reals(wx, ury)) != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    if (targetfont == NULL) {
	declare_error(undefined);
    }

    setcachedevice(ee->gontext,
		   wx->value.real, wy->value.real,
		   llx->value.real, lly->value.real,
		   urx->value.real, ury->value.real,
		   0.0, 0.0);

    adj_ostack(-6);
    JUMP_OLD;
}

static
int setcachedevice2_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *wx;
    register struct object *wy;
    register struct object *llx;
    register struct object *lly;
    register struct object *urx;
    register struct object *ury;
    register struct object *w1x;
    register struct object *w1y;
    register struct object *vx;
    register struct object *vy;
    register enum error_type err;

    /* wx wy llx lly urx ury w1x w1y vx vy => - */

    check_ostackunderflow(10);

    wx = ee->ostack_ptr-10;
    wy = ee->ostack_ptr-9;
    llx = ee->ostack_ptr-8;
    lly = ee->ostack_ptr-7;
    urx = ee->ostack_ptr-6;
    ury = ee->ostack_ptr-5;
    w1x = ee->ostack_ptr-4;
    w1y = ee->ostack_ptr-3;
    vx = ee->ostack_ptr-2;
    vy = ee->ostack_ptr-1;

    if ((err = coerce_to_reals(wx, vy)) != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    if (targetfont == NULL) {
	declare_error(undefined);
    }

    /* REMIND - need to handle /CDevProc here. */

    if (rootfont->wmode) {
	setcachedevice(ee->gontext,
		       w1x->value.real, w1y->value.real,
		       llx->value.real, lly->value.real,
		       urx->value.real, ury->value.real,
		       vx->value.real, vy->value.real);
    } else {
	setcachedevice(ee->gontext,
		       wx->value.real, wy->value.real,
		       llx->value.real, lly->value.real,
		       urx->value.real, ury->value.real,
		       0.0, 0.0);
    }

    adj_ostack(-10);
    JUMP_OLD;
}

static
void setcachedevice(gc, wx, wy, llx, lly, urx, ury, vx, vy)
    REF gc;
    float wx, wy;
    float llx, lly;
    float urx, ury;
    float vx, vy;
{
    struct rpoint w;
    struct rpoint v;
    struct rpoint ul;
    struct rpoint ll;
    struct rpoint ur;
    struct rpoint lr;
    float minx,
	  maxx,
	  miny,
	  maxy;
    struct lpoint size;
    register int bytes;
    COORD_2D dims;
#ifdef NEWSPLATE
extern short IN_RECORDING_MODE;
#endif

    cs_fldtransform(gc, wx, wy, &w.x, &w.y);
    charwidth.x = fractf(w.x), charwidth.y = fractf(w.y);

    cs_fldtransform(gc, vx, vy, &v.x, &v.y);

    /* Compute the transformed bounding box. */
    cs_fldtransform(gc, llx, lly, &ll.x, &ll.y);
    cs_fldtransform(gc, llx, ury, &ul.x, &ul.y);
    cs_fldtransform(gc, urx, ury, &ur.x, &ur.y);
    cs_fldtransform(gc, urx, lly, &lr.x, &lr.y);

    /* Compute the bounding box of the transformed bounding box in ll & ur. */
    minx = ll.x;
    if (ur.x < minx)
	minx = ur.x;
    if (lr.x < minx)
	minx = lr.x;
    if (ul.x < minx)
	minx = ul.x;

    miny = ll.y;
    if (ur.y < miny)
	miny = ur.y;
    if (lr.y < miny)
	miny = lr.y;
    if (ul.y < miny)
	miny = ul.y;

    maxx = ur.x;
    if (ll.x > maxx)
	maxx = ll.x;
    if (lr.x > maxx)
	maxx = lr.x;
    if (ul.x > maxx)
	maxx = ul.x;

    maxy = ur.y;
    if (ll.y > maxy)
	maxy = ll.y;
    if (lr.y > maxy)
	maxy = lr.y;
    if (ul.y > maxy)
	maxy = ul.y;

    /*
     * Make a raw estimate of the number of pixels in the glyph.  This
     * may be less than the size of the glyph that is allocated, but the
     * cachelimit behaviour will make more sense to the user this way.
     */
    size.x = ceil(maxx) - floor(minx);
    size.y = ceil(maxy) - floor(miny);
    bytes = (size.x * size.y) / 8;

    if (bytes <= cachelimit && bytes > 0) {
	RMATRIX matrix;
	Pool *outer_pool;
        register int diff;

	/*
	 * Expand the bbox by 2 on every side to make sure that we
	 * get the whole character onto the glyph. Adobe also
	 * adds 2 pixels to all sides of the glyph.
	 */
	minx -= 2; miny -=2; maxx +=2; maxy +=2;
	size.x += 4;
	size.y += 4;

	thiswglyph->origin.x = -floor(minx - v.x);
	thiswglyph->origin.y = -floor(miny - v.y);

	/* Now make a more accurate estimate of the size of the glyph. */
	Set_Raster(renderraster, RAS_DIM, Coord_2D(&dims, size.x, size.y));
#ifdef NEWSPLATE
	if (IN_RECORDING_MODE) {
	    /* additional 4 bytes for id */
	    bytes = size.y * Get_Raster(renderraster, RAS_LINEBYTES) +4;
	} else
#endif /* NEWSPLATE */
	  bytes = size.y * Get_Raster(renderraster, RAS_LINEBYTES);

	outer_pool = pset_default_pool(cs_font_pool);
	thisglyph = Create_Glyph(RAS_OPT_SPEED | RAS_DEPTH_1 | RAS_ALIGN_32, 
            size.x, size.y);
	(void) pset_default_pool(outer_pool);

	memset((char *)(thisglyph + 1), 0, bytes);

        if ((diff = thiswglyph->origin.y - targetfont->origin.y) > 0) {
		targetfont->origin.y += diff;
		targetfont->size.y += diff;
        }
        if ((diff = (thisglyph->gl_HEIGHT - thiswglyph->origin.y)
		 - (targetfont->size.y - targetfont->origin.y)) > 0) {
		targetfont->size.y += diff;
        }
        if ((diff = thiswglyph->origin.x - targetfont->origin.x) > 0) {
		targetfont->origin.x += diff;
		targetfont->size.x += diff;
        }
        if ((diff = (thisglyph->gl_WIDTH - thiswglyph->origin.x)
		 - (targetfont->size.x - targetfont->origin.x)) > 0) {
		targetfont->size.x += diff;
        }

	if (size.x > 16)
	    targetfont->narrow = 0;

	cs_currentmatrix(gc, matrix);

	incref(rendercanvas);
	decref(cs_currentcanvas(gc));

	Box_Shape(&rcv_ref(rendercanvas)->outerclip, 0, 0, size.x, size.y);

	cs_setcurrentcanvas(gc, rendercanvas);
	cs_initclip(gc);
	Set_Raster(renderraster, RAS_DIM, Coord_2D(&dims, size.x, size.y));
#ifdef NEWSPLATE
/* For NeWSplate, the first 4 bytes of data are reserved for the glyph id */
	if (IN_RECORDING_MODE) {
	    Set_Raster(renderraster, RAS_DATA, 
		       ((unsigned char *)(thisglyph+1)+4));
	} else
#endif
	  Set_Raster(renderraster, RAS_DATA, thisglyph+1);
	cs_setgray(gc, 0.0);
	matrix[2][0] = -floor(minx);
	matrix[2][1] = -floor(miny);
	cs_setmatrix(gc, matrix);

	/*
	 * The fill operator behaves differently when
	 * filling an entry in the font cache: it uses
	 * much more careful fill rules.  These are
	 * implemented using the routines in libfolio
	 */
	cs_setdropoutcontrol(gc, 1);

	/* Reset the dust control to none. */
	lSetDustControl(3);

    } else if (compute_size_only) {
	this_glyph_size = size;
	thiswglyph->origin.x = -floor(minx - v.x);
	thiswglyph->origin.y = -floor(miny - v.y);

	cs_setcanvas(gc, cs_theemptycanvas(), 0);
    }
}


static
int setcharwidth_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *wx;
    register struct object *wy;
    register enum error_type err;
    register double xval, yval;
    double x, y;
    /* wx wy => - */

    check_ostackunderflow(2);

    wx = ee->ostack_ptr-2;
    wy = ee->ostack_ptr-1;

    object_to_double(wx, xval);
    object_to_double(wy, yval);

    if (targetfont == NULL) {
	declare_error(undefined);
    }

    cs_fldtransform(ee->gontext, xval, yval, &x, &y);
    charwidth.x = fractf(x), charwidth.y = fractf(y);

    this_glyph_size.x = 0;
    this_glyph_size.y = 0;

    if (compute_size_only) {
        cs_setcanvas(ee->gontext, cs_theemptycanvas(), 0);
    }

    adj_ostack(-2);
    JUMP_OLD;
}

static
int setdustcontrol_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dustkey;
    extern void lSetDustControl();
    /* name|null => - */

    check_ostackunderflow(1);

    dustkey = ee->ostack_ptr-1;

    if (dustkey->type != name_type && dustkey->type != null_type) {
	declare_error(typecheck);
    }

    if (targetfont == NULL) {
	declare_error(undefined);
    }

    if (dustkey->type == null_type) {
	lSetDustControl(-1);
    } else if (equal_object(dustkey, &LeftFDust)) {
	lSetDustControl(0);
    } else if (equal_object(dustkey, &RightFDust)) {
	lSetDustControl(1);
    } else if (equal_object(dustkey, &StrokeFDust)) {
	lSetDustControl(2);
    } else if (equal_object(dustkey, &NoFDust)) {
	lSetDustControl(3);
    } else {
	declare_error(undefined);
    }

    adj_ostack(-1);
    JUMP_OLD;
}

static
int setcachelimit_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *num;
    extern Sgn32 fontmemsize;

    /* num => - */

    check_ostackunderflow(1);

    num = ee->ostack_ptr-1;

    if (num->type != integer_type) {
        declare_error(typecheck);
    }

    if ((num->value.integer < 0) || (num->value.integer > fontmemsize)) {
        declare_error(rangecheck);
    }

    cachelimit = num->value.integer;

    adj_ostack(-1);
    JUMP_OLD;
}


static
int cachestatus_prim(ee)
    register struct execution_environment *ee;
{
    extern Sgn32 sh_shapes_family;
    extern void cv_freecachespace();
    extern Sgn32 cachesize;
    extern Sgn32 fontmemsize;
    Family *shapes_family = &family_list[sh_shapes_family];

    /* - => bsize bmax msize mmax csize cmax blimit */

    check_ostackoverflow(7);

    cv_freecachespace(0);	/* remove uncached fonts from cache */

    set_integer_object(ee->ostack_ptr+0, shapes_family->memory[0]);
    set_integer_object(ee->ostack_ptr+1, MAX_VM_ADDRESS - 1);
    set_integer_object(ee->ostack_ptr+2, cachesize);
    set_integer_object(ee->ostack_ptr+3, fontmemsize);
    set_integer_object(ee->ostack_ptr+4, shapes_family->number[0]);
    set_integer_object(ee->ostack_ptr+5, MAX_VM_ADDRESS - 1);
    set_integer_object(ee->ostack_ptr+6, cachelimit);

    adj_ostack(7);
    JUMP_OLD;
}


void
initialize_ps_gr_cache()
{
    register Pool *outer_pool;

    cachelimit = 72 * 72 / 8;

    outer_pool = pset_default_pool(cs_font_pool);
    renderraster = Create_Raster(RAS_TYPE_MEMORY, RAS_PRIVATEDATA);
    Set_Raster(renderraster, RAS_DEPTH, 1);
    rendercanvas = cs_create_canvas_from_raster(renderraster, 1);
    (void) pset_default_pool(outer_pool);

    define_operator("setcachedevice", setcachedevice_prim); 
    define_operator("setcachedevice2", setcachedevice2_prim); 
    define_operator("setcharwidth", setcharwidth_prim);     
    define_operator("setdustcontrol", setdustcontrol_prim);     
    define_operator("setcachelimit", setcachelimit_prim);   
    define_operator("cachestatus", cachestatus_prim);

    LeftFDust = new_name_from_str("LeftFDust");
    RightFDust = new_name_from_str("RightFDust");
    StrokeFDust = new_name_from_str("StrokeFDust");
    NoFDust = new_name_from_str("NoFDust");
}
