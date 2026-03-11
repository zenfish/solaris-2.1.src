#ident "@(#)ps_canvas.c	24.50 92/02/14 LIBNEWS SMI"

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

#include <NeWS/PostScript.h>

#include <NeWS/input.h>
#include <NeWS/visual.h>
#include <cscript/cs_canvas.h>
#include <cscript/cs_cmapst.h>
#include <nucleus/canvas.h>

#ifndef NEWS_ONLY
#include <X11/X.h>
#include <X11server/windowstr.h>
#endif

extern int retainthreshold;	/* from libnucleus/canvasdict.c */


#ifndef object_to_double
#define object_to_double(p, d) {		\
    switch ((p)->type) {			\
    case integer_type:				\
        (d) = (p)->value.integer;		\
        break;					\
    case real_type:				\
        (d) = (p)->value.real;			\
        break;					\
    default:					\
        declare_error(typecheck);		\
    }						\
}
#endif /* object_to_double */


static int
newcanvas_prim(ee)    /* 1st form: parentcanvas => canvas */
		      /* 2nd form: parentcanvas depth => canvas */
                      /* 3rd form: parentcanvas colormaptype => canvas */
    register struct execution_environment *ee;
{
    RCANVAS		cv;
    COLORMAP		cmap;
    unsigned int	depth;
    REF         	cvref, parent;
    int			argcnt, using_depth = 0;

    check_ostackunderflow(1);
    if (ee->ostack_ptr[-1].type == colormap_type) {
        /* 3rd form: parentcanvas colormaptype => canvas */
	check_ostackunderflow(2);
	argcnt = 2;
	parent = getref(&ee->ostack_ptr[-2]);
	if (parent.type != xn_canvas_type)
	    declare_error(typecheck);
	cmap = cmap_ref(getref(&ee->ostack_ptr[-1]));
	if (CMAP_IS_ZOMBIE(cmap))
	    declare_error(typecheck);
    } else if(ee->ostack_ptr[-1].type == integer_type) {
        /* 2nd form: parentcanvas depth => canvas */
	check_ostackunderflow(2);
	argcnt = 2;
	depth = ee->ostack_ptr[-1].value.integer;
        if (ee->ostack_ptr[-2].type != xn_canvas_type)
	    declare_error(typecheck);
	parent = getref(&ee->ostack_ptr[-2]);
	using_depth = 1;
    } else if(ee->ostack_ptr[-1].type == xn_canvas_type) {
        /* 1st form: parentcanvas => canvas */
	argcnt = 1;
	parent = getref(&ee->ostack_ptr[-1]);
    } else
	declare_error(typecheck);

    /*
     * Children of the global root are always device canvases
     * and device canvases must be created through createdevice
     * rather than newcanvas.
     */
    if (cs_isoverlay(parent) || cs_isglobalroot(parent))
	declare_error(invalidaccess);

    cvref = pnew(NO_POOL, xn_canvas_type, 0);
    if (is_ref_zero(cvref)) /* this is true iff we're out of memory */
	declare_error(VMerror);
    cv = rcv_ref(cvref);

    /*
     * Initialize new canvas, specifying a height and width of 1.
     * Set the parent of the canvas to be the parent argument.
     */
    cs_init_canvas(cvref, parent, 1, 1, 0, 0);
    cv->colormap = NULL;

    if (argcnt == 2 && using_depth) {
	if (depth > MAX_DEPTH) {
	    decref(cvref);
	    declare_error(limitcheck);
	}
	/* use the default static colormap for that depth */
        if (!(cmap = staticmaps_get_default(cv->screeninfo, depth))) {
	    decref(cvref);
	    declare_error(typecheck);
	}
    }

    if (argcnt == 2) {
        /* set the visual index to that of the colormap */
        Set_Raster(cv->screenpart, RAS_VISUAL_INDEX, cmap->pVisual->vindex);
	/* set depth based on selected visual */
        cv->depth      = Get_Raster(cv->screenpart, RAS_DEPTH);
        cv->visDepth   = cmap->pVisual->visDepth;
	/* set canvas's colormap and visual to specified colormap */
        cv->pVisual  = cmap->pVisual;
	if (!cv_set_colormap(cv, cmap)) {
	    decref(cvref);
	    declare_error(VMerror);
	}
    } else {
        RCANVAS	parcv = rcv_ref(parent);
        /* set the canvas depth to parent depth */
        cv->depth      = parcv->depth;
        cv->visDepth   = parcv->visDepth;
	/* set canvas's and visual according to inheritence rule */
        if (!cv_inherit_visual(cv, parcv, 0)) {
	    decref(cvref);
	    declare_error(VMerror);
	}
    }

    /*
    ** REMINDDDJ: 4-bit visual depth canvases are not
    ** yet supported in NeWS (except for testing purposes).  
    ** In order to fully support them, at least the following needs
    ** to be done:
    **
    ** 1) Implement the 4->n and n->4 cases of imagecanvas.
    ** 
    ** 2) Provide a decent conversion of Postscript 24-bit
    **    color objects into the 4-bit color space.
    ** 
    ** #2 is the most involved task; it is the reason why
    ** support is not yet provided. It has not yet been
    ** determined what the best conversion is.  One way
    ** to do it is to provide only 4-bit grayscale visuals.
    ** Another way to do it is to implement color halftoning.
    */
    if (argcnt == 1)
        cmap = cv->colormap;
    if (visual_get_visDepth(cmap->pVisual) == 4)
	if (!getenv("ALLOW_NEWS_4BIT_CANVASES")) { /* for testing */
	    decref(cvref);
	    declare_error(typecheck);
	}

    /* WARNING: can't declare errors below here */

    /* Put new canvas in canvas tree. */
    cv_insert(cvref, parent);
    cv_set_pos(cv, 0, 0);

    /*
     * A NeWS canvas is created opaque if its parent is the framebuffer.
     * Although documentation warns that this behavior could go away at any
     * time, it's carried on in an attempt at backward compatibility.
     */
    if (!cs_isroot(parent))
	cs_make_transparent(cvref);

    xncv_seteventsconsumed(cvref, MatchedEvents);
    if (!cs_transparent(cvref) && cs_visual_depth(cvref) <= retainthreshold)
	cs_make_retained(cvref);
    newCanvasMasks(cvref);

    if (argcnt == 2) {
	if (!using_depth)
	    object_decref(&ee->ostack_ptr[-1]);
        adj_ostack(-1);		
    }
    decref(parent);
    set_object_from_ref(&ee->ostack_ptr[-1], cvref);
    JUMP_OLD;
}


