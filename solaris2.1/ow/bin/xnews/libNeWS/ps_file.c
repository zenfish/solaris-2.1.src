#ident "@(#)ps_file.c	24.62 92/02/26 LIBNEWS SMI"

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
#include <errno.h>

#include <NeWS/PostScript.h>
#include <NeWS/encoding.h>

#include "objectexec.h"

#define SIZE_SYSCOMMON_VEC 32+256
struct object   syscommon_vec[SIZE_SYSCOMMON_VEC];

extern char *strncpy();

#define EEXEC_C1	52845
#define EEXEC_C2	22719
#define EEXEC_R		55665

#define EEXEC_BIN	0
#define EEXEC_HEX	1
#define EEXEC_BIN_UNGET	2
#define EEXEC_HEX_UNGET	3

#define hextobin(ch)	(isdigit(ch) ? ((ch) - '0')			\
				     : (islower(ch) ? ((ch) - 'a' + 10)	\
						    : ((ch) - 'A' + 10)))

#define pf_getc(ob,f,c,bogus_label)					\
    psio_pgetc(f,c,							\
        /* This code gets run right after the buffer is filled */	\
        if (psio_error(f)) {						\
            declare_error(ioerror);					\
        }								\
        if (psio_eof(f)) {						\
            close_file_object(ob,TRUE);					\
            c = EOF;							\
            break;							\
        }								\
        /* no error and no eof, let others have time */			\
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
        bogus_label:							\
        )


#define pf_putc(c,f,bogus_label)				\
    psio_pputc(c,f,							\
        /* This code gets run right after the buffer is flushed */	\
        if (psio_error(f)) {						\
            declare_error(ioerror);					\
        }								\
        /* no error, let others have time */				\
        if (psio_availoutputbytes(f) > 0)				\
            ee->process_state = runnable_process;			\
        else								\
            ee->process_state = file_write_wait(psio_fileno(f));	\
        adj_estack(1);							\
        STOP;								\
        bogus_label:							\
        )


int
run_cont(ee)        /* - */
    register struct execution_environment *ee;
{
    JUMP_OLD;
}

static void
current_file(ee, file)
    register struct execution_environment *ee;
    register struct object *file;
{
    register struct estack_ent *es;

    es = ee->estack_ptr;
    while (--es >= ee->estack_base) {
        if (es->p == psparse_token) {
            struct corpus *c;

            c = corpus_of(es->ob1);

            if (!is_string_type(c->corpus.file.xstr.type)) {
                *file = es->ob1;
                file->executable = FALSE;
                return;
            }
        }
    }

    clear_object(file);
}


/*
 * This is a restricted file operator used by pageview.
 */
static int
_file_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *access;
    register struct object *name;
    register char  *access_str;
    register char  *name_str;
    struct object   newobj;
    struct object restricted_open_file();
    char *err_str = NULL;

    check_ostackunderflow(2);

    access = ee->ostack_ptr - 1;
    name = access - 1;

    if (!is_string_type(access->type) || !is_string_type(name->type)) {
        declare_error(typecheck);
    }
    if (is_readable(access) == 0 || is_readable(name) == 0) {
        declare_error(invalidaccess);
    }
    access_str = ((char *) corpus_of(*access)->corpus.string.chars) +
        access->value.substring.start;

    if (access->value.substring.length != 1 ||
        (*access_str != 'r' && *access_str != 'w')) {
        declare_error(invalidfileaccess);
    }
    name_str = ((char *) corpus_of(*name)->corpus.string.chars) +
        name->value.substring.start;

    newobj = restricted_open_file(name_str, name->value.substring.length, 
		access_str, &err_str);

    if (newobj.type == null_type) {
	ee->error_detail = err_str;
        declare_error(undefinedfilename);
    }
    object_decref(access);
    object_decref(name);

    *name = newobj;

    adj_ostack(-1);

    JUMP_OLD;
}

static int
file_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *access;
    register struct object *name;
    register char  *access_str;
    register char  *name_str;
    struct object   newobj;
    char *err_str = NULL;

    check_ostackunderflow(2);

    access = ee->ostack_ptr - 1;
    name = access - 1;

    if (!is_string_type(access->type) || !is_string_type(name->type)) {
        declare_error(typecheck);
    }
    if (is_readable(access) == 0 || is_readable(name) == 0) {
        declare_error(invalidaccess);
    }
    access_str = ((char *) corpus_of(*access)->corpus.string.chars) +
        access->value.substring.start;

    if (access->value.substring.length != 1 ||
        (*access_str != 'r' && *access_str != 'w')) {
        declare_error(invalidfileaccess);
    }
    name_str = ((char *) corpus_of(*name)->corpus.string.chars) +
        name->value.substring.start;

    newobj = open_file(name_str, name->value.substring.length, access_str,
	&err_str);

    if (newobj.type == null_type) {
	ee->error_detail = err_str;
        declare_error(undefinedfilename);
    }
    object_decref(access);
    object_decref(name);

    *name = newobj;

    adj_ostack(-1);

    JUMP_OLD;
}


static int
closefile_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }

    close_file_object(file, FALSE);

    object_decref(file);

    adj_ostack(-1);
    JUMP_OLD;
}


