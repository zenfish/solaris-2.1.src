#ident "@(#)decode.c	24.33 92/02/05 LIBNUCLEUS SMI"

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

#include <NeWS/environ.h>
#include <cscript/cs_context.h>
#include <cscript/cs_cmapst.h>
#include <nucleus/compile.h>
#include <X11/X.h>
#include <X11/Xproto.h>

extern struct object ClassName;
extern struct object ParentDictArray;
extern struct object PackageName;
extern struct object get_font_name();


char *
process_state_name(ee)
    register struct execution_environment *ee;
{

    if (ee == NULL)
	return "internal_error";
    else
	switch (ee->process_state) {
	case runnable_process:
	    return "runnable";
	case zombie_process:
	    return "zombie";
	case dead_process:
	    return "dead";
	case suspended_process:
	    return "suspended";
	case event_wait:
	    return "event_wait";
	case priority_wait:
	    return "priority_wait";
	case eventdist_wait:
	    return "eventdist_wait";
	case monitor_wait:
	    return "monitor_wait";
	case process_wait:
	    return "process_wait";
	case time_wait:
	    return "sleeping";
	default:
	    if (ee->process_state > 0)
		return "io_wait";
	    else
		return "unknown_state";
	}
}


void
decode_process(f, ee)
    register PSFILE *f;
    register struct execution_environment *ee;
{
    psio_fprintf(f, "process(0x%x", ee);
    if (ee) {
	psio_fprintf(f, ", '%.*s'",
		 ee->process_name.value.substring.length,
	     (corpus_of(ee->process_name)->corpus.string.chars +
	      ee->process_name.value.substring.start));
	psio_fprintf(f, ", %s", process_state_name(ee));
	decode_dict(instancedict_of(ee), f, TRUE);
    }
    psio_fprintf(f, ")");
}

/*
 * print out meaningfull information about the given REF.
 */

dump_ref(ref)
    REF	     ref;
{
    psio_fprintf(psio_stderr,
	     "ref type %u e %u soft %u exec %u\n",
	     ref.type, ref.entity, ref.soft, ref.executable);

    if (ref_has_entity(ref)) {
	register ENTITY *e;
	e = entity_addr(ref);
	dump_entity(e);
    }
    psio_flush(psio_stderr);
}

dump_obj(obj)
    struct object   obj;
{
    psio_fprintf(psio_stderr,
	     "obj type %u e %u soft %u exec %u value.int %d\n",
     obj.type, obj.entity, obj.soft, obj.executable, obj.value.integer);

    if (object_has_entity(&obj)) {
	register ENTITY *e;
	e = entity_addr(getref(&obj));
	dump_entity(e);
    }
    psio_flush(psio_stderr);
}

dump_entity(e)
    register ENTITY *e;
{
    register DICT  *id;

    id = instancedict_of(e);

    psio_fprintf(psio_stderr,
             "entity 0x%08x type %u id 0x%08x access %u refcount %u softcount %u\n",
             e, e->type, id, e->access, e->refcount, e->softcount);
    psio_flush(psio_stderr);
}

decode_ref(ref, depth)
    REF	     ref;
    int	     depth;
{
    struct object   obj;
    set_object_from_ref(&obj, ref);
    psio_fprintf(psio_stderr, "ref = ");
    decode_object(psio_stderr, obj, depth);
    psio_fprintf(psio_stderr, "\n");
    psio_flush(psio_stderr);
}

decode_obj(obj, depth)
    struct object   obj;
    int	     depth;
{
    psio_fprintf(psio_stderr, "obj = ");
    decode_object(psio_stderr, obj, depth);
    psio_fprintf(psio_stderr, "\n");
    psio_flush(psio_stderr);
}

extern struct object truetype_table[];

