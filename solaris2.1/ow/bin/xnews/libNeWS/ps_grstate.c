#ident "@(#)ps_grstate.c	24.38 92/01/27 LIBNEWS SMI"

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
#include <NeWS/svrstr.h>
#include <cscript/cscript.h>
#include <math.h>


extern RCANVAS GlobalRoot;	/* from libnucleus/canvasdict.c */
#define FORECOLOR 0
#define BACKCOLOR 1


static int
gsave_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    ee->gontext = cs_gsave(ee->gontext);
    JUMP_OLD;
}


static int
grestore_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    if (cs_grestoreable(ee->gontext) && (ee->savelog == 0
        || ee->savelog->level+1 < gsave_level(ee))) {
            ee->gontext = cs_grestore(ee->gontext);
    }

    JUMP_OLD;
}


static int
grestoreall_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    while (cs_grestoreable(ee->gontext) && (ee->savelog == 0
    	|| ee->savelog->level+1 < gsave_level(ee))) {
            ee->gontext = cs_grestore(ee->gontext);
    }

    JUMP_OLD;
}


static int
initgraphics_prim(ee)
    register struct execution_environment *ee;
{
    /* - => - */

    cs_initgraphics(ee->gontext);
    JUMP_OLD;
}


static int
setlinewidth_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *linewidth;
    double width;

    /* num => - */

    check_ostackunderflow(1);

    linewidth = ee->ostack_ptr-1;

    object_to_double(linewidth, width);

    cs_setlinewidth(ee->gontext, fabs(width));

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentlinewidth_prim(ee)
    register struct execution_environment *ee;
{
    /* - => num */

    check_ostackoverflow(1);

    set_real_object(ee->ostack_ptr, cs_currentlinewidth(ee->gontext));
  
    adj_ostack(1);

    JUMP_OLD;
}


static int
setlinecap_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *linecap;
    register enum cs_linecap cap;

    /* int => - */

    check_ostackunderflow(1);

    linecap = ee->ostack_ptr-1;

    if (linecap->type != integer_type) {
        declare_error(typecheck);
    }

    switch (cap = (enum cs_linecap) linecap->value.integer) {
    case cs_buttcap:
    case cs_roundcap:
    case cs_squarecap:
         cs_setlinecap(ee->gontext, cap);
         break;
    default:
        declare_error(rangecheck);
    }

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentlinecap_prim(ee)
    register struct execution_environment *ee;
{
    /* - => int */

    check_ostackoverflow(1);

    set_integer_object(ee->ostack_ptr, (int) cs_currentlinecap(ee->gontext));
 
    adj_ostack(1);

    JUMP_OLD;
}


