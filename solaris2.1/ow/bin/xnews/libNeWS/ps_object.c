#ident "@(#)ps_object.c	24.36 92/01/27 LIBNEWS SMI"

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

#include <math.h>
#include <limits.h>
#include <NeWS/PostScript.h>


extern enum error_type conv_str_to_num();
extern double aint(double); /* missing from <math.h> */


static int
type_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    register unsigned type;

    /* any => name */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;
    type = (unsigned) get_type(ob);

    assert(type < maximum_type);

    object_decref(ob);

    *ob = type_table[type];

    ob->executable = 1;

    JUMP_OLD;
}


static int
truetype_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    register unsigned type;
    extern struct object truetype_table[];

    /* any => name */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;
    type = (unsigned) get_type(ob);

    assert(type < maximum_type);

    object_decref(ob);

    *ob = truetype_table[type];

    ob->executable = 1;

    JUMP_OLD;
}


static int
cvlit_prim(ee)
    register struct execution_environment *ee;
{
    /* any => any */

    check_ostackunderflow(1);
    ee->ostack_ptr[-1].executable = 0;
    JUMP_OLD;
}


static int
cvx_prim(ee)
    register struct execution_environment *ee;
{
    /* any => any */

    check_ostackunderflow(1);
    ee->ostack_ptr[-1].executable = 1;
    JUMP_OLD;
}


/* xcheck checks the literal/executable attribute, as opposed to the access */
/* (rwx) attributes, which are checked by wcheck and rcheck		    */

static int
xcheck_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    struct object   newob;

    /* any => boolean */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    set_boolean_object(&newob, ob->executable); 

    object_decref(ob);
    *ob = newob;

    JUMP_OLD;
}


static int
readonly_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    enum access ob_access;

    /* array => array */
    /* packedarray => packedarray */
    /* dict => dict */
    /* file => file */
    /* string => string */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    if( !is_dict(ob) && !is_encoded_type(ob)) {
        declare_error(typecheck);
    }

    if ( get_access(ob) < readonly_access ) {
	   set_access(ob, readonly_access);
    }

    JUMP_OLD;
}


static int
executeonly_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    enum access ob_access;

    /* array => array */
    /* packedarray => packedarray */
    /* file => file */
    /* string => string */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    if( !is_encoded_type(ob)) {
        declare_error(typecheck);
    }

    if (get_access(ob) < executeonly_access) {
		set_access(ob, executeonly_access);
    }


    JUMP_OLD;
}

static int
noaccess_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    enum access ob_access;

    /* array => array */
    /* packedarray => packedarray */
    /* dict => dict */
    /* file => file */
    /* string => string */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    if( !is_dict(ob) && !is_encoded_type(ob)) {
        declare_error(typecheck);
    }

    if ( get_access(ob) < no_access ) {
	    set_access(ob, no_access);
    }


    JUMP_OLD;
}


static int
rcheck_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    struct object newob;

    /* array => bool */
    /* packedarray => bool */
    /* dict => bool */
    /* file => bool */
    /* string => bool */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    if (!is_dict(ob) && !is_encoded_type(ob)) {
	declare_error(typecheck);
    }

    {
    register struct corpus *wbody = corpus_of(*ob);

    if (!is_file_type(ob->type)) {
    	set_boolean_object(&newob, is_readable(ob));
    }
    else if (wbody->corpus.file.inbuf && 
	     !psio_error(wbody->corpus.file.inbuf) &&
             !psio_eof(wbody->corpus.file.inbuf)) {
    	set_boolean_object(&newob, is_readable(ob));
    } 
    else {
    	set_boolean_object(&newob, FALSE);
    }
    }

    object_decref(ob);
    *ob = newob;

    JUMP_OLD;
}

