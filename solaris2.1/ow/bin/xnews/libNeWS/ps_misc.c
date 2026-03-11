#ident "@(#)ps_misc.c	24.21 91/07/26 LIBNEWS SMI"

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
#include <NeWS/visual.h> 

#include <X11/X.h>
#include <X11server/resource.h>
#include <X11server/windowstr.h>


extern int current_timeout;


static int
null_prim(ee)
    register struct execution_environment *ee;
{
    /* - => null */

    check_ostackoverflow(1);

    clear_object(ee->ostack_ptr);
 
    adj_ostack(1);
 
    JUMP_OLD;
}


static int
statusdict_jobtimeout_prim(ee)
    register struct execution_environment *ee;
{
    /* - => int */
    
    check_ostackoverflow(1);

    set_integer_object(ee->ostack_ptr, ee->timeout);

    adj_ostack(1);

    JUMP_OLD;
}


static int
statusdict_setjobtimeout_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *timeout;
    register int val;

    /* int => - */

    check_ostackunderflow(1);

    timeout = ee->ostack_ptr-1;

    if (timeout->type != integer_type) {
        declare_error(typecheck);
    }

    val = timeout->value.integer;

    if (val < 0) {
        declare_error(rangecheck);
    }

    ee->timeout = val;
    current_timeout = val;

    adj_ostack(-1);

    JUMP_OLD;
}


static int
putcard32_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string;
    register struct object *offset;
    register struct object *bits;
    register int index;
    long v;
    register unsigned char *s, *r;

    /* string index integer => - */

    check_ostackunderflow(3);

    string = ee->ostack_ptr-3;
    offset = ee->ostack_ptr-2;
    bits = ee->ostack_ptr-1;

    if (bits->type != integer_type
            || offset->type != integer_type
                || !is_string_type(string->type)) {
        declare_error(typecheck);
    }

    if (!is_writeable(string)) {
        declare_error(invalidaccess);
    }

    index = offset->value.integer;

    if (index < 0 || ((index + 1) * 4) > (int)string->value.substring.length) {
        declare_error(rangecheck);
    }

    v = bits->value.integer;

    assert(sizeof(v) == 4);
    s = (unsigned char *) &v;

    r = corpus_of(*string)->corpus.string.chars
        + string->value.substring.start
            + (index * 4);

    r[0] = s[0];
    r[1] = s[1];
    r[2] = s[2];
    r[3] = s[3];

    object_decref(string);

    adj_ostack(-3);

    JUMP_OLD;
}


static int
getcard32_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string;
    register struct object *offset;
    register int index;
    long v;
    register unsigned char *s, *r;

    /* string index => integer */

    check_ostackunderflow(2);

    string = ee->ostack_ptr-2;
    offset = ee->ostack_ptr-1;

    if (offset->type != integer_type || !is_string_type(string->type)) {
        declare_error(typecheck);
    }

    if (!is_readable(string)) {
        declare_error(invalidaccess);
    }

    index = offset->value.integer;

    if (index < 0 || ((index + 1) * 4) > (int)string->value.substring.length) {
        declare_error(rangecheck);
    }

    s = corpus_of(*string)->corpus.string.chars
        + string->value.substring.start
            + (index * 4);

    assert(sizeof(v) == 4);
    r = (unsigned char *) &v;

    r[0] = s[0];
    r[1] = s[1];
    r[2] = s[2];
    r[3] = s[3];

    object_decref(string);

    set_integer_object(string, v);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
version_prim(ee)
    register struct execution_environment *ee;
{
    struct object *optop;

    /* -- => string */

    check_ostackoverflow(1);

    if (!new_composite(NO_POOL, ee->ostack_ptr, string_type,
		strlen(VENDOR_VERSION_NEWS), VENDOR_VERSION_NEWS)) {
	declare_error(VMerror);
    }

    adj_ostack(1);
    JUMP_OLD;
}


