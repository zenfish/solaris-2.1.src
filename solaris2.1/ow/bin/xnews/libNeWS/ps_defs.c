#ident "@(#)ps_defs.c	24.22 91/07/06 LIBNEWS SMI"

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

static int
globalroot_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    REF         cvref;
    extern RCANVAS GlobalRoot;

    /* - => canvas */

    check_ostackoverflow(1);

    canvas = ee->ostack_ptr;

    /* get current canvas */
    cvref = GlobalRoot->opaqueparent;

    set_object_from_ref(canvas, cvref);

    incref(cvref);

    adj_ostack(1);

    JUMP_OLD;
}

static int
smoothscrollymax_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ymax;
    extern int smoothy_max;
    int smoothy_set;

    /* value => value */

    check_ostackunderflow(1);

    ymax = ee->ostack_ptr-1;

    if (ymax->type != integer_type){
      declare_error(typecheck);
    }

    /* Set the smooth scrolling y max limit and return current setting */

    smoothy_set = ymax->value.integer;
    ymax->value.integer = smoothy_max;
    smoothy_max = smoothy_set;

    JUMP_OLD;
}


#ifdef DEBUG
static int
verifytree_prim(ee)
    register struct execution_environment *ee;
{
    struct object *validtree;
    REF cvref;
    int result;

    /* - => bool */

    cvref = cs_currentcanvas(ee->gontext);
    if (cs_isglobalroot(cvref)) {
        declare_error(typecheck);
    }

    result = cs_treevalid(rcv_ref(cvref));

    if (result) {
        result = FALSE;
    } else {
        result = TRUE;
    }

    check_ostackoverflow(1);

    validtree = ee->ostack_ptr;

    set_boolean_object(validtree, result);
  
    adj_ostack(1);

    JUMP_OLD;
}
#endif


void
dno_ps_defs(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("globalroot", globalroot_prim, NeWSPackage);
    define_package_operator("smoothscrollymax",
	smoothscrollymax_prim, NeWSPackage);
#ifdef DEBUG
    define_package_operator("verifytree", verifytree_prim, NeWSPackage);
#endif
}