decode_object(f, obj, depth)
    register PSFILE *f;
    struct object   obj;
    int	     depth;
{
    register ENTITY *entity;
    /* used in many, but not all of the cases */
    register struct corpus *corpus;
    register unsigned char *cop;    /* Char object ptr */
    struct object   o;

    if (f == 0)
	f = psio_stdout;/* To facilitate calling from dbx */

    if (object_has_entity(&obj)) {
	entity = entity_addr(obj);
	corpus = (struct corpus *) entity;
	if (entity->type != get_type(&obj)) {
	    psio_fprintf(f, "**obj/corpus type mismatch**");
	    return;
	}
    }

    if (is_encoded_type(&obj) && !is_readable(&obj)) {
        struct name_data *nd;
	o = truetype_table[(unsigned)get_type(&obj)];
	nd = (struct name_data *) entity_addr(o);
	psio_fprintf(f, "%.*s", nd->namelen, nd->name);

	switch(obj.type) {
	case event_type:
        case colormap_type:
        case orphan_canvas_type:
        case process_type:
        case psfont_type:
        case visual_type:
        case xn_canvas_type:
        CaseStringType:
        CaseFileType:
	    psio_fprintf(f, "()");
	    break;
	    case dictionary_type:
	    psio_fprintf(f, "[]");
	    break;
	    CaseArrayType:
	    CasePackedarrayType:
	    psio_fprintf(f, (obj.executable ? "{}" : "[]"));
	    break;
	}
	return;
    }

    switch (obj.type) {
    case integer_type:
	psio_fprintf(f, "%d", obj.value.integer);
	break;
    case real_type:
	psio_fprintf(f, "%@g", obj.value.real);
	break;
    case boolean_type:
	psio_fprintf(f, obj.value.boolean ? "true" : "false");
	break;
    case null_type:
	psio_fprintf(f, "null");
	break;
    case color_type:
	if (obj.value.color.pcolor.type == 0) {
	    register float  r, g, b;

	    r = (float)obj.value.color.pcolor.red / 255.0;
	    g = (float)obj.value.color.pcolor.green / 255.0;
	    b = (float)obj.value.color.pcolor.blue / 255.0;
	    psio_fprintf(f, "color(%.2f,%.2f,%.2f)", r, g, b);
	} else {
            assert(obj.value.color.pcolor.type == 1);
	    psio_fprintf(f, "color(%d)", obj.value.color.icolor.index);
        }
	break;
    case save_type:
	psio_fprintf(f, "save[%d]", obj.value.save.level);
	break;
    case visual_type: {
	VISUAL	pVisual = ((Visual_datap)entity)->pVisual;
	psio_fprintf(f, "visual(%d, %d, ", pVisual->ColormapEntries,
				   	   pVisual->visDepth);
	switch (pVisual->class) {
	case StaticGray:
	    psio_fprintf(f, "StaticGray)");
	    break;
	case GrayScale:
	    psio_fprintf(f, "GrayScale)");
	    break;
	case StaticColor:
	    psio_fprintf(f, "StaticColor)");
	    break;
	case PseudoColor:
	    psio_fprintf(f, "PseudoColor)");
	    break;
	case TrueColor:
	    psio_fprintf(f, "TrueColor)");
	    break;
	case DirectColor:
	    psio_fprintf(f, "DirectColor)");
	    break;
	default:    /* better be one of these... */
	    assert(0);
	    break;
	}
	break;
    }
    case colormap_type: {
	COLORMAP cmap = (COLORMAP)entity;
	int	 size = cmap_size(cmap);

	if (CMAP_IS_ZOMBIE(cmap))
            psio_fprintf(f, "colormap(%d, zombie)", size);
	else
            psio_fprintf(f, "colormap(%d)", size);
	break;
    }
    case marker_type:
	psio_fprintf(f, "marker");
	break;
    case fontid_type:
	psio_fprintf(f, "fontid");
	break;
    case opaque_type:
	psio_fprintf(f, "opaque");
	break;
    case psfont_type:
	{
	    register PSFONT ft = (PSFONT) entity;
	    register FONTFAMILY fam = (FONTFAMILY) entity_addr(ft->family);
	    register struct object nameobj;
	    extern struct fontfamily_opsvector folio_ops;
	    extern struct fontfamily_opsvector bitmap_ops;

	    psio_fprintf(f, "font(");
	    nameobj = get_font_name(ft);
	    if (nameobj.type == name_type)
		nameobj.executable = 1;	/* So preceding / doesn't print */
	    decode_object(f, nameobj, 1);
	    if (ft->simplescale) {
		register float pointsize = ft->matrix[0][0];

		if (pointsize < 32768.0 && pointsize >= -32768.0)
		    psio_fprintf(f, ",%p", fractf(pointsize));
		else
		    psio_fprintf(f, ",%@g", pointsize);
	    } else {
		register float ratio;

		if (fam->m.ops == &folio_ops || fam->m.ops == &bitmap_ops)
		    ratio = 0.001;
		else
		    ratio = 1.0;

		psio_fprintf(f, ",[%@g %@g %@g %@g %@g %@g]",
			     ft->matrix[0][0] * ratio,
			     ft->matrix[0][1] * ratio,
			     ft->matrix[1][0] * ratio,
			     ft->matrix[1][1] * ratio,
			     ft->matrix[2][0],
			     ft->matrix[2][1]);
	    }
	    if (ft->wmode)
		psio_fprintf(f, ",vertical");
	    psio_fprintf(f, ")");
	}
	break;
    CaseFileType:
	psio_fprintf(f, "file(");
	if (corpus_of(corpus->corpus.file.fname))
	    psio_fprintf(f, "'%.*s'",
		     corpus_of(corpus->corpus.file.fname)->corpus.string.size,
		     corpus_of(corpus->corpus.file.fname)->corpus.string.chars);
	else if (corpus->corpus.file.outbuf == psio_stdout)
	    psio_fprintf(f, "%stdout");
	else if (corpus->corpus.file.inbuf
	     && psio_fileno(corpus->corpus.file.inbuf) == 0)
	    psio_fprintf(f, "%stdin");
	else
	    psio_fprintf(f, "?");
	if (corpus->corpus.file.inbuf == 0 && corpus->corpus.file.outbuf == 0)
	    psio_fprintf(f, ",nil");
	else {
	    if (corpus->corpus.file.outbuf)
		psio_fprintf(f, ",W");
	    if (corpus->corpus.file.inbuf) {
		psio_fprintf(f, ",R");
		if (psio_eof(corpus->corpus.file.inbuf))
		    psio_fprintf(f, ",EOF");
		if (psio_error(corpus->corpus.file.inbuf))
		    psio_fprintf(f, ",ERR");
	    }
	}
	psio_fprintf(f, ")");
	break;
    case operator_type:{
	    register struct operator_def *opdef;
	    opdef = obj.value.def;
	    psio_fprintf(f, "'%.*s'", opdef->name->namelen, opdef->name->name);
	} break;
    case obptr_type:
	psio_fprintf(f, "ptr0x%08x", obj.value.obptr);
	break;
	/* These should never be accessible via PostScript */
    case magic_variable_type:{
	    register struct magic_def *mvdef;
	    mvdef = obj.value.mvdef;
	    psio_fprintf(f, "'%.*s!'", mvdef->name->namelen, mvdef->name->name);
	} break;
    case name_type:{
	    register struct name_data *nd;
	    nd = (struct name_data *) entity_addr(obj);
	    if (!obj.executable)
		psio_putc('/', f);
	    psio_fprintf(f, "%.*s", nd->namelen, nd->name);
	} break;
    CaseStringType:
	{
	    register unsigned char *s = (unsigned char *)
	    corpus->corpus.string.chars + obj.value.substring.start;
	    register	n = obj.value.substring.length;

	    psio_putc('(', f);
	    while (--n >= 0) {
		switch (*s) {
		case '\n':
		    psio_fprintf(f, "\\n");
		    break;
		case '\f':
		    psio_fprintf(f, "\\f");
		    break;
		case '\t':
		    psio_fprintf(f, "\\t");
		    break;
		case '\b':
		    psio_fprintf(f, "\\b");
		    break;
		case '\r':
		    psio_fprintf(f, "\\r");
		    break;
		case BACKSLASH:
		case '(':
		case ')':
		    psio_fprintf(f, "\\%c", *s);
		    break;
		default:
		    if (*s < 040 || *s >= 0177) {
			psio_fprintf(f, "\\%03o", *s);
		    } else
			psio_putc(*s, f);
		}
		s++;
	    }
	    psio_putc(')', f);
	}
	break;
    CasePackedarrayType:
    CaseArrayType:
	if (depth > 0) {
	    psio_putc((unsigned char) (obj.executable ? '{' : '['), f);
	    cop = (unsigned char *) corpus->corpus.array.objects;
	    if (ispacked_array_corpus(corpus)) {
	next_array_element:
		switch (*cop) {
		case packed_terminator:
		    goto done;
		case packed_executable_name:
		    {
			unpacked_addr addr;
			unpack_addr(&addr, &cop[1]);
			set_executable_name_from_address(&o, addr);
			cop += (1 + sizeof_packed_addr);
		    }
		    break;
		case packed_name:
		    {
			unpacked_addr addr;
			unpack_addr(&addr, &cop[1]);
			set_name_from_address(&o, addr);
			cop += (1 + sizeof_packed_addr);
		    }
		    break;
		case unpacked_object:
		    unpack_object(&o, &cop[1]);
		    cop += (1 + sizeof_packed_object);
		    break;
		default:
		    if (unpacked_objects[*cop].type == maximum_type) {
                        cop++;
			goto next_array_element;
                    }
		    o = unpacked_objects[*cop];
                    cop++;
		    break;
		}
		decode_object(f, o, depth - 1);
		/* Look ahead to next marker for formatting */
		if (*cop != (unsigned int) packed_terminator)
		    psio_putc(' ', f);
		goto next_array_element;
	    } else {
		register int    i = obj.value.substring.start;
		register int    n;
		n = obj.value.substring.length;
		for (; --n >= 0; ++i) {
		    decode_object(f, corpus->corpus.array.objects[i], depth - 1);
		    if (n)
			psio_putc(' ', f);
		}
	    }
    done:
	    psio_putc((unsigned char) (obj.executable ? '}' : ']'), f);
	} else
	    psio_fprintf(f, obj.executable ? "%sarray{%d}" : "%sarray[%d]",
		 (is_packedarray_type(obj.type) ? "packed" : ""),
		     obj.value.substring.length);
	break;
    case dictionary_type:{
	    register DICT  *dict = (DICT *) entity;
	    if (depth > 50) {
		register	n;
		register	dumped = 0;
		struct object   key;
		struct object   value;
		DictEnumState   es;

		psio_fprintf(f, "dict[");

		es = DictEnumInit(dict);

		while(DictEnumNext(&key, &value, &es)) {
		    if (++dumped > 15) 
			break;
		    psio_fprintf(f, "\n    ");
		    decode_object(f, key, 1);
		    psio_fprintf(f, ": ");
		    decode_object(f, value, 1);
		}
	        psio_fprintf(f, (dumped <= 15) ? "\n    ]" : "\n    ... ]");
	    } else {
		if (decode_dict(dict, f, FALSE) == FALSE) {
		    /* plain boring dictionary */
		    psio_fprintf(f, "dictionary[%d/%d]",
			dict->used, dict->max_size);
		}
	    }
	    break;
	}
    case orphan_canvas_type:
	psio_fprintf(f, "canvas(0x%x, %dx%d",
	       entity_addr(obj), cs_width(obj), cs_height(obj));
	psio_fprintf(f, ", unmapped, orphan");
	if (cs_retained(obj))
	    psio_fprintf(f, ", retained");

	if (object_has_entity(&obj)) {
	    decode_dict(instancedict_of(entity_addr(obj)), f, TRUE);
	}
	psio_putc(')', f);
	break;
    case xn_canvas_type:
	psio_fprintf(f, "canvas(0x%x, %dx%d",
	       entity_addr(obj), cs_width(obj), cs_height(obj));
	if (!cs_mapped(obj))
	    psio_fprintf(f, ", unmapped");
	if (cs_transparent(obj))
	    psio_fprintf(f, ", transparent");
	if (is_ref_zero(cs_parent(obj))) {
	    psio_fprintf(f, ", root");
	}
	if (!is_ref_zero(cs_topchild(obj)))
	    psio_fprintf(f, ", parent");
	if (cs_retained(obj))
	    psio_fprintf(f, ", retained");

	if (object_has_entity(&obj)) {
	    decode_dict(instancedict_of(entity_addr(obj)), f, TRUE);
	}
	psio_putc(')', f);
	break;
    case vm_type:{
	    struct object  *name = &corpus->corpus.vm.vm_name;
	    psio_fprintf(f, "vm('%.*s')",
		     name->value.substring.length,
		     (corpus_of(*name)->corpus.string.chars +
		      name->value.substring.start));
	    break;
	}
    case process_type:{
	    struct execution_environment *ee =
	    (struct execution_environment *) entity;
	    decode_process(f, ee);
	    break;
	}
    case event_type:
	if (depth > 0) {
	    if (corpus->corpus.event.is_interest)
		psio_fprintf(f, "interest");
	    else
		psio_fprintf(f, "event");
	    psio_fprintf(f, "(0x%x, [%d,%d]", corpus,
		     corpus->corpus.event.loc_x,
		     corpus->corpus.event.loc_y);
	    if (corpus->corpus.event.is_queued) 
	        psio_fprintf(f, ", queued");
	    psio_fprintf(f, ", name(");
	    decode_object(f, corpus->corpus.event.name, depth - 1);
	    psio_fprintf(f, "), action(");
	    decode_object(f, corpus->corpus.event.action, depth - 1);
	    if (!is_ref_zero(corpus->corpus.event.canvas)) {
		psio_fprintf(f, "), canvas(");
		decode_object(f, corpus->corpus.event.canvas, depth - 1);
	    }
	    psio_fprintf(f, ")");
	    if (object_has_entity(&obj)) {
		decode_dict(instancedict_of(entity_addr(obj)), f, TRUE);
	    }
	    psio_fprintf(f, ")");
	} else if (corpus->corpus.event.is_interest)
	    psio_fprintf(f, "interest(0x%x)", corpus);
	else
	    psio_fprintf(f, "event(0x%x)", corpus);
	break;
    case x_interest_type:
	psio_fprintf(f, "x_interest");
	break;
    case shape_type:
	{
	    register SHAPE  sh = corpus->corpus.shape;
	    if (sh) {
		psio_fprintf(f, "shape(0x%x)", sh);
	    } else {
		psio_fprintf(f, "shape(null)");
	    }
	}
	break;
    case monitor_type:
	psio_fprintf(f, "monitor(");
	if (corpus->corpus.monitor.holder)
	    psio_fprintf(f, "held");
	if (pq_head(corpus->corpus.monitor.monitor_waitq) != NULL)
	    psio_fprintf(f, ", waiting");
	psio_fprintf(f, ")");
	break;
    case cursor_type:
	psio_fprintf(f, "cursor()");
	break;
    case cs_gc_type:
    case x_gc_type:
	psio_fprintf(f, "graphicsstate()");
	break;
    case environ_type:
	psio_fprintf(f, "environment(%s)", corpus->corpus.environ->devname);
	break;
    case cs_halftone_type:
	psio_fprintf(f, "halftone()");
	break;
    default:
	psio_fprintf(f, "Unknown_type(%d)", obj.type);
	break;
    }
}


