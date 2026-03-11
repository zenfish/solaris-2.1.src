#ident "@(#)ps_grpath.c	24.51 91/10/23 LIBNEWS SMI"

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
#include <math.h>
#include <nucleus/canvas.h>
#include "objectexec.h"

struct pathinfo {
    PATHREADER	*pathreadobj;
    float	penx, peny;
    float	lastmovex, lastmovey;
};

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


void
pathforallvec_cleanup(ee)
    register struct execution_environment *ee;
{
    register struct pathinfo *info;
    register struct object *array;

    info = (struct pathinfo *)estack_ob1.value.obptr;
    array = &estack_ob2;

    cs_abortpathread(ee->gontext, &info->pathreadobj);
    pfree(info);
    object_decref(array);

    estack_cnt = 0;
}


int
pathforallvec_cont(ee) /* pathinfo, array */
    register struct execution_environment *ee;
{
    register struct pathinfo *info;
    register struct object *array;
    struct object proc;

    assert(estack_cnt == 2);
    assert(estack_ob1.type == obptr_type);
    assert(is_array_type(estack_ob2.type));

    check_estackoverflow(2);

    info = (struct pathinfo *)estack_ob1.value.obptr;
    array = &estack_ob2;

    {
        int convert_arcs_to_cubics;
        struct dpoint2h q0, q1, q2; /* arc to convert */
        struct dpoint cp[4]; /* converted arc */
        register PATH_ITEM *path_item;
        int proc_index;
        register int nvalues;
        register struct object *stack_ptr;
        register struct corpus *c;

    next_path_item:

        path_item = Next_Path(info->pathreadobj);

        if (path_item == (PATH_ITEM *)NULL) {
	    pathforallvec_cleanup(ee);
	    JUMP_OLD;
	}

        switch (Path_Item_Type(path_item)) {
        case PT_CURVE_B2H:
        case PT_CURVE_F2H:
            proc_index = 4;
            nvalues = 5;
            break;
        case PATH_CLOSE:
        case PATH_CLOSE_SUB:
            proc_index = 3;
            nvalues = 0;
	    info->penx = info->lastmovex;
	    info->peny = info->lastmovey;
            break;
        case PT_CURVE_B2D:
        case PT_CURVE_F2D:
            proc_index = 2;
            nvalues = 6;
            break;
        case PT_LINEREL_B2D:
        case PT_LINEREL_F2D:
        case PT_LINE_B2D:
        case PT_LINE_F2D:
            proc_index = 1;
            nvalues = 2;
	    break;
        case PT_MOVEREL_B2D:
        case PT_MOVEREL_F2D:
        case PT_MOVE_B2D:
        case PT_MOVE_F2D:
            proc_index = 0;
            nvalues = 2;
            break;
        case PATH_CURVE:
            /* This is a marker indicating a new order of curves.
             * Ignore it for now since all of our curves are beziers.
             */
            goto next_path_item;
        default:
            /* This means that some type of path information
             * that we weren't expecting found its way into
             * a PostScript path.
             */
            assert(Path_Item_Type(path_item) == PATH_CLOSE);
            goto next_path_item;
        }

        if (proc_index >= (int)array->value.subarray.length) {
            if (proc_index == 4) {
                proc_index = 2;
                nvalues = 6;
                convert_arcs_to_cubics = 1;

                q0.x = info->penx;
                q0.y = info->peny;
                q0.w = 1.0;

                switch (Point_Type(path_item)) {
                case PT_BIN2H:
		    path_item->point.f.w = floatfr(path_item->point.b.w);
                    /* NO BREAK */
                case PT_BIN2D:
		    path_item->point.f.x = floatfr(path_item->point.b.x);
		    path_item->point.f.y = floatfr(path_item->point.b.y);
		    path_item->point.f.t |= PT_FLT2D;
		    break;
		}
                if (Path_Item_Type(path_item) & PT_REL) {
                    path_item->point.f.x += info->penx;
                    path_item->point.f.y += info->peny;
                }
                info->penx = path_item->point.f.x;
                info->peny = path_item->point.f.y;
                q1.x = path_item->point.f.x;
                q1.y = path_item->point.f.y;
                q1.w = path_item->point.f.w;

                path_item = Next_Path(info->pathreadobj);
                switch (Point_Type(path_item)) {
                case PT_BIN2H:
		    path_item->point.f.w = floatfr(path_item->point.b.w);
                    /* NO BREAK */
                case PT_BIN2D:
		    path_item->point.f.x = floatfr(path_item->point.b.x);
		    path_item->point.f.y = floatfr(path_item->point.b.y);
		    path_item->point.f.t |= PT_FLT2D;
		    break;
		}
                if (Path_Item_Type(path_item) & PT_REL) {
                    path_item->point.f.x += info->penx;
                    path_item->point.f.y += info->peny;
                }
                info->penx = path_item->point.f.x;
                info->peny = path_item->point.f.y;
                q2.x = path_item->point.f.x;
                q2.y = path_item->point.f.y;
                q2.w = 1.0;

		flcubic_approx_to_conic(&q0, &q1, &q2,
                    &cp[0], &cp[1], &cp[2], &cp[3]);
            } else {
                declare_error(rangecheck);
            }
        } else {
	    convert_arcs_to_cubics = 0;
	}

        c = corpus_of(*array);
        if (ispacked_array_corpus(c)) {
	    proc = get_packedarray_object(array, proc_index);
	} else {
            proc = c->corpus.array.objects
                [array->value.subarray.start + proc_index];
	}

        check_ostackoverflow(nvalues);
	stack_ptr = ee->ostack_ptr;

        if (convert_arcs_to_cubics) {
            assert(nvalues == 6);

            set_typed_object(&stack_ptr[0], real_type);
            set_typed_object(&stack_ptr[1], real_type);
            set_typed_object(&stack_ptr[2], real_type);
            set_typed_object(&stack_ptr[3], real_type);
            set_typed_object(&stack_ptr[4], real_type);
            set_typed_object(&stack_ptr[5], real_type);

            cs_flitransform(ee->gontext,
                cp[1].x, cp[1].y,
                &stack_ptr[0].value.real, &stack_ptr[1].value.real);

            cs_flitransform(ee->gontext,
                cp[2].x, cp[2].y,
                &stack_ptr[2].value.real, &stack_ptr[3].value.real);

            cs_flitransform(ee->gontext,
                cp[3].x, cp[3].y,
                &stack_ptr[4].value.real, &stack_ptr[5].value.real);

            stack_ptr += 6;
            adj_ostack(6);
        } else {
            while (nvalues > 0) {
                register int valuespushed = 2;

                switch (Point_Type(path_item)) {

                case PT_BIN2H:
                    /* Q: how/when do we report the w's?
                     * A: we stay compatible with NeWS, which reports
                     * only the w of the midpoint, assuming the endpoints
                     * have w=1. At present (13feb89) this assumption is
                     * true for the forseeable future.
                     */
		    if (nvalues > 2) {
                        set_real_object(stack_ptr+2,
					floatfr(path_item->point.b.w));
                        ++valuespushed;
                    } else {
			assert(path_item->point.b.w == fracti(1));
		    }
                    /* NO BREAK */
                case PT_BIN2D:
                    if (Path_Item_Type(path_item) & PT_REL) {
                        path_item->point.b.x += fractf(info->penx);
                        path_item->point.b.y += fractf(info->peny);
                    }
                    info->penx = floatfr(path_item->point.b.x);
                    info->peny = floatfr(path_item->point.b.y);
                    break;
                case PT_FLT2H:
		    if (nvalues > 2) {
                        set_real_object(stack_ptr+2, path_item->point.f.w);
			++valuespushed;
		    } else {
			assert(path_item->point.f.w == 1.0);
		    }
                    /* NO BREAK */
                case PT_FLT2D:
                    if (Path_Item_Type(path_item) & PT_REL) {
                        path_item->point.f.x += info->penx;
                        path_item->point.f.y += info->peny;
                    }
                    info->penx = path_item->point.f.x;
                    info->peny = path_item->point.f.y;
                    break;
                }
                set_typed_object(stack_ptr, real_type);
                set_typed_object(stack_ptr+1, real_type);
                cs_flitransform(ee->gontext, info->penx, info->peny,
                                    &stack_ptr[0].value.real,
                                    &stack_ptr[1].value.real);
                stack_ptr += valuespushed;
                nvalues -= valuespushed;
                adj_ostack(valuespushed);

                if (nvalues) {
                    path_item = Next_Path(info->pathreadobj);
                    assert ((path_item != (PATH_ITEM *)NULL) &&
                            (Path_Item_Type(path_item) == PT_CURVE_B2D ||
                             Path_Item_Type(path_item) == PT_CURVE_B2H ||
                             Path_Item_Type(path_item) == PT_CURVE_F2D ||
                             Path_Item_Type(path_item) == PT_CURVE_F2H));
                }
            } /* while nvalues */

	    assert(nvalues == 0);

        } /* don't convert arcs to conics */

	if (proc_index == 0) {
	    /* This is a moveto, save the pen aside for next closepath. */
	    info->lastmovex = info->penx;
	    info->lastmovey = info->peny;
	}

    } /* pathforall local declarations */

    OBJECT_EXEC(&proc, FALSE, TRUE, TRUE);
}


