#ident "@(#)Xpackage.c	1.8 91/08/14 LIBX11SERVER SMI"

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
#include <nucleus/dictionary.h>

#include <X11/X.h>
#include <X11server/dixstruct.h>

/*
 * The X11Package dictionary
 */

DICT *X11Package;

void
define_X_operator(name, func)
    char *name;
    int (*func)();
{
    assert(X11Package);
    define_operator_in_dict(X11Package, name, func);
    return;
}

int
initX11operators_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    check_dstackunderflow(1, 0);
    
    X11Package = dict_of(ee->dstack_ptr[-1].dict);

    /* call all the X operator initialization code */
    initialize_x_window();
    init_grabint();                     /* grabs */
    init_Xinterp();                     /* interpreter */
    init_Xinput_ops();                  /* keyboard input code */
    init_Xresource();                   /* X11 resource operators */
    InitProperties();			/* X11 Window Properties */
    init_NeWSAtoms();

    JUMP_OLD;
}

initX11resources_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *array;
    register int numcv;
    register int i;
    register struct object *cvobj;

    /* [ canvases ] => - */

    check_ostackunderflow(1);
    check_dstackunderflow(1, 0);
    
    array = &ee->ostack_ptr[-1];

    if (!is_array_type(array->type)) {
        declare_error(typecheck);
    }

    X11Package = dict_of(ee->dstack_ptr[-1].dict);

    init_x_cache();

    numcv = array->value.subarray.length;
    InitX11(numcv, array);

    /*
     * This replaces the call to EventSelectForWindow in
     * window.c:CreateRootWindow().
     */

    cvobj = corpus_of(getref(array))->corpus.array.objects
        + array->value.subarray.start;

    for (i=0; i<numcv; i++) {
        XEventSelectForWindow(getref(cvobj + i), serverClient, (Mask) 0);
    }

    object_decref(array);
    adj_ostack(-1);
    JUMP_OLD;
}

initialize_atoms()
{
    InitAtoms();			/* X11 Atoms */
}

initialize_x_package()
{
    define_operator("initX11operators", initX11operators_prim);
    define_operator("initX11resources", initX11resources_prim);
}