static int
wcheck_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    struct object newob;

    /* array => bool */
    /* packedarray => bool */
    /* dict => bool */
    /* file => bool */
    /* string => bool */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    if (!is_dict(ob) && !is_encoded_type(ob)) {
	declare_error(typecheck);
    }

    {
    register struct corpus *wbody = corpus_of(*ob);

    if (!is_file_type(ob->type)) {
    	set_boolean_object(&newob, is_writeable(ob));
    }
    else if (wbody->corpus.file.outbuf && 
             !psio_error(wbody->corpus.file.outbuf)) {
        set_boolean_object(&newob, is_writeable(ob));
    }
    else {
    	set_boolean_object(&newob, FALSE);
    }
    }

    object_decref(ob);
    *ob = newob;

    JUMP_OLD;
}


static int
cvi_prim(ee)  /* operator | ob,token,ok */
    register struct execution_environment *ee;
{
    register struct object *ob;
    REF file;
    register struct corpus *c;

    if (estack_cnt == 1) {
        check_ostackunderflow(1);
        clear_object(&estack_ob1);
    } else {
        assert(estack_cnt == 3);
        assert(estack_ob1.type == file_type);
        assert(estack_ob3.type == boolean_type);

        check_ostackoverflow(1);
        if (estack_ob3.value.boolean) {
            ee->ostack_ptr[0] = estack_ob2;
            adj_ostack(1);
            clear_object(&estack_ob2);
        } else {
            c = corpus_of(estack_ob1);
            ee->ostack_ptr[0] = c->corpus.file.xstr;
            adj_ostack(1);
            object_incref(&c->corpus.file.xstr);
            declare_error(syntaxerror);
        }
    }

    /* num | string => int */

    ob = ee->ostack_ptr - 1;

    switch (ob->type) {
    case real_type:
        if (ob->value.real > INT_MAX || ob->value.real < INT_MIN) {
            declare_error(rangecheck);
        }

        set_integer_object(ob, (int) aint(ob->value.real));
        break;

    case integer_type:
        break;

    CaseStringType:

        if (estack_ob1.type != file_type) {
            file = pnew(current_pool, file_type, 0);
            set_object_from_ref(&estack_ob1, file);
        }

        /* REMIND: check for errors */

        c = corpus_of(estack_ob1);
        if (c == NULL) {
            declare_error(VMerror);
        }

        object_decref(&c->corpus.file.xstr);
        c->corpus.file.xstr = *ob;

        if (c->corpus.file.inbuf != NULL)
            psio_close(c->corpus.file.inbuf);

        c->corpus.file.inbuf = psio_sopen(
	    (unsigned char *)(corpus_of(*ob)->corpus.string.chars) +
	    ob->value.substring.start,
	    ob->value.substring.length,
	    "r"
	);

        adj_ostack(-1);
 
        estack_p = psparse_token;
        estack_cnt = 2;
        set_typed_object(&estack_ob2, obptr_type);
        estack_ob2.value.obptr = (char *) cvi_prim;
 
        JUMP_NEW;

    default:
        declare_error(typecheck);
    }

    object_decref(&estack_ob1);

    JUMP_OLD;
}


static int
cvn_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    struct object   name;

    /* string => name */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    if (!is_string_type(ob->type)) {
        declare_error(typecheck);
    }
    name = new_name_from_buf(
                 (char *) (corpus_of(*ob)->corpus.string.chars +
                       ob->value.substring.start),
                 (int) ob->value.substring.length);

    name.executable = ob->executable;

    object_decref(ob);
    *ob = name;

    JUMP_OLD;
}


