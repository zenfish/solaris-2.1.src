#ident "@(#)ps_grmat.c	24.26 91/07/06 LIBNEWS SMI"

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
#include "ps_math.h"


static int
initmatrix_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */
    cs_initmatrix(ee->gontext);
    JUMP_OLD;
}


static int
defaultmatrix_prim(ee)
    register struct execution_environment *ee;
{
    register RMATRIX *matrix;

    /* matrix => matrix */

    check_ostackunderflow(1);

    matrix = cs_defaultmatrix(cs_currentcanvas(ee->gontext));

    if (write_matrix(ee, ee->ostack_ptr - 1, *matrix) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    JUMP_OLD;
}


static int
currentmatrix_prim(ee)
    register struct execution_environment *ee;
{
    RMATRIX         matrix;

    /* matrix => matrix */

    check_ostackunderflow(1);

    cs_currentmatrix(ee->gontext, matrix);
    
    if (write_matrix(ee, ee->ostack_ptr - 1, matrix) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    JUMP_OLD;
}


static int
setmatrix_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *mat;
    RMATRIX         matrix;

    /* matrix => - */

    check_ostackunderflow(1);

    mat = ee->ostack_ptr - 1;
    if ( read_matrix(ee, mat, matrix) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    cs_setmatrix(ee->gontext, matrix);

    object_decref(mat);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
translate_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *x;
    register struct object *y;
    register struct object *p;
    register struct object *mat = ee->ostack_ptr-1;
    register enum error_type err;

    /* x, y [matrix] => [matrix] */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        check_ostackunderflow(3);
        x = ee->ostack_ptr - 3;
        y = ee->ostack_ptr - 2;

	if ((err = coerce_to_reals(x, y)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        if ((p = write_matrix(ee, mat, NULL)) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
	set_real_object(p, 1.0 );
	set_real_object(p+1, 0.0 );
	set_real_object(p+2, 0.0 );
	set_real_object(p+3, 1.0 );
	set_real_object(p+4, x->value.real );
	set_real_object(p+5, y->value.real );
        *x = *mat;
    } else {
	check_ostackunderflow(2);
        x = ee->ostack_ptr - 2;
        y = ee->ostack_ptr - 1;	
	if ((err = coerce_to_reals(x, y)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_translate(ee->gontext, x->value.real, y->value.real);
    }



    adj_ostack(-2);
    JUMP_OLD;
}

static int
scale_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *x;
    register struct object *y;
    register struct object *p;
    register struct object *mat = ee->ostack_ptr-1;
    register enum error_type err;

    /* x, y [matrix] => [matrix] */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        check_ostackunderflow(3);
        x = ee->ostack_ptr - 3;
        y = ee->ostack_ptr - 2;
	if ((err = coerce_to_reals(x, y)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        if (( p = write_matrix(ee, mat, NULL)) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
	set_real_object(p,   x->value.real);
	set_real_object(p+1, 0.0 );
	set_real_object(p+2, 0.0 );
	set_real_object(p+3, y->value.real);
	set_real_object(p+4, 0.0 );
	set_real_object(p+5, 0.0 );
        *x = *mat;
    } else {
	check_ostackunderflow(2);
        x = ee->ostack_ptr - 2;
        y = ee->ostack_ptr - 1;	
	if ((err = coerce_to_reals(x, y)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_scale(ee->gontext, x->value.real, y->value.real);
    }

    adj_ostack(-2);
    JUMP_OLD;
}


static int
rotate_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *rot;
    register struct object *p;
    register struct object *mat = ee->ostack_ptr-1;
    register enum error_type err;

    /* angle [matrix] => [matrix] */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        double angle, sinf, cosf;

        check_ostackunderflow(2);
        rot = ee->ostack_ptr - 2;
	if ((err = coerce_to_real(rot)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        if (( p = write_matrix(ee, mat, NULL)) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
        angle = rot->value.real * DEG_TO_RAD;
	sinf = sin(angle);
	cosf = cos(angle);
	set_real_object(p,   cosf);
	set_real_object(p+1, sinf);
	set_real_object(p+2, -sinf);
	set_real_object(p+3, cosf);
	set_real_object(p+4, 0.0);
	set_real_object(p+5, 0.0);
	*rot = *mat;
    } else {
        rot = ee->ostack_ptr - 1;

	if ((err = coerce_to_real(rot)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
	cs_rotate(ee->gontext, rot->value.real );
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
concat_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *mat = ee->ostack_ptr-1;
    RMATRIX         matrix;

    /* matrix => - */

    check_ostackunderflow(1);

    if ( read_matrix(ee, mat, matrix) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    cs_concat(ee->gontext, matrix);

    object_decref(mat);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
concatmatrix_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ostack_ptr = ee->ostack_ptr;
    RMATRIX         matrix1, matrix2, matrix3;

    /* matrix3 matrix2 matrix1 => matrix1 */

    check_ostackunderflow(3);
    if (read_matrix(ee, ostack_ptr - 3, matrix3) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }
    if (read_matrix(ee, ostack_ptr - 2, matrix2) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }
    cs_concatmatrix(matrix1, matrix3, matrix2);

    if (write_matrix(ee, ostack_ptr - 1, matrix1) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    object_decref(ostack_ptr - 3);
    object_decref(ostack_ptr - 2);
    ostack_ptr[-3] = ostack_ptr[-1];
    adj_ostack(-2);
    JUMP_OLD;
}

static int
transform_prim(ee)
    register struct execution_environment *ee;
{
    register int    err;
    register struct object *mat = ee->ostack_ptr-1;
    register struct object *t;
    RMATRIX         matrix;

    /* x y => x' y' */
    /* x y matrix => x' y' */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        check_ostackunderflow(3);
        t = ee->ostack_ptr-3;
        if (read_matrix(ee, mat, matrix) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_mtransform(matrix,
            t[0].value.real, t[1].value.real,
            &t[0].value.real, &t[1].value.real);
        object_decref(mat);
        adj_ostack(-1);
    } else {
	check_ostackunderflow(2);
        t = ee->ostack_ptr-2;
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_fltransform(ee->gontext,
            t[0].value.real, t[1].value.real,
            &t[0].value.real, &t[1].value.real);
    }

    JUMP_OLD;
}


static int
dtransform_prim(ee)
    register struct execution_environment *ee;
{
    register int    err;
    register struct object *mat = ee->ostack_ptr-1;
    register struct object *t;
    RMATRIX         matrix;

    /* dx dy => dx' dy' */
    /* dx dy matrix => dx' dy' */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        check_ostackunderflow(3);
        t = ee->ostack_ptr-3;
        if (read_matrix(ee, mat, matrix) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_mdtransform(matrix,
            t[0].value.real, t[1].value.real,
            &t[0].value.real, &t[1].value.real);
        object_decref(mat);
        adj_ostack(-1);
    } else {
	check_ostackunderflow(2);
        t = ee->ostack_ptr-2;
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_fldtransform(ee->gontext,
           t[0].value.real, t[1].value.real,
           &t[0].value.real, &t[1].value.real);
    }

    JUMP_OLD;
}


static int
itransform_prim(ee)
    register struct execution_environment *ee;
{
    register int    err;
    register struct object *mat = ee->ostack_ptr-1;
    register struct object *t;
    RMATRIX         matrix;

    /* x' y' => x y */
    /* x' y' matrix => x y */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        check_ostackunderflow(3);
        t = ee->ostack_ptr-3;
        if ( read_matrix(ee, mat, matrix) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
	if ( !cs_mitransform(matrix,
             t[0].value.real, t[1].value.real,
             &t[0].value.real, &t[1].value.real) ) {
            declare_error(undefinedresult);
        }
        object_decref(mat);
        adj_ostack(-1);
    } else {
	check_ostackunderflow(2);
        t = ee->ostack_ptr-2;
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
	if ( !cs_flitransform(ee->gontext,
             t[0].value.real, t[1].value.real,
             &t[0].value.real, &t[1].value.real) ) {
            declare_error(undefinedresult);
        }
    }

    JUMP_OLD;
}


static int
idtransform_prim(ee)
    register struct execution_environment *ee;
{
    register int    err;
    register struct object *mat = ee->ostack_ptr-1;
    register struct object *t;
    RMATRIX         matrix;

    /* dx' dy' => dx dy */
    /* dx' dy' matrix => dx dy */

    check_ostackunderflow(1);

    if (is_array_type(mat->type)) {
        check_ostackunderflow(3);
        t = ee->ostack_ptr-3;
        if ( read_matrix(ee, mat, matrix) == NULL) {
            handle_error(ee, ee->error_code);
            JUMP_NEW;
        }
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
        cs_midtransform(matrix,
             t[0].value.real, t[1].value.real,
             &t[0].value.real, &t[1].value.real);
        object_decref(mat);
        adj_ostack(-1);
    } else {
	check_ostackunderflow(2);
        t = ee->ostack_ptr-2;
	if ((err = coerce_to_reals(t, t+1)) != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}
	cs_flidtransform(ee->gontext,
             t[0].value.real, t[1].value.real,
             &t[0].value.real, &t[1].value.real);
    }

    JUMP_OLD;
}


static int
invertmatrix_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *mat = ee->ostack_ptr-2;
    RMATRIX         matrix1;
    RMATRIX         matrix2;

    /* matrix1 matrix2 => matrix2 */

    check_ostackunderflow(2);

    if (!is_array_type(mat[0].type)) {
        declare_error(typecheck);
    }
    if (!is_array_type(mat[1].type)) {
        declare_error(typecheck);
    }
    
    if ( read_matrix(ee, mat, matrix1) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    if (!cs_invertmatrix(matrix1, matrix2)) {
        declare_error(undefinedresult);
    }
    
    if (write_matrix(ee, mat+1, matrix2) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }

    object_decref(mat);
    mat[0] = mat[1];
    adj_ostack(-1);
    JUMP_OLD;
}


initialize_ps_gr_matrix()
{
    /* matrix is not implemented */
    define_operator("initmatrix", initmatrix_prim);    
    /* identmatrix is not implemented */
    define_operator("defaultmatrix", defaultmatrix_prim);    
    define_operator("currentmatrix", currentmatrix_prim);    
    define_operator("setmatrix", setmatrix_prim);    
    define_operator("translate", translate_prim);    
    define_operator("scale", scale_prim);    
    define_operator("rotate", rotate_prim);    
    define_operator("concat", concat_prim);    
    define_operator("concatmatrix", concatmatrix_prim);    
    define_operator("transform", transform_prim);    
    define_operator("dtransform", dtransform_prim);    
    define_operator("itransform", itransform_prim);    
    define_operator("idtransform", idtransform_prim);    
    define_operator("invertmatrix", invertmatrix_prim);    
}
