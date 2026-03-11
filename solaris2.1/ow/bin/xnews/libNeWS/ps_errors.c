#ident "@(#)ps_errors.c	24.39 91/07/06 LIBNEWS SMI"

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
#include <NeWS/debug.h>

#include "objectexec.h"


struct object defaulterrordict;

#define MAX_ERR_NUM ((int) killprocess_error_code)

static struct object error_table[MAX_ERR_NUM + 1];

static struct object errordictkey;
static struct object dollarerrorkey;

static struct object newerrorkey;
static struct object errornamekey;
static struct object commandkey;
static struct object ostackkey;
static struct object estackkey;
static struct object dstackkey;
static struct object messagekey;

static struct object standarderroractionkey;
static struct object handleerrorkey;
static struct object defaulterroractionkey;
static struct object stopkey;
static struct object quitkey;

static struct object standarderroractionop;
static struct object defaulterroractionop;
static struct object stopop;
static struct object quitop;

extern void decode_process();
extern void decode_process_stacks();

static void
setup_dollar_error(ee, errorname, command)
    register struct execution_environment *ee;
    register struct object *errorname;
    register struct object *command;
{
    struct object NullObject;
    register DICT *edict;
    struct object temp;
    struct object ostack;
    struct object estack;
    struct object dstack;

    clear_object(&NullObject);

    if (ee->dollar_error.type != dictionary_type
            || (edict = dict_of(ee->dollar_error)) == NULL
                || (((int)edict->max_size) - ((int)edict->used)) < 7) {
        clear_object(&temp);
	edict = (DICT *) new_composite(ee->private_pool, &temp,
            dictionary_type, 20, (char *)NULL);
	decref(ee->dollar_error);
	ee->dollar_error = getref(&temp);
    }

    /* REMIND: maybe should clean out $error here? */

    /* /errorname key (Redbook) */
    if (define_object_in_dictionary(errornamekey, *errorname, edict,
            (ENTITY *) NULL) != no_error_code) {
        object_decref(errorname);
        ee->error_code = no_error_code;
        return;
    }

    /* /command key (Redbook) */
    if (define_object_in_dictionary(commandkey, *command, edict,
            (ENTITY *) NULL) != no_error_code) {
        object_decref(command);
        ee->error_code = no_error_code;
        return;
    }

    /* /newerror key (Redbook) */
    set_boolean_object(&temp, TRUE);
    if (define_object_in_dictionary(newerrorkey, temp, edict,
            (ENTITY *) NULL) != no_error_code) {
        ee->error_code = no_error_code;
        return;
    }

    if (define_object_in_dictionary(ostackkey, NullObject, edict,
            (ENTITY *) NULL) != no_error_code) {
        ee->error_code = no_error_code;
        return;
    }

    if (define_object_in_dictionary(estackkey, NullObject, edict,
            (ENTITY *) NULL) != no_error_code) {
        ee->error_code = no_error_code;
        return;
    }

    if (define_object_in_dictionary(dstackkey, NullObject, edict,
            (ENTITY *) NULL) != no_error_code) {
        ee->error_code = no_error_code;
        return;
    }

    if (define_object_in_dictionary(messagekey, NullObject, edict,
            (ENTITY *) NULL) != no_error_code) {
        ee->error_code = no_error_code;
        return;
    }

    clear_object(&ostack);
    clear_object(&estack);
    clear_object(&dstack);

    if (equal_object(errorname, &error_table[stackoverflow_error_code])
            && ee->ostack_ptr > ee->ostack_base) {

        temp = ee->ostack_ptr[-1];
        adj_ostack(-1);
        if (ee->detail_desired > 1) {
            ostack = temp;
        } else {
            object_decref(&temp);
        }
    }

    if (equal_object(errorname, &error_table[execstackoverflow_error_code])
            && ee->ostack_ptr > ee->ostack_base) {

        temp = ee->ostack_ptr[-1];
        adj_ostack(-1);
        if (ee->detail_desired > 1) {
            estack = temp;
        } else {
            object_decref(&temp);
        }
    }

    if (equal_object(errorname, &error_table[dictstackoverflow_error_code])
            && ee->ostack_ptr > ee->ostack_base) {
        temp = ee->ostack_ptr[-1];
        adj_ostack(-1);

        if (ee->detail_desired > 1) {
            dstack = temp;
        } else {
            object_decref(&temp);
        }
    }

    /* /ostack key (Redbook) */
    if (ee->detail_desired > 1) {
        if (ostack.type == null_type)
            get_ostack_as_object(ee, &ostack);
        (void) define_object_in_dictionary(ostackkey, ostack, edict,
            (ENTITY *) NULL);
        object_incref(&ostack);
    }

    /* /estack key (Redbook) */
    if (ee->detail_desired > 1) {
        if (estack.type == null_type)
            get_estack_as_object(ee, &estack);
        (void) define_object_in_dictionary(estackkey, estack, edict,
            (ENTITY *) NULL);
        object_incref(&estack);
    }

    /* /dstack key (Redbook) */
    if (ee->detail_desired > 1) {
        if (dstack.type == null_type)
            get_dstack_as_object(ee, &dstack);
        (void) define_object_in_dictionary(dstackkey, dstack, edict,
            (ENTITY *) NULL);
        object_incref(&dstack);
    }

    /* /message key (not Redbook, this is a NeWS extension) */
    if (ee->detail_desired > 0) {
	register PSFILE *f;

        f = psio_sopen(NULL, 0, "w");

	if (f != NULL) {
            register int size;

	    decode_process(f, ee);
	    psio_fprintf(f, "\n");

 	    psio_fprintf(f, "Error: ");
	    decode_object(f, *errorname, 1);
	    if (ee->error_detail) {
        	psio_fprintf(f, "   %s\n", ee->error_detail);
		/*
		 * ASSUMPTION: the detail pointer points to static data.
		 * If not, a leak will occur.
		 */
		ee->error_detail = NULL;
	    } else {
	    	psio_fprintf(f, "\n");
	    }

	    psio_fprintf(f, "Command: ");
	    decode_object(f, *command, 1);
	    psio_fprintf(f, "\n");

	    decode_process_stacks(f, ee, &ostack, &estack, &dstack);

	    size = psio_bytesoutput(f);
	    if (size > 32767)
		size = 32767;

            clear_object(&temp);
	    new_composite(ee->private_pool, &temp,
                string_type, size, (char *) f->base);

	    psio_close(f);

	    (void) define_object_in_dictionary(messagekey, temp, edict,
                (ENTITY *) NULL);
	}
    }

    object_decref(&ostack);
    object_decref(&estack);
    object_decref(&dstack);
}