static int
movecanvas_prim(ee)
    register struct execution_environment *ee;
{
    register int argcnt;
    register struct object *x;
    register struct object *y;
    enum error_type err;
    REF         cvref;		/* the canvas */
    double dx, dy;

    /*
     *	x y => -
     *	x y canvas => -
     */

    check_ostackunderflow(2);
    cvref = cs_currentcanvas(ee->gontext);
    if (cvref.type != xn_canvas_type)
	declare_error(invalidaccess);
    if (ee->ostack_ptr[-1].type == xn_canvas_type) {
	check_ostackunderflow(3);
	argcnt = 3;
    	x = &ee->ostack_ptr[-3];
    	y = &ee->ostack_ptr[-2];
	cvref = getref(&ee->ostack_ptr[-1]);
    } else {
	/* Already did underflow check */
	argcnt = 2;	
    	x = &ee->ostack_ptr[-2];
    	y = &ee->ostack_ptr[-1];
    }

    object_to_double(x, dx);
    object_to_double(y, dy);

    if (argcnt == 3) {
        cs_placecanvas(cvref, ee->gontext, dx, dy);
	decref(cvref);
    } else {
        cs_movecanvas(cvref, cvref, ee->gontext, dx, dy);
    }

    /* Changed the canvas hierarchy, so we must . . . */
    CheckCrossings(lastEventTime);

    adj_ostack(-argcnt);
    JUMP_OLD;
}


static int
getcanvaslocation_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    register struct object *x;
    register struct object *y;
    REF         cvref;

    /* canvas => x y */

    check_ostackunderflow(1);
    check_ostackoverflow(1);

    canvas = &ee->ostack_ptr[-1];

    if (canvas->type != xn_canvas_type) {
	declare_error(typecheck);
    }

    cvref = getref(canvas);

    x = &ee->ostack_ptr[-1];
    y = &ee->ostack_ptr[0];
    set_typed_object(x, real_type);
    set_typed_object(y, real_type);

    cs_usercanvaslocation(cvref, ee->gontext,
			    &x->value.real,
			    &y->value.real);

    decref(cvref);
    adj_ostack(1);
    JUMP_OLD;
}