static int
packdata_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *valuelist;
    register struct object *fmtstr;
    register struct object *value;
    register int valuelen;
    register unsigned char *fmt;
    register int fmtlen;
    register int i;
    unsigned char data[1024];
    register unsigned char *dataptr;
    struct object datastr;

    /* valuelist fmtstr => datastr */

    check_ostackunderflow(2);

    valuelist = &ee->ostack_ptr[-2];
    fmtstr = &ee->ostack_ptr[-1];

    if (!is_array_type(valuelist->type)
            || !is_string_type(fmtstr->type)) {
        declare_error(typecheck);
    }

    if (!is_readable(valuelist) || !is_readable(fmtstr)) {
        declare_error(invalidaccess);
    }

    value = corpus_of(*valuelist)->corpus.array.objects
        + valuelist->value.subarray.start;
    valuelen = valuelist->value.subarray.length;

    fmt = corpus_of(*fmtstr)->corpus.string.chars
        + fmtstr->value.substring.start;
    fmtlen = fmtstr->value.substring.length;

    if (fmtlen > 256) { /* assume each format item turns into a value */
        declare_error(rangecheck);
    }

    dataptr = data;

    while (valuelen > 0 && fmtlen > 0) {
        switch (*fmt) {
        case 'i': /* INT8 */
            if (value->type != integer_type) {
                declare_error(typecheck);
            }
            i = value->value.integer;
            value++;
            valuelen--;
            dataptr[0] = i;
            dataptr += 1;
            break;

        case 'j': /* INT16 */
            if (value->type != integer_type) {
                declare_error(typecheck);
            }
            i = value->value.integer;
            value++;
            valuelen--;
            dataptr[0] = i>>8;
            dataptr[1] = i;
            dataptr += 2;
            break;

        case 'k': /* INT32 */
            if (value->type != integer_type) {
                declare_error(typecheck);
            }
            i = value->value.integer;
            value++;
            valuelen--;
            dataptr[0] = i>>24;
            dataptr[1] = i>>16;
            dataptr[2] = i>>8;
            dataptr[3] = i;
            dataptr += 4;
            break;

        case 'c': /* CARD8 */
            if (value->type != integer_type) {
                declare_error(typecheck);
            }
            i = value->value.integer;
            value++;
            valuelen--;
            dataptr[0] = i;
            dataptr += 1;
            break;

        case 'd': /* CARD16 */
            if (value->type != integer_type) {
                declare_error(typecheck);
            }
            i = value->value.integer;
            value++;
            valuelen--;
            dataptr[0] = i>>8;
            dataptr[1] = i;
            dataptr += 2;
            break;

        case 'e': /* CARD32 */
            if (value->type != integer_type) {
                declare_error(typecheck);
            }
            i = value->value.integer;
            value++;
            valuelen--;
            dataptr[0] = i>>24;
            dataptr[1] = i>>16;
            dataptr[2] = i>>8;
            dataptr[3] = i;
            dataptr += 4;
            break;

        case 'p': /* PAD8 */
            dataptr[0] = 0;
            dataptr += 1;
            break;

        case 'q': /* PAD16 */
            dataptr[0] = 0;
            dataptr[1] = 0;
            dataptr += 2;
            break;

        case 'r': /* PAD32 */
            dataptr[0] = 0;
            dataptr[1] = 0;
            dataptr[2] = 0;
            dataptr[3] = 0;
            dataptr += 4;
            break;

        case 'b': /* BOOL */
            if (value->type != boolean_type) {
                declare_error(typecheck);
            }
            i = value->value.boolean != 0;
            value++;
            valuelen--;
            dataptr[0] = i;
            dataptr += 1;
            break;

        case 't': /* TIMESTAMP */ {
            TimeStamp ts;
            enum error_type err;

            err = ValidateTimeObj(value, FALSE);
            if (err != no_error_code) {
                handle_error(ee, err);
                JUMP_NEW;
            }

            if (!is_readable(value)) {
                declare_error(invalidaccess);
            }

            ts = TimeObjToTimeStamp(value);
            i = TSTOMILLI(ts);

            value++;
            valuelen--;

            dataptr[0] = i>>24;
            dataptr[1] = i>>16;
            dataptr[2] = i>>8;
            dataptr[3] = i;
            dataptr += 4;
            } break;

        case 'x': /* XID */
            i = 0;

            switch (value->type) {

            case xn_canvas_type:
            case orphan_canvas_type:
                i = xcs_wid(getref(value));
                break;
            }

            value++;
            valuelen--;

            dataptr[0] = i>>24;
            dataptr[1] = i>>16;
            dataptr[2] = i>>8;
            dataptr[3] = i;
            dataptr += 4;
            break;

        case 'a': /* ATOM */ {
	    register struct name_data *kwd;
            extern int MakeAtom();

            if (value->type != name_type) {
                declare_error(typecheck);
            }

	    kwd = (struct name_data *) entity_addr(*value);
	    i = MakeAtom(kwd->name, kwd->namelen, TRUE);

            value++;
            valuelen--;

            dataptr[0] = i>>24;
            dataptr[1] = i>>16;
            dataptr[2] = i>>8;
            dataptr[3] = i;
            dataptr += 4;
            } break;

        default:
            declare_error(unimplemented);
        }

        fmt++;
        fmtlen--;
    }

    if (valuelen != 0 || fmtlen != 0) {
        declare_error(rangecheck);
    }

    if (new_composite(current_pool, &datastr,
            string_type, dataptr-data, data) == NULL) {
        declare_error(VMerror);
    }

    object_decref(valuelist);
    object_decref(fmtstr);

    adj_ostack(-1);
    ee->ostack_ptr[-1] = datastr;
    JUMP_OLD;
}


