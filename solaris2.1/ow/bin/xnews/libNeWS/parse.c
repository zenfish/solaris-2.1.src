#ident "@(#)parse.c	24.49 91/11/15 LIBNEWS SMI"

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

#include <ctype.h>
#include <sys/errno.h>
#include <memory.h>
#include <math.h>

#include <nucleus/account.h>
#include <NeWS/PostScript.h>
#include <NeWS/encoding.h>

#include "tables.h"


#define MAX_PARSE_BUF_SIZE 3000


#define check_buffer(n) \
    if ((ps->p_currenti+(n)) >= ps->p_bufsize) { \
        ps = expand_p_buffer(ee,(n)); \
        /* REMIND: handle failure */ \
    }

#define trim_buffer \
    if (ps->p_bufsize > MAX_PARSE_BUF_SIZE) { \
        ps = contract_p_buffer(ee); \
        /* REMIND: handle failure */ \
    }

#define copy_to_buffer(c) \
    check_buffer(0); \
    ps->p_buffer[ps->p_currenti++] = (c)

#define copy_to_buffer_nc(c) \
    ps->p_buffer[ps->p_currenti++] = (c)

#define buffer_to_name \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    register int slashes = 0; \
    while (len > 0 && *start == '/') { \
        start++; \
        len--; \
        if (slashes < 2) slashes++; \
    } \
    err = p_buffer_to_name(ee,start,len,slashes,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee, err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_string \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    err = p_buffer_to_string(ee,start,len,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee,err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_image \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    err = p_buffer_to_image(ee,start,len,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee,err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_array \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_arrayi; \
    register int len = ps->p_currenti-ps->p_arrayi; \
    err = p_buffer_to_array(ee,start,len,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee,err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_integer \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    err = p_buffer_to_num(ee,start,len,0,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee,err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_real \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    err = p_buffer_to_num(ee,start,len,1,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee,err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_radix_integer \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    err = p_buffer_to_num(ee,start,len,2,&newobj); \
    if (err != no_error_code) { \
        handle_error(ee,err); \
        JUMP_NEW; \
    } \
}

#define buffer_to_magic_int \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    p_buffer_to_magic_int(ee,start,len,&newobj); \
}

#define buffer_to_magic_float \
{ \
    register unsigned char *start = ps->p_buffer+ps->p_stringi; \
    register int len = ps->p_currenti-ps->p_stringi; \
    p_buffer_to_magic_float(ee,start,len,&newobj); \
}

#define got_object \
    if (ps->p_arrayi > 0) { \
        check_buffer(sizeof(struct object)-1); \
        *((struct object *)(ps->p_buffer+ps->p_stringi)) = newobj; \
        ps->p_currenti = ps->p_stringi += sizeof(struct object); \
        move = 0; \
    } else { \
        assert(ps->p_arrayi == 0 && ps->p_stringi == 0); \
        ps->p_currenti = 0; \
        trim_buffer; \
        estack_p = (psproc) estack_ob2.value.obptr;  \
        estack_cnt = 3; \
        /* estack_ob1 = file; */ \
        estack_ob2 = newobj; \
        set_boolean_object(&estack_ob3,TRUE); \
        JUMP_NEW; \
    }

#define oct_in_buffer(n) \
{ \
    register int len = (n); \
    register unsigned char *start = ps->p_buffer+ps->p_currenti-len; \
    register unsigned char *end = ps->p_buffer+ps->p_currenti; \
    int num = 0; \
    while (start < end) { \
        num = (num << 3) + (*start++ - '0'); \
    } \
    ps->p_currenti -= len; \
    ps->p_buffer[ps->p_currenti++] = num; \
}

#define hex_in_buffer(n) \
{ \
    register int len = (n); \
    register unsigned char *start = ps->p_buffer+ps->p_currenti-len; \
    register unsigned char *end = ps->p_buffer+ps->p_currenti; \
    register int num = 0; \
    while (start < end) { \
        if (*start >= '0' && *start <= '9') \
            num = (num << 4) + (*start++ - '0'); \
        else if (*start >= 'a' && *start <= 'f') \
            num = (num << 4) + (*start++ - 'a' + 10); \
        else \
            num = (num << 4) + (*start++ - 'A' + 10); \
    } \
    ps->p_currenti -= len; \
    ps->p_buffer[ps->p_currenti++] = num; \
}

#define pf_getc(c,bogus_label)						\
    psio_pgetc(f, c,							\
        /* This code gets run right after the buffer is filled */	\
        if (psio_error(f)) {						\
            estack_ob4 = estack_ob1;					\
            object_incref(&estack_ob4);					\
            parse_cleanup(ee);						\
            declare_error(ioerror);					\
        }								\
        if (psio_eof(f)) {						\
            close_file_object(&estack_ob1, TRUE);			\
            c = EOF;							\
            break;							\
        }								\
        /* no error and no eof, let other's have time */		\
        check_estackoverflow(2);					\
        adj_estack(1);							\
        estack_p = flush_stdfile;					\
        estack_cnt = 1;							\
        set_object_from_ref(&estack_ob1, ee->psstdout);			\
        object_incref(&estack_ob1);					\
        if (psio_availinputbytes(f) > 0)				\
            ee->process_state = runnable_process;			\
        else								\
            ee->process_state = file_read_wait(psio_fileno(f));		\
        JUMP_NEW;							\
        bogus_label:)

#define pf_ungetc(ch) \
    (eexecflag ? eexec_ungetc(c,f,(ch)) : psio_ungetc((ch),f))

#define INIT_STATE(ns) \
        ps->p_state = current_state = (ns); \
        current_moves = moves[(ns)]; \
        current_actions = actions[(ns)]

#define RESTORE_STATE(ns) \
        current_state = (ns); \
        current_moves = moves[(ns)]; \
        current_actions = actions[(ns)]

#define CHANGE_STATE(ns) \
    if (current_state != (ns)) { \
        ps->p_state = current_state = (ns); \
        current_moves = moves[(ns)]; \
        current_actions = actions[(ns)]; \
    }

#define case1(tag)	\
	case tag

#define case4(tag)	\
	case1(tag):	\
	case1(tag+1):	\
	case1(tag+2):	\
	case1(tag+3)

#define case16(tag)	\
	case4(tag):	\
	case4(tag+4):	\
	case4(tag+8):	\
	case4(tag+12)

#define case32(tag)	\
	case16(tag):	\
	case16(tag+16)

#define chBS	8
#define chTAB	9
#define chLF	10
#define chFF	12
#define chCR	13
#define chSP	32

#define collect_int			1
#define collect_string			2
#define collect_string_length		3
#define collect_IEEEfloat		4
#define collect_syscommon2		5
#define collect_lusercommon		6
#define collect_eusercommon		7
#define collect_IEEEdouble		8
#define collect_boolean			9
#define collect_image_parameter		10
#define collect_image_type_length	11
#define collect_image			12

extern void parse_cleanup(/* ee */);
extern struct parse_state *expand_p_buffer(/* ee, n */);
extern struct parse_state *contract_p_buffer(/* ee */);

extern enum error_type p_buffer_to_name(/* ee,start,len,slashes,newobj */);
extern enum error_type p_buffer_to_string(/* ee,start,len,newobj */);
extern enum error_type p_buffer_to_image(/* ee,start,len,newobj */);
extern enum error_type p_buffer_to_array(/* ee,start,len,newobj */);
extern enum error_type p_buffer_to_num(/* ee,start,len,kind,newobj */);
extern void p_buffer_to_magic_int(/* ee,start,len,newobj */);
extern void p_buffer_to_magic_float(/* ee,start,len,newobj */);
extern void p_get_usercommon(/* c,i,newobj */);
extern void p_get_syscommon(/* ee,i,newobj */);

extern int flush_stdfile();

/*
 * Try to parse an object from file,
 * jump to done_proc when done.
 */

int
psparse_token(ee)
    struct execution_environment *ee;
{
    register struct parse_state *ps = ee->ps;
    register struct corpus *c = corpus_of(estack_ob1);
    register PSFILE *f = c->corpus.file.inbuf;
    int current_state;
    unsigned char *current_moves;
    unsigned char *current_actions;
    register int ch,ach,action,move,i,eexecflag;
    struct object newobj;
    register enum error_type err;

    if (estack_cnt == 2) {
        /* Initialize parser state */

        if (ps == NULL) {
            ps = (struct parse_state *) palloc(ee->private_pool,
                sizeof(struct parse_state));

            if (ps == NULL) {
                declare_error(VMerror);
            }

            memset((char *) ps, 0, sizeof(struct parse_state));

            MA_create(interpreter_family, parse_buffer,
                sizeof(struct parse_state));

            ps->p_bufsize = INIT_PARSE_BUF_SIZE;

            ee->ps = ps;
        }

        assert(sizeof(ps->p_arrayi) == sizeof(long));

        estack_cnt = 4;
        clear_object(&estack_ob3);
        clear_object(&estack_ob4);

        INIT_STATE(0);

        ps->p_arrayi = ps->p_stringi = ps->p_currenti = 0;
    } else {
        RESTORE_STATE(ps->p_state);
    }

    /* Parsing is by finite state machine. Tables are indexed by
     * state and input character. Result is an action and a move
     * (or new state). Parsing continues until an action terminates
     * it (by jumping to done_proc). Syntax errors are reported
     * by pushing the file object on the operand stack and then
     * declaring a syntax_error. stringi marks the start of the
     * current string, arrayi the start of the current array.
     */

    eexecflag = is_file_type(c->corpus.file.xstr.type);

    if (f == 0) {
	if (eexecflag)
	    goto handle_EOF;
        estack_ob4 = estack_ob1;
        object_incref(&estack_ob4);
        parse_cleanup(ee);
	declare_error(invalidaccess);
    }

    if (psio_error(f)) {
        estack_ob4 = estack_ob1;
        object_incref(&estack_ob4);
        parse_cleanup(ee);
        declare_error(ioerror);
    }

    while (1) {
        if (current_state == 10) {

            assert(ps->p_count > 0);

            check_buffer(ps->p_count-1);

            while (ps->p_count > 0) {
                pf_getc(ch, bogus_label_2);
                if (ch == EOF)
                    break;
		if (eexecflag && (ch = eexec_parse(c, ch)) < 0) {
		    /* hex-mode and need another digit */
		    continue;
		}
                copy_to_buffer_nc(ch);
                ps->p_count--;
            }

            if (ch == EOF)
                ach = chEOF;
            else if (ch < 128)
                ach = ch;
            else
                ach = chMAGIC;

            move = current_moves[ach];
            action = current_actions[ach];
        } else {
            pf_getc(ch, bogus_label_1);

            /* Tables are compressed: all characters < 128
             * stand for themselves, all characters >= 128
             * are magic and go through chMAGIC. EOF is handled
             * as the character chEOF.
             */

            if (ch == EOF)
                ach = chEOF;
            else {
		if (eexecflag && (ch = eexec_parse(c, ch)) < 0) {
		    /* hex-mode and need another digit */
		    continue;
		}
		if (ch < 128)
		    ach = ch;
		else
		    ach = chMAGIC;
	    }

            move = current_moves[ach];
            action = current_actions[ach];
        }

        switch (action) {
        case 0: /* NOP */
            break;
        case 1: /* Handle EOF */
handle_EOF:
            if (ps->p_arrayi > 0) {
                /* syntax_error - eof before } */
                estack_ob4 = estack_ob1;
                object_incref(&estack_ob4);
                parse_cleanup(ee);
                declare_error(syntaxerror);
            }

            trim_buffer;

            estack_p = (psproc) estack_ob2.value.obptr; 
            estack_cnt = 3;
            /* estack_ob1 = file; */
            clear_object(&estack_ob2);
            set_boolean_object(&estack_ob3,FALSE);
            JUMP_NEW;
        case 2: /* copy ch to buffer, convert buffer to name object */
            copy_to_buffer(ch);
            buffer_to_name;
            got_object;
            break;
        case 3: /* copy ch to buffer */
            copy_to_buffer(ch);
            break;
        case 4: /* convert buffer to name object */
            buffer_to_name;
            got_object;
            break;
        case 5: /* ungetc, convert buffer to name object */
            pf_ungetc(ch);
            buffer_to_name;
            got_object;
            break;
        case 6: /* clear paren count */
            ps->p_count = 0;
            break;
        case 7: /* handle syntax error */
            copy_to_buffer(ch);
            buffer_to_string;
            estack_ob4 = newobj;
            parse_cleanup(ee);
            declare_error(syntaxerror);
        case 8: /* handle ( in string */
            copy_to_buffer(ch);
            ps->p_count++;
            break;
        case 9: /* handle ) in string */
            if (ps->p_count-- > 0) {
                copy_to_buffer(ch);
            } else {
                buffer_to_string;
                got_object;
            }
            break;
        case 10: /* initial string escape handler */
       /* REDBOOK COMPLIANCE: string escapes in strings handled incorrectly */
#ifdef SNOT
            if (psio_isstringfile(f)) {
                copy_to_buffer(ch);
                move = 3;
            }
#endif
            break;
        case 11: /* handle string escape */
            switch (ch) {
            case 'b': copy_to_buffer(chBS);  break;
            case 'f': copy_to_buffer(chFF);  break;
            case 'n': copy_to_buffer(chLF);  break;
            case 'r': copy_to_buffer(chCR);  break;
            case 't': copy_to_buffer(chTAB); break;
            default:  copy_to_buffer(ch);    break;
            }
            break;
        case 12: /* ungetc, convert state-4 octal characters from buffer, delete, copy */
            pf_ungetc(ch);
            oct_in_buffer(current_state-4);
            break;
        case 13: /* convert state-4 octal characters from buffer, delete, copy */
            oct_in_buffer(current_state-4);
            break;
        case 14: /* copy, convert 3 octal characters from buffer, delete, copy */
            copy_to_buffer(ch);
            oct_in_buffer(3);
            break;
        case 15: /* convert buffer to string object */
            buffer_to_string;
            got_object;
            break;
        case 16: /* copy, convert 2 hex characters from buffer, delete, copy */
            copy_to_buffer(ch);
            hex_in_buffer(2);
            break;
        case 17: /* ungetc, copy '0', convert hex chrs, delete, copy */
            pf_ungetc(ch);
            copy_to_buffer('0');
            hex_in_buffer(2);
            break;
        case 18: /* start array */
            check_buffer(sizeof(long)-1);
            *((long *)(ps->p_buffer+ps->p_currenti)) = ps->p_arrayi;
            ps->p_arrayi = ps->p_stringi = ps->p_currenti += sizeof(long); 
            break;
        case 19: /* finish array */
            if (ps->p_arrayi > 0) {
                buffer_to_array;
                ps->p_stringi = ps->p_currenti = ps->p_arrayi - sizeof(long);
                ps->p_arrayi = *((long *)(ps->p_buffer+ps->p_currenti));
                got_object;
            } else {
                copy_to_buffer(ch);
                buffer_to_string;
                estack_ob4 = newobj;
                parse_cleanup(ee);
                declare_error(syntaxerror);
            }
            break;
        case 20: /* ungetc */
            pf_ungetc(ch);
            break;
        case 21: /* init magic token */
            ps->p_magic = ch;
            switch (ch) {
            case16(enc_int):
                ps->p_count = ((ch & 0x03) + 1);
                ps->p_action = collect_int;
                break;
            case16(enc_short_string):
                ps->p_count = (ch & 0x0f);
                if (ps->p_count <= 0) {
                    buffer_to_string;
                    got_object;
                } else {
                    ps->p_action = collect_string;
                }
                break;
            case4(enc_string):
                ps->p_count = (ch & 0x03) + 1;
                ps->p_action = collect_string_length;
                break;
            case1(enc_IEEEfloat):
                ps->p_count = 4;
                ps->p_action = collect_IEEEfloat;
                break;
            case1(enc_IEEEdouble):
                ps->p_count = 8;
                ps->p_action = collect_IEEEdouble;
                break;
            case1(enc_syscommon2):
                ps->p_count = 1;
                ps->p_action = collect_syscommon2;
                break;
            case4(enc_lusercommon):
                ps->p_count = 1;
                ps->p_action = collect_lusercommon;
                break;
            case1(enc_eusercommon):
                ps->p_count = 2;
                ps->p_action = collect_eusercommon;
                break;
            case1(enc_boolean):
                ps->p_count = 1;
                ps->p_action = collect_boolean;
                break;
            case1(enc_image):
                ps->p_count = 1;
                ps->p_action = collect_image_parameter;
                break;
            case32(enc_syscommon):
                i = ch - enc_syscommon;
                p_get_syscommon(ee,i,&newobj);
                got_object;
                break;
            case32(enc_usercommon):
                i = ch - enc_usercommon;
                p_get_usercommon(c,i,&newobj);
                got_object;
                break;
            default:
                copy_to_buffer(ch);
                buffer_to_string;
                estack_ob4 = newobj;
                parse_cleanup(ee);
                declare_error(syntaxerror);
            }
            break;
        case 22: /* copy magic token */
            assert(ps->p_count == 0);
            switch (ps->p_action) {
            case collect_int:
                buffer_to_magic_int;
                got_object;
                break;
            case collect_string:
                buffer_to_string;
                got_object;
                break;
            case collect_string_length:
                i = ps->p_stringi;
                while (i < ps->p_currenti) {
                    ps->p_count = (ps->p_count << 8) + ps->p_buffer[i];
                    i++;
                }
                ps->p_currenti = ps->p_stringi;
                if (ps->p_count == 0) {
                    buffer_to_string;
                    got_object;
                } else if (ps->p_count < 0) {
                    set_integer_object(&estack_ob4, ps->p_count);
                    parse_cleanup(ee);
                    declare_error(rangecheck);
                } else {
                    ps->p_action = collect_string;
                }
                break;
            case collect_IEEEfloat:
                buffer_to_magic_float;
                got_object;
                break;
            case collect_IEEEdouble:
                buffer_to_magic_float;
                got_object;
                break;
            case collect_syscommon2:
                assert(ps->p_stringi+1 == ps->p_currenti);
                i = ps->p_buffer[ps->p_stringi] + 32;
                ps->p_currenti = ps->p_stringi;
                p_get_syscommon(ee,i,&newobj);
                got_object;
                break;
            case collect_lusercommon:
                assert(ps->p_stringi+1 == ps->p_currenti);
                i = ((ps->p_magic - enc_lusercommon) << 8)
                    + ps->p_buffer[ps->p_stringi] + 32;
                ps->p_currenti = ps->p_stringi;
                p_get_usercommon(c,i,&newobj);
                got_object;
                break;
            case collect_eusercommon:
                assert(ps->p_stringi+2 == ps->p_currenti);
                i = ((ps->p_buffer[ps->p_stringi] + 4) << 8)
                    + ps->p_buffer[ps->p_stringi+1] + 32;
                ps->p_currenti = ps->p_stringi;
                p_get_usercommon(c,i,&newobj);
                got_object;
                break;
            case collect_boolean:
                assert(ps->p_stringi+1 == ps->p_currenti);
                i = (ps->p_buffer[ps->p_stringi] ? 1 : 0);
                set_boolean_object(&newobj, i);
                got_object;
                break;
            case collect_image_parameter:
                assert((ps->p_buffer[ps->p_stringi] & 0xf0) == 0);
                i = ((int)(ps->p_buffer[ps->p_stringi] & 0x0c)) >> 2;
                ps->p_count += i+1;
                i = ps->p_buffer[ps->p_stringi] & 0x03;
                ps->p_count += i+1;
                ps->p_action = collect_image_type_length;
                break;
            case collect_image_type_length:
                assert((ps->p_buffer[ps->p_stringi] & 0xf0) == 0);
                i = ps->p_buffer[ps->p_stringi] & 0x03;
                i = ps->p_currenti - (i+1);
                while (i < ps->p_currenti) {
                    ps->p_count = (ps->p_count << 8) + ps->p_buffer[i];
                    i++;
                }
                if (ps->p_count == 0) {
                    buffer_to_image;
                    got_object;
                } else if (ps->p_count < 0) {
                    set_integer_object(&estack_ob4, ps->p_count);
                    parse_cleanup(ee);
                    declare_error(rangecheck);
                } else {
                    ps->p_action = collect_image;
                }
                break;
            case collect_image:
                buffer_to_image;
                got_object;
                break;
            }
            break;
        case 23: /* convert buffer to integer object */
            buffer_to_integer;
            got_object;
            break;
        case 24: /* convert buffer to real object */
            buffer_to_real;
            got_object;
            break;
        case 25: /* convert buffer to radix integer object */
            buffer_to_radix_integer;
            got_object;
            break;
        case 26: /* ungetc, convert buffer to integer object */
            pf_ungetc(ch);
            buffer_to_integer;
            got_object;
            break;
        case 27: /* ungetc, convert buffer to real object */
            pf_ungetc(ch);
            buffer_to_real;
            got_object;
            break;
        case 28: /* ungetc, convert buffer to radix integer object */
            pf_ungetc(ch);
            buffer_to_radix_integer;
            got_object;
            break;
        default:
            break;
        }

        CHANGE_STATE(move);
    }
}


void
psparse_token_decode(src,dst)
    register struct estack_ent *src;
    register struct object *dst;
{
  switch (src->cnt) {
  case 4:
    dst[4] = src->ob4;
    object_incref(dst+4);
  case 3:
    dst[3] = src->ob3;
    object_incref(dst+3);
  case 2:
    clear_object(dst+2);
    dst[2].type = operator_type;
    dst[2].value.def = (struct operator_def *)
        operator_def_from_function(src->ob2.value.obptr);
    dst[2].executable = 1;
  case 1:
    dst[1] = src->ob1;
    object_incref(dst+1);
  }
}


#define RETURN_OK \
    return no_error_code


#ifndef __STDC__

#define RETURN_ERROR(error) \
    parse_cleanup(ee); \
    return error/**/_error_code;

#else

#define RETURN_ERROR(error) \
    parse_cleanup(ee); \
    return error##_error_code;

#endif


static enum error_type
p_buffer_to_name(ee,start,len,slashes,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register int slashes;
    register struct object *newobj;
{
    struct parse_state *ps = ee->ps;
    register struct lookup_return *ret;
    struct lookup_return r;

    if (len == 0) {
        assert(slashes > 0);
        start -= slashes;
        len += slashes;
        *newobj = new_name_from_buf(NULL, 0);
        RETURN_OK;
    }

    if (len > MAX_NAME_LEN) {
        start -= slashes;
        len += slashes;
        new_composite(current_pool, &estack_ob4, string_type, len, (char *)start);
        RETURN_ERROR(limitcheck);
    }

    *newobj = new_name_from_buf((char *)start, len);

    if (slashes == 1) {
        RETURN_OK;
    }

    if (slashes == 0) {
        newobj->executable = TRUE;
        if (ps->p_arrayi == 0
            || ee->autobind == 0
                || estack_ob2.value.obptr != (void *) file_exec_done) {
            /* don't try autobind */
            RETURN_OK;
        }
    }

    /* Lookup the object */

    ret = find_obj_in_dictstack(ee, newobj, &r);

    if (ret != NULL) {
        if (slashes == 0 && ret->val->type == operator_type) {
            *newobj = *ret->val;
        } else if (slashes == 2) {
            if (ret->val->type == magic_variable_type) {
                register ENTITY *e;
                register enum error_type err;

                e = entity_addr(ret->dsent->dict);

                err = get_magic_variable(ee, e, ret->val, newobj);

                if (err != no_error_code) {
                    estack_ob4 = *newobj;
                    parse_cleanup(ee);
                    return err;
                }
            } else {
                object_incref(ret->val);
                *newobj = *ret->val;
            }
        }

        RETURN_OK;
    } else if (slashes == 2) {
        /* had //name but couldn't find name */
        estack_ob4 = *newobj;
        RETURN_ERROR(undefined);
    }

    RETURN_OK;
}


static enum error_type
p_buffer_to_string(ee,start,len,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register struct object *newobj;
{
    struct corpus *c;

    if (len > MAX_STRING_LENGTH) {
        RETURN_ERROR(rangecheck);
    }

    c = new_composite(current_pool, newobj, string_type, len, (char *)start);
    if (c == NULL) {
        RETURN_ERROR(VMerror);
    }

    RETURN_OK;
}


static enum error_type
p_buffer_to_image(ee,start,len,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register struct object *newobj;
{
    RETURN_ERROR(undefined);
}


static enum error_type
p_buffer_to_array(ee,start,len,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register struct object *newobj;
{
    /* BUG: p_buffer_to_array does not handle VMerror */

    if (len > MAX_ARRAY_LENGTH) {
        RETURN_ERROR(rangecheck);
    }

    *newobj = make_executable_array((struct object *) start,
        len / sizeof(struct object), ee->packedarrays);

    newobj->executable = TRUE;

    RETURN_OK;
}


static enum error_type
p_buffer_to_num(ee,start,len,kind,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register int kind;
    register struct object *newobj;
{
    register unsigned char *s = start;
    register int l = len;

    switch (kind) {
    case 0: /* integer */
        {
            register int i_num = 0;
            register int i_sign;

            /* Get the sign */

            i_sign = 1;
            if (*s == '-' || *s == '+') {
                i_sign = (*s == '-' ? -1 : 1);
                s++;
                l--;
            }

            /* Get the body */

            while (l > 0) {
                register int i_ch = *s;
                register int i_val;

                i_val = i_ch - '0';

                /* Look for overflow */

                if (i_sign > 0) {
                    if ((i_num == 214748364 && i_val > 7) || i_num > 214748364)
                        return p_buffer_to_num(ee,start,len,1,newobj);
                } else {
                    if ((-214748364 == i_num && i_val > 8) || -214748364 > i_num)
                        return p_buffer_to_num(ee,start,len,1,newobj);
                }

                i_num = (i_num * 10) + (i_val * i_sign);

                s++;
                l--;
            }

            set_integer_object(newobj, i_num);

            RETURN_OK;
        }
    case 1: /* real */
        {
            register int sign;
            register double num;
            register int sawdot;
            register double mul;
            register int e_num;
            register int temp_int;

            /* Get the sign */

            sign = 1;
            if (l > 0 && (*s == '-' || *s == '+')) {
                if (*s == '-') sign = -1;
                s++;
                l--;
            }

            /* Get the body */

            num = 0.0;
            sawdot = FALSE;
            mul = 10.0;
            while (l > 0) {
                register int ch = *s;

                s++;
                l--;

                if ('0' <= ch && ch <= '9') {
                    register int val = ch - '0';

                    if (!sawdot) {
                        num = (num * 10) + (val * sign);
                    } else {
                        num = num + (val * sign * mul);
                        mul = mul * 0.1;
                    }
                } else if (ch == '.') {
                    sawdot = TRUE;
                    mul = 0.1;
                } else if (ch == 'e' || ch == 'E') {
                    break;
                }
            }

            /* Get the exp. sign */

            sign = 1;
            if (l > 0 && (*s == '-' || *s == '+')) {
                if (*s == '-') sign = -1;
                s++;
                l--;
            }

            /* Get the exp. body */

            e_num = 0;
            while (l > 0) {
                register int ch = *s;
                register int val = ch - '0';

                if (e_num >= 214748364) {
                    if (sign > 0) {
                        set_real_object(newobj, HUGE);
                    } else {
                        set_real_object(newobj, 0.0);
                    }
                    RETURN_OK;
                }

                e_num = (e_num * 10) + val;

                s++;
                l--;
            }

            /* Combine num and sign and e_num into a number */

            if (e_num < 10) {
                register int emul = 1;
                while (e_num-- > 0) emul *= 10;
                if (sign > 0)
                    num *= (float) emul;
                else
                    num /= (float) emul;
            } else {
                double demul = 1;
                while (e_num-- > 0) demul *= 10;
                if (sign > 0)
                    num *= demul;
                else
                    num /= demul;
            }

            set_real_object(newobj, num);

            RETURN_OK;
        }
    case 2: /* radix */
        {
            register int rad_base = 0;
            register int rad_num = 0;

            while (*s != '#') {
                rad_base = (rad_base * 10) + (*s - '0');
                if (rad_base > 36)
                    return p_buffer_to_name(ee,start,len,0,newobj);
                s++;
                l--;
            }

            if (rad_base < 2)
                return p_buffer_to_name(ee,start,len,0,newobj);

            s++;
            l--;

            while (l > 0) {
                register int rad_ch = *s;
                register int rad_val;

                if ('0' <= rad_ch && rad_ch <= '9')
                    rad_val = rad_ch - '0';
                else if ('a' <= rad_ch && rad_ch <= 'z')
                    rad_val = rad_ch - 'a' + 10;
                else if ('A' <= rad_ch && rad_ch <= 'Z')
                    rad_val = rad_ch - 'A' + 10;
                else
                    return p_buffer_to_name(ee,start,len,0,newobj);

                if (rad_val >= rad_base)
                    return p_buffer_to_name(ee,start,len,0,newobj);

                rad_num = (rad_num * rad_base) + rad_val;

                s++;
                l--;
            }

            set_integer_object(newobj, rad_num);

            RETURN_OK;
        }
    }

    /* failed as num, try name */

    return p_buffer_to_name(ee,start,len,0,newobj);
}



static void
p_buffer_to_magic_int(ee,start,len,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register struct object *newobj;
{
    struct parse_state *ps = ee->ps;
    register int right;
    register int val;

    assert(len >= 1 && len <= 4);

    /* right is number of bytes to the right of the binary point */

    right = (ps->p_magic >> 2) & 0x03;

    if (*((char *)start) >= 0) {
        val = 0;
    } else {
        val = -1;
    }

    switch (len) {
    case 4: val = (val << 8) | (*start++);
    case 3: val = (val << 8) | (*start++);
    case 2: val = (val << 8) | (*start++);
    case 1: val = (val << 8) | (*start);
    }

    if (right == 0) {
        set_integer_object(newobj, val);
        return;
    }

    set_typed_object(newobj, real_type);
    newobj->value.real = ((double) val) / (1 << (8 * right));
}


static void
p_buffer_to_magic_float(ee,start,len,newobj)
    register struct execution_environment *ee;
    register unsigned char *start;
    register int len;
    register struct object *newobj;
{
    assert(len == 4 || len == 8);
    assert(sizeof(long) == 4);
    assert(sizeof(float) == 4);
    assert(sizeof(double) == 8);

    set_typed_object(newobj, real_type);

    if (len == 4) {
        union ltof {
            long l;
            float f;
        } ltof;

        ltof.l = (start[0] << 24)
            | (start[1] << 16)
                | (start[2] << 8)
                    | start[3];

        newobj->value.real = ltof.f;
    } else {
        union ltod {
            long l[2];
            double d;
        } ltod;

        ltod.l[0] = (start[0] << 24)
            | (start[1] << 16)
                | (start[2] << 8)
                    | start[3];

        ltod.l[1] = (start[4] << 24)
            | (start[5] << 16)
                | (start[6] << 8)
                    | start[7];

        newobj->value.real = ltod.d;
    }
}


static void
p_get_syscommon(ee,i,newobj)
    register struct execution_environment *ee;
    register int i;
    register struct object *newobj;
{
    struct parse_state *ps = ee->ps;
    register struct lookup_return *ret;
    struct lookup_return r;

    /*
     * The table is filled with executable names.
     */
    assert(i >= 0 && i < (256+32));
    *newobj = syscommon_vec[i];
    object_incref(newobj);	/* XXX should be no-op */

    /*
     * REMINDJDN
     * I picked this up from p_buffer_to_name() but I think
     * the file_exec_done test below might be bogus (too restrictive).
     *
     * If this object is an executable name then check to see
     * if we should autobind it.
     */
    if (!(newobj->type == name_type && newobj->executable)
	|| ps->p_arrayi == 0
        || ee->autobind == 0
            || estack_ob2.value.obptr != (void *) file_exec_done) {
        /* don't try autobind */
        return;
    }

    ret = find_obj_in_dictstack(ee, newobj, &r);

    if (ret != NULL) {
        if (ret->val->type == operator_type) {
            *newobj = *ret->val;
	}
    }
}


static void
p_get_usercommon(c,i,newobj)
    register struct corpus *c;
    register int i;
    register struct object *newobj;
{
    if (i >= 0 && i < c->corpus.file.ntok) {
        *newobj = c->corpus.file.tok[i];
        object_incref(newobj);
    } else {
        clear_object(newobj);
    }
}


void
parse_cleanup(ee)
    register struct execution_environment *ee;
{
    struct parse_state *ps = ee->ps;
    register struct object *obptr;
    register struct object *lastobptr;

    if (ps == NULL)
        return;

    assert(sizeof(ps->p_arrayi) == sizeof(long));

    /* cleanup buffer and decref every object in it */

    while (ps->p_arrayi > 0) {
        obptr = (struct object *) (ps->p_buffer+ps->p_arrayi);
        lastobptr = (struct object *) (ps->p_buffer+ps->p_stringi);

        while (obptr < lastobptr) {
            object_decref(obptr);
            obptr++;
        }

        ps->p_stringi = (ps->p_arrayi - sizeof(long));
	ps->p_arrayi = *((long *) (ps->p_buffer+ps->p_stringi));
    }

    ps->p_currenti = 0;
    assert(ps->p_stringi == 0);
    assert(ps->p_arrayi == 0);

    trim_buffer;
}


static struct parse_state *
expand_p_buffer(ee, n)
    register struct execution_environment *ee;
    register int n;
{
    struct parse_state *ps = ee->ps;
    register int new_bufsize;
    register int new_size;

    new_bufsize = (ps->p_currenti+n) * 3 / 2;

    new_size = sizeof(struct parse_state) - INIT_PARSE_BUF_SIZE 
        + new_bufsize;

    ps = (struct parse_state *) prealloc((void *) ps, new_size);
    if (ps == NULL)
        return NULL;

    MA_adjust(interpreter_family, parse_buffer,
        new_bufsize-ps->p_bufsize);

    ps->p_bufsize = new_bufsize;

    ee->ps = ps;

    return ps;
}


static struct parse_state *
contract_p_buffer(ee)
    register struct execution_environment *ee;
{
    struct parse_state *ps = ee->ps;
    register int new_bufsize;
    register int new_size;

    assert(ps->p_currenti == 0);

    new_bufsize = MAX_PARSE_BUF_SIZE;

    new_size = sizeof(struct parse_state) - INIT_PARSE_BUF_SIZE 
        + new_bufsize;

    ps = (struct parse_state *) prealloc((void *) ps, new_size);

    if (ps == NULL)
        return NULL;

    MA_adjust(interpreter_family, parse_buffer,
        new_bufsize-ps->p_bufsize);

    ps->p_bufsize = new_bufsize;

    ee->ps = ps;

    return ps;
}


enum error_type
conv_str_to_num(ee, type, ob)
    register struct execution_environment *ee;
    register enum type type;
    register struct object *ob;
{
    struct parse_state *ps = ee->ps;
    register struct corpus *c;
    register unsigned char *s;
    register int n;
    register int state;
    register int ch;
    register int ach;
    register int move;
    register int action;
    struct object newobj;
    register unsigned char *start;
    register int len;
    register enum error_type err;

    assert(is_string_type(ob->type));
    assert(type == integer_type || type == real_type);

    c = corpus_of(*ob);
    s = c->corpus.string.chars + ob->value.substring.start;
    n = ob->value.substring.length;

    /* Initialize the finite state parser */

    state = 0;
    ps->p_arrayi = ps->p_stringi = ps->p_currenti = 0;

    /* Run the finite state parser */

    while (TRUE) {
        if (n <= 0) {
            ach = chEOF;
            ch = EOF;
        } else if (*s >= 128) {
            ach = chMAGIC;
            ch = *s++;
            n--;
        } else {
            ach = ch = *s++;
            n--;
        }

        move = moves[state][ach];
        action = actions[state][ach];

        switch (action) {
        case 0: /* NOP */
            break;
        case 3: /* copy ch to buffer */
            copy_to_buffer(ch);
            break;
        case 20: /* ungetc */
            s--;
            n++;
            break;
        case 23: /* convert buffer to integer object */
            start = ps->p_buffer+ps->p_stringi;
            len = ps->p_currenti-ps->p_stringi;
            err = p_buffer_to_num(ee,start,len,0,&newobj);
            goto done;
        case 24: /* convert buffer to real object */
            start = ps->p_buffer+ps->p_stringi;
            len = ps->p_currenti-ps->p_stringi;
            err = p_buffer_to_num(ee,start,len,1,&newobj);
            goto done;
        case 25: /* convert buffer to radix integer object */
            start = ps->p_buffer+ps->p_stringi;
            len = ps->p_currenti-ps->p_stringi;
            err = p_buffer_to_num(ee,start,len,2,&newobj);
            goto done;
        case 1: /* Handle EOF */
        case 7: /* handle syntax error */
        case 26: /* ungetc, convert buffer to integer object */
        case 27: /* ungetc, convert buffer to real object */
        case 28: /* ungetc, convert buffer to radix integer object */
        default:
            err = syntaxerror_error_code;
            goto done;
        }

        state = move;
    }

done:

    parse_cleanup(ee);

    if (err != no_error_code)
        return err;

    /* If tail of buffer is bogus, we catch it here */
    /* Example is: (123 xyz) cvi -> should fail! */

    while (n > 0) {
        switch (*s) {
        case chSP:
        case chTAB:
        case chLF:
        case chCR:
        case chFF:
            break;
        default:
            return syntaxerror_error_code;
        }

        s++;
        n--;
    }

    /* Convert the type of newobj to be that of type */

    switch ((((unsigned) type) << 6) + ((unsigned) newobj.type)) {

    case tp(integer_type,integer_type):
        /* nothing */
        break;

    case tp(integer_type,real_type):
        set_integer_object(&newobj, newobj.value.real);
        break;

    case tp(real_type,integer_type):
        set_real_object(&newobj, newobj.value.integer);
        break;

    case tp(real_type,real_type):
        /* nothing */
        break;

    default:
        return syntaxerror_error_code;
    }

    *ob = newobj;

    return no_error_code;
}