#define EVENODD		0
#define NONZERO 	1

static enum error_type
reshapecanvas(gontext, canvas, path, bw, reshape_type)
    REF gontext;
    register struct object *canvas;
    register struct object *path;
    register struct object *bw;
    int reshape_type;
{
    REF cvref;
    int isRoot;
    int delta = 0;
    SHAPE shape = (SHAPE)0;

    if (canvas->type != xn_canvas_type)
        return typecheck_error_code;

    if ((gc_get_canvas(gc_ref(gontext))).type != xn_canvas_type)
        return invalidaccess_error_code;

    cvref = getref(canvas);

    if (cv_isglobalroot(rcv_ref(cvref)))
        return invalidaccess_error_code;

    isRoot = cv_isroot(rcv_ref(cvref));

    cvref = getref(canvas);
    if (bw) {
        if (xcs_x(cvref) == 0)
            return typecheck_error_code;
	if (!isRoot) {
            delta = bw->value.integer - xcs_borderwidth(cvref);
            xcs_borderwidth(cvref) = bw->value.integer;
	}
	if (path) {
    	    if (path->type != shape_type)
        	return typecheck_error_code;
	    shape = corpus_of(*path)->corpus.shape;
	}
    } else if (path) {
        if (xcs_x(cvref) == 0)
            return typecheck_error_code; 
        if (path->type != shape_type)
       	    return typecheck_error_code;
        shape = corpus_of(*path)->corpus.shape;
    }

    if (reshape_type == NONZERO)
        cs_setcanvasshape(gontext, cvref, shape, delta);
    else
        cs_eosetcanvasshape(gontext, cvref, shape, delta);

    CheckCrossings(lastEventTime);

    return no_error_code;
}


static int
reshapecanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas = 0;
    register struct object *path = 0;
    register struct object *bw = 0;
    register int argcnt;
    enum error_type err;

    /*
     * canvas => -
     * canvas bw => -
     * canvas path => -
     * canvas path bw => -
     */

    check_ostackunderflow(1);
    if (ee->ostack_ptr[-1].type == integer_type) {
	check_ostackunderflow(2);
	if (ee->ostack_ptr[-2].type == shape_type) {
	    check_ostackunderflow(3);
            canvas = &ee->ostack_ptr[-3];
            path  = &ee->ostack_ptr[-2];
            bw  = &ee->ostack_ptr[-1];
            argcnt = 3;
	} else {
            canvas = &ee->ostack_ptr[-2];
            bw  = &ee->ostack_ptr[-1];
            argcnt = 2;
	}
    } else if (ee->ostack_ptr[-1].type == shape_type) {
	check_ostackunderflow(2);
        canvas = &ee->ostack_ptr[-2];
        path  = &ee->ostack_ptr[-1];
        argcnt = 2;
    } else {
        canvas = &ee->ostack_ptr[-1];
        argcnt = 1;
    }

    err = reshapecanvas(ee->gontext, canvas, path, bw, NONZERO);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    if (path)
        object_decref(path);
    object_decref(canvas);
    adj_ostack(-argcnt);
    JUMP_OLD;
}


static int
eoreshapecanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas = 0;
    register struct object *path = 0;
    register struct object *bw = 0;
    register int argcnt;
    enum error_type err;

    /*
     * canvas => -
     * canvas bw => -
     * canvas path => -
     * canvas path bw => -
     */

    check_ostackunderflow(1);
    if (ee->ostack_ptr[-1].type == integer_type) {
        check_ostackunderflow(2);
        if (ee->ostack_ptr[-2].type == shape_type) {
            check_ostackunderflow(3);
            canvas = &ee->ostack_ptr[-3];
            path  = &ee->ostack_ptr[-2];
            bw  = &ee->ostack_ptr[-1];
            argcnt = 3;
        } else {
            canvas = &ee->ostack_ptr[-2];
            bw  = &ee->ostack_ptr[-1];
            argcnt = 2;
        }
    } else if (ee->ostack_ptr[-1].type == shape_type) {
        check_ostackunderflow(2);
        canvas = &ee->ostack_ptr[-2];
        path  = &ee->ostack_ptr[-1];
        argcnt = 2;
    } else {
        canvas = &ee->ostack_ptr[-1];
        argcnt = 1;
    }

    err = reshapecanvas(ee->gontext, canvas, path, bw, EVENODD);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    if (path)
        object_decref(path);
    object_decref(canvas);
    adj_ostack(-argcnt);
    JUMP_OLD;
}