static void
print_dollar_error(f, ee)
    register PSFILE *f;
    register struct execution_environment *ee;
{
    struct object temp;
    register struct object *ret;
    register DICT *edict;
    register char *message;

    if (ee->dollar_error.type != dictionary_type
            || (edict = dict_of(ee->dollar_error)) == NULL) {
        psio_fprintf(f,"No $error to print!\n");
        return;
    }

    ret = FindObjectInDict(newerrorkey, edict);
    if (ret != NULL
            && ret->type == boolean_type
                && ret->value.boolean == FALSE)
        return;

    set_boolean_object(&temp, FALSE);
    (void) define_object_in_dictionary(newerrorkey, temp, edict,
        (ENTITY *) NULL);

    ret = FindObjectInDict(messagekey, edict);
    if (ret != NULL && is_string_type(ret->type)) {
	message = (char *)ALLOCATE_LOCAL(ret->value.substring.length+1);
	if (message == NULL) {
	    psio_fprintf(f, "VMerror while processing error message!\n");
	    return;
	}
	obj_to_str(ret, message);
	psio_fprintf(f, "%s", message);
	DEALLOCATE_LOCAL(message);
    } else {
	decode_process(f, ee);
	psio_fprintf(f, "\n");

	psio_fprintf(f, "Error: ");
        ret = FindObjectInDict(errornamekey, edict);
        if (ret != NULL)
            decode_object(f, *ret, 1);
        else
            psio_fprintf(f, "???");
        psio_fprintf(f, "\n");

	psio_fprintf(f, "Command: ");
        ret = FindObjectInDict(commandkey, edict);
        if (ret != NULL)
            decode_object(f, *ret, 1);
        else
            psio_fprintf(f, "???");
	psio_fprintf(f, "\n");
    }
}


