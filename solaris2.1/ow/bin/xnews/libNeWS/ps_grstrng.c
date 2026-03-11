#ident "@(#)ps_grstrng.c	1.25 91/07/22 LIBNEWS SMI"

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

#include "objectexec.h"

static int
show_prim(ee)
    register struct execution_environment *ee;
{
    struct object string;
    register int ret;

    /* string => - */

    check_ostackunderflow(1);

    string = ee->ostack_ptr[-1];

    if (!is_string_type(string.type)) {
        declare_error(typecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    adj_ostack(-1);	/* string is now a counted reference to the string. */

    assert(ee->error_code == no_error_code);
    ret = cs_cshow(ee->gontext,
		   (unsigned char *) (corpus_of(string)->corpus.string.chars
				      + string.value.substring.start),
		   (int) string.value.substring.length);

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
ashow_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ax;
    register struct object *ay;
    register double xval,yval;
    struct object string;
    register enum error_type err;
    register int ret;

    /* ax ay string => - */

    check_ostackunderflow(3);

    ax = ee->ostack_ptr-3;
    ay = ee->ostack_ptr-2;
    string = ee->ostack_ptr[-1];

    if (!is_string_type(string.type)) {
        declare_error(typecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    if ((ax->type != integer_type && ax->type != real_type) ||
	(ay->type != integer_type && ay->type != real_type)) {
      declare_error(typecheck);
    }

    xval = ax->type == integer_type ? 
      ax->value.integer : ax->value.real;

    yval = (ay->type == integer_type) ? 
      ay->value.integer : ay->value.real;

    adj_ostack(-3);	/* string is now a counted reference to the string. */

    assert(ee->error_code == no_error_code);
    ret = cs_cashow(ee->gontext,
		      xval, yval,
		      (unsigned char *) (corpus_of(string)->corpus.string.chars
					 + string.value.substring.start),
		      (int) string.value.substring.length);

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
widthshow_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *cx;
    register struct object *cy;
    register struct object *ch;
    struct object string;
    register double xval, yval;
    register enum error_type err;
    register int ret;

    /* cx cy char string => - */

    check_ostackunderflow(4);

    cx = ee->ostack_ptr-4;
    cy = ee->ostack_ptr-3;
    ch = ee->ostack_ptr-2;
    string = ee->ostack_ptr[-1];

    if (!is_string_type(string.type) || ch->type != integer_type) {
        declare_error(typecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    if ((cx->type != integer_type && cx->type != real_type) ||
	(cy->type != integer_type && cy->type != real_type)) {
      declare_error(typecheck);
    }

    xval = (cx->type == integer_type) ? 
      cx->value.integer :
	cx->value.real;

    yval = (cy->type == integer_type) ? 
      cy->value.integer :
	cy->value.real;

    adj_ostack(-4);	/* string is now a counted reference to the string. */

    assert(ee->error_code == no_error_code);
    ret = cs_cwidthshow(ee->gontext,
			  xval, yval, ch->value.integer,
			  (unsigned char *) (corpus_of(string)->corpus.string.chars
					     + string.value.substring.start),
			  (int) string.value.substring.length);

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
awidthshow_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *cx;
    register struct object *cy;
    register struct object *ch;
    register struct object *ax;
    register struct object *ay;
    register double cxval, cyval, axval, ayval;
    struct object string;
    register enum error_type err;
    register int ret;

    /* cx cy char ax ay string => - */

    check_ostackunderflow(6);

    cx = ee->ostack_ptr-6;
    cy = ee->ostack_ptr-5;
    ch = ee->ostack_ptr-4;
    ax = ee->ostack_ptr-3;
    ay = ee->ostack_ptr-2;
    string = ee->ostack_ptr[-1];

    if (!is_string_type(string.type) || ch->type != integer_type) {
        declare_error(typecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    if ((cx->type != integer_type && cx->type != real_type) ||
	(cy->type != integer_type && cy->type != real_type) ||
	(ax->type != integer_type && ax->type != real_type) ||
	(ay->type != integer_type && ay->type != real_type)) {
      declare_error(typecheck);
    }

    cxval = (cx->type == integer_type) ? 
      cx->value.integer : 
	cx->value.real;

    cyval = (cy->type == integer_type) ? 
      cy->value.integer : 
	cy->value.real;

    axval = (ax->type == integer_type) ? 
      ax->value.integer : 
	ax->value.real;

    ayval = (ay->type == integer_type) ? 
      ay->value.integer : 
	ay->value.real;

    adj_ostack(-6);	/* string is now a counted reference to the string. */

    assert(ee->error_code == no_error_code);
    ret = cs_cawidthshow(ee->gontext,
			 cxval, cyval, ch->value.integer, axval, ayval,
			   (unsigned char *) (corpus_of(string)->corpus.string.chars
					      + string.value.substring.start),
			   (int) string.value.substring.length);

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
kshow_cont(ee)
    register struct execution_environment *ee;
{
    struct object *string;
    struct object *proc;
    struct object *index;
    struct object *showflag;
    unsigned char *strchars;
    PSFONT psfont;
    FONTFAMILY family;

    /* proc string => - */

    check_estackoverflow(2);

    string = &estack_ob1;
    proc = &estack_ob2;
    index = &estack_ob3;
    showflag = &estack_ob4;

    assert(estack_cnt == 4);
    assert(is_string_type(string->type));
    assert(is_array_type(proc->type) || is_packedarray_type(proc->type));
    assert(index->type == integer_type);
    assert(showflag->type == boolean_type);

    if (showflag->value.boolean) {
	assert(index->value.integer < (int) string->value.substring.length);

	showflag->value.boolean = 0;

	check_ostackoverflow(1);

	ee->ostack_ptr[0] = *string;
	object_incref(&ee->ostack_ptr[0]);
	ee->ostack_ptr[0].value.substring.length = 1;
	ee->ostack_ptr[0].value.substring.start += index->value.integer;
	index->value.integer++;

	adj_ostack(1);

	adj_estack(1);
	estack_p = show_prim;
	estack_cnt = 0;
    } else {
	if (index->value.integer >= (int) string->value.substring.length) {
	    object_decref(string);
	    object_decref(proc);
	    JUMP_OLD;
	}

	showflag->value.boolean = 1;

	if (index->value.integer > 0) {
	    check_ostackoverflow(2);

	    strchars = corpus_of(getref(string))->corpus.string.chars
		+ string->value.substring.start
		    + index->value.integer - 1;
	    set_integer_object(ee->ostack_ptr, strchars[0]);
	    set_integer_object(ee->ostack_ptr + 1, strchars[1]);

	    adj_ostack(2);

	    OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
	}
    }
    JUMP_NEW;
}


static int
kshow_prim(ee)
    register struct execution_environment *ee;
{
    struct object *string;
    struct object *proc;
    PSFONT psfont;
    FONTFAMILY family;
    extern struct fontfamily_opsvector compfont_ops;

    /* proc string => - */

    check_ostackunderflow(2);

    string = ee->ostack_ptr - 1;
    proc = ee->ostack_ptr - 2;

    if (!is_string_type(string->type)) {
        declare_error(typecheck);
    }
    if (!is_array_type(proc->type)
	    && !is_packedarray_type(proc->type)) {
        declare_error(typecheck);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    psfont = (PSFONT) entity_addr(cs_currentfont(ee->gontext));
    family = (FONTFAMILY) entity_addr(psfont->family);

    if (family->m.ops == &compfont_ops) {
	declare_error(invalidfont);
    }

    estack_p = kshow_cont;
    estack_cnt = 4;
    estack_ob1 = *string;
    estack_ob2 = *proc;
    set_integer_object(&estack_ob3, 0);
    set_boolean_object(&estack_ob4, 0);

    adj_ostack(-2);
    JUMP_NEW;
}


static int
cshow_prim(ee)
    register struct execution_environment *ee;
{
    struct object string;
    struct object proc;
    register int ret;

    /* proc string => - */

    check_ostackunderflow(2);

    string = ee->ostack_ptr[-1];
    proc = ee->ostack_ptr[-2];

    if (!is_string_type(string.type)) {
        declare_error(typecheck);
    }
    if (!is_array_type(proc.type)
	    && !is_packedarray_type(proc.type)) {
        declare_error(typecheck);
    }

    if (is_executable(&proc) == FALSE) {
        declare_error(invalidaccess);
    }

    if (cs_nocurrentpoint(ee->gontext)) {
        declare_error(nocurrentpoint);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    adj_ostack(-2);	/* string and proc are now counted references. */

    assert(ee->error_code == no_error_code);
    ret = cs_ccshow(ee->gontext,
		   (char *)(corpus_of(string)->corpus.string.chars
			    + string.value.substring.start),
		   (int) string.value.substring.length,
		   proc);

    ps_cleanup_cshow();
    object_decref(&string);
    object_decref(&proc);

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
stringwidth_prim(ee)
    register struct execution_environment *ee;
{
    struct object string;
    register struct object *wx;
    register struct object *wy;
    register int ret;
    float x;
    float y;

    /* string => wx wy */

    check_ostackunderflow(1);

    string = ee->ostack_ptr[-1];

    if (!is_string_type(string.type)) {
        declare_error(typecheck);
    }

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	declare_error(invalidfont);
    }

    adj_ostack(-1);	/* string is now a counted reference to the string. */

    assert(ee->error_code == no_error_code);
    ret = cs_cstringwidth(ee->gontext,
			    (char *)(corpus_of(string)->corpus.string.chars
				     + string.value.substring.start),
			    (int) string.value.substring.length,
			    &x, &y);

    object_decref(&string);
                                        /* cs_cstringwidth() determined */
    if ( ret == -2 )                    /* the CTM is non-invertible.   */
        declare_error(invalidfont);     /* This error is executed by    */
                                        /* Qume LaserPrinter and DPSH.  */
    if (ee->error_code != no_error_code) {
        ee->error_code = no_error_code;
        assert(ee->estack_ptr > ee->estack_base);
        assert(ee->estack_ptr[0].p == handle_error_cont);
        JUMP_NEW;
    } else if (ret < 0) {
        declare_error(rangecheck);
    }

    check_ostackoverflow(2);

    wx = ee->ostack_ptr;
    wy = ee->ostack_ptr+1;
    set_real_object(wx, x);
    set_real_object(wy, y);

    adj_ostack(2);
    JUMP_OLD;
}


void
initialize_ps_gr_string()
{
    define_operator("show", show_prim);               
    define_operator("ashow", ashow_prim);             
    define_operator("widthshow", widthshow_prim);     
    define_operator("awidthshow", awidthshow_prim);   
    define_operator("kshow", kshow_prim);
    define_operator("cshow", cshow_prim);
    define_operator("stringwidth", stringwidth_prim); 

    define_debug_operator(".kshow_cont", kshow_cont);    
}
