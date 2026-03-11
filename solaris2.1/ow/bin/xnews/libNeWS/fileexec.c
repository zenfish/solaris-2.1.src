#ident "@(#)fileexec.c	24.10 91/07/06 LIBNEWS SMI"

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


int file_exec(ee) /* file */
    register struct execution_environment *ee;
{
    if (is_executable(&estack_ob1) == 0) {
        declare_error(invalidaccess);
    }

    estack_p = psparse_token;
    estack_cnt = 2;
    /* estack_ob1 = file ; */
    set_typed_object(&estack_ob2,obptr_type);
    estack_ob2.value.obptr = (char *) file_exec_done;
    JUMP_NEW;
}

/*
 * Handle the parsed object for file_exec.
 */

int file_exec_done(ee) /* file,object,ok */
    register struct execution_environment *ee;
{
    if (estack_ob3.value.boolean != 0) {
        struct object execee;

        /* Parse succeeded */

        check_estackoverflow(2);

        execee = estack_ob2;

        estack_p = psparse_token;
        estack_cnt = 2;
        /* estack_ob1 = file; */
        clear_object(&estack_ob2);
        estack_ob2.type = obptr_type;
        estack_ob2.value.obptr = (char *) file_exec_done;

        INPUTSTREAM_EXEC(&execee, TRUE, TRUE, FALSE, TRUE);
    } else {
        /* Parse failed */

        object_decref(&estack_ob1);

        JUMP_OLD;
    }
}