struct my_data {
    struct corpus *psarray;
    int arrayElement;
};


static int
allocate(cvref, numberOfMarkedChildren, data)
    REF cvref;
    int numberOfMarkedChildren;
    struct my_data *data;
{
    register struct object *dest;

    dest = &data->psarray->corpus.array.objects[data->arrayElement];

    /* BUG FIXED: allocate VMerrors previously not detected */
    return (new_composite(current_pool, dest, array_type,
        	numberOfMarkedChildren * 2, (char *)NULL) != NULL);
}


int
addtoarray(childref, childshape, n, data)
    REF childref;
    SHAPE childshape;
    int n;
    struct my_data * data;
{
    struct corpus *ar = corpus_of(data->psarray->
				  corpus.array.objects[data->arrayElement]);
    struct object *dest = &ar->corpus.array.objects[n*2];
    struct my_data newData;

    set_object_from_ref(dest, childref);
    if (softcount_of(*dest) == refcount_of(*dest))
	dest->soft = TRUE;
    object_incref(dest);
    newData.psarray = ar;
    newData.arrayElement = n*2+1;
    
    /* BUG FIXED: VMerrors previously not detected (2 places) */
    if (cs_canvasesundershape(childref, childshape, (char *)&newData, 
			  		allocate, addtoarray) == NULL)
	return 0; 
    
    dest++;
    if (dest->type == null_type) {
        if (new_composite(current_pool, dest,
			array_type, 0, (char *)NULL) == NULL)
	    return 0;
    }
    return 1;
}


static int
canvasesunderpath_prim(ee)
    register struct execution_environment *ee;
{
    struct my_data data;
    REF cvref;
    SHAPE curpathshape, canvasShape;
    struct corpus *array;
    struct object *dest;
    struct object new;

    /* - => array */
    
    check_ostackoverflow(1);
    cvref = cs_currentcanvas(ee->gontext);
    if (cvref.type != xn_canvas_type) {
	declare_error(typecheck);
    }

    curpathshape = cs_currentpath(ee->gontext);
    canvasShape = cs_currentcanvasshape(ee->gontext);

    if (!Overlap_Shape(canvasShape, curpathshape)) {
	Destroy_Shape(curpathshape);
	Destroy_Shape(canvasShape);

	/* put empty array on stack */
	array = new_composite(current_pool, &new,
			   array_type, 0, (char *)NULL);
        if (array == NULL) {
            declare_error(VMerror);
        }
    } else {
        Intersect_Shape(curpathshape, canvasShape, curpathshape);

        /* create 2 element PostScript array fill it with [cv, NULL] */
        array = new_composite(current_pool, &new, array_type, 2, (char *)NULL);
    
        if (array == NULL) {
            declare_error(VMerror);
        }

        dest = array->corpus.array.objects;
        set_object_from_ref(dest, cvref);
        object_incref(dest);

        ++dest;
        data.psarray =  array;
        data.arrayElement = 1;
    
        if (cs_canvasesundershape(cvref, curpathshape, (char *)&data,
						allocate, addtoarray) == 0) {
	     declare_error(VMerror);
	}
    
        /* if dest is still NULL, put in an empty PostScript array */
        if (dest->type == null_type) {
            if (new_composite(current_pool, dest,
			array_type, 0, (char *)NULL) == NULL) {
		object_decref(&new);
		declare_error(VMerror);
	    }
        }
        Destroy_Shape(curpathshape);
        Destroy_Shape(canvasShape);
    } 

    ee->ostack_ptr[0] = new;
    adj_ostack(1);

    JUMP_OLD;
}

/*
 * return an array of canvases which are under this point on the current
 * framebuffer.  Canvases ordered from leaf to root.  Uses the CTM to
 * calculate where the given coordinates are.
 *
 */

