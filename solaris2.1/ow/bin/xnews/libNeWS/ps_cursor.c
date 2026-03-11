#ident "@(#)ps_cursor.c	24.20 91/08/27 LIBNEWS SMI"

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

extern REF findfontfromdict();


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
newcursor_prim(ee)
    register struct execution_environment *ee;
{
    REF curs;
    static struct packedcolor foreground = { 0, 0, 0, 0 };
    static struct packedcolor background = { 0, 255, 255, 255 };

    /* char char font => cursor */
    /* char char font font => cursor */

    if (ee->ostack_ptr[-1].type == psfont_type ||
	ee->ostack_ptr[-1].type == dictionary_type) {
        struct object cursfont_obj;
        struct object maskfont_obj;
        register struct object *curschar_obj;
        register struct object *maskchar_obj;
        register int curschar;
        register int maskchar;
        register int argcnt;
        REF maskfontref, cursfontref;

        check_ostackunderflow(3);

        maskfont_obj = ee->ostack_ptr[-1];

        switch (maskfont_obj.type) {
        case psfont_type:
            maskfontref = getref(&maskfont_obj);
            break;
        case dictionary_type:
            maskfontref = findfontfromdict(dict_of(maskfont_obj));
            if (is_ref_zero(maskfontref)) {
                declare_error(invalidfont);
	}
            break;
        default:
            declare_error(typecheck);
        }

        cursfont_obj = ee->ostack_ptr[-2];

        switch (cursfont_obj.type) {
        case psfont_type:
            check_ostackunderflow(4);
            argcnt = 4;
            cursfontref = getref(&cursfont_obj);
            break;
        case dictionary_type:
            check_ostackunderflow(4);
            argcnt = 4;
            cursfontref = findfontfromdict(dict_of(cursfont_obj));
            if (is_ref_zero(cursfontref)) {
                declare_error(invalidfont);
	    }
            break;
        default:
            cursfont_obj = maskfont_obj;
	    cursfontref = maskfontref;
            argcnt = 3;
	    break;
        }

        maskchar_obj = ee->ostack_ptr - argcnt + 1;
        curschar_obj = ee->ostack_ptr - argcnt;

        if (curschar_obj->type != integer_type ||
            maskchar_obj->type != integer_type) {
            declare_error(typecheck);
        }

        curschar = curschar_obj->value.integer;
        maskchar = maskchar_obj->value.integer;

        if (curschar < 0 || curschar > 255 || maskchar < 0 || maskchar > 255) {
            declare_error(rangecheck);
        }

        adj_ostack(-argcnt);
        /*
         * cursfont_obj and maskfont_obj are now counted references.
         * We must remove them from the stack here because the
         * cs_createglyphcursor() function may call into a user
         * defined font which might corrupt the stack.  We remove
         * the objects from the stack to protect our references.
         */

        /* Make the cursor object.  cs_createglyphcursor() */
        /* handles all the necessary incref-ing. */

        curs = cs_createglyphcursor(ee->gontext,
            cursfontref, maskfontref,
            curschar, maskchar,
            &foreground, &background);

        /*
         * Decref the refcounted objects before error checking so
         * that we don't leak them.
         */
        object_decref(&cursfont_obj);

        if (argcnt == 4) {
            object_decref(&maskfont_obj);
        }

        if (is_ref_zero(curs)) {
            declare_error(VMerror);
        }

        /*
         * You can't use check_ostackoverflow(1) here because the
         * curs object needs to be freed if there is an error.
         */
        if (ee->ostack_ptr+(1) > ee->ostack_limit) {
            if (handle_ostackoverflow(ee, 1)) {
	        decref(curs);
                JUMP_NEW;
            }
        }
    } else {
	REF src, msk;
	struct object *x, *y;
	double dx, dy;
	float xt, yt;
	int ix, iy;
	int width, height;

        check_ostackunderflow(4);

	x = &ee->ostack_ptr[-4];
	y = &ee->ostack_ptr[-3];
	src = getref(&ee->ostack_ptr[-2]);
	msk = getref(&ee->ostack_ptr[-1]);

	if (src.type != orphan_canvas_type || msk.type != orphan_canvas_type) {
	    declare_error(typecheck);
	}

	object_to_double(x, dx);
	object_to_double(y, dy);

        if (cs_width(src) != cs_width(msk) ||
	    cs_height(src) != cs_height(msk) ||
	    cs_visual_depth(src) != 1 ||
	    cs_visual_depth(msk) != 1) {
	    declare_error(rangecheck);
	}

        cs_fltransform(ee->gontext, dx, dy, &xt, &yt);
	ix = irint(xt);
	iy = irint(yt);
	width = cs_width(src);
	height = cs_height(src);

        if (!(ix >= 0 && ix < width && iy >= 0 && iy < height)) {
	    declare_error(rangecheck);
        }

        curs = cs_createrastercursor(src, msk, &foreground, &background,
	    ix, iy, cs_width(src), cs_height(src));

	if (is_ref_zero(curs)) {
	    declare_error(VMerror);
	}

	decref(src);
	decref(msk);
	adj_ostack(-4);
    }


    set_object_from_ref(ee->ostack_ptr, curs);

    adj_ostack(1);

    JUMP_OLD;
}


void
dno_ps_cursor(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("newcursor", newcursor_prim, NeWSPackage);
}