static int
read_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *corp;
    register PSFILE *f;
    register int    c;
    register int    eexec_flag;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    corp = corpus_of(*file);
    f = corp->corpus.file.inbuf;
    eexec_flag = is_file_type(corp->corpus.file.xstr.type);

    if (is_readable(file) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    check_ostackoverflow(1);
    /*
     * check_ostackoverflow may very well reallocate the stack
     */
    file = ee->ostack_ptr - 1;

    pf_getc(file, f, c, bogus_label_1);

    if (c != EOF && eexec_flag && (c = eexec_parse(corp, c)) < 0) {
	JUMP_NEW;
    }

    object_decref(file);

    if (c != EOF) {
        set_integer_object(file, c);
        set_boolean_object(file + 1, TRUE);
        adj_ostack(1);
    } else {
        set_boolean_object(file, FALSE);
    }

    JUMP_OLD;
}


static int
write_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct object *val;
    register PSFILE *f;

    check_ostackunderflow(2);

    val = ee->ostack_ptr - 1;
    file = val - 1;

    if (!is_file_type(file->type) || val->type != integer_type) {
        declare_error(typecheck);
    }
    f = corpus_of(*file)->corpus.file.outbuf;

    if (is_writeable(file) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    pf_putc((unsigned char) val->value.integer, f, bogus_label_1);

    object_decref(file);

    adj_ostack(-2);

    JUMP_OLD;
}


#define hti(c) ((c) >= '0' && (c) <= '9' ? (c) - '0' : (c) - 'a' + 10)
#define convert_from_hex(c1,c2,i) ((i) = ((hti(c1) << 4) + hti(c2)))


static int
readhexstring_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *str;
    register struct object *file;
    register struct corpus *corp;
    register PSFILE *f;
    register int    c;
    register int    chars_read;
    register int    eexec_flag;
    register unsigned char *chars;
    register int    last_c;

    if (estack_cnt == 1) {
        estack_cnt = 2;
        set_integer_object(&estack_ob1, 0);    /* chars_read */
        set_integer_object(&estack_ob2, 0);    /* last_c */
    }
    check_ostackunderflow(2);

    str = ee->ostack_ptr - 1;
    file = str - 1;

    if (!is_string_type(str->type) || !is_file_type(file->type)) {
        declare_error(typecheck);
    }
    corp = corpus_of(*file);
    f = corp->corpus.file.inbuf;
    eexec_flag = is_file_type(corp->corpus.file.xstr.type);

    if (is_readable(file) == 0 || is_writeable(str) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    chars = corpus_of(*str)->corpus.string.chars + str->value.substring.start;
    chars_read = estack_ob1.value.integer;
    last_c = estack_ob2.value.integer;
    c = 0;
    while (chars_read < (int)str->value.substring.length) {
        pf_getc(file, f, c, bogus_label_1);

        if (c == EOF)
            break;

	if (eexec_flag && (c = eexec_parse(corp, c)) < 0) {
	    c = 0;
	    continue;
	}

        if (c >= 'A' && c <= 'F')
            c = c - 'A' + 'a';

        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            continue;

        if (last_c == 0) {
            last_c = c;
            estack_ob2.value.integer = last_c;
            continue;
        }
        convert_from_hex(last_c, c, chars[chars_read++]);
        last_c = 0;

        estack_ob1.value.integer = chars_read;
        estack_ob2.value.integer = 0;
    }

    if (last_c != 0) {
        assert(c == EOF);
        convert_from_hex(last_c, '0', chars[chars_read++]);
    }
    str->value.substring.length = chars_read;

    object_decref(file);
    *file = *str;

    set_boolean_object(str, c != EOF);

    JUMP_OLD;
}


#undef hti
#undef convert_from_hex


#define ith(i) ((i) < 10 ? (i) + '0' : (i) - 10 + 'a')
#define convert_to_hex(i,c1,c2) ((c1) = ith(((i)>>4)&0x0f),(c2) = ith((i)&0x0f))

static int
writehexstring_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct object *str;
    register PSFILE *f;
    register int    n;
    register unsigned char *s;
    register int    c;
    register int    next_c;

    assert(estack_cnt == 1);

    if (estack_ob1.type == operator_type) {
        set_integer_object(&estack_ob1, 0);
    }

    check_ostackunderflow(2);

    str = ee->ostack_ptr - 1;
    file = str - 1;

    if (!is_file_type(file->type) || !is_string_type(str->type)) {
        declare_error(typecheck);
    }

    f = corpus_of(*file)->corpus.file.outbuf;

    if (is_writeable(file) == 0 || is_readable(str) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    s = corpus_of(*str)->corpus.string.chars + str->value.substring.start;
    n = str->value.substring.length;
    next_c = estack_ob1.value.integer;
    while (n > 0 || next_c != 0) {
        if (next_c == 0) {
            convert_to_hex((int)*s, c, next_c);

            pf_putc(c, f, bogus_label_1);

            str->value.substring.start++;
            s++;
            str->value.substring.length--;
            n--;

            estack_ob1.value.integer = next_c;
        }
        pf_putc(next_c, f, bogus_label_2);
        next_c = 0;
        estack_ob1.value.integer = 0;
    }

    object_decref(file);
    object_decref(str);

    adj_ostack(-2);

    JUMP_OLD;
}

#undef ith
#undef convert_to_hex