void
extract_execee(ee, obj)
    register struct execution_environment *ee;
    register struct object *obj;
{
    register struct operator_def *od;
    extern struct operator_def *operator_def_from_function();

    clear_object(obj);

    if (ee->process_state == zombie_process)
      return;

    if (ee == current_process) {
        assert(ee->estack_ptr >= ee->estack_base);
	if(ee->estack_ptr[0].p == name_exec) {
            *obj = ee->estack_ptr[0].ob1;
            object_incref(obj);
            return;
        }
        else
            od = operator_def_from_function(ee->estack_ptr[0].p);
    } else {
        assert(ee->estack_ptr > ee->estack_base);
	if(ee->estack_ptr[-1].p == name_exec) {
            *obj = ee->estack_ptr[-1].ob1;
            object_incref(obj);
            return;
        }
        else
            od = operator_def_from_function(ee->estack_ptr[-1].p);
    }

    if (od != NULL) {
        obj->type = operator_type;
        obj->executable = 1;
        obj->value.def = od;
    }
}

void
handle_error(ee, err)
    register struct execution_environment *ee;
    register enum error_type err;
{
    struct object temp;

    assert(err >= 0);
    assert(err <= MAX_ERR_NUM);

    if (ee->estack_ptr+2 > ee->estack_limit) {
        if (handle_estackoverflow(ee, 2)) {
            return;
        }
    }

    extract_execee(ee, &temp);

    ee->error_code = no_error_code;

    adj_estack(1); /* push the offending proc back on */

    estack_p = handle_error_cont;
    estack_cnt = 2;
    estack_ob1 = error_table[(int) err];
    estack_ob2 = temp;
    object_incref(&estack_ob2);
}


static int
standarderroraction_prim(ee) /* errorhandled */
    register struct execution_environment *ee;
{
    register struct object *errorname;
    register struct object *command;
    register struct estack_ent *es;

    assert(ee->error_code == no_error_code);

    /* [stack] command errorname => - */

    check_ostackunderflow(2);

    errorname = &ee->ostack_ptr[-1];
    command = &ee->ostack_ptr[-2];

    adj_ostack(-2);

    setup_dollar_error(ee, errorname, command);

    /* Check for a stop handler */

    for (es = ee->estack_ptr-1; es >= ee->estack_base; es--) {
        if (es->p == stopped_cont || es->p == superstopped_cont) {

            /* Execute stop */

            estack_p = object_exec;
            estack_cnt = 1;
            estack_ob1 = stopop;
            JUMP_NEW;
        }
    }

    /* Check for a killprocess */

    if (equal_object(errorname, &error_table[killprocess_error_code])) {

        /* Execute quit */

        estack_p = object_exec;
        estack_cnt = 1;
        estack_ob1 = quitop;
        JUMP_NEW;
    }

    /*
     * No stop handler, not a killprocess, act like the system error
     * handler: kill process group, print message, then quit. The
     * quit happens because in the standard error handlers there
     * is a stop after standarderroraction, and an unstopped stop
     * is a quit.
     */

    (void) kill_process_group(ee);

    check_estackoverflow(2);

    estack_p = object_exec;
    estack_cnt = 1;
    estack_ob1 = quitop;
    adj_estack(1);

    estack_p = object_exec;
    estack_cnt = 1;
    estack_ob1 = handleerrorkey;
    estack_ob1.executable = 1;
    JUMP_NEW;
}


