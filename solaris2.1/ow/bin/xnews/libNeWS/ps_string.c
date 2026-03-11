#ident "@(#)ps_string.c	24.20 91/07/06 LIBNEWS SMI"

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
string_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *arg;
    register    unsigned int string_size;
    register struct corpus *c;
    struct object newobj;

    check_ostackunderflow(1);

    arg = ee->ostack_ptr-1;

    if (arg->type != integer_type) {
	declare_error(typecheck);
    }

    /* BUG FIXED: array now does rangecheck and limitcheck */

    if (arg->value.integer < 0) {
	declare_error(rangecheck);
    }

    string_size = (unsigned int) arg->value.integer;
    if (string_size > 65535) {
	declare_error(limitcheck);
    }

    /* BUG FIXED: dict did not check for VMerror */

    c = new_composite(current_pool, &newobj,
	      string_type, string_size, (char *)NULL);
    if (c == NULL) {
	declare_error(VMerror);
    }

    *arg = newobj;

    JUMP_OLD;
}


static int
anchorsearch_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string_ob;
    register struct object *match_ob;

    register unsigned char *string;
    register unsigned char *match;

    int match_length;

    check_ostackunderflow(2);

    match_ob  = ee->ostack_ptr-1;
    string_ob = ee->ostack_ptr-2;

    if (!is_string_type(match_ob->type) || !is_string_type(string_ob->type)) {
	declare_error(typecheck);
    }

    string = corpus_of(*string_ob)->corpus.string.chars
	   + string_ob->value.substring.start;
    match = corpus_of(*match_ob)->corpus.string.chars
	   + match_ob->value.substring.start;
    
    match_length = match_ob->value.substring.length;
    if ( (match_length <= (int)string_ob->value.substring.length) &&
	 (strncmp((char *) string, (char *)match, match_length) == 0) ) {
	
	/* Search succeeded */
	check_ostackoverflow(1);

	match_ob  = ee->ostack_ptr-1;
	string_ob = ee->ostack_ptr-2;

	object_decref(match_ob);
	*match_ob = *string_ob;
	object_incref(match_ob);

	match_ob->value.substring.length = match_length;
	string_ob->value.substring.length -= match_length;
	string_ob->value.substring.start += match_length;

	set_boolean_object(ee->ostack_ptr, TRUE);

	adj_ostack(1);
	
    } else {

	/* Search failed */

	object_decref(match_ob);
	set_boolean_object(match_ob, FALSE);
    }

    JUMP_OLD;
}


static int
search_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string_ob;
    register struct object *match_ob;

    register unsigned char *string;
    register unsigned char *string0;
    register unsigned char *limit;
    register unsigned char *match;

    int match_length;

    check_ostackunderflow(2);

    match_ob  = ee->ostack_ptr-1;
    string_ob = ee->ostack_ptr-2;

    if (!is_string_type(match_ob->type) || !is_string_type(string_ob->type)) {
	declare_error(typecheck);
    }

    string = corpus_of(*string_ob)->corpus.string.chars
	   + string_ob->value.substring.start;
    string0 = string;
    match = corpus_of(*match_ob)->corpus.string.chars
	   + match_ob->value.substring.start;
    
    match_length = match_ob->value.substring.length;
    limit = string + string_ob->value.substring.length - match_length;

    while (string <= limit) {
	if (*string == *match &&
	    strncmp((char *) string, (char *)match, match_length) == 0) {
	
	    /* Search succeeded */

	    register struct object *pre_ob;
	    int pre_length = string - string0;

	    check_ostackoverflow(2);

	    pre_ob = ee->ostack_ptr;
	    match_ob = ee->ostack_ptr-1;
	    string_ob = ee->ostack_ptr-2;

	    object_decref(match_ob);
	    *match_ob = *string_ob;
	    object_incref(match_ob);

	    *pre_ob = *string_ob;
	    object_incref(pre_ob);

	    string_ob->value.substring.start += pre_length + match_length;
	    string_ob->value.substring.length -= pre_length + match_length;
	    match_ob->value.substring.start += pre_length;
	    match_ob->value.substring.length = match_length;
	    pre_ob->value.substring.length = pre_length;
    
	    set_boolean_object(ee->ostack_ptr+1, TRUE);

	    adj_ostack(2);

	    JUMP_OLD;
	
	} 
	++string;
    } 

    /* Search failed */

    object_decref(match_ob);
    set_boolean_object(match_ob, FALSE);

    JUMP_OLD;
}


int
token_done(ee) /* ob,token,ok */
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;

    check_ostackoverflow(3);

    stack_ptr = ee->ostack_ptr;

    if (estack_ob3.value.boolean) {
        register struct corpus *c = corpus_of(estack_ob1);
        register PSFILE *inf = c->corpus.file.inbuf;

        if (psio_isstringfile(inf)) {
            register int remain;
            struct object str;

            str = c->corpus.file.xstr;

            clear_object(&c->corpus.file.xstr);

            /* fiddle the start and length to account for characters consumed */
            remain = (inf->cnt > 0 ? inf->cnt : 0);
            str.value.substring.start += (str.value.substring.length - remain);
            str.value.substring.length = remain;

            psio_close(inf);
            c->corpus.file.inbuf = (PSFILE *) NULL;

            *stack_ptr++ = str;
        }

        *stack_ptr++ = estack_ob2;
    }

    object_decref(&estack_ob1);

    *stack_ptr++ = estack_ob3;

    ee->ostack_ptr = stack_ptr;
 
    JUMP_OLD;
}


static int
token_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ob;
    register struct corpus *c;
    REF file;

    check_ostackunderflow(1);

    ob = ee->ostack_ptr-1;

    switch (ob->type) {

    CaseFileType:
        c = corpus_of(*ob);
        if (c->corpus.file.inbuf == NULL ||
		psio_error(c->corpus.file.inbuf)) {
            declare_error(ioerror);
        }
        break;

    CaseStringType:

        file = pnew(current_pool,file_type,0);

        /* REMIND: check for errors */

        c = corpus_of(file);
        c->corpus.file.xstr = *ob;
        c->corpus.file.inbuf = psio_sopen(
	    (unsigned char *)(corpus_of(*ob)->corpus.string.chars) +
	    ob->value.substring.start,
	    ob->value.substring.length,
	    "r"
	);
        set_object_from_ref(ob,file);
        break;

    default:
        declare_error(typecheck);
    }
 
    adj_ostack(-1);
 
    estack_p = psparse_token;
    estack_cnt = 2;
    estack_ob1 = *ob;
    set_typed_object(&estack_ob2,obptr_type);
    estack_ob2.value.obptr = (char *) token_done;
 
    JUMP_NEW;
}


void
initialize_ps_string()
{
    define_operator("string", string_prim); 
    /* length is in ps_poly.c */
    /* get is in ps_poly.c */
    /* put is in ps_poly.c */
    /* getinterval is in ps_poly.c */
    /* putinterval is in ps_poly.c */
    /* copy is in ps_poly.c */
    /* forall is in ps_control.c */
    define_operator("anchorsearch", anchorsearch_prim); 
    define_operator("search", search_prim); 
    define_operator("token", token_prim); 
}