static int
readstring_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *str;
    register struct object *file;
    register struct corpus *corp;
    register PSFILE *f;
    register int    c;
    register int    chars_read;
    register int    eexec_flag;
    register unsigned char *chars;

    assert(estack_cnt == 1);
    if (estack_ob1.type == operator_type) {
        set_integer_object(&estack_ob1, 0);    /* chars_read */
    }

    check_ostackunderflow(2);

    str = ee->ostack_ptr - 1;
    file = str - 1;

    if (!is_string_type(str->type) || !is_file_type(file->type)) {
        declare_error(typecheck);
    }
    corp = corpus_of(*file);
    f = corp->corpus.file.inbuf;
    eexec_flag = is_file_type(corp->corpus.file.xstr.type);

    if (is_readable(file) == 0 || is_writeable(str) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    chars = corpus_of(*str)->corpus.string.chars + str->value.substring.start;
    chars_read = estack_ob1.value.integer;
    c = 0;
    while (chars_read < (int)str->value.substring.length) {
        pf_getc(file, f, c, bogus_label_1);

        if (c == EOF)
            break;

	if (eexec_flag && (c = eexec_parse(corp, c)) < 0) {
	    c = 0;
	    continue;
	}

        chars[chars_read++] = c;

        estack_ob1.value.integer = chars_read;
    }

    str->value.substring.length = chars_read;

    object_decref(file);
    *file = *str;

    set_boolean_object(str, c != EOF);

    JUMP_OLD;
}

static int
writestring_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct object *str;
    register PSFILE *f;
    register int    n;
    register unsigned char *s;

    check_ostackunderflow(2);

    str = ee->ostack_ptr - 1;
    file = str - 1;

    if (!is_file_type(file->type) || !is_string_type(str->type)) {
        declare_error(typecheck);
    }
    f = corpus_of(*file)->corpus.file.outbuf;

    if (is_writeable(file) == 0 || is_readable(str) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    s = corpus_of(*str)->corpus.string.chars + str->value.substring.start;
    n = str->value.substring.length;
    while (n > 0) {
        pf_putc(*s, f, bogus_label_1);
        str->value.substring.start++;
        s++;
        str->value.substring.length--;
        n--;
    }

    object_decref(file);
    object_decref(str);

    adj_ostack(-2);

    JUMP_OLD;
}


static int
readline_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *str;
    register struct object *file;
    register struct corpus *corp;
    register PSFILE *f;
    register int    c, newline;
    register int    chars_read;
    register int    eexec_flag;
    register unsigned char *chars;

    if (estack_cnt == 1) {
        set_integer_object(&estack_ob2, 0);    /* chars_read */
        set_integer_object(&estack_ob3, 0);    /* newline state */
	estack_cnt = 3;
    }
    check_ostackunderflow(2);

    str = ee->ostack_ptr - 1;
    file = str - 1;

    if (!is_string_type(str->type) || !is_file_type(file->type)) {
        declare_error(typecheck);
    }
    corp = corpus_of(*file);
    f = corp->corpus.file.inbuf;
    eexec_flag = is_file_type(corp->corpus.file.xstr.type);

    if (is_readable(file) == 0 || is_writeable(str) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    chars = corpus_of(*str)->corpus.string.chars + str->value.substring.start;
    chars_read = estack_ob2.value.integer;
    newline = estack_ob3.value.integer;
    c = 0;
    while (TRUE) {
        pf_getc(file, f, c, bogus_label_1);

        if (c == EOF)
            break;

	if (eexec_flag && (c = eexec_parse(corp, c)) < 0) {
	    c = 0;
	    continue;
	}

	if (newline) {
	    assert(newline == '\r');
	    if (c != '\n') {
		if (eexec_flag) {
		    eexec_ungetc(corp, f, c);
		} else {
		    psio_ungetc(c, f);
		}
	    }
	    break;
	}

	if (c == '\r') {
	    newline = c;
	    estack_ob3.value.integer = newline;
	    continue;
	}

	if (c == '\n') {
	    newline = c;
	    break;
	}

        /* REMIND: old interpreter doesn't do this */
        if (chars_read >= (int)str->value.substring.length) {
	    if (eexec_flag) {
		eexec_ungetc(corp, f, c);
	    } else {
		psio_ungetc(c, f);
	    }
            declare_error(rangecheck);
        }
        chars[chars_read++] = c;

        estack_ob2.value.integer = chars_read;
    }

    str->value.substring.length = chars_read;

    object_decref(file);
    *file = *str;

    set_boolean_object(str, (newline != 0));

    JUMP_OLD;
}


static int
bytesavailable_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    register PSFILE *inf;
    register long    bytes;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    c = corpus_of(*file);
    inf = c->corpus.file.inbuf;

    if (inf == 0 || psio_error(inf)) {
        declare_error(ioerror);
    }
    if (!psio_eof(inf)) {
        bytes = psio_availinputbytes(inf);
	if (bytes == 0) {
            bytes = (long)osi_bytes_remaining(psio_fileno(inf));
            if (bytes < 0) {
                declare_error(ioerror);
            }
	}
    } else {
        bytes = -1;
    }

    object_decref(file);
    set_integer_object(file, bytes);

    JUMP_OLD;
}


static int
fileposition_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    register PSFILE *inf;
    register long    fpos, bytes;

    /* file => position */

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    c = corpus_of(*file);
    inf = c->corpus.file.inbuf;

    if (inf == 0 || psio_error(inf)) {
        declare_error(ioerror);
    }
    if (!psio_eof(inf)) {
        fpos = (long)osi_file_position(psio_fileno(inf));
        if (fpos < 0) {
            declare_error(ioerror);
        }
        bytes = psio_availinputbytes(inf);
        if (bytes < 0) {
            declare_error(ioerror);
        }
	fpos -= bytes;
    } else {
        bytes = -1;
    }

    object_decref(file);
    set_integer_object(file, fpos);

    JUMP_OLD;
}