decode_dict(dict, f, comma_flag)
    register DICT  *dict;
    register PSFILE *f;
    int	     comma_flag;
{
    register struct object *pda;
    register struct object *pn;
    register ENTITY *entity;
    register struct corpus *corpus;
    register unsigned char *s;
    register int    n;
    REF ref;
    extern struct object InvalidFont;
    extern REF findfontfromdict();

    if (dict == NULL)
	return (FALSE);

    ref = findfontfromdict(dict);
    if (!is_ref_zero(ref)) {
	struct object obj;
	set_object_from_ref(&obj, ref);
	decode_object(f, obj, 0);
	return (TRUE);
    }

    if (dict == dict_of(InvalidFont)) {
	psio_fprintf(f, "font(InvalidFont,0)");
	return (TRUE);
    }

    pda = FindObjectInDict(ParentDictArray, dict);
    if (pda != NULL && is_array_type(pda->type)) {
	/* class */
	register struct object *cn;
	psio_fprintf(f, "class(");
	cn = FindObjectInDict(ClassName, dict);
	if (cn != NULL && cn->type == name_type) {
	    register struct name_data *k;
	    k = (struct name_data *) entity_addr(*cn);
	    if (comma_flag) {
		psio_putc(',', f);
		psio_putc(' ', f);
	    }
	    psio_fprintf(f, "%.*s", k->namelen, k->name);
	} else {
	    psio_fprintf(f, "???");
	}
	psio_fprintf(f, ")");
	return (TRUE);
    } else if (pda != NULL && pda->type == dictionary_type) {
	/* instance of class */
	if (comma_flag) {
	    psio_putc(',', f);
	    psio_putc(' ', f);
	}
	psio_fprintf(f, "instance(");
	decode_object(f, *pda, 0);
	psio_fprintf(f, ")");
	return (TRUE);
    } 

    pn = FindObjectInDict(PackageName, dict);

    if (pn != NULL && pn->type == name_type) {
      register struct name_data *k;

      k = (struct name_data *) entity_addr(*pn);
      psio_fprintf(f, "package(%.*s)", k->namelen, k->name);
      return (TRUE);
    }

    return (FALSE);
}