static int
newpath_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_newpath(ee->gontext);
    JUMP_OLD;
}


static int
currentpoint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *points;
    register POINT *cp;

    /* - => x y */

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    check_ostackoverflow(2);

    points = ee->ostack_ptr;

    if ( !(cp = gc_get_currentpoint(gc_ref(ee->gontext))) )
        declare_error(undefinedresult);

    set_typed_object(&points[0], real_type);
    set_typed_object(&points[1], real_type);

    if (cp->b.t & PT_FLT2D) {           /* is the point real? */
        points[0].value.real = cp->f.x;
        points[1].value.real = cp->f.y;
    } else {                            /* or fract? */
        points[0].value.real = floatfr(cp->b.x);
        points[1].value.real = floatfr(cp->b.y);
    }

    adj_ostack(2);
    JUMP_OLD;
}


static int
moveto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *x;
    register struct object *y;
    double dx;
    double dy;

    /* x y => - */

    check_ostackunderflow(2);
  
    x = &ee->ostack_ptr[-2];
    y = &ee->ostack_ptr[-1];

    object_to_double(x, dx);
    object_to_double(y, dy);

    cs_moveto(ee->gontext, dx, dy);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
rmoveto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *x;
    register struct object *y;
    double dx;
    double dy;

    /* x y => - */

    check_ostackunderflow(2);
  
    x = &ee->ostack_ptr[-2];
    y = &ee->ostack_ptr[-1];

    object_to_double(x, dx);
    object_to_double(y, dy);

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_rmoveto(ee->gontext, dx, dy);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
lineto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *x;
    register struct object *y;
    double dx;
    double dy;

    /* x y => - */

    check_ostackunderflow(2);
  
    x = &ee->ostack_ptr[-2];
    y = &ee->ostack_ptr[-1];

    object_to_double(x, dx);
    object_to_double(y, dy);

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_lineto(ee->gontext, dx, dy);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
rlineto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *x;
    register struct object *y;
    double dx;
    double dy;

    /* x y => - */

    check_ostackunderflow(2);
  
    x = &ee->ostack_ptr[-2];
    y = &ee->ostack_ptr[-1];

    object_to_double(x, dx);
    object_to_double(y, dy);

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_rlineto(ee->gontext, dx, dy);

    adj_ostack(-2);
    JUMP_OLD;
}