static int
flush_prim(ee)
    register struct execution_environment *ee;
{
    register REF *file;
    register PSFILE *f;

    file = &ee->psstdout;

    if (!is_file_type(file->type)) {
        declare_error(ioerror);
    }

    f = corpus_of(*file)->corpus.file.outbuf;

    assert(is_writeable(file) != 0 && f != NULL);

    if (psio_error(f)) {
        declare_error(ioerror);
    }

    psio_clearblockok(f);

    if (psio_flush(f) < 0) {
        if (psio_error(f)) {
            declare_error(ioerror);
        }

        ee->process_state = file_write_wait(psio_fileno(f));
        adj_estack(1);
        STOP;
    }

    JUMP_OLD;
}


static int
flushfile_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register PSFILE *inf;
    register PSFILE *outf;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    inf = corpus_of(*file)->corpus.file.inbuf;
    outf = corpus_of(*file)->corpus.file.outbuf;

    /* Resolve an ambiguous case in favor of flushing output */

    if (outf != 0) {
        if (is_writeable(file) == 0) {
            declare_error(invalidaccess);
        }
        if (psio_error(outf)) {
            declare_error(ioerror);
        }
        psio_clearblockok(outf);

        if (psio_flush(outf) < 0) {
            if (psio_error(outf)) {
                declare_error(ioerror);
            }
            ee->process_state = file_write_wait(psio_fileno(outf));
            adj_estack(1);
            STOP;
        }
    } else if (inf != 0) {
        if (is_readable(file) == 0) {
            declare_error(invalidaccess);
        }
        if (psio_error(inf)) {
            declare_error(ioerror);
        }
        psio_clearblockok(inf);

        psio_dropbuf(inf);    /* REMIND: well, it's a start... */
    } else {
        declare_error(invalidaccess);
    }

    object_decref(file);

    adj_ostack(-1);

    /* REMIND: STOP here might be nicer */

    JUMP_OLD;
}


static int
status_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    register int    ret;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }

    c = corpus_of(*file);
    ret = FALSE;

    if (c != NULL
        && (c->corpus.file.inbuf == NULL
          || (psio_eof(c->corpus.file.inbuf) == 0
            && psio_error(c->corpus.file.inbuf) == 0))
        && (c->corpus.file.outbuf == NULL
          || (psio_eof(c->corpus.file.outbuf) == 0      /* added for closed */
            && psio_error(c->corpus.file.outbuf) == 0)) /* writeable file   */
        && (c->corpus.file.outbuf != NULL               /* -jaikumar */
          || c->corpus.file.inbuf != NULL))
        ret = TRUE;

    object_decref(file);
    set_boolean_object(file, ret);

    JUMP_OLD;
}

int
run_prim(ee)
    register struct execution_environment *ee;
{
    struct object *name;
    struct object file_obj;
    char   *err_str = NULL;
    char   access_str[2];
    char   *name_str;

    check_ostackunderflow(1);
    check_estackoverflow(2);

    name = ee->ostack_ptr - 1;
    if (!is_string_type(name->type)) {
	declare_error(typecheck);
    }
    if (!is_readable(name)) {
	declare_error(invalidaccess);
    }
    name_str = ((char *) corpus_of(*name)->corpus.string.chars) +
	name->value.substring.start;
    access_str[0] = 'r';
    access_str[1] = '\0';
    file_obj = open_file(name_str, name->value.substring.length, access_str,
	&err_str);

    if (file_obj.type == null_type) {
	ee->error_detail = err_str;
	declare_error(undefinedfilename);
    }
    /* convert file object to executable */
    file_obj.executable = 1;

    object_decref(name);
    adj_ostack(-1);

    /* put run cont on stack */
    estack_p   = run_cont;
    estack_cnt = 0;
    adj_estack(1);
    /* call file execute proc */
    estack_p =  object_exec_type_table[file_type];
    estack_cnt = 1;
    estack_ob1 = file_obj;
    JUMP_NEW;
}

static int
currentfile_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;

    check_ostackoverflow(1);

    stack_ptr = ee->ostack_ptr;

    current_file(ee, stack_ptr);
    object_incref(stack_ptr);

    adj_ostack(1);

    JUMP_OLD;
}


static int
print_prim(ee)
    register struct execution_environment *ee;
{
    register REF *file;
    register struct object *str;
    register PSFILE *f;
    register unsigned char *s;
    register int n;

    check_ostackunderflow(1);

    file = &ee->psstdout;
    str = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(ioerror);
    }
    if (!is_string_type(str->type)) {
        declare_error(typecheck);
    }
    if (is_readable(str) == 0) {
        declare_error(invalidaccess);
    }
    f = corpus_of(*file)->corpus.file.outbuf;

    assert(is_writeable(file) != 0 && f != 0);

    if (psio_error(f)) {
        declare_error(ioerror);
    }
    psio_clearblockok(f);

    s = corpus_of(*str)->corpus.string.chars + str->value.substring.start;
    n = str->value.substring.length;
    while (n > 0) {
        pf_putc(*s, f, bogus_label_1);
        str->value.substring.start++;
        s++;
        str->value.substring.length--;
        n--;
    }

    object_decref(str);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