char	   *error_names[] =
{
    "none",
    "accept",
    "dictfull",
    "dictstackoverflow",
    "dictstackunderflow",
    "execstackoverflow",
    "interrupt",
    "invalidaccess",
    "invalidexit",
    "invalidfileaccess",
    "invalidfont",
    "invalidrestore",
    "ioerr",
    "limitcheck",
    "nocurrentpoint",
    "rangecheck",
    "stackoverflow",
    "stackunderflow",
    "syntaxerror",
    "timeout",
    "typecheck",
    "undefined",
    "undefinedfilename",
    "undefinedresult",
    "unimplemented",
    "unmatchedmark",
    "unregistered",
    "VMerror",
    "killprocess",
};


void
decode_process_stacks(f, ee, ostack, estack, dstack)
    register PSFILE *f;
    register struct execution_environment *ee;
    register struct object *ostack;
    register struct object *estack;
    register struct object *dstack;
{
    register struct object *o;
    register struct estack_ent *e;
    register struct dstack_ent *d;
    register struct operator_def *op;
    register int    depth;
    extern struct operator_def *operator_def_from_function();

    /* REMIND: if xstack isn't null and xstack.type isn't null_type, */
    /* then that represents the corresponding stack object to decode */

    if (f == NULL)
	f = psio_stdout;

    if (ee == NULL)
	ee = current_process;

    if (ee == NULL) {
	psio_fprintf(f, "decode_process_stacks: NULL process handle\n");
	return;
    }

    psio_fprintf(f, "Ostack:");

    if (ee->ostack_ptr - ee->ostack_base > 12)
	o = &ee->ostack_ptr[-12];
    else
	o = &ee->ostack_base[0];

    while (o < ee->ostack_ptr) {
	psio_putc(' ', f);
	decode_object(f, *o++, 1);
    }
    psio_fprintf(f, "\n");

    psio_fprintf(f, "Estack:");
    for (depth=12, e=ee->estack_ptr - 1; e >= ee->estack_base && --depth; --e) {
	psio_fprintf(f, "\n  at: ");
	op = operator_def_from_function(e->p);
	psio_fprintf(f, "'%.*s'", op->name->namelen, op->name->name);

	/* if this is an operator, just print out the name */
	if (e->ob1.type == operator_type) {
	    continue;
	}

	if (is_packedarray_exec_cont(e->p) || is_array_exec_cont(e->p)) {
	    register struct object *ip;
	    register struct object *old = NULL;
	    register struct corpus *cp = corpus_of(e->ob1);
	    register int    left = e->ob1.value.subarray.length;
	    register int    trimright = 0;
	    register int    old_size;
	    register int    arrayleft;
	    register int    index;

	    if (is_array_exec_cont(e->p)) {
                index = get_array_index_from_estack(e);
		arrayleft = e->ob1.value.subarray.length - index;
		ip = cp->corpus.array.objects + e->ob1.value.subarray.start;
	    } else {
                index = get_packedarray_index_from_estack(e);
		arrayleft = e->ob1.value.subarray.length - index;
		old_size = cp->corpus.array.packed_size;
		old = unpack(cp, TRUE);
		ip = cp->corpus.array.objects;
	    }
	    psio_fprintf(f, " {");
	    if (left - arrayleft > 10) {
		left = arrayleft + 6;
		ip += e->ob1.value.substring.length - left;
		psio_fprintf(f, "... ");
	    }
	    if (left > 20) {
		trimright = left - 12;
		left = 12;
	    }
	    while (--left >= 0) {
		if (left == arrayleft - trimright)
		    psio_fprintf(f, "*");
		decode_object(f, *ip++, 0);
		psio_fprintf(f, left ? " " : trimright ? " ...}" : "}");
	    }
	    if (old) {    /* Restore packed array if there before */
		pfree(cp->corpus.array.objects);
		cp->corpus.array.objects = old;
		set_packed_array_size(cp, old_size);
	    }
	} else {
	    switch (e->cnt) {
	    case 1:
		psio_putc(' ', f);
		decode_object(f, e->ob1, 2);
		break;
	    case 2:
		psio_putc(' ', f);
		decode_object(f, e->ob1, 2);
		psio_putc(' ', f);
		decode_object(f, e->ob2, 2);
		break;
	    case 3:
		psio_putc(' ', f);
		decode_object(f, e->ob1, 2);
		psio_putc(' ', f);
		decode_object(f, e->ob2, 2);
		psio_putc(' ', f);
		decode_object(f, e->ob3, 2);
		break;
	    case 4:
		psio_putc(' ', f);
		decode_object(f, e->ob1, 2);
		psio_putc(' ', f);
		decode_object(f, e->ob2, 2);
		psio_putc(' ', f);
		decode_object(f, e->ob3, 2);
		psio_putc(' ', f);
		decode_object(f, e->ob4, 2);
		break;
	    default:
		break;
	    }
	}
    }
    if (e >= ee->estack_base) {
	psio_fprintf(f, "\n  at: ... (omitted)\n");
    } else {
	psio_fprintf(f, "\n");
    }

    psio_fprintf(f, "Dstack:");
    d = ee->dstack_ptr - 1;
    while (d >= ee->dstack_base) {
        struct object   obj;

	psio_fprintf(f, "\n  ");
        set_object_from_ref(&obj, d->dict);
	decode_object(f, obj, 1);
	d--;
    }
    psio_fprintf(f, "\n");
}