#define do_arc_object_to_double(p, d) {		\
    switch ((p)->type) {			\
    case integer_type:				\
        (d) = (p)->value.integer;		\
        break;					\
    case real_type:				\
        (d) = (p)->value.real;			\
        break;					\
    default:					\
        return typecheck_error_code;		\
    }						\
}


static enum error_type
do_arc(ee, args, direction)
    register struct execution_environment *ee;
    register struct object *args;
    register int direction;
{
    double x;
    double y;
    double r;
    double a1;
    double a2;
    struct dpoint temp1;
    struct dpoint temp2;

    do_arc_object_to_double(&args[0], x);
    do_arc_object_to_double(&args[1], y);
    do_arc_object_to_double(&args[2], r);
    do_arc_object_to_double(&args[3], a1);
    do_arc_object_to_double(&args[4], a2);

    cs_arc(ee->gontext,
        x, y, r, a1, a2,
            &temp1, &temp2, direction);

    return no_error_code;
}


#undef do_arc_object_to_double


static int
arc_prim(ee)
    register struct execution_environment *ee;
{
    enum error_type err;

    /* x y r ang1 ang2 => - */

    check_ostackunderflow(5);

    err = do_arc(ee, &ee->ostack_ptr[-5], COUNTER_CLOCK);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    adj_ostack(-5);
    JUMP_OLD;
}