cvsprint_prim(ee)
    register struct execution_environment *ee;
{
    register REF *file;
    register PSFILE *psf;

    check_ostackunderflow(1);

    file = &ee->psstdout;

    if (!is_file_type(file->type)) {
        declare_error(ioerror);
    }
    psf = corpus_of(*file)->corpus.file.outbuf;

    assert(is_writeable(file) != 0 && psf != NULL);

    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    psio_clearblockok(psf);

    decode_object(psf, ee->ostack_ptr[-1], 0);
    psio_putc('\n', psf);

    object_decref(ee->ostack_ptr - 1);
    adj_ostack(-1);

    JUMP_OLD;
}


static int
stack_prim(ee)
    register struct execution_environment *ee;
{
    register REF *file;
    register PSFILE *psf;
    register struct object *b;
    register struct object *t;

    file = &ee->psstdout;

    if (!is_file_type(file->type)) {
        declare_error(ioerror);
    }
    psf = corpus_of(*file)->corpus.file.outbuf;

    assert(is_writeable(file) != 0 && psf != NULL);

    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    psio_clearblockok(psf);

    b = ee->ostack_base;
    t = ee->ostack_ptr;

    if (b >= t) {
        psio_fprintf(psf, "Empty stack");
    } else
        while (b < t) {
            decode_object(psf, *b, 0);
            psio_putc(' ', psf);
            b++;
        }

    psio_putc('\n', psf);

    JUMP_OLD;
}


static int
cleverprint_prim(ee)
    register struct execution_environment *ee;
{
    register REF *file;
    register PSFILE *psf;

    check_ostackunderflow(1);

    file = &ee->psstdout;

    if (!is_file_type(file->type)) {
        declare_error(ioerror);
    }
    psf = corpus_of(*file)->corpus.file.outbuf;

    assert(is_writeable(file) != 0 && psf != NULL);

    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    psio_clearblockok(psf);

    decode_object(psf, ee->ostack_ptr[-1], 99);
    psio_putc('\n', psf);

    object_decref(ee->ostack_ptr - 1);
    adj_ostack(-1);

    JUMP_OLD;
}


static int
pstack_prim(ee)
    register struct execution_environment *ee;
{
    register REF *file;
    register PSFILE *psf;
    register struct object *b;
    register struct object *t;

    file = &ee->psstdout;

    if (!is_file_type(file->type)) {
        declare_error(ioerror);
    }
    psf = corpus_of(*file)->corpus.file.outbuf;

    assert(is_writeable(file) != 0 && psf != NULL);

    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    psio_clearblockok(psf);

    b = ee->ostack_base;
    t = ee->ostack_ptr;

    if (b >= t) {
        psio_fprintf(psf, "Empty stack");
    } else
        while (b < t) {
            decode_object(psf, *b, 4);
            psio_putc(' ', psf);
            b++;
        }

    psio_putc('\n', psf);

    JUMP_OLD;
}


static int
countfileinputtoken_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *b;
    register int    n;
    register struct object *obj;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    b = corpus_of(*file);

    /* trim trailing null objects */
    n = b->corpus.file.ntok;
    obj = b->corpus.file.tok + n - 1;
    while (n > 0 && obj->type == null_type) {
        n--;
        obj--;
    }

    object_decref(file);

    set_integer_object(file, n);

    JUMP_OLD;
}


static int
getfileinputtoken_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct object *index;
    register int    n;
    register struct corpus *b;
    struct object   file_ob;

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (is_file_type(file->type)) {
        check_ostackunderflow(2);
        index = file - 1;
    } else {
        index = file;
        file = &file_ob;
        current_file(ee, file);
    }

    if (index->type != integer_type || !is_file_type(file->type)) {
        declare_error(typecheck);
    }
    b = corpus_of(*file);

    n = index->value.integer;

    if (n < 0 || n > 32767) {
        declare_error(rangecheck);
    }
    if (n >= b->corpus.file.ntok) {
        clear_object(index);
    } else {
        *index = b->corpus.file.tok[n];
        object_incref(index);
    }

    if (file != &file_ob)
        object_decref(file);

    ee->ostack_ptr = index + 1;

    JUMP_OLD;
}


static int
setfileinputtoken_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct object *index;
    register struct object *obj;
    register int    n;
    register struct corpus *b;
    struct object   file_ob;
    register struct object *dst;

    check_ostackunderflow(2);

    file = ee->ostack_ptr - 1;

    if (is_file_type(file->type)) {
        check_ostackunderflow(3);
        index = file - 1;
        obj = index - 1;
    } else {
        index = file;
        obj = index - 1;
        file = &file_ob;
        current_file(ee, file);
	if (file->type == null_type) {
	    declare_error(invalidfileaccess);
	}
    }

    if (index->type != integer_type || !is_file_type(file->type)) {
        declare_error(typecheck);
    }
    n = index->value.integer;

    if (n < 0 || n > 65535) {
        declare_error(rangecheck);
    }
    b = corpus_of(*file);
    if (n >= b->corpus.file.ntok) {
        register int    ntok = n + 10;
        if (b->corpus.file.tok)
            b->corpus.file.tok = (struct object *)
                prealloc((char *) b->corpus.file.tok, ntok * sizeof(struct object));
        else
            b->corpus.file.tok = (struct object *)
                palloc(pool_of(b), ntok * sizeof(struct object));
        memset((char *) (b->corpus.file.tok + b->corpus.file.ntok), 0,
              (ntok - b->corpus.file.ntok) * sizeof(struct object));
        b->corpus.file.ntok = ntok;
    }
    dst = b->corpus.file.tok + n;
    object_decref(dst);
    *dst = *obj;        /* don't have to incref dst since we're
                 * pulling it off the stack and would just
                 * have to decref it again anyway */
    if (file != &file_ob)
        object_decref(file);

    ee->ostack_ptr = obj;

    JUMP_OLD;
}