static int
handleerror_prim(ee)
    register struct execution_environment *ee;
{
    register PSFILE *f;
    register struct corpus *c;

    f = NULL;
    if (is_file_type(ee->psstderr.type) && is_writeable(&ee->psstderr)) {
        c = corpus_of(ee->psstderr);
        if (c != NULL && is_file_type(c->type)) {
            f = c->corpus.file.outbuf;
        }
    }

    if (f == NULL || psio_error(f))
        f = psio_stderr;

    assert(f != NULL);

    if (estack_cnt < 2) {
        estack_cnt = 2;
        set_boolean_object(&estack_ob1, FALSE);
        clear_object(&estack_ob2);
    }

    if (estack_ob1.value.boolean == FALSE) {
        register int waslinebuf;

        waslinebuf = psio_linebuf(f);
        psio_clearlinebuf(f);
        psio_clearblockok(f);

        print_dollar_error(f, ee);

        /* restore the diagnostic file to its original state */

        if (waslinebuf) {
            psio_setlinebuf(f);
        }

        set_boolean_object(&estack_ob1, TRUE);
    }

    /* flush the file */

    if (psio_flush(f) < 0) {
        if (psio_error(f)) {
            goto done;
        }

        adj_estack(1);
        ee->process_state = file_write_wait(psio_fileno(f));
        STOP;
    }

done:
    JUMP_OLD;
}


static int
defaulterroraction_prim(ee)
    register struct execution_environment *ee;
{
    register struct corpus *c;
    register PSFILE *f;
    register struct object *errkey;
    register struct object *execee;
    register struct estack_ent *es;
    register int waslinebuf;

    assert(ee->error_code == no_error_code);

    f = NULL;
    if (is_file_type(ee->psstderr.type) && is_writeable(&ee->psstderr)) {
        c = corpus_of(ee->psstderr);
        if (c != NULL && is_file_type(c->type)) {
            f = c->corpus.file.outbuf;
        }
    }

    if (f == NULL)
        f = psio_stderr;

    assert(f != NULL);

    if (estack_cnt < 2) {
        estack_cnt = 2;
        set_boolean_object(&estack_ob1, FALSE);
        set_boolean_object(&estack_ob2, FALSE);
    }

    if (estack_ob1.value.boolean == FALSE) {

        check_ostackunderflow(2);

        errkey = &ee->ostack_ptr[-1];
        execee = &ee->ostack_ptr[-2];

        adj_ostack(-2);

        if (equal_object(errkey, &error_table[killprocess_error_code])) {
            estack_ob2.value.boolean = TRUE;
        }

        setup_dollar_error(ee, errkey, execee);

        /* Check for a stop handler */

        for (es = ee->estack_ptr-1; es >= ee->estack_base; es--) {
            if (es->p == stopped_cont || es->p == superstopped_cont) {

                /* Execute stop */

                estack_p = object_exec;
                estack_cnt = 1;
                estack_ob1 = stopop;
                JUMP_NEW;
            }
        }

        /* Check for a killprocess */

        if (estack_ob2.value.boolean) {

            /* Execute quit */

            estack_p = object_exec;
            estack_cnt = 1;
            estack_ob1 = quitop;
            JUMP_NEW;
        }

        /*
         * No stop handler, not killprocess, print a message
         * to stddiag and kill ourselves.
         */

        waslinebuf = psio_linebuf(f);
        psio_clearlinebuf(f);
        psio_clearblockok(f);

        print_dollar_error(f, ee);

        /* restore the diagnostic file to its original state */

        if (waslinebuf) {
            psio_setlinebuf(f);
        }

        set_boolean_object(&estack_ob1, TRUE);

        /* NOTE: might move stacks around */

        (void) kill_process_group(ee);

        assert(estack_p == defaulterroraction_prim);
        assert(estack_cnt == 2);
        assert(estack_ob1.type == boolean_type);
        assert(estack_ob2.type == boolean_type);
    }

    /* flush stderr */

    if (psio_flush(f) < 0) {
        if (psio_error(f)) {
            goto done;
        }

        adj_estack(1);
        ee->process_state = file_write_wait(psio_fileno(f));
        STOP;
    }

done:

    estack_p = object_exec;
    estack_cnt = 1;
    estack_ob1 = quitop;
    JUMP_NEW;
}