static int
arcn_prim(ee)
    register struct execution_environment *ee;
{
    enum error_type err;

    /* x y r ang1 ang2 => - */

    check_ostackunderflow(5);

    err = do_arc(ee, &ee->ostack_ptr[-5], CLOCK_WISE);

    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }

    adj_ostack(-5);
    JUMP_OLD;
}


static int
arcto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *args;
    double dargs[5];
    register int i;
    register struct object *results;

    /* x1 y1 x2 y2 r => xt1 yt1 xt2 yt2 */

    check_ostackunderflow(5);

    args = &ee->ostack_ptr[-5];

    for (i=0; i<5; i++) {
        object_to_double(&args[i], dargs[i]);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    results = args;

    set_typed_object(&results[0], real_type);
    set_typed_object(&results[1], real_type);
    set_typed_object(&results[2], real_type);
    set_typed_object(&results[3], real_type);

    if ( !cs_arcto(ee->gontext,
          dargs[0], dargs[1], dargs[2], dargs[3], dargs[4],
          &results[0].value.real, &results[1].value.real,
          &results[2].value.real, &results[3].value.real) )
        declare_error(undefinedresult);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
curveto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *args;
    double dargs[6];
    register int i;

    /* x1 y1 x2 y2 x3 y3 => - */

    check_ostackunderflow(6);

    args = &ee->ostack_ptr[-6];

    for (i=0; i<6; i++) {
        object_to_double(&args[i], dargs[i]);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_curveto(ee->gontext,
        dargs[0], dargs[1], dargs[2], dargs[3], dargs[4], dargs[5]);

    adj_ostack(-6);
    JUMP_OLD;
}


static int
rcurveto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *args;
    double dargs[6];
    register int i;

    /* x1 y1 x2 y2 x3 y3 => - */

    check_ostackunderflow(6);

    args = &ee->ostack_ptr[-6];

    for (i=0; i<6; i++) {
        object_to_double(&args[i], dargs[i]);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_rcurveto(ee->gontext,
        dargs[0], dargs[1], dargs[2], dargs[3], dargs[4], dargs[5]);

    adj_ostack(-6);
    JUMP_OLD;
}


static int
closepath_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_closepath(ee->gontext);
    JUMP_OLD;
}


static int
flattenpath_prim(ee)
    register struct execution_environment *ee;
{
    register wasprotected = FALSE;

    /* - => - */

    if (IsProtected_path(path_ref(ee->gontext))) {
	wasprotected = TRUE;
    }

    cs_flattenpath(ee->gontext);

    if (wasprotected) {
	Protect_Path(path_ref(ee->gontext));
    }

    JUMP_OLD;
}


static int
strokepath_prim(ee)
    register struct execution_environment *ee;
{
    register wasprotected = FALSE;

    /* - => - */

    if (IsProtected_path(path_ref(ee->gontext))) {
	wasprotected = TRUE;
    }

    cs_strokepath(ee->gontext);

    if (wasprotected) {
	Protect_Path(path_ref(ee->gontext));
    }

    JUMP_OLD;
}


static int
charpath_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *which;
    struct object string;
    register int flag;
    register int ret;

    /* string bool => - */

    check_ostackunderflow(2);

    string = ee->ostack_ptr[-2];
    which = &ee->ostack_ptr[-1];

    if (which->type != boolean_type
        || !is_string_type(string.type)) {
        declare_error(typecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    flag = which->value.boolean;

    adj_ostack(-2);	/* string is now a counted reference to the string. */

    assert(ee->error_code == no_error_code);
    ret = cs_charpath(ee->gontext, (unsigned char *)
		      (corpus_of(string)->corpus.string.chars
		       + string.value.substring.start),
		      ((int) string.value.substring.length),
		      flag);

    object_decref(&string);

    if (ee->error_code != no_error_code) {
        ee->error_code = no_error_code;
        assert(ee->estack_ptr > ee->estack_base);
        assert(ee->estack_ptr[0].p == handle_error_cont);
        JUMP_NEW;
    } else if (ret < 0) {
        declare_error(rangecheck);
    }

    JUMP_OLD;
}


static int
clippath_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_clippath(ee->gontext);
    JUMP_OLD;
}