static int
canvasesunderpoint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dest;
    register int n;
    register struct corpus *array;
    register struct object *x;
    register struct object *y;
    float	xval;
    float	yval;
    REF		cv;
    REF		cv_tmp;
    int		screen_x;
    int		screen_y;
    struct object new;
    enum error_type err;

    /*
     *	x y  => cvarray
     *	null => cvarray at currentcursorlocation
     */
 
    check_ostackunderflow(1);
    if (ee->ostack_ptr[-1].type == null_type) {
        xval = floatfr(lastEventX);		/* screen coordinates */
        yval = floatfr(lastEventY);
	/*
	 * REMIND: we really want the local framebuffer, but we don't
	 * have a macro to do that.
	 */
	cv = global_root();
    } else {
        double dx, dy;

	check_ostackunderflow(2);

	x = &ee->ostack_ptr[-2];
	y = &ee->ostack_ptr[-1];

        object_to_double(x, dx);
        object_to_double(y, dy);

        cs_fltransform(ee->gontext, dx, dy, &xval, &yval);

	cv = cs_currentcanvas(ee->gontext);
	
	if (cv.type != xn_canvas_type) {
	    cv = global_root();
	}

	adj_ostack(-1);
    }

    /* translate to globalroot-relative coordinates */
    if (!cs_isglobalroot(cv)) {
	cs_canvastoscreen(cv, (int) xval, (int) yval, &screen_x, &screen_y);
    } else {
	screen_x = (int) xval;
	screen_y = (int) yval;
    }

    /* get outermost canvas at this point */
    cv = cs_locatecanvasinglobalroot(screen_x, screen_y);
    /* calculate array size */
    for (n=0, cv_tmp = cv; !is_ref_zero(cv_tmp); ++n)
	cv_tmp = cs_parent(cv_tmp);

    if (n > 0) {
	array = new_composite(current_pool,&new,array_type,n,NULL);
	if (array == NULL) {
	    declare_error(VMerror);
	}

	ee->ostack_ptr[-1] = new;

        for (dest = array->corpus.array.objects, cv_tmp = cv; n--; dest++) {
            set_object_from_ref(dest, cv_tmp);
	    if (softcount_of(*dest) == refcount_of(*dest))
		dest->soft = TRUE;
            object_incref(dest);
            cv_tmp = cs_parent(cv_tmp);
        }
    } else
	clear_object(&ee->ostack_ptr[-1]);

    assert(is_ref_zero(cv_tmp));

    JUMP_OLD;
}


#define CANVASTOBOTTOM	0
#define CANVASTOTOP	1

static enum error_type
canvas_to_top_bottom(canvas, where)
    register struct object *canvas;
    register int where;

{
   REF	valref;
   REF	cvref;

    cvref = getref(canvas);
    valref = cs_parent(cvref);

    if (is_ref_zero(valref))
	return invalidaccess_error_code;

    if (where == CANVASTOTOP)
        valref = cs_topchild(valref);
    else
        zero_ref(valref);

    cs_insertcanvasabove(cvref, valref, cs_xrelpos(cvref), cs_yrelpos(cvref));

    CheckCrossings(lastEventTime);

    return no_error_code;
}

static int
canvastobottom_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    enum error_type canvas_to_top_bottom();
    enum error_type err;

    /* canvas => - */

    check_ostackunderflow(1);

    canvas = &ee->ostack_ptr[-1];
    if (canvas->type != xn_canvas_type) {
        declare_error(typecheck);
    }

    err = canvas_to_top_bottom(canvas, CANVASTOBOTTOM);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(canvas);
    adj_ostack(-1);

    JUMP_OLD;
}

static int
canvastotop_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    enum error_type err;
    enum error_type canvas_to_top_bottom();

    /* canvas => - */

    check_ostackunderflow(1);

    canvas = &ee->ostack_ptr[-1];
    if (canvas->type != xn_canvas_type) {
        declare_error(typecheck);
    }

    err = canvas_to_top_bottom(canvas, CANVASTOTOP);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(canvas);
    adj_ostack(-1);

    JUMP_OLD;
}

#define BELOW 0
#define ABOVE 1

