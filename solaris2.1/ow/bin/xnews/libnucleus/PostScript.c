#ident "@(#)PostScript.c	24.26 92/01/27 LIBNUCLEUS SMI"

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
#include <math.h>
#include <fcntl.h>

#include <NeWS/PostScript.h>

#include <NeWS/encoding.h>
#include <nucleus/account.h>
#include <NeWS/svrstr.h>
#include <nucleus/compile.h>
#include <NeWS/visual.h>

int verbose;                    /* true iff PostScript should print out
                                 * various tidbits about what it is currently
                                 * up to
				 */

DICT *system_dictionary;
struct corpus *stdout_file;
struct corpus *stderr_file;
struct corpus *stdin_file;
DICT *magicdict_table[maximum_type];	 /* Maps types to corresponding "magic"
                                   	   dictionaries */
struct object type_table[maximum_type];    /* type to name mapping table */
struct object truetype_table[maximum_type];/* type to true name mapping table */

extern void remove_selectable_inputfile();
extern void package_push_endpackage_procs();

PerformCompare(po1, po2)
    register struct object *po1, *po2;
{
    register    ret;
    float	realtmp, realtmp2;
    fract	fracttmp;
    struct object o;

#define CMP_RETURN(A, B) \
	return(A < B ? 4 : A == B ? 2 : 1);

    switch (object_type_pair(*po1, *po2)) {
    /* BUG FIXED: PerformCompare didn't handle booleans and colors correctly */
    case tp(boolean_type, boolean_type):
        if((po2->value.boolean ? 1 : 0) == (po1->value.boolean ? 1 : 0))
            return(2);
        else
            return(0);
    case tp(color_type, color_type):
        if ((po2->value.color.pcolor.type == po1->value.color.pcolor.type) &&
            (po2->value.color.pcolor.red == po1->value.color.pcolor.red) &&
            (po2->value.color.pcolor.green == po1->value.color.pcolor.green) &&
            (po2->value.color.pcolor.blue == po1->value.color.pcolor.blue))
            return(2);
        else
            return(0);
    case tp(real_type, real_type):
	CMP_RETURN(po1->value.real, po2->value.real);
    case tp(integer_type, integer_type):
	CMP_RETURN(po1->value.integer, po2->value.integer);
    case tp(integer_type, real_type):
	realtmp = po1->value.integer;
	CMP_RETURN(realtmp, po2->value.real);
    case tp(real_type, integer_type):
	realtmp = po2->value.integer;
	CMP_RETURN(po1->value.real, realtmp);
    case tp(visual_type, visual_type):{
	register Visual_datap vdp1, vdp2;
	vdp1 = visual_of(*po1);
	vdp2 = visual_of(*po2);
	CMP_RETURN(vdp1->pVisual, vdp2->pVisual);
    }
#undef CMP_RETURN
    case tp(string_readonly_type, name_type):
    case tp(string_type, name_type) :
        o  = new_name_from_buf((char *)
		corpus_of(*po1)->corpus.string.chars + 
		po1->value.substring.start, 
		(int)po1->value.substring.length);
	return (equal_object(&o, po2) ? 2 : 8);
    case tp(name_type, string_readonly_type):
    case tp(name_type, string_type) :
        o =  new_name_from_buf((char *)
		corpus_of(*po2)->corpus.string.chars + 
		po2->value.substring.start, 
		(int)po2->value.substring.length);
	return (equal_object(&o, po1) ? 2 : 8);
    case tp(string_readonly_type, string_readonly_type):
    case tp(string_readonly_type, string_type):
    case tp(string_type, string_readonly_type):
    case tp(string_type, string_type):{
	    register unsigned char *p1,
			       *p2;
	    register    l,
	                tr;
	    p1 = corpus_of(*po1)->corpus.string.chars + 
					po1->value.substring.start;
	    p2 = corpus_of(*po2)->corpus.string.chars + 
					po2->value.substring.start;
	    l = po1->value.substring.length;
	    if ((ret = l - po2->value.substring.length) > 0)
		l = po2->value.substring.length;
	    while (--l >= 0)
		if (tr = *p1++ - *p2++) {
		    ret = tr;
		    break;
		}
	}
	break;
    default:
	return -1;
    }
    return ret < 0 ? 4 : ret == 0 ? 2 : 1;
}


#ifdef PROCEDURIZE_HASH
long
hash_object_proc(obj)
register struct object *obj;
{
    register long hash;

    hash = (object_word0(obj) & ValidObjectBits) ^ object_word1(obj);
    return(hash);
}

hash_index(hash, mod)
register hash, mod;
{
    return((((unsigned short) hash) % ((unsigned short) mod))*2);
}
#endif