static int
pathbbox_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *results;

    /* - => llx lly urx ury */

    check_ostackoverflow(4);

    results = ee->ostack_ptr;

    if (cs_emptypath(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    set_typed_object(&results[0], real_type);
    set_typed_object(&results[1], real_type);
    set_typed_object(&results[2], real_type);
    set_typed_object(&results[3], real_type);

    if ( !cs_pathbbox(ee->gontext,
         &results[0].value.real, &results[1].value.real,
         &results[2].value.real, &results[3].value.real) )
        declare_error(undefinedresult);

    adj_ostack(4);
    JUMP_OLD;
}


static int
initclip_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_initclip(ee->gontext);
    JUMP_OLD;
}


static int
clip_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_clip(ee->gontext);
    JUMP_OLD;
}


static int
eoclip_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_eoclip(ee->gontext);
    JUMP_OLD;
}


static int
pathforallvec_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *array;
    register struct pathinfo *info;

    /* array => - */

    check_ostackunderflow(1);

    array = &ee->ostack_ptr[-1];

    if (!is_array_type(array->type)) {
        declare_error(typecheck);
    }

    if (array->value.subarray.length > 5
            || array->value.subarray.length < 4) {
        declare_error(rangecheck);
    }

    if (IsProtected_path(path_ref(ee->gontext))) {
	declare_error(invalidaccess);
    }

    info = palloc(NO_POOL, sizeof(struct pathinfo));
    if (!info) {
	declare_error(VMerror);
    }
    if (cs_initpathread(ee->gontext, &info->pathreadobj)) {
	pfree(info);
	declare_error(VMerror);
    }
    info->penx = 0.0;
    info->peny = 0.0;
    info->lastmovex = 0.0;
    info->lastmovey = 0.0;

    estack_p = pathforallvec_cont;
    estack_cnt = 2;
    set_typed_object(&estack_ob1, obptr_type);
    estack_ob1.value.obptr = (void *) info;
    estack_ob2 = *array;

    adj_ostack(-1);

    JUMP_NEW;
}