static enum error_type
insertcanvas_above_below(gontext, canvas, x, y, which)
    REF gontext;
    register struct object *canvas;
    register struct object *x;
    register struct object *y;
    int which;
{
    REF         cvref;
    REF         ocvref;
    enum error_type err;
    double dx, dy;

    cvref = cs_currentcanvas(gontext);

    if (canvas->type != xn_canvas_type || cvref.type != xn_canvas_type)
	return typecheck_error_code;

    ocvref = getref(canvas);

    if (is_ref_zero(cs_parent(cvref)) || 
			!equal_ref(cs_parent(ocvref), cs_parent(cvref)))
	return invalidaccess_error_code;

    if (which == BELOW)
	ocvref = cs_prev(ocvref);

    switch (x->type) {
    case integer_type:
        dx = x->value.integer;
        break;
    case real_type:
        dx = x->value.real;
        break;
    default:
        return typecheck_error_code;
    }

    switch (y->type) {
    case integer_type:
        dy = y->value.integer;
        break;
    case real_type:
        dy = y->value.real;
	break;
    default:
        return typecheck_error_code;
    }

    cs_movecanvas(cvref, ocvref, gontext, dx, dy);

    CheckCrossings(lastEventTime);

    return no_error_code;
}


static int
insertcanvasbelow_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    register struct object *x;
    register struct object *y;
    enum error_type err;
    enum error_type insertcanvas_above_below();

    /* canvas x y => - */

    check_ostackunderflow(3);

    canvas = &ee->ostack_ptr[-3];
    x      = &ee->ostack_ptr[-2];
    y 	   = &ee->ostack_ptr[-1];

    err = insertcanvas_above_below(ee->gontext, canvas, x, y, BELOW);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(canvas);
    adj_ostack(-3);

    JUMP_OLD;
}


static int
insertcanvasabove_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    register struct object *x;
    register struct object *y;
    enum error_type err;
    enum error_type insertcanvas_above_below();

    /* canvas x y => - */

    check_ostackunderflow(3);

    canvas = &ee->ostack_ptr[-3];
    x      = &ee->ostack_ptr[-2];
    y 	   = &ee->ostack_ptr[-1];

    err = insertcanvas_above_below(ee->gontext, canvas, x, y, ABOVE);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    object_decref(canvas);
    adj_ostack(-3);

    JUMP_OLD;
}


static int
clipcanvas_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_clipcanvas(ee->gontext);
    JUMP_OLD;
}


static int
eoclipcanvas_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_eoclipcanvas(ee->gontext);
    JUMP_OLD;
}


static int
clipcanvaspath_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_clipcanvasshape(ee->gontext);
    JUMP_OLD;
}


static int
setretainthreshold_prim(ee)
    register struct execution_environment *ee;
{
    /* int => - */

    /* BUG: setretainthreshold is not documented */

    check_ostackunderflow(1);

    if (ee->ostack_ptr[-1].type != integer_type) {
        declare_error(typecheck);
    }

    retainthreshold = ee->ostack_ptr[-1].value.integer;

    adj_ostack(-1);
    JUMP_OLD;
}


static int
setcanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
  
    /* canvas => - */

    check_ostackunderflow(1);

    canvas = &ee->ostack_ptr[-1];

    if (canvas->type != xn_canvas_type && canvas->type != orphan_canvas_type) {
        declare_error(typecheck);
    }

    cs_setcanvas(ee->gontext, getref(canvas), 0);

    object_decref(canvas);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
currentcanvas_prim(ee)
    register struct execution_environment *ee;
{
    REF cvref;

    /* - => canvas */

    check_ostackoverflow(1);

    cvref = cs_currentcanvas(ee->gontext);
    set_object_from_ref(&ee->ostack_ptr[0], cvref);

    adj_ostack(1);
    incref(cvref);
    JUMP_OLD;
}


static int
setothercanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;

    /* canvas => - */

    /* BUG: setothercanvas is not documented */

    check_ostackunderflow(1);

    canvas = &ee->ostack_ptr[-1];

    if (canvas->type != xn_canvas_type && canvas->type != orphan_canvas_type) {
        declare_error(typecheck);
    }

    cs_setcanvas(ee->gontext, getref(canvas), 1);

    object_decref(canvas);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