static int
unpackdata_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *datastr;
    register struct object *fmtstr;
    register unsigned char *data;
    register int datalen;
    register unsigned char *fmt;
    register int fmtlen;
    register int i;
    struct object values[256];
    register struct object *value;
    struct object valuelist;

    /* datastr fmtstr => datastr valuelist */

    check_ostackunderflow(2);

    datastr = &ee->ostack_ptr[-2];
    fmtstr = &ee->ostack_ptr[-1];

    if (!is_string_type(datastr->type)
            || !is_string_type(fmtstr->type)) {
        declare_error(typecheck);
    }

    if (!is_readable(datastr) || !is_readable(fmtstr)) {
        declare_error(invalidaccess);
    }

    data = corpus_of(*datastr)->corpus.string.chars
        + datastr->value.substring.start;
    datalen = datastr->value.substring.length;

    fmt = corpus_of(*fmtstr)->corpus.string.chars
        + fmtstr->value.substring.start;
    fmtlen = fmtstr->value.substring.length;

    if (fmtlen > 256) { /* assume each format item turns into a value */
        declare_error(rangecheck);
    }

    value = values;

    while (datalen > 0 && fmtlen > 0) {
        switch (*fmt) {
        case 'i': /* INT8 */
            i = data[0];
            if (i >= 128)
                i = i - 256;
            set_integer_object(value, i);
            value++;
            data += 1;
            datalen -= 1;
            break;

        case 'j': /* INT16 */
            if (datalen >= 2) {
                i = (data[0] << 8)
                    | data[1];
                if (i >= 32768)
                    i = i - 65536;
                set_integer_object(value, i);
                value++;
            }
            data += 2;
            datalen -= 2;
            break;

        case 'k': /* INT32 */
            if (datalen >= 4) {
                i = (data[0] << 24)
                    | (data[1] << 16)
                        | (data[2] << 8)
                            | data[3];
                set_integer_object(value, i);
                value++;
            }
            data += 4;
            datalen -= 4;
            break;

        case 'c': /* CARD8 */
            i = data[0];
            set_integer_object(value, i);
            value++;
            data += 1;
            datalen -= 1;
            break;

        case 'd': /* CARD16 */
            if (datalen >= 2) {
                i = (data[0] << 8)
                    | data[1];
                set_integer_object(value, i);
                value++;
            }
            data += 2;
            datalen -= 2;
            break;

        case 'e': /* CARD32 */
            if (datalen >= 4) {
                i = (data[0] << 24)
                    | (data[1] << 16)
                        | (data[2] << 8)
                            | data[3];
                set_integer_object(value, i);
                value++;
            }
            data += 4;
            datalen -= 4;
            break;

        case 'p': /* PAD8 */
            data += 1;
            datalen -= 1;
            break;

        case 'q': /* PAD16 */
            data += 2;
            datalen -= 2;
            break;

        case 'r': /* PAD32 */
            data += 4;
            datalen -= 4;
            break;

        case 'b': /* BOOL */
            i = data[0] != 0;
            set_boolean_object(value, i);
            value++;
            data += 1;
            datalen -= 1;
            break;

        case 't': /* TIMESTAMP */
            if (datalen >= 4) {
                TimeStamp ts;
                enum error_type err;

                i = (data[0] << 24)
                    | (data[1] << 16)
                        | (data[2] << 8)
                            | data[3];

                ts = ClientTimeToServerTime(i);
                err = TimeStampToTimeObj(value, &ts);

                if (err != no_error_code) {
                    while (--value >= values) {
                        object_decref(value);
                    }
                    handle_error(ee, err);
                    JUMP_NEW;
                }

                value++;
            }
            data += 4;
            datalen -= 4;
            break;

        case 'x': /* XID */
            if (datalen >= 4) {
                REF r;
                extern RESTYPE object_rtype_table[];

                i = (data[0] << 24)
                    | (data[1] << 16)
                        | (data[2] << 8)
                            | data[3];

                r = REFLookupIDByClass((XID) i, RC_ENTITY);

                if (is_ref_zero(r) || object_rtype_table[r.type] == RT_NONE) {
                    clear_object(value);
                } else {
                    set_object_from_ref(value, r);
                    object_incref(value);
                }

                value++;
            }
            data += 4;
            datalen -= 4;
            break;

        case 'a': /* ATOM */
            if (datalen >= 4) {
                register char *name;
                extern char *NameForAtom();

                i = (data[0] << 24)
                    | (data[1] << 16)
                        | (data[2] << 8)
                            | data[3];

                name = NameForAtom(i);

                if (name == NULL) {
                    clear_object(value);
                } else {
                    *value = new_name_from_buf(name, strlen(name));
                }

                value++;
            }
            data += 4;
            datalen -= 4;
            break;

        default:
            while (--value >= values) {
                object_decref(value);
            }
            declare_error(unimplemented);
        }

        fmt++;
        fmtlen--;
    }

    if (datalen < 0 || fmtlen != 0) {
        while (--value >= values) {
            object_decref(value);
        }
        declare_error(rangecheck);
    }

    if (new_composite(current_pool, &valuelist,
            array_type, value - values, values) == NULL) {
        while (--value >= values) {
            object_decref(value);
        }
        declare_error(VMerror);
    }

    datastr->value.substring.start += datastr->value.substring.length - datalen;
    datastr->value.substring.length = datalen; 

    object_decref(fmtstr);
    *fmtstr = valuelist;

    JUMP_OLD;
}


void
initialize_ps_misc()
{
    /* bind is not implemented */
    define_operator("null", null_prim); 
    /* usertime is not implemented */

    define_operator("version", version_prim);
    define_operator("statusdict_jobtimeout", statusdict_jobtimeout_prim); 
    define_operator("statusdict_setjobtimeout", statusdict_setjobtimeout_prim); 
}


void
dno_ps_misc(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("getcard32", getcard32_prim, NeWSPackage);
    define_package_operator("putcard32", putcard32_prim, NeWSPackage);

    define_package_operator("packdata", packdata_prim, NeWSPackage);
    define_package_operator("unpackdata", unpackdata_prim, NeWSPackage);
}