int flush_stdfile(ee) /* file,event */
    register struct execution_environment *ee;
{
    register struct object *file;
    register struct object *event;
    register PSFILE *f;

    file = &estack_ob1;
    event = &estack_ob2;

    if (estack_cnt == 1) {
        estack_cnt = 2;
        set_integer_object(event, ee->process_state);
    }

    if (!is_file_type(file->type)) {
        goto done;
    }

    f = corpus_of(*file)->corpus.file.outbuf;

    if (is_writeable(file) == 0
            || f == NULL
                || psio_error(f)
                    || psio_needsflush(f) == 0) {
        goto done;
    }

    psio_clearblockok(f);

    if (psio_flush(f) < 0) {
        if (psio_error(f)) {
            goto done;
        }

        if (event->value.integer != suspended_process) {
            event->value.integer = runnable_process;
        }

        adj_estack(1);
        ee->process_state = file_write_wait(psio_fileno(f));
        STOP;
    }

done:

    object_decref(file);
    ee->process_state = event->value.integer;
    STOP;
}



int end_exec(ee) /* - */
    register struct execution_environment *ee;
{
    check_estackoverflow(1);

    if (estack_cnt == 0) {
	estack_p = end_exec;
	estack_cnt = 1;
	clear_object(&estack_ob1);
	package_push_endpackage_procs(ee);
    } else {
	estack_p = flush_stdfile;
	estack_cnt = 1;
	set_object_from_ref(&estack_ob1, ee->psstdout);
	object_incref(&estack_ob1);
    }
    JUMP_NEW;
}


close_file_object(file, implicit)
    register struct object *file;
    register int implicit;
{
    register struct corpus *c;
    register int ifd, ofd;

    if (implicit)
        return;

    c = corpus_of(*file);

    if (is_file_type(c->corpus.file.xstr.type)) {
	/*
	 * Close eexec files by severing their PSFILE pointers.
	 */
	c->corpus.file.inbuf = 0;
	c->corpus.file.outbuf = 0;
    } else {
	ifd = c->corpus.file.inbuf  ? psio_fileno(c->corpus.file.inbuf)  : -1;
	ofd = c->corpus.file.outbuf ? psio_fileno(c->corpus.file.outbuf) : -1;

	psio_nodropclose(c->corpus.file.inbuf, c->corpus.file.outbuf);

	if(ifd != -1) {
	    remove_selectable_inputfile(ifd);
	    notify_io_waiters(ifd, TRUE);
	}

	if(ofd != -1) {
	    remove_selectable_outputfile(ofd);
	    notify_io_waiters(ofd, FALSE);
	}
    }
}


/*
 * Copy a string from an object into a null-terminated string.
 */
obj_to_str(obj, str)
    register struct object *obj;
    register char *str;
{
    xnewscopy(str, (char *)(corpus_of(*obj)->corpus.string.chars +
          obj->value.substring.start),
          (int)obj->value.substring.length);

    str[obj->value.substring.length] = 0;
}


#define type_name(t,k) type_table[(int) CPPCONCAT(t,_type)] = new_name_from_str(k)
#define truetype_name(t,k) truetype_table[(int) CPPCONCAT(t,_type)] = new_name_from_str(k)

void
initialize_1_PostScript()
{
    struct object d_obj;
	
    system_dictionary = (DICT *) new_composite(server_pool,
			(struct object *)NULL,
			dictionary_type, 2000, (char *)NULL);


    /*
     * Build nucleus-level type table that's used by the type primitive: 
     * matches an object type with a name.  Some types have the same name as 
     * far as the user knows.  Note that opaque_type and the three cscript 
     * types (cs_font, cs_fontfamily, and cs_transfers) are missing - they are 
     * internal types.
     */ 
    type_name(boolean, "booleantype");
    type_name(operator, "operatortype");
    type_name(magic_variable, "magicvariable");
    type_name(obptr, "obptr");
    type_name(color, "colortype");
    type_name(integer, "integertype");
    type_name(marker, "marktype");
    type_name(fontid, "fonttype");
    type_name(save, "savetype");
    type_name(null, "nulltype");
    type_name(real, "realtype");
    type_name(name, "nametype");
    type_name(array, "arraytype");
    type_name(packedarray, "packedarraytype");
    type_name(environ, "environmenttype");
    type_name(event, "eventtype");
    type_name(file, "filetype");
    type_name(monitor, "monitortype");
    type_name(vm, "vmtype");
    type_name(process, "processtype");
    type_name(string, "stringtype");
    type_name(dictionary, "dicttype");
    type_name(orphan_canvas, "canvastype");
    type_table[(int) xn_canvas_type] = type_table[(int) orphan_canvas_type];
    type_name(cs_gc, "graphicsstatetype");
    type_table[(int) x_gc_type] = type_table[(int) cs_gc_type];
    type_name(colormap, "colormaptype");
    type_name(cursor, "cursortype");
    type_table[(int) psfont_type] = type_table[(int) dictionary_type];
    type_name(shape, "pathtype");
    type_name(visual, "visualtype");

    xnewscopy(truetype_table, type_table, sizeof truetype_table);
    truetype_name(psfont, "fonttype");
}