void
dump()
{
    decode_process(psio_stdout, current_process);
    psio_fprintf(psio_stdout, "\n");
    decode_process_stacks(psio_stdout, current_process, NULL, NULL, NULL);
    psio_setblockok(psio_stdout);
    psio_flush(psio_stdout);
    psio_clearblockok(psio_stdout);
}


void
decode_shapes_context(f, context)
    register PSFILE *f;
    register CONTEXT context;
{
}


void
decode_shapes_path(f, path)
    register PSFILE *f;
    register SHAPE  path;
{
}


void
decode_graphics_context(f, gc)
    register PSFILE *f;
    register GRAPHICS_CONTEXT gc;
{
    struct object   ob;

    psio_fprintf(f, "Graphics context 0x%08x:\n", gc);

    psio_fprintf(f, "  canvas ");
    set_object_from_ref(&ob, gc->canvas);
    decode_object(f, ob, 1);
    psio_fprintf(f, "\n");

    psio_fprintf(f, "  font ");
    set_object_from_ref(&ob, gc->font);
    decode_object(f, ob, 1);
    psio_fprintf(f, "\n");

    decode_shapes_context(f, gc->context);

    psio_fprintf(f, "  fgpixel %08x\n", gc->fgpixel);
    psio_fprintf(f, "  bgpixel %08x\n", gc->bgpixel);

    psio_fprintf(f, "  paintouter %d\n", gc->paintouter);
    psio_fprintf(f, "  drawthrough %d\n", gc->drawthrough);
    psio_fprintf(f, "  literalpixels %d\n", gc->literalpixels);
    psio_fprintf(f, "  printermatch %d\n", gc->printermatch);
    psio_fprintf(f, "  pathisshape %d\n", gc->pathisshape);
    psio_fprintf(f, "  pathisclosed %d\n", gc->pathisclosed);

    if (gc->pathisshape) {
	decode_shapes_path(f, gc->pathshape);
    }
    /* skip transfers and halftone for now */
}


void
grdump()
{
    decode_graphics_context(psio_stdout, gc_ref(current_process->gontext));
    psio_setblockok(psio_stdout);
    psio_flush(psio_stdout);
    psio_clearblockok(psio_stdout);
}
