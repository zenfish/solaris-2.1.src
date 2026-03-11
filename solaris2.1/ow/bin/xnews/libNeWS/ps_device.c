#ident "@(#)ps_device.c	24.13 91/07/06 LIBNEWS SMI"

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
createoverlay_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    REF cv;
    REF parent;

    /* canvas => overlaycanavs */

    check_ostackunderflow(1);

    canvas = &ee->ostack_ptr[-1];

    if (canvas->type != xn_canvas_type) {
	declare_error(typecheck);
    }

    parent = getref(canvas);
    if (cs_isoverlay(parent) || cs_isglobalroot(parent)) {
	declare_error(invalidaccess);
    }

    cv = cs_create_overlay(parent);
    if (is_ref_zero(cv)) {
	declare_error(invalidaccess);
    }

    object_decref(canvas);
    set_object_from_ref(canvas, cv);

    JUMP_OLD;
}

static int
setdevicename_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *class;
    register struct object *device;

    /* string string => - */

    check_ostackunderflow(2);

    device = &ee->ostack_ptr[-1];
    class = &ee->ostack_ptr[-2];

    if (!is_string_type(class->type) || !is_string_type(device->type)) {
	declare_error(typecheck);
    }

    if (!folio_set_device_name(class, device)) {
	declare_error(invalidaccess);
    }

    object_decref(class);
    object_decref(device);

    adj_ostack(-2);
    JUMP_OLD;
}

#ifdef NEWSPLATE
static int
banddevice_prim(ee)
     register struct execution_environment *ee;
{
    register struct object *marray;
    register struct object *bytes_per_line;
    register struct object *height;
    register struct object *proc;
    register enum error_type err;
    REF  cvref;
    /* matrix bytes_per_line height proc => -- */
    /* proc unused; simply popped off */

    RMATRIX  matrix;     /* [3][2] */

    check_ostackunderflow(4);
    
    marray = ee->ostack_ptr-4;
    bytes_per_line = ee->ostack_ptr-3;
    height = ee->ostack_ptr-2;
    proc = ee->ostack_ptr-1;

    if (height->type != integer_type) {
      declare_error(typecheck);
    }

    if (bytes_per_line->type != integer_type) {
      declare_error(typecheck);
    }

    if (read_matrix(ee, marray, matrix) == NULL) {
        handle_error(ee, ee->error_code);
        JUMP_NEW;
    }
	
    cvref = cs_currentcanvas(ee->gontext);
    if (is_ref_zero(cvref)) {
	declare_error(VMerror);
    }
    cs_init_record_device(cvref, matrix, bytes_per_line->value.integer,
			  height->value.integer, 0);
    cs_initcontext(ee->gontext,cvref);

/* no decref for cvref necessary AR*/
    adj_ostack(-4);
    JUMP_OLD;
}
#endif /* NEWSPLATE */

void
initialize_ps_device()
{
    /* showpage is not implemented */
    /* copypage is not implemented */
    /* banddevice is not implemented for anything but NEWSPLATE*/
    /* framedevice is not implemented */
    /* nulldevice is not implemented */
    /* renderbands is not implemented */

#ifdef NEWSPLATE
    define_operator("banddevice",banddevice_prim);
#endif /* NEWSPLATE */
}

void
dno_ps_device(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("createoverlay", createoverlay_prim, NeWSPackage);
    define_package_operator("setdevicename", setdevicename_prim, NeWSPackage);
}