static int
tagprint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *obj;
    REF file;
    register PSFILE *psf;

    check_ostackunderflow(1);

    obj = &ee->ostack_ptr[-1];

    if (is_file_type(obj->type)) {
        check_ostackunderflow(2);
        file = getref(obj);
        obj = &ee->ostack_ptr[-2];
        if (is_writeable(&file) == 0) {
            declare_error(invalidaccess);
        }
        psf = corpus_of(file)->corpus.file.outbuf;
    } else {
        zero_ref(file);
        psf = corpus_of(ee->psstdout)->corpus.file.outbuf;
    }

    if (psf == NULL) {
        declare_error(invalidaccess);
    }
    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    if (obj->type != integer_type) {
        declare_error(typecheck);
    }
    psio_clearblockok(psf);

    psio_putc(enc_tag, psf);
    psio_putc((unsigned char) (obj->value.integer >> 8), psf);
    psio_putc((unsigned char) (obj->value.integer), psf);

    decref(file);
    object_decref(obj);
    ee->ostack_ptr = obj;
    JUMP_OLD;
}


static int
typedprint_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *obj;
    REF file;
    register PSFILE *psf;

    check_ostackunderflow(1);

    obj = &ee->ostack_ptr[-1];

    if (is_file_type(obj->type)) {
        check_ostackunderflow(2);
        file = getref(obj);
        obj = &ee->ostack_ptr[-2];
        if (is_writeable(&file) == 0) {
            declare_error(invalidaccess);
        }
        psf = corpus_of(file)->corpus.file.outbuf;
    } else {
        zero_ref(file);
        psf = corpus_of(ee->psstdout)->corpus.file.outbuf;
    }

    if (psf == NULL) {
        declare_error(invalidaccess);
    }
    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    psio_clearblockok(psf);

    printobj(*obj, psf);

    decref(file);
    object_decref(obj);
    ee->ostack_ptr = obj;
    JUMP_OLD;
}


static int
setsysinputtoken_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *index;
    register struct object *obj;
    register int    n;

    check_ostackunderflow(2);

    index = ee->ostack_ptr - 1;
    obj = index - 1;

    if (index->type != integer_type || entity_has_refcount(*obj)) {
        declare_error(typecheck);
    }
    n = index->value.integer;

    if (n < 0 || n >= SIZE_SYSCOMMON_VEC) {
        declare_error(rangecheck);
    }

    syscommon_vec[n] = *obj;

    adj_ostack(-2);

    JUMP_OLD;
}


static int
acceptconnection_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    register struct corpus *fc;
    register PSFILE *f;
    register int    fd;
    register int    new_dni;
    REF    fref;
    char            fname[128];

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    c = corpus_of(*file);
    f = c->corpus.file.inbuf;
    fc = corpus_of((c->corpus.file.fname));

    if (is_readable(file) == 0 || f == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(f)) {
        declare_error(ioerror);
    }

    if (estack_ob1.type == operator_type) {
        /* Flush stdout */

        check_estackoverflow(2);

        clear_object(&estack_ob1);
        adj_estack(1);

        estack_p = flush_stdfile;
        estack_cnt = 1;
        set_object_from_ref(&estack_ob1, ee->psstdout);
        object_incref(&estack_ob1);

        ee->process_state = file_read_wait(psio_fileno(f));
        JUMP_NEW;
    } else if (estack_cnt == 1 && estack_ob1.type == null_type) {
        /* Wait for connection */

        estack_cnt = 2;
        clear_object(&estack_ob2);

        ee->process_state = file_read_wait(psio_fileno(f));
        adj_estack(1);
        STOP;
    }
    strncpy(fname, fc->corpus.string.chars, fc->corpus.string.size);
    fname[fc->corpus.string.size] = '\0';

    fd = accept_connect(f, fname);

    if (fd < 0) {
        extern char    *sys_errlist[];
        extern int      sys_nerr;

        if (errno > 0 && errno < sys_nerr) {
            ee->error_detail = sys_errlist[errno];
        } else {
            ee->error_detail = 0;
        }

        declare_error(accept);
    } else if (verbose)
        psio_fprintf(psio_stdout,
                 "Accepted new connection on fd %d\n", fd);

    if (psio_dnimode(f))
        new_dni = TRUE;
    else
        new_dni = FALSE;

    object_decref(file);

    fref = pnew(current_pool, file_type, 0);
    if (is_ref_zero(fref)) {
        close(fd);
        declare_error(VMerror);
    }
    c = corpus_of(fref);

    c->corpus.file.inbuf = psio_fdopen(fd, "r");

    if (c->corpus.file.inbuf == 0) {
        decref(fref);
        close(fd);
        declare_error(VMerror);
    }
    c->corpus.file.outbuf = psio_fdopen(fd, "w");

    if (c->corpus.file.outbuf == 0) {
        psio_close(c->corpus.file.inbuf);
        c->corpus.file.inbuf = 0;
        decref(fref);
        close(fd);
        declare_error(VMerror);
    }
    if (new_dni) {
        psio_setdnimode(c->corpus.file.inbuf);
        psio_setdnimode(c->corpus.file.outbuf);
    }
    set_object_from_ref(file, fref);

    JUMP_OLD;
}