static int
setpath_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *path;

    /* path => - */

    check_ostackunderflow(1);

    path = &ee->ostack_ptr[-1];

    switch (path->type) {
    case shape_type:
        cs_setpath(ee->gontext, corpus_of(*path)->corpus.shape);
        object_decref(path);
        break;
    case null_type:
        cs_newpath(ee->gontext);
        break;
    default:
        declare_error(typecheck);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
put_path_on_ostack(ee, path)
    register struct execution_environment *ee;
    register SHAPE path;
{
    REF ref;

    if (path) {
        ref = pnew(current_pool, shape_type, 0);
        if (is_ref_zero(ref))
            return 0;
        set_object_from_ref(ee->ostack_ptr, ref);
        corpus_of(ref)->corpus.shape = path;
    } else {
        clear_object(ee->ostack_ptr);
    }

    return 1;
}


static int
getcanvasshape_prim(ee)
    register struct execution_environment *ee;
{
    register SHAPE path;

    /* - => path */

    check_ostackoverflow(1);

    path = cs_currentcanvasshape(ee->gontext);

    if (put_path_on_ostack(ee, path) == 0) {
        declare_error(VMerror);
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
currentpath_prim(ee)
    register struct execution_environment *ee;
{
    register SHAPE path;
 
    /* - => path */

    check_ostackoverflow(1);

    path = cs_currentpath(ee->gontext);

    if (put_path_on_ostack(ee, path) == 0) {
        declare_error(VMerror);
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
eocurrentpath_prim(ee)
    register struct execution_environment *ee;
{
    register SHAPE path;

    /* - => path */

    check_ostackoverflow(1);

    path = cs_eocurrentpath(ee->gontext);

    if (put_path_on_ostack(ee, path) == 0) {
        declare_error(VMerror);
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
emptypath_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *result;

    /* - => bool */

    check_ostackoverflow(1);

    result = ee->ostack_ptr;

    set_boolean_object(result, cs_emptypath(ee->gontext) ? TRUE : FALSE);

    adj_ostack(1);
    JUMP_OLD;
}


static int
pointinpath_prim(ee)
    register struct execution_environment *ee;
{

    register struct object *xp;
    register struct object *yp;
    double dx;
    double dy;
    float fx;
    float fy;
    register int x;
    register int y;
    register SHAPE shape;

    /* x y => bool */

    check_ostackunderflow(2);

    xp = &ee->ostack_ptr[-2];
    yp = &ee->ostack_ptr[-1];

    object_to_double(xp, dx);
    object_to_double(yp, dy);

    cs_fltransform(ee->gontext, dx, dy, &fx, &fy);

    x = fx;
    y = fy;
    shape = cs_currentpath(ee->gontext);
    set_boolean_object(xp, cs_pointinshape(shape, x, y) ? TRUE : FALSE);
    Destroy_Shape(shape);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
damagepath_prim(ee)
    register struct execution_environment *ee;
{
    REF  currentcv;

    /* - => - */

    currentcv = cs_currentcanvas(ee->gontext);

    /*
     * Orphan canvases don't have damage
     */
    if (currentcv.type != xn_canvas_type) {
	declare_error(typecheck);
    }

    if (cs_hasdamagearea(currentcv)) {
        SHAPE dam = cs_getdamagearea(currentcv);
        cs_setpath(ee->gontext, dam);
        cs_destroyshape(dam);
        cs_cleardamagearea(currentcv);
    } else {
        cs_newpath(ee->gontext);
    }

    ((XNCANVAS)entity_addr(currentcv))->damage_in_q = 0;

    JUMP_OLD;
}


static int
conicto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *args;
    double dargs[5];
    int i;

    /* x1 y1 w x2 y2 => - */

    check_ostackunderflow(5);

    args = &ee->ostack_ptr[-5];

    for (i=0; i<5; i++) {
        object_to_double(&args[i], dargs[i]);
    }

    if (dargs[2] < 0.0) {
        declare_error(rangecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_conicto(ee->gontext,
       dargs[0], dargs[1], dargs[2], dargs[3], dargs[4]);

    adj_ostack(-5);
    JUMP_OLD;
}

static int
rconicto_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *args;
    double dargs[5];
    int i;

    /* x1 y1 w x2 y2 => - */

    check_ostackunderflow(5);

    args = &ee->ostack_ptr[-5];

    for (i=0; i<5; i++) {
        object_to_double(&args[i], dargs[i]);
    }

    if (dargs[2] <= 0.0 || dargs[2] > 1.0) {
        declare_error(rangecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    cs_rconicto(ee->gontext,
       dargs[0], dargs[1], dargs[2], dargs[3], dargs[4]);

    adj_ostack(-5);
    JUMP_OLD;
}


void
initialize_ps_gr_path()
{
    define_operator("newpath", newpath_prim);
    define_operator("currentpoint", currentpoint_prim);
    define_operator("moveto", moveto_prim);
    define_operator("rmoveto", rmoveto_prim);
    define_operator("lineto", lineto_prim);
    define_operator("rlineto", rlineto_prim);
    define_operator("arc", arc_prim);
    define_operator("arcn", arcn_prim);
    define_operator("arcto", arcto_prim);
    define_operator("curveto", curveto_prim);
    define_operator("rcurveto", rcurveto_prim);
    define_operator("closepath", closepath_prim);
    define_operator("flattenpath", flattenpath_prim);
    /* reversepath is not implemented */
    define_operator("strokepath", strokepath_prim);
    define_operator("charpath", charpath_prim);
    define_operator("clippath", clippath_prim);
    define_operator("pathbbox", pathbbox_prim);
    /* pathforall is not implemented */
    define_operator("initclip", initclip_prim);
    define_operator("clip", clip_prim);
    define_operator("eoclip", eoclip_prim);

    define_debug_operator(".pathforallvec_cont", pathforallvec_cont);
}


dno_ps_grpath(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("pathforallvec", pathforallvec_prim, NeWSPackage);
    define_package_operator("setpath", setpath_prim, NeWSPackage);
    define_package_operator("getcanvasshape", getcanvasshape_prim, NeWSPackage);
    define_package_operator("currentpath", currentpath_prim, NeWSPackage);
    define_package_operator("eocurrentpath", eocurrentpath_prim, NeWSPackage);
    define_package_operator("emptypath", emptypath_prim, NeWSPackage);
    define_package_operator("pointinpath", pointinpath_prim, NeWSPackage);
    define_package_operator("damagepath", damagepath_prim, NeWSPackage);
    /* imagepath_prim lives in ps_grimage.c */
    define_package_operator("conicto", conicto_prim, NeWSPackage);
    define_package_operator("rconicto", rconicto_prim, NeWSPackage);
}
