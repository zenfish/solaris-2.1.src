#ident "@(#)stringexec.c	24.7 91/07/06 LIBNEWS SMI"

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

int string_exec(ee) /* string */
    register struct execution_environment *ee;
{
    register struct object *str = &estack_ob1;
    register struct corpus *c;
    REF file;

    if (is_executable(str) == 0) {
        declare_error(invalidaccess);
    }

    file = pnew(current_pool,file_type,0);

    if (is_ref_zero(file)) {
        declare_error(VMerror);
    }

    c = corpus_of(file);
    c->corpus.file.xstr  = *str;
    c->corpus.file.inbuf = psio_sopen(
        (unsigned char *)(corpus_of(*str)->corpus.string.chars) +
            str->value.substring.start,
        str->value.substring.length,
        "r");

    if (c->corpus.file.inbuf == 0) {
        declare_error(VMerror);
    }

    estack_p = file_exec;
    /* estack_cnt = 1; */
    set_object_from_ref(&estack_ob1,file);
    JUMP_NEW;
}