static int
cvr_prim(ee) /* operator | ob,token,ok */
    register struct execution_environment *ee;
{
    register struct object *ob;
    REF file;
    register struct corpus *c;

    if (estack_cnt == 1) {
        check_ostackunderflow(1);
        clear_object(&estack_ob1);
    } else {
        assert(estack_cnt == 3);
        assert(estack_ob1.type == file_type);
        assert(estack_ob3.type == boolean_type);

        check_ostackoverflow(1);
        if (estack_ob3.value.boolean) {
            ee->ostack_ptr[0] = estack_ob2;
            adj_ostack(1);
            clear_object(&estack_ob2);
        } else {
            c = corpus_of(estack_ob1);
            ee->ostack_ptr[0] = c->corpus.file.xstr;
            adj_ostack(1);
            object_incref(&c->corpus.file.xstr);
            declare_error(syntaxerror);
        }
    }

    /* num | string => real */

    ob = ee->ostack_ptr - 1;

    switch (ob->type) {
    case real_type:
        break;

    case integer_type:
	set_real_object(ob, ob->value.integer);
        break;

    CaseStringType:

        if (estack_ob1.type != file_type) {
            file = pnew(current_pool, file_type, 0);
            set_object_from_ref(&estack_ob1, file);
        }

        c = corpus_of(estack_ob1);
        if (c == NULL) {
            declare_error(VMerror);
        }

        object_decref(&c->corpus.file.xstr);
        c->corpus.file.xstr = *ob;

        if (c->corpus.file.inbuf != NULL)
            psio_close(c->corpus.file.inbuf);

        c->corpus.file.inbuf = psio_sopen(
	    (unsigned char *)(corpus_of(*ob)->corpus.string.chars) +
	    ob->value.substring.start,
	    ob->value.substring.length,
	    "r"
	);

        adj_ostack(-1);
 
        estack_p = psparse_token;
        estack_cnt = 2;
        set_typed_object(&estack_ob2, obptr_type);
        estack_ob2.value.obptr = (char *) cvr_prim;
 
        JUMP_NEW;

    default:
        declare_error(typecheck);
    }

    object_decref(&estack_ob1);

    JUMP_OLD;
}


static int
cvrs_int(s, n, num, radix)
    register unsigned char *s;
    register int    n;
    register unsigned num;
    register int    radix;
{
    register unsigned char *b;
    register int    k;
    unsigned char   buf[100];

    if (num == 0) {
        if (n <= 0)
            return -1;
        *s = '0';
        return 1;
    }
    /* generate the string (backwards) in buf */

    k = 0;
    b = buf;
    while (num > 0) {
        register unsigned r;

        if (k >= n)
            return -1;

        r = num % radix;
        num = num / radix;

        if (r <= 9)
            *b++ = r + '0';
        else
            *b++ = r - 10 + 'A';

        k++;
    }

    /* reverse the string (and copy to s) */

    assert(k <= n);
    n = k;

    while (--k >= 0) {
        *s++ = *--b;
    }

    return n;
}


static int
cvrs_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *str;
    register struct object *rad;
    register struct object *num;
    register struct corpus *dst_c;
    register unsigned char *dst_s;
    register int    dst_n;
    register int    radix;
    register int    n;

    /* num radix string => substring */

    check_ostackunderflow(3);

    str = ee->ostack_ptr - 1;
    rad = str - 1;
    num = rad - 1;

    if (!is_string_type(str->type)) {
        declare_error(typecheck);
    }
    if (is_writeable(str) == 0) {
        declare_error(invalidaccess);
    }
    dst_c = corpus_of(*str);
    dst_s = dst_c->corpus.string.chars + str->value.substring.start;
    dst_n = str->value.substring.length;

    switch (num->type) {
    case integer_type:
        n = num->value.integer;
        break;
    case real_type:
        n = num->value.real;
        break;
    default:
        declare_error(typecheck);
    }

    switch (rad->type) {
    case integer_type:
        radix = rad->value.integer;
        break;
    case real_type:
        radix = rad->value.real;
        break;
    default:
        declare_error(typecheck);
    }

    if (radix < 2 || radix > 36) {
        declare_error(rangecheck);
    }
    dst_n = cvrs_int(dst_s, dst_n, n, radix);

    if (dst_n < 0) {
        declare_error(rangecheck);
    }
    str->value.substring.length = dst_n;
    *num = *str;
    adj_ostack(-2);
    JUMP_OLD;
}


