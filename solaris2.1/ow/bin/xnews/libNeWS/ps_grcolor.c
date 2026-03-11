#ident "@(#)ps_grcolor.c	24.9 91/07/06 LIBNEWS SMI"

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

extern RCANVAS GlobalRoot;	/* from libnucleus/canvasdict.c */

static int
indexcolor_prim(ee)
    register struct execution_environment *ee;
{
    struct object *index;
    int i;

    /* index => color */

    check_ostackunderflow(1);

    index = ee->ostack_ptr-1;

    if (index->type != integer_type) {
        declare_error(typecheck);
    }

    i = index->value.integer;

    if (i < 0 || i > 0x00ffffff) {
        declare_error(rangecheck);
    }

    set_typed_object(index, color_type);
    index->value.color.icolor.type = 1;
    index->value.color.icolor.index = i;

    JUMP_OLD;
}


static int
hsbcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *hue, *sat, *bright;
    register double h,s,b;

    /* h s b => color */

    check_ostackunderflow(3);

    bright = ee->ostack_ptr-1;
    sat = bright - 1;
    hue = sat - 1;

    if ((bright->type != real_type && bright->type != integer_type) ||
	(sat->type != real_type && sat->type != integer_type) ||
	(hue->type != real_type && hue->type != integer_type)) {
      declare_error(typecheck);
    }

    h = (hue->type == integer_type) ?
      hue->value.integer : hue->value.real;
    s = (sat->type == integer_type) ?
      sat->value.integer : sat->value.real;
    b = (bright->type == integer_type) ?
      bright->value.integer : bright->value.real;

    set_typed_object(hue, color_type);
    hue->value.color.pcolor = cs_hsbcolor(h,s,b);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
rgbcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *red, *green, *blue;
    register double r,g,b;

    check_ostackunderflow(3);

    blue = ee->ostack_ptr-1;
    green = blue - 1;
    red = green - 1;

    if ((blue->type != real_type && blue->type != integer_type) ||
	(green->type != real_type && green->type != integer_type) ||
	(red->type != real_type && red->type != integer_type)) {
      declare_error(typecheck);
    }

    r = (red->type == integer_type) ?
      red->value.integer : red->value.real;
    g = (green->type == integer_type) ?
      green->value.integer : green->value.real;
    b = (blue->type == integer_type) ?
      blue->value.integer : blue->value.real;

    set_typed_object(red, color_type);
    red->value.color.pcolor = cs_rgbcolor(r,g,b);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
contrastswithcurrent_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *color;
    struct packedcolor pc;

    /* color => boolean */

    check_ostackunderflow(1);

    color = ee->ostack_ptr-1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    if (color->type != color_type || color->value.color.pcolor.type != 0) {
        declare_error(typecheck);
    }

    pc = color->value.color.pcolor;

    set_typed_object(color, boolean_type);
    color->value.boolean = cs_contrastswithcurrent(ee->gontext, pc);

    JUMP_OLD;
}


void
initialize_ps_gr_color()
{
}


dno_ps_grcolor(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("indexcolor", indexcolor_prim, NeWSPackage); 
    define_package_operator("hsbcolor", hsbcolor_prim, NeWSPackage); 
    define_package_operator("rgbcolor", rgbcolor_prim, NeWSPackage); 
    define_package_operator("contrastswithcurrent", contrastswithcurrent_prim,
	NeWSPackage); 
}