static int
writeobject_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *obj;
    register struct object *file;
    register PSFILE *psf;

    check_ostackunderflow(2);

    obj = ee->ostack_ptr - 1;
    file = obj - 1;

    if (!is_file_type(file->type)) {
        declare_error(typecheck);
    }
    psf = corpus_of(*file)->corpus.file.outbuf;

    if (is_writeable(file) == 0 || psf == 0) {
        declare_error(invalidaccess);
    }
    if (psio_error(psf)) {
        declare_error(ioerror);
    }
    psio_clearblockok(psf);

    decode_object(psf, *obj, 4);

    object_decref(obj);
    object_decref(file);
    adj_ostack(-2);
    JUMP_OLD;
}

static int
eexec_cont(ee)
    register struct execution_environment *ee;
{
    register int cnt, limit, c;
    register PSFILE *f;
    int  buf[2];
    register char *chars = (char *) buf;
    register struct corpus *cin, *cout;
    REF file_ref;

    if (estack_cnt == 0) {
	/*
	 * estack_cnt == 0 flags the second stage where
	 * we just have to clean up after ourselves.
	 */
	if ((ee->dstack_ptr - 1 >= ee->dstack_base+ee->dstack_lock)
		&& (equal_ref(ee->dstack_ptr[-1].dict,
			      ee->dstack_base[0].dict))) {
	    deactivate_dict(ee, ee->dstack_ptr[-1].dict);
	    decref(ee->dstack_ptr[-1].dict);
	    adj_dstack(-1);
	}
	JUMP_OLD;
    }

    /*
     * estack_cnt == 4 flags the first stage where
     * we are determining the type of eexec file.
     */
    assert(estack_cnt == 4);

    buf[0] = estack_ob3.value.integer;
    buf[1] = estack_ob4.value.integer;
    limit = 8;
    for (cnt = 0; cnt < estack_ob2.value.integer; ++cnt) {
	if (!isxdigit(chars[cnt]))
	    limit = 4;
    }

    f = corpus_of(getref(&estack_ob1))->corpus.file.inbuf;
    c = 0;
    while (cnt < limit) {
	pf_getc(&estack_ob1, f, c, bogus_label_1);

	if (c == EOF) {
	    object_decref(&estack_ob1);
	    JUMP_OLD;
	}

	if (cnt == 0 && isspace(c)) {
	    continue;
	}

	if (!isxdigit(c)) {
	    if (cnt < 4) {
		/*
		 * First 4 characters are not hex digits,
		 * thus we aren't doing hex mode.
		 */
		limit = 4;
	    } else {
		/*
		 * First 4 characters must have been hex digits,
		 * so ignore any non hex digit characters now.
		 */
		continue;
	    }
	}

	chars[cnt++] = c;
	estack_ob2.value.integer = cnt;
	estack_ob3.value.integer = buf[0];
	estack_ob4.value.integer = buf[1];
    }

    check_estackoverflow(2);
    check_dstackoverflow(1);

    file_ref = pnew(current_pool, file_type, 0);

    if (is_ref_zero(file_ref)) {
	declare_error(VMerror);
    }

    cout = corpus_of(file_ref);
    cin = corpus_of(getref(&estack_ob1));
    cout->corpus.file.inbuf = cin->corpus.file.inbuf;
    cout->corpus.file.outbuf = cin->corpus.file.outbuf;
    cout->corpus.file.fname = cin->corpus.file.fname;
    object_incref(&cout->corpus.file.fname);
    cout->corpus.file.xstr  = estack_ob1;
    /* REF for estack_ob1 transfers from execstack */
    /* object_incref(&cout->corpus.file.xstr); */
    cout->corpus.file.tok = (struct object *) NULL;
    cout->corpus.file.ntok = 0;
    cout->corpus.file.xstr.value.substring.start = EEXEC_R;
    cout->corpus.file.xstr.value.substring.length =
	((limit == 8) ? EEXEC_HEX : EEXEC_BIN);

    for (cnt = 0; cnt < limit; cnt++) {
	c = eexec_parse(cout, chars[cnt]);
	assert(c != -2);
    }

    /* REF for estack_ob1 was transfered to cout->corpus.file.xstr above. */
    estack_cnt = 0;

    ee->dstack_ptr->dict = ee->dstack_base->dict;
    incref(ee->dstack_ptr->dict);
    adj_dstack(1);
    activate_dict(ee, ee->dstack_ptr->dict);

    adj_estack(1);
    estack_p = file_exec;
    estack_cnt = 1;
    set_object_from_ref(&estack_ob1, file_ref);
    JUMP_NEW;
}