static int
setlinejoin_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *linejoin;
    register enum cs_linejoin join;

    /* int => - */

    check_ostackunderflow(1);

    linejoin = ee->ostack_ptr-1;

    if (linejoin->type != integer_type) {
        declare_error(typecheck);
    }

    switch (join = (enum cs_linejoin) linejoin->value.integer) {
    case cs_miterjoin:
    case cs_roundjoin:
    case cs_beveljoin:
        cs_setlinejoin(ee->gontext, join);
        break;
    default:
        declare_error(rangecheck);
    }

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentlinejoin_prim(ee)
    register struct execution_environment *ee;
{
    /* - => int */

    check_ostackoverflow(1);

    set_integer_object(ee->ostack_ptr, (int) cs_currentlinejoin(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
    
}


static int
setmiterlimit_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *miter;
    double limit;

    /* num => - */

    check_ostackunderflow(1);
  
    miter = ee->ostack_ptr-1;

    object_to_double(miter, limit);

    if (limit < 1.0) {
        declare_error(rangecheck);
    }

    cs_setmiterlimit(ee->gontext, limit);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentmiterlimit_prim(ee)
    register struct execution_environment *ee;
{
    /* - => num */

    check_ostackoverflow(1);

    set_real_object(ee->ostack_ptr, cs_currentmiterlimit(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setdash_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *pattern;
    register struct object *offset;
    double off;
    register int alen;
    register float *buf;
    register struct corpus *c;
    register struct object *elem;
    register int i; 
    register int numnonzeros;
    register enum error_type err;
    register int oldpacked_size;
    register struct object *oldpacked_objects;

    /* array offset => - */

    check_ostackunderflow(2);

    pattern = ee->ostack_ptr-2;
    offset = ee->ostack_ptr-1;

    object_to_double(offset, off);

    if (!is_array_type(pattern->type) && !is_packedarray_type(pattern->type)) {
        declare_error(typecheck);
    }

    alen = pattern->value.substring.length;

    if (alen > 40) {
        declare_error(limitcheck);
    }

    buf = (float *) ALLOCATE_LOCAL(alen * sizeof(float));
    if (buf == NULL) {
        declare_error(VMerror);
    }

    c = corpus_of(*pattern);

    oldpacked_size = 0;
    if (ispacked_array_corpus(c)) {
	oldpacked_size = c->corpus.array.packed_size;
	oldpacked_objects = unpack(c, TRUE);
    }

    elem = c->corpus.array.objects + pattern->value.subarray.start;
    numnonzeros = 0;
    err = no_error_code;
    for (i = 0; i < alen; i++, elem++) {
        double e;

        switch (elem->type) {
        case integer_type:
            e = elem->value.integer;
            break;
        case real_type:
            e = elem->value.real;
            break;
        default:
            err = typecheck_error_code;
            goto error_exit;
        }

        if (e < 0.0) {
            err = rangecheck_error_code;
            goto error_exit;
	}

        if (e > 0.0) {
            numnonzeros++;
        }

        buf[i] = e;
    }

error_exit:

    if (oldpacked_size) {
	/* Restore packed array */
	pfree(c->corpus.array.objects);
	set_packed_array_size(c, oldpacked_size);
	c->corpus.array.objects = oldpacked_objects;
    }

    if (numnonzeros == 0 && alen > 0) {
        err = rangecheck_error_code;
    }

    if (err != no_error_code) {
        DEALLOCATE_LOCAL((char *) buf);
        handle_error(ee, err);
        JUMP_NEW;
    }

    /*
     * Establish a new dash pattern.  If the length of the array is zero, then
     * the dash pattern will be deleted and dashing disabled.  Otherwise, set
     * the dash pattern offset and enable dashing.
     */

    cs_setdashpattern(ee->gontext, buf, alen, CS_PATSPACE_USER);

    if (alen == 0) {
        cs_setlinestyle(ee->gontext, CTX_LINE_SOLID);
    } else {
        cs_setdashoffset(ee->gontext, off);
        cs_setlinestyle(ee->gontext, CTX_LINE_DASHED);
    }

    DEALLOCATE_LOCAL((char *) buf);
    object_decref(pattern);

    adj_ostack(-2);

    JUMP_OLD;
}


static int
currentdash_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *pattern;
    register struct corpus *c;
    register struct object *elem;
    struct object newobj;
    register int len;

    /* - => array offset */

    check_ostackoverflow(2);

    pattern = ee->ostack_ptr;

    len = cs_currentdashlength(ee->gontext);

    if ((c = new_composite(current_pool, &newobj, array_type,
            len, (char *)NULL)) == NULL) {
	declare_error(VMerror);
    }

    if (len > 0) {
        float *arr;
        float *arrptr;

        arr = (float *) ALLOCATE_LOCAL(len * sizeof(float));
        if (arr == NULL) {
            object_decref(&newobj);
            declare_error(VMerror);
        }

        cs_currentdashpattern(ee->gontext, arr);

        elem = c->corpus.array.objects;

        arrptr = arr;
        while (--len >= 0) {
            set_real_object(elem, *arrptr);
            arrptr++;
            elem++;
        }

        DEALLOCATE_LOCAL((char*) arr);
    }

    *pattern = newobj;
    set_real_object(pattern+1, cs_currentdashoffset(ee->gontext));

    adj_ostack(2);

    JUMP_OLD;
}


static int
setflat_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *flat;
    register enum error_type err;
    double d;

    /* num => - */

    check_ostackunderflow(1);

    flat = ee->ostack_ptr-1;

    object_to_double(flat, d); 

    /* Restrict to range 0.2 to 100.0, as per RB2 */

    if (d < 0.2)
        d = 0.2;
    else if (d > 100.0)
        d = 100.0;

    cs_setflat(ee->gontext, d);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentflat_prim(ee)
    register struct execution_environment *ee;
{
    /* - => num */

    check_ostackoverflow(1);

    set_real_object(ee->ostack_ptr, cs_currentflat(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setgray_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *gray;
    double level;

    /* num => - */

    check_ostackunderflow(1);

    gray = ee->ostack_ptr-1;

    object_to_double(gray, level);

    cs_setgray(ee->gontext, level);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentgray_prim(ee)
    register struct execution_environment *ee;
{
    /* - => num */
   
    check_ostackoverflow(1);

    set_real_object(ee->ostack_ptr, cs_currentgray(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
sethsbcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *hue;
    register struct object *saturation;
    register struct object *brightness;
    double h, s, b;

    /* hue saturation brightness => - */

    check_ostackunderflow(3);

    hue = ee->ostack_ptr-3;
    saturation = ee->ostack_ptr-2;
    brightness = ee->ostack_ptr-1;
    
    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    object_to_double(hue, h);
    object_to_double(saturation, s);
    object_to_double(brightness, b);

    cs_sethsbcolor(ee->gontext, h, s, b);

    adj_ostack(-3);

    JUMP_OLD;
}


static int
currenthsbcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    float h, s, b;

    /* - => hue saturation brightness */

    check_ostackoverflow(3);

    stack_ptr = ee->ostack_ptr;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    cs_currenthsbcolor(ee->gontext, &h, &s, &b);

    set_real_object(stack_ptr    , h);
    set_real_object(stack_ptr + 1, s);
    set_real_object(stack_ptr + 2, b);

    adj_ostack(3);
    
    JUMP_OLD;
}


static int
setrgbcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *red;
    register struct object *green;
    register struct object *blue;
    double r, g, b;

    /* red green blue => - */

    check_ostackunderflow(3);

    red = ee->ostack_ptr-3;
    green = ee->ostack_ptr-2;
    blue = ee->ostack_ptr-1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    object_to_double(red, r);
    object_to_double(green, g);
    object_to_double(blue, b);

    cs_setrgbcolor(ee->gontext, r, g, b);

    adj_ostack(-3);

    JUMP_OLD;
}


static int
currentrgbcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    float r, g, b;

    /* - => red green blue */

    check_ostackoverflow(3);

    stack_ptr = ee->ostack_ptr;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    cs_currentrgbcolor(ee->gontext, &r, &g, &b);

    set_real_object(stack_ptr    , r);
    set_real_object(stack_ptr + 1, g);
    set_real_object(stack_ptr + 2, b);

    adj_ostack(3);

    JUMP_OLD;
}


static int
transfer_arg(arg, trt)
    register struct object *arg;
    register unsigned char *trt;
{
    register struct object *p;
    register int i;
    register    identity_transfer = 0;
    if (!is_array_type(arg->type)
	    || arg->value.subarray.length != 256)
	return 1;
    p = corpus_of(*arg)->corpus.array.objects
	+ arg->value.subarray.start;
    for (i = 0; i < 256; i++, p++) {
	register fract val;
	if (p->type == real_type)
	    val = fractf(p->value.real);
	else if (p->type == integer_type)
	    val = fracti(p->value.integer);
	else
	    return 0;
	if (val < 0)
	    val = 0;
	if (val > fracti(1))
	    val = fracti(1);
	trt[i] = roundfr(val * 255);
	if (trt[i] != i)
	    identity_transfer = 2;
    }
    return identity_transfer;
}

static int
setcolortransferfromarray_prim(ee)
    register struct execution_environment *ee;
{
    register GRAPHICS_CONTEXT gc = gc_ref(ee->gontext);
    register TRANSFERS t;

    /* array => - */

    check_ostackunderflow(8);

    if (is_ref_zero(gc->transfers))
	gc->transfers = pnew(NO_POOL, cs_transfers_type, 0);
    else if (refcount_of(gc->transfers) > 1) {
	decref(gc->transfers);
	gc->transfers = pnew(NO_POOL, cs_transfers_type, 0);
    } else {
	t = (TRANSFERS) entity_addr(gc->transfers);
	object_decref(&t->functions[0]);
	object_decref(&t->functions[1]);
	object_decref(&t->functions[2]);
	object_decref(&t->functions[3]);
    }
    t = (TRANSFERS) entity_addr(gc->transfers);
    memset(t->functions, 0, sizeof t->functions);
    switch (transfer_arg(ee->ostack_ptr - 4, t->red)
	    | transfer_arg(ee->ostack_ptr - 3, t->green)
	    | transfer_arg(ee->ostack_ptr - 2, t->blue)
	    | transfer_arg(ee->ostack_ptr - 1, t->gray)) {
    case 1:
    case 3:
	decref(gc->transfers);
	zero_ref(gc->transfers);
	t = 0;
	declare_error(typecheck);
	break;
    case 0:			/* all identity */
	decref(gc->transfers);
	zero_ref(gc->transfers);
	t = 0;
	break;
    case 2:			/* no errors, some non-identity */
	break;
    }
    object_decref(ee->ostack_ptr - 1);
    object_decref(ee->ostack_ptr - 2);
    object_decref(ee->ostack_ptr - 3);
    object_decref(ee->ostack_ptr - 4);
    if (t)
	xnewscopy(t->functions, (char *) (ee->ostack_ptr - 8), sizeof t->functions);
    else {
	object_decref(ee->ostack_ptr - 5);
	object_decref(ee->ostack_ptr - 6);
	object_decref(ee->ostack_ptr - 7);
	object_decref(ee->ostack_ptr - 8);
    }
    adj_ostack(-8);

    /* 
    ** since the transfer function may have changed, we need to 
    ** update the gc frgd and bkgd pixels (device color) from
    ** the gc current frgd and bkgd color values (user color).
    */
    cs_gc_update_pixel(gc, 1);
    cs_gc_update_pixel(gc, 0);

    JUMP_OLD;
}

static
build_transfer_array(tr, ob)
    register unsigned char *tr;
    register struct object *ob;
{
    struct object tarr[256];
    register i;
    for (i = 0; i < 256; i++, tr++)
	set_real_object(&tarr[i], (float)*tr/255.0);
    return new_composite(current_pool, ob, array_type, 256, (char *) tarr) == 0;
}

static int
currentcolortransferarray_prim(ee)
    register struct execution_environment *ee;
{
    register GRAPHICS_CONTEXT gc = gc_ref(ee->gontext);
    if (is_ref_zero(gc->transfers)) {
	check_ostackoverflow(1);
	set_boolean_object(ee->ostack_ptr, 0);
	adj_ostack(1);
    } else {
	register TRANSFERS t;
	check_ostackoverflow(5);
	t = (TRANSFERS) entity_addr(gc->transfers);
	if (build_transfer_array(t->red, ee->ostack_ptr)
		|| build_transfer_array(t->green, ee->ostack_ptr + 1)
		|| build_transfer_array(t->blue, ee->ostack_ptr + 2)
		|| build_transfer_array(t->gray, ee->ostack_ptr + 3))
	    declare_error(VMerror);
	set_boolean_object(ee->ostack_ptr + 4, 1);
	adj_ostack(5);
    }
    JUMP_OLD;
}

static int
currentcolortransfer_prim(ee)
    register struct execution_environment *ee;
{
    register GRAPHICS_CONTEXT gc = gc_ref(ee->gontext);
    check_ostackoverflow(4);
    if (is_ref_zero(gc->transfers)) {
	if (!new_composite(current_pool, ee->ostack_ptr, array_type, 0, 0))
	    clear_object(ee->ostack_ptr);
	ee->ostack_ptr->executable = 1;
	ee->ostack_ptr[1] = ee->ostack_ptr[0];
	ee->ostack_ptr[2] = ee->ostack_ptr[0];
	ee->ostack_ptr[3] = ee->ostack_ptr[0];
    } else {
	register TRANSFERS t;
	t = (TRANSFERS) entity_addr(gc->transfers);
	xnewscopy(ee->ostack_ptr, t->functions, sizeof t->functions);
	object_incref(ee->ostack_ptr);
    }
    object_incref(ee->ostack_ptr + 1);
    object_incref(ee->ostack_ptr + 2);
    object_incref(ee->ostack_ptr + 3);
    adj_ostack(4);
    JUMP_OLD;
}


static int
setcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *color;

    /* color => - */

    check_ostackunderflow(1);

    color = ee->ostack_ptr - 1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    if (color->type != color_type) {
        declare_error(typecheck);
    }

    if (color->value.color.pcolor.type == 0) {
        cs_setrgb8color(ee->gontext,
            (int) color->value.color.pcolor.red,
            (int) color->value.color.pcolor.green,
            (int) color->value.color.pcolor.blue,
            FORECOLOR);
    } else {
        assert(color->value.color.pcolor.type == 1);
        cs_setfgpixel(ee->gontext, color->value.color.icolor.index);
    }

    adj_ostack(-1);
    JUMP_OLD;
}


static int
currentcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *color;

    /* - => color */

    check_ostackoverflow(1);
    color = ee->ostack_ptr;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    set_typed_object(color, color_type);
    color->value.color.pcolor = cs_currentcolor(ee->gontext, FORECOLOR);

    adj_ostack(1);
    JUMP_OLD;
}


static int
setbackcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *color;
   
    /* color => - */

    check_ostackunderflow(1);

    color = ee->ostack_ptr-1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    if (color->type != color_type) {
        declare_error(typecheck);
    }

    if (color->value.color.pcolor.type == 0) {
        cs_setrgb8color(ee->gontext,
            (int) color->value.color.pcolor.red,
            (int) color->value.color.pcolor.green,
            (int) color->value.color.pcolor.blue,
            BACKCOLOR);
    } else {
        assert(color->value.color.pcolor.type == 1);
        cs_setbgpixel(ee->gontext, color->value.color.icolor.index);
    }

    adj_ostack(-1);

    JUMP_OLD;
}

static int
currentbackcolor_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *color;

    /* - => color */

    check_ostackoverflow(1);

    color = ee->ostack_ptr;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    set_typed_object(color, color_type);
    color->value.color.pcolor = cs_currentcolor(ee->gontext, BACKCOLOR);

    adj_ostack(1);
    JUMP_OLD;
}

static int
setbackpixel_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;

    /* pixel => - */

    check_ostackunderflow(1);

    stack_ptr = ee->ostack_ptr-1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    if (stack_ptr->type == integer_type) {   

        cs_setbgpixel(ee->gontext, stack_ptr->value.integer);

        adj_ostack(-1);

    } else {
        declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
currentbackpixel_prim(ee)
    register struct execution_environment *ee;
{
    /* - => integer */

    check_ostackoverflow(1);

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    set_integer_object(ee->ostack_ptr, cs_currentbgpixel(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setpixel_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;

    /* pixel => - */

    check_ostackunderflow(1);

    stack_ptr = ee->ostack_ptr-1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    if (stack_ptr->type == integer_type) {
        cs_setfgpixel(ee->gontext, stack_ptr->value.integer);

        adj_ostack(-1);

    } else {
        declare_error(typecheck);
    }

    JUMP_OLD;
}


static int
currentpixel_prim(ee)
    register struct execution_environment *ee;
{
    /* - => integer */

    check_ostackoverflow(1);

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
      declare_error(invalidaccess);
    }

    set_integer_object(ee->ostack_ptr, cs_currentfgpixel(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setplanemask_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *mask;

    /* integer => - */

    check_ostackunderflow(1);

    mask = ee->ostack_ptr-1;

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    if (mask->type != integer_type) {
        declare_error(typecheck);
    }

    cs_setplanemask(ee->gontext, mask->value.integer);
  
    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentplanemask_prim(ee)
    register struct execution_environment *ee;
{
    /* - => int */

    check_ostackoverflow(1);

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    set_integer_object(ee->ostack_ptr, cs_currentplanemask(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setprintermatch_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *match;

    /* bool => - */

    check_ostackunderflow(1);

    match = ee->ostack_ptr-1;

    if (match->type != boolean_type) {
        declare_error(typecheck);
    }

    cs_setprintermatch(ee->gontext, match->value.boolean);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentprintermatch_prim(ee)
    register struct execution_environment *ee;
{
    /* - => bool */

    check_ostackoverflow(1);

    set_boolean_object(ee->ostack_ptr, cs_currentprintermatch(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setrasteropcode_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *code;

    /* num => - */

    check_ostackunderflow(1);

    code = ee->ostack_ptr-1;

    if (code->type != integer_type) {
        declare_error(typecheck);
    }

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    cs_setrasteropcode(ee->gontext, code->value.integer);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentrasteropcode_prim(ee)
    register struct execution_environment *ee;
{
    /* - => num */

    check_ostackoverflow(1);

    if (cs_isglobalroot(cs_currentcanvas(ee->gontext))) {
        declare_error(invalidaccess);
    }

    set_integer_object(ee->ostack_ptr, cs_currentrasteropcode(ee->gontext));

    adj_ostack(1);

    JUMP_OLD;
}


static int
setstate_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *state;
    GRAPHICS_CONTEXT gsaved;
    GRAPHICS_CONTEXT gc = gc_ref(ee->gontext);

    /* graphicsstate => - */

    check_ostackunderflow(1);

    state = ee->ostack_ptr-1;

    if (state->type != cs_gc_type) {
        declare_error(typecheck);
    }

    gsaved = gc->gsaved;
    gc->gsaved = 0;

    cs_copy_context(getref(state), ee->gontext);

    gc_ref(ee->gontext)->gsaved = gsaved;

    object_decref(state);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentstate_prim(ee)
    register struct execution_environment *ee;
{
    REF newGC;

    /* - => state */

    check_ostackoverflow(1);

    newGC = cs_create_copy_of_context(gc_ref(ee->gontext));

    set_object_from_ref(ee->ostack_ptr, newGC);
  
    adj_ostack(1);

    JUMP_OLD;
}


void
initialize_ps_gr_state()
{
    define_operator("gsave", gsave_prim);			    
    define_operator("grestore", grestore_prim);			    
    define_operator("grestoreall", grestoreall_prim);		    	
    define_operator("initgraphics", initgraphics_prim);		    
    define_operator("setlinewidth", setlinewidth_prim);		    
    define_operator("currentlinewidth", currentlinewidth_prim);	    
    define_operator("setlinecap", setlinecap_prim);		    
    define_operator("currentlinecap", currentlinecap_prim);	    
    define_operator("setlinejoin", setlinejoin_prim);		    
    define_operator("currentlinejoin", currentlinejoin_prim);	    
    define_operator("setmiterlimit", setmiterlimit_prim);	    
    define_operator("currentmiterlimit", currentmiterlimit_prim);   
    define_operator("setdash", setdash_prim);			    
    define_operator("currentdash", currentdash_prim);		    
    define_operator("setflat", setflat_prim);			    
    define_operator("currentflat", currentflat_prim);		    
    define_operator("setgray", setgray_prim);			    
    define_operator("currentgray", currentgray_prim);		    
    define_operator("sethsbcolor", sethsbcolor_prim);		    
    define_operator("currenthsbcolor", currenthsbcolor_prim);	    
    define_operator("setrgbcolor", setrgbcolor_prim);		    
    define_operator("currentrgbcolor", currentrgbcolor_prim);	    
    define_operator("currentcolortransfer", currentcolortransfer_prim);
    /* settransfer is not implemented */
    /* currenttransfer is not implemented */
}

dno_ps_gr_state(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("setbackpixel", setbackpixel_prim, NeWSPackage);
    define_package_operator("currentbackpixel",
	currentbackpixel_prim, NeWSPackage);
    define_package_operator("setpixel", setpixel_prim, NeWSPackage);
    define_package_operator("currentpixel", currentpixel_prim, NeWSPackage);
    define_package_operator("setplanemask", setplanemask_prim, NeWSPackage);
    define_package_operator("currentplanemask",
	currentplanemask_prim, NeWSPackage);
    define_package_operator("setrasteropcode",
	setrasteropcode_prim, NeWSPackage);
    define_package_operator("currentrasteropcode",
	currentrasteropcode_prim, NeWSPackage);
    define_package_operator("setstate", setstate_prim, NeWSPackage);
    define_package_operator("currentstate", currentstate_prim, NeWSPackage);
    define_package_operator("setcolor", setcolor_prim, NeWSPackage); 
    define_package_operator("currentcolor", currentcolor_prim, NeWSPackage); 
    define_package_operator("setbackcolor", setbackcolor_prim, NeWSPackage);
    define_package_operator("currentbackcolor", currentbackcolor_prim,
	NeWSPackage);
    define_package_operator("setprintermatch", setprintermatch_prim,
	NeWSPackage);
    define_package_operator("currentprintermatch", currentprintermatch_prim,
	NeWSPackage);
    define_package_operator("setcolortransferfromarray",
	setcolortransferfromarray_prim, NeWSPackage); 
    define_package_operator("currentcolortransferarray",
	currentcolortransferarray_prim, NeWSPackage);
}