framebuffer_prim(ee)
    register struct execution_environment *ee;
{
    REF  cv, cv_tmp;

    /* - => canvas */

    check_ostackoverflow(1);

    cv = cs_locatecanvasinglobalroot(floorfr(lastEventX), floorfr(lastEventY));

    while(TRUE) {
      assert(!is_ref_zero(cv));
      cv_tmp = cs_parent(cv);
      if (cs_isglobalroot(cv_tmp))
	break;
      cv = cv_tmp;
    }

    incref(cv);
    set_object_from_ref(ee->ostack_ptr, cv);
    adj_ostack(1);
    JUMP_OLD;
}


#if defined(DEBUG) && defined(CG12_DEBUG)
/*
** For Debug Only - CG12 specific.
**
** Returns the value that is in the CG12 WID memory buffer at the
** given x, y position (in screen absolute coordinates).
** The screen is determined by the screen of the argument canvas, cv.
** cv must be a rooted canvas.
**
** This is useful for determining if the WID buffer has been
** properly prepared.
**
** Note: because the CG12 WID buffer shares bits with the 4-bit
** overlay buffer, the value returned may contain 4-bit overlay
** data if the x, y position is over a 4-bit window.
*/

static int
cg12actualwid_prim (ee)	
    register struct execution_environment *ee;
{
    struct object 	*obj, *cvobj;
    int	   		x, y;
    RASTER		scrras;
    RCANVAS		cv;
    unsigned char	value;

    /* cv x y => wid */    
    check_ostackunderflow(3);

    cvobj = &ee->ostack_ptr[-3];
    if (cvobj->type != xn_canvas_type) {
	declare_error(typecheck);
    }

    obj = &ee->ostack_ptr[-2];
    if (obj->type != integer_type) {
	declare_error(typecheck);
    }
    x = obj->value.integer;

    obj = &ee->ostack_ptr[-1];
    if (obj->type != integer_type) {
	declare_error(typecheck);
    }
    y = obj->value.integer;

    cv = (RCANVAS)entity_addr(getref(cvobj));
    scrras = cs_get_screenpart(cv->screeninfo->canvases);

    value = cg12_peek_wid(scrras, x, y);

    adj_ostack(-2);

    set_integer_object(&ee->ostack_ptr[-1], (int)(value&0x3f));

    JUMP_OLD;
}
#endif /*DEBUG && CG12_DEBUG*/


void
initialize_ps_canvas()
{
    cs_init_overlays();
}

dno_ps_canvas(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("newcanvas",
	newcanvas_prim, NeWSPackage);
    define_package_operator("movecanvas",
	movecanvas_prim, NeWSPackage);
    define_package_operator("getcanvaslocation",
	getcanvaslocation_prim, NeWSPackage);
    define_package_operator("reshapecanvas",
	reshapecanvas_prim, NeWSPackage);
    define_package_operator("eoreshapecanvas",
	eoreshapecanvas_prim, NeWSPackage);
    define_package_operator("canvasesunderpath",
	canvasesunderpath_prim, NeWSPackage);
    define_package_operator("canvasesunderpoint",
	canvasesunderpoint_prim, NeWSPackage);
    define_package_operator("canvastobottom",
	canvastobottom_prim, NeWSPackage);
    define_package_operator("canvastotop",
	canvastotop_prim, NeWSPackage);
    define_package_operator("insertcanvasabove",
	insertcanvasabove_prim, NeWSPackage);
    define_package_operator("insertcanvasbelow",
	insertcanvasbelow_prim, NeWSPackage);
    define_package_operator("clipcanvas",
	clipcanvas_prim, NeWSPackage);
    define_package_operator("eoclipcanvas",
	eoclipcanvas_prim, NeWSPackage);
    define_package_operator("clipcanvaspath",
	clipcanvaspath_prim, NeWSPackage);
    define_package_operator("setretainthreshold",
	setretainthreshold_prim, NeWSPackage);
    define_package_operator("setcanvas",
	setcanvas_prim, NeWSPackage);
    define_package_operator("currentcanvas",
	currentcanvas_prim, NeWSPackage);
    define_package_operator("setothercanvas",
	setothercanvas_prim, NeWSPackage);
    define_package_operator("framebuffer",
	framebuffer_prim, NeWSPackage);

#if defined(DEBUG) && defined(CG12_DEBUG)
    define_package_operator("cg12actualwid", 
	cg12actualwid_prim, NeWSPackage);
#endif /*DEBUG && CG12_DEBUG*/
}

