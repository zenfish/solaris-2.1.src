#ifndef _LIBNEWS_OBJECTEXEC_H
#define _LIBNEWS_OBJECTEXEC_H

#ident "@(#)objectexec.h	24.10 91/07/06 LIBNEWS SMI"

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

extern struct object unpacked_objects[UNPACKED_OBJECT_TBLSIZE];
extern psproc object_exec_type_table[maximum_type];
extern struct object get_name_from_buf();

/*
 * All these macros assume the estack_ptr is pointing at the
 * currently executing primitive.
 *
 * The args for the macros are:
 *    obj = pointer to object to be executed
 *    transfer_ref = boolean indicating if ref will be transfered
 *    preserve = boolean indicating if it should preserve the current
 *               estack entry
 *    nounbind = boolean indicating if bindoveride should be ignored.
 *
 * Be careful if obj is a pointer into the execution stack.
 * 
 */

/* INPUTSTREAM - object came from executing an input stream (array or file) */
/* OBJECT - object execution is by explicit request */


#define OBJECT_EXEC(obj, transfer_ref, preserve, ostackoverflowcheck) {	\
    if ((obj)->executable) {						\
        if ((obj)->type == operator_type) {				\
            if (preserve) {						\
                adj_estack(1);						\
            }								\
            estack_p = (obj)->value.def->function;			\
            estack_cnt = 1;						\
            estack_ob1 = *(obj);					\
            JUMP_NEW;							\
        } else if (object_exec_type_table[(obj)->type] != NULL) {	\
            if (preserve) {						\
                adj_estack(1);						\
            }								\
            estack_p = object_exec_type_table[(obj)->type];		\
            estack_cnt = 1;						\
            estack_ob1 = *(obj);					\
            if (!transfer_ref) {					\
                object_incref(obj);					\
            }								\
            JUMP_NEW;							\
        } else if ((obj)->type == null_type) {				\
            if (preserve) {						\
                JUMP_NEW;						\
            } else {							\
                JUMP_OLD;						\
            }								\
        } else if ((obj)->type == magic_variable_type) {		\
            assert(/* can't execute mv without its magic dict */ FALSE);\
            declare_error(unregistered);				\
        }								\
    }									\
									\
    /* cannot execute, just push it on operand stack */			\
									\
    if (ostackoverflowcheck) {						\
        check_ostackoverflow(1);					\
    }									\
    ee->ostack_ptr[0] = *(obj);						\
    adj_ostack(1);							\
    if (!transfer_ref) {						\
        object_incref(obj);						\
    }									\
    if (preserve) {							\
        JUMP_NEW;							\
    } else {								\
        JUMP_OLD;							\
    }									\
}

#define INPUTSTREAM_EXEC(obj, transfer_ref, preserve, nounbind, osofc) {\
    if ((obj)->executable) switch ((obj)->type) {			\
    case operator_type:							\
        if (preserve) {							\
            adj_estack(1);						\
        }								\
        if (nounbind || ee->bindoverride == FALSE) {			\
            estack_p = (obj)->value.def->function;			\
            estack_ob1 = *(obj);			       		\
            estack_cnt = 1;						\
        } else {							\
            estack_ob1 = get_name_from_buf(				\
                (char *) (obj)->value.def->name->name,			\
                    (obj)->value.def->name->namelen);			\
            estack_ob1.executable = TRUE;				\
            estack_p = name_exec;					\
            estack_cnt = 1;						\
        }								\
        JUMP_NEW;							\
    CaseStringType:							\
    CaseFileType:							\
        if (!transfer_ref) {						\
            object_incref(obj);						\
        }								\
    case name_type:							\
        if (preserve) {							\
            adj_estack(1);						\
        }								\
        estack_p = object_exec_type_table[(obj)->type];			\
        estack_cnt = 1;							\
        estack_ob1 = *(obj);						\
        JUMP_NEW;							\
    case null_type:							\
        if (preserve) {							\
            JUMP_NEW;							\
        } else {							\
            JUMP_OLD;							\
        }								\
    }									\
									\
    /* Not something we can execute, push on operand stack */		\
									\
    if (osofc) {							\
        check_ostackoverflow(1);					\
    }									\
    ee->ostack_ptr[0] = *(obj);						\
    adj_ostack(1);							\
    if (!transfer_ref) {						\
        object_incref(obj);						\
    }									\
    if (preserve) {							\
        JUMP_NEW;							\
    } else {								\
        JUMP_OLD;							\
    }									\
 }


#define CHECK_FOR_TIMEOUT {						\
    if (ee->timedout) {							\
        ee->timedout = FALSE;						\
        declare_error(timeout);						\
    }									\
}

#endif /* _LIBNEWS_OBJECTEXEC_H */