int
handle_error_cont(ee) /* errkey,execee */
    register struct execution_environment *ee;
{
    register struct object *errkey;
    register struct object *execee;
    register struct object *ret;
    register int bkpt;
    register int estack_space;
    struct object obj;

    /* Steps to handling an error: */
    /* 0: see if there is an error breakpoint */
    /* 1: lookup errkey in errordict */
    /* 2: if step 1 success, execute it, with execee on the stack, else */
    /* 3: push execee, errkey on stack and execute defaulterroraction_prim */
    /* 4: if step 0 success, push debug_cont as well, then exec obj */

    assert(estack_cnt == 2);
    assert(estack_ob1.type == name_type);

    errkey = &estack_ob1;
    execee = &estack_ob2;

    ret = FindObjectInDict(*errkey, dict_of(ee->errordict));

    bkpt = match_error_bkpt(ee, errkey, &obj);

    if (bkpt)
	estack_space = 4;
    else if (ret != NULL)
	estack_space = 2;
    else
	estack_space = 1;

    if (ee->estack_ptr + estack_space > ee->estack_limit) {
	if (grow_estack(ee, estack_space)) {
	    /* No space for the error handler or breakpoint, so clear them. */
	    ret = NULL;
	    bkpt = FALSE;
	}
	errkey = &estack_ob1;
	execee = &estack_ob2;
    }

    if (ret != NULL) {
        assert(ret->type != magic_variable_type);

        check_ostackoverflow(1);
        ee->ostack_ptr[0] = *execee;
        adj_ostack(1);

        estack_p = object_exec;
        estack_cnt = 1;
        estack_ob1 = *ret;
        object_incref(ret);
    } else {
        check_ostackoverflow(2);
        ee->ostack_ptr[0] = *execee;
        ee->ostack_ptr[1] = *errkey;
        adj_ostack(2);

        /* Maybe should execute the name defaulterroraction? */

        estack_p = object_exec;
        estack_cnt = 1;
        estack_ob1 = standarderroractionop;
    }

    if (bkpt) {
        adj_estack(1);
        estack_p = debug_cont;
	set_boolean_object(&estack_ob1, ee->bindoverride);
        estack_cnt = 1;
	ee->bindoverride = FALSE;

        adj_estack(1);
        estack_p = object_exec;
        estack_cnt = 1;
        estack_ob1 = obj;
        object_incref(&obj);

        disable_breakpoints(ee);
    }

    JUMP_NEW;
}


int
errkeyToErrnum(errkey)
    register struct object *errkey;
{
    register int i;

    for (i = 0; i <= ((int) killprocess_error_code); i++) {
	if (equal_object(errkey, &error_table[i])) {
	    return i;
	}
    }

    return -1;
}


static int
assert_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *op;
    register int    errnum;

    /* boolean errorname => - */

    check_ostackunderflow(2);

    op = ee->ostack_ptr;

    if (op[-1].type != name_type || op[-2].type != boolean_type) {
        declare_error(typecheck);
    }

    if (op[-2].value.boolean) {    /* assertion didn't fail */
        adj_ostack(-2);
        JUMP_OLD;
    }

    errnum = errkeyToErrnum(op - 1);

    if (errnum < 0) {
        declare_error(undefined);
    }

    adj_ostack(-2);

    handle_error(ee, (enum error_type) errnum);
    JUMP_NEW;
}