static int
cvs_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *str;
    register struct object *any;
    register struct corpus *dst_c;
    register unsigned char *dst_s;
    register int    dst_n;
    register struct corpus *src_c;
    register unsigned char *src_s;
    register int    src_n;

    /* any string => substring */

    check_ostackunderflow(2);

    str = ee->ostack_ptr - 1;
    any = str - 1;

    if (!is_string_type(str->type)) {
        declare_error(typecheck);
    }
    if (is_writeable(str) == 0) {
        declare_error(invalidaccess);
    }
    dst_c = corpus_of(*str);
    dst_s = dst_c->corpus.string.chars + str->value.substring.start;
    dst_n = str->value.substring.length;

    switch (any->type) {
    case name_type:{
            register struct name_data *kwd = (struct name_data *) entity_addr(*any);
            src_s = (unsigned char *) kwd->name;
            src_n = kwd->namelen;
            if (src_n > dst_n) {
                declare_error(rangecheck);
            }
            str->value.substring.length = src_n;
            xnewscopy(dst_s, src_s, src_n);
        } break;
    CaseStringType:
        if (is_readable(any) == 0) {
            declare_error(invalidaccess);
        }
        src_c = corpus_of(*any);
        src_s = src_c->corpus.string.chars + any->value.substring.start;
        src_n = any->value.substring.length;
        if (src_n > dst_n) {
            declare_error(rangecheck);
        }
        str->value.substring.length = src_n;
        xnewscopy(dst_s, src_s, src_n);
        break;
    default:{
            register PSFILE *str_file;
            str_file = psio_sopen(dst_s, dst_n, "w");
            decode_object(str_file, *any, 0);
            if (psio_availoutputbytes(str_file) < 0) {
                psio_close(str_file);
                declare_error(rangecheck);
            }
            str->value.substring.length = psio_bytesoutput(str_file);
            psio_close(str_file);
        } break;
    }

    object_decref(any);
    *any = *str;
    adj_ostack(-1);
    JUMP_OLD;
}


static int
isarray_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    register int    boolval;

    /* any => boolean */

    check_ostackunderflow(1);

    ob = ee->ostack_ptr - 1;

    boolval = (is_array_type(ob->type) || is_packedarray_type(ob->type));

    object_decref(ob);
    set_boolean_object(ob, boolval);

    JUMP_OLD;
}


static int
packedarray_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ostack_ptr = ee->ostack_ptr;
    register int n;

    check_ostackunderflow(1);

    if (ostack_ptr[-1].type != integer_type) {
	declare_error(typecheck);
    }

    if ((n = ostack_ptr[-1].value.integer) < 0) {
	declare_error(rangecheck);
    }

    /*
     * Probably never a problem because the ostack is the limiting factor,
     * but be consistent. 
     */
    if (n > MAX_ARRAY_LENGTH) {
	declare_error(limitcheck);
    }

    check_ostackunderflow(n+1);

    ostack_ptr -= n;

    ee->ostack_ptr = ostack_ptr;

    ostack_ptr[-1] = make_executable_array(&ostack_ptr[-1], n, 1);

    JUMP_OLD;
}

initialize_ps_object()
{
    define_operator("type", type_prim);    
    define_operator("cvlit", cvlit_prim);    
    define_operator("cvx", cvx_prim);    
    define_operator("xcheck", xcheck_prim);    
    define_operator("readonly", readonly_prim);    
    define_operator("executeonly", executeonly_prim);    
    define_operator("noaccess", noaccess_prim);    
    define_operator("rcheck", rcheck_prim);    
    define_operator("wcheck", wcheck_prim);    
    define_operator("cvi", cvi_prim);    
    define_operator("cvn", cvn_prim);    
    define_operator("cvr", cvr_prim);    
    define_operator("cvrs", cvrs_prim);    
    define_operator("cvs", cvs_prim);    
    define_operator("packedarray", packedarray_prim);	
}


dno_ps_object(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("truetype", truetype_prim, NeWSPackage);
    define_package_operator("isarray?", isarray_prim, NeWSPackage);    
}