static int
eexec_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct corpus *c;
    REF file_ref;

    /* file => - */
    /* string => - */

    check_ostackunderflow(1);

    file = ee->ostack_ptr - 1;

    switch (file->type) {
    case file_type:
	if (is_executable(file) == 0
		    || corpus_of(*file)->corpus.file.inbuf == 0) {
	    declare_error(invalidaccess);
	}

	estack_ob1 = *file;

	break;
    CaseStringType:
	if (is_executable(file) == 0) {
	    declare_error(invalidaccess);
	}

	file_ref = pnew(current_pool, file_type, 0);

	if (is_ref_zero(file_ref)) {
	    declare_error(VMerror);
	}
	
	c = corpus_of(file_ref);
	c->corpus.file.xstr  = *file;
	c->corpus.file.inbuf =
	    psio_sopen((unsigned char *)(corpus_of(*file)->corpus.string.chars)
		       + file->value.substring.start,
		       file->value.substring.length,
		       "r");

	if (c->corpus.file.inbuf == 0) {
	    declare_error(VMerror);
	}

	set_object_from_ref(&estack_ob1, file_ref);

	break;
    default:
        declare_error(typecheck);
    }

    adj_ostack(-1);

    estack_p = eexec_cont;
    set_integer_object(&estack_ob2, 0); /* chars read */
    set_integer_object(&estack_ob3, 0); /* char buffer 1 */
    set_integer_object(&estack_ob4, 0); /* char buffer 2 */
    estack_cnt = 4;
    JUMP_NEW;
}

int
eexec_parse(c, ch)
    register struct corpus *c;
    register int ch;
{
    register unsigned char cipher, plain;
    register unsigned short int eexec_status;
    register unsigned short int r;

    eexec_status = c->corpus.file.xstr.value.substring.length;
    switch (eexec_status) {
    case EEXEC_BIN_UNGET:
	c->corpus.file.xstr.value.substring.length = EEXEC_BIN;
	return ch;
    case EEXEC_HEX_UNGET:
	c->corpus.file.xstr.value.substring.length = EEXEC_HEX;
	return ch;
    case EEXEC_BIN:
	cipher = ch;
	break;
    default:
	if (!isxdigit(ch))
	    return -2;

	if (eexec_status == EEXEC_HEX) {
	    c->corpus.file.xstr.value.substring.length = EEXEC_HEX | (ch << 8);
	    return -1;
	}
	assert((eexec_status & 0xf) == EEXEC_HEX);
	cipher = hextobin(eexec_status >> 8) << 4 | hextobin(ch);
	c->corpus.file.xstr.value.substring.length = EEXEC_HEX;
    }
    r = c->corpus.file.xstr.value.substring.start;
    plain = (cipher ^ (r >> 8));
    r = (cipher + r) * EEXEC_C1 + EEXEC_C2;
    c->corpus.file.xstr.value.substring.start = r;
    return (int) plain;
}

int
eexec_ungetc(c, f, ch)
    register struct corpus *c;
    register PSFILE *f;
    register int ch;
{
    register unsigned short int eexec_status;

    eexec_status = c->corpus.file.xstr.value.substring.length;
    switch (eexec_status) {
    case EEXEC_BIN:
	eexec_status = EEXEC_BIN_UNGET;
	break;
    case EEXEC_HEX:
	eexec_status = EEXEC_HEX_UNGET;
	break;
    default:
	(void)osi_server_message(MESSAGE_WARNING, "bad decryption state during ungetc into eexec filter");
	return -1;
    }
    c->corpus.file.xstr.value.substring.length = eexec_status;
    return psio_ungetc(ch, f);
}


void
initialize_ps_file()
{
    define_operator("file", file_prim);    
    define_operator("_file", _file_prim);    
    define_operator("closefile", closefile_prim);    
    define_operator("read", read_prim);    
    define_operator("write", write_prim);    
    define_operator("readhexstring", readhexstring_prim);    
    define_operator("writehexstring", writehexstring_prim);    
    define_operator("readstring", readstring_prim);    
    define_operator("writestring", writestring_prim);    
    define_operator("readline", readline_prim);    
    /* token is in ps_string.c */
    define_operator("bytesavailable", bytesavailable_prim);    
    define_operator("fileposition", fileposition_prim);    
    define_operator("flush", flush_prim);    
    define_operator("flushfile", flushfile_prim);    
    /* resetfile is not implemented */
    define_operator("status", status_prim);    
    define_operator("run", run_prim);    
    define_operator("currentfile", currentfile_prim);    
    define_operator("print", print_prim);    
    define_operator("=", cvsprint_prim);    
    define_operator("stack", stack_prim);    
    define_operator("==", cleverprint_prim);    
    define_operator("pstack", pstack_prim);    
    /* prompt is not implemented */
    /* echo is not implemented */
    define_operator("eexec", eexec_prim);

    define_debug_operator(".run_cont", run_cont);    
    define_debug_operator(".eexec_cont", eexec_cont);
}


dno_ps_file(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("writeobject", writeobject_prim, NeWSPackage);
    define_package_operator("tagprint", tagprint_prim, NeWSPackage);
    define_package_operator("typedprint", typedprint_prim, NeWSPackage);
    define_package_operator("countfileinputtoken", countfileinputtoken_prim,
	NeWSPackage);
    define_package_operator("getfileinputtoken", getfileinputtoken_prim,
	NeWSPackage);
    define_package_operator("setfileinputtoken", setfileinputtoken_prim,
	NeWSPackage);
    define_package_operator("setsysinputtoken", setsysinputtoken_prim,
	NeWSPackage);
    define_package_operator("acceptconnection", acceptconnection_prim,
	NeWSPackage);
}