void
initialize_ps_errors()
{
    register DICT *d;
    register struct object *op;
    struct object eh[4];
    struct object obj;

    define_operator("standarderroraction", standarderroraction_prim);
    define_operator("defaulterroraction", defaulterroraction_prim);
    define_operator("assert", assert_prim);    

    errordictkey = new_name_from_str("errordict");
    dollarerrorkey = new_name_from_str("$error");

    newerrorkey = new_name_from_str("newerror");
    errornamekey = new_name_from_str("errorname");
    commandkey = new_name_from_str("command");
    ostackkey = new_name_from_str("ostack");
    estackkey = new_name_from_str("estack");
    dstackkey = new_name_from_str("dstack");
    messagekey = new_name_from_str("message");

    standarderroractionkey = new_name_from_str("standarderroraction");
    op = FindObjectInDict(standarderroractionkey, system_dictionary);
    assert(op != NULL);
    standarderroractionop = *op;
    assert(standarderroractionop.type == operator_type);

    defaulterroractionkey = new_name_from_str("defaulterroraction");
    op = FindObjectInDict(defaulterroractionkey, system_dictionary);
    assert(op != NULL);
    defaulterroractionop = *op;
    assert(defaulterroractionop.type == operator_type);

    handleerrorkey = new_name_from_str("handleerror");

    stopkey = new_name_from_str("stop");
    op = FindObjectInDict(stopkey, system_dictionary);
    assert(op != NULL);
    stopop = *op;
    assert(stopop.type == operator_type);

    quitkey = new_name_from_str("quit");
    op = FindObjectInDict(quitkey, system_dictionary);
    assert(op != NULL);
    quitop = *op;
    assert(quitop.type == operator_type);

    /* systemdict /handleerror {errordict /handleerror get exec} put */

    eh[0] = errordictkey;
    eh[0].executable = 1;
    eh[1] = handleerrorkey;
    eh[2] = new_name_from_str("get");
    eh[2].executable = 1;
    eh[3] = new_name_from_str("exec");
    eh[3].executable = 1;

    new_composite(NO_POOL, &obj, array_type, 4, (char *) eh);
    obj.executable = 1;
    define_object_in_dictionary(handleerrorkey, obj, system_dictionary,
        (ENTITY *) NULL);

    /* build default errordict */

    d = (DICT *) new_composite(NO_POOL, &defaulterrordict,
        dictionary_type, 400, (char *) NULL);

    define_operator_in_dict(d, "handleerror", handleerror_prim);

#ifndef __STDC__
#define set_error_table(n) \
    error_table[(int) CPPCONCAT(n,_error_code)] = new_name_from_str("n");
#else
#define set_error_table(n) \
    error_table[(int) CPPCONCAT(n,_error_code)] = new_name_from_str(#n);
#endif

/* REMIND: should make error handler executable arrays readonly */

#define errkey(n) {							     \
    set_error_table(n)							     \
    eh[0] = error_table[(int) CPPCONCAT(n,_error_code)];		     \
    eh[1] = standarderroractionop;					     \
    new_composite(NO_POOL, &obj, array_type, 2, (char *) eh);		     \
    obj.executable = TRUE;						     \
    define_object_in_dictionary(error_table[(int) CPPCONCAT(n,_error_code)], \
        obj, d, (ENTITY *) NULL);					     \
}

    errkey(no);
    errkey(accept);
    errkey(dictfull);
    errkey(dictstackoverflow);
    errkey(dictstackunderflow);
    errkey(execstackoverflow);
    errkey(interrupt);
    errkey(invalidaccess);
    errkey(invalidexit);
    errkey(invalidfileaccess);
    errkey(invalidfont);
    errkey(invalidpackage);
    errkey(invalidrestore);
    errkey(ioerror);
    errkey(limitcheck);
    errkey(nocurrentpoint);
    errkey(rangecheck);
    errkey(stackoverflow);
    errkey(stackunderflow);
    errkey(syntaxerror);
    errkey(timeout);
    errkey(typecheck);
    errkey(undefined);
    errkey(undefinedfilename);
    errkey(undefinedresult);
    errkey(unimplemented);
    errkey(unmatchedmark);
    errkey(unregistered);
    errkey(VMerror);
    errkey(killprocess);

#undef errkey
}
