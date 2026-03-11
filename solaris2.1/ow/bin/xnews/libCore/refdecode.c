#ident "@(#)refdecode.c	24.13 91/07/25 LIBCORE SMI"

/*
**   ----------------------------------------------------------------- 
**          Copyright (C) 1986,1991  Sun Microsystems, Inc
**                      All rights reserved. 
**            Notice of copyright on this source code 
**            product does not indicate publication. 
**   
**                    RESTRICTED RIGHTS LEGEND: 
**   Use, duplication, or disclosure by the Government is subject 
**   to restrictions as set forth in subparagraph (c)(1)(ii) of 
**   the Rights in Technical Data and Computer Software clause at 
**   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
**   FAR Supplement. 
**   ----------------------------------------------------------------- 
*/


/*-
	Decoding and printing of PostScript objects

	modified version of decode_object() for use for the ref tracer

 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#ifdef REF_TRACE

#include <NeWS/PostScript.h>
#include <NeWS/environ.h>
#include <NeWS/visual.h>
#include <cscript/cs_cmapst.h>
#include <nucleus/compile.h>
#include <X11/X.h>
#include <X11/Xproto.h>

/*
 * print out meaningfull information about the given object
 */
ref_decode(f, obj, depth)
    FILE	*f;
    struct object obj;
    int depth;
{
    ENTITY *entity;
    /* used in many, but not all of the cases */
    struct corpus *corpus;
    unsigned char *cop;        /* Char object ptr */
    struct object o;


    if (object_has_entity(&obj)) {
	entity = entity_addr(obj);
	corpus = (struct corpus *)entity;
	if (entity->type != get_type(&obj)) {
	    fprintf(f, "**obj/corpus type mismatch**");
	    return;
	}
    }
    switch (obj.type) {
    case integer_type: fprintf(f, "%#p", obj.value.integer);		 break;
    case real_type:    fprintf(f, "%#g", obj.value.real);		 break;
    case boolean_type: fprintf(f, obj.value.boolean ? "true ":"false "); break;
    case null_type:    fprintf(f, "null ");				 break;
    case save_type:    fprintf(f, "save[%d] ", obj.value.save.level);    break;
    case marker_type:  fprintf(f, "marker ");				 break;
    case opaque_type:  fprintf(f, "opaque ");				 break;
    case operator_type:fprintf(f, "'%s' ", obj.value.def->pname);	 break;
    case cursor_type:  fprintf(f, "cursor()");				 break;

    case called_operator_type:fprintf(f, "`%s' ", obj.value.def->pname); break;
    case magic_variable_type: fprintf(f, "`%s!' ", obj.value.def->pname);break;

    case color_type:
        {
	    float r, g, b;

	    r = obj.value.color.red / 255.0;
	    g = obj.value.color.green / 255.0;
	    b = obj.value.color.blue / 255.0;
	    fprintf(f, "color(%.2f,%.2f,%.2f) ", r, g, b);
	}
	break;
    case visual_type: {
	VISUAL	pVisual = ((Visual_datap)entity)->pVisual;
	fprintf(f, "visual(%d, %d, ", pVisual->ColormapEntries,
				   	   pVisual->visDepth);
	switch (pVisual->class) {
	case StaticGray:	fprintf(f, "StaticGray)");  break;
	case GrayScale:		fprintf(f, "GrayScale)");   break;
	case StaticColor:	fprintf(f, "StaticColor)"); break;
	case PseudoColor:	fprintf(f, "PseudoColor)"); break;
	case TrueColor:		fprintf(f, "TrueColor)");   break;
	case DirectColor:	fprintf(f, "DirectColor)"); break;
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
            fprintf(f, "colormap(%d, zombie)", size);
	else
            fprintf(f, "colormap(%d)", size);
	break;
    }
    case psfont_type:
	{
	PSFONT ft = (PSFONT)entity;

	  if (!is_ref_zero(ft->family))	{	/* keep from dying in 'new' */
	    fprintf(f, "font(%s%p",
		((FONTFAMILY)entity_addr(ft->family))->FamilyName,
		fractf(ft->matrix[0][0]) );
	    if (ft->matrix[0][1] != 0
		    || ft->matrix[1][0] != 0
		    || ft->matrix[1][1] != ft->matrix[0][0])
		fprintf(f, ",%p,%p,%p",
			fractf(ft->matrix[0][1]),
			fractf(ft->matrix[1][0]),
			fractf(ft->matrix[1][1]) );
	    if (ft->remap)
		fprintf(f, ",remapped");
	    fprintf(f, ") ");
	  }
	}
	break;
    CaseFileType:
#ifdef NOTYET		/* this one uses some evil stuff */
	fprintf(f, "file(");
	if (corpus_of(corpus->corpus.file.fname))
	    fprintf(f, "'%.*s'",
		    corpus_of(corpus->corpus.file.fname)->corpus.string.used,
		    corpus_of(corpus->corpus.file.fname)->corpus.string.chars);
	else if (corpus->corpus.file.outbuf == stdout)
	    fprintf(f, "%stdout");
	else if (corpus->corpus.file.inbuf
	  && fileno(corpus->corpus.file.inbuf) == 0)
	    fprintf(f, "%stdin");
	else
	    fprintf(f, "?");
	if (corpus->corpus.file.inbuf == 0 && corpus->corpus.file.outbuf == 0)
	    fprintf(f, ",nil");
	else {
	    if (corpus->corpus.file.outbuf)
		fprintf(f, ",W");
	    if (corpus->corpus.file.inbuf) {
		fprintf(f, ",R");
		if (eof(corpus->corpus.file.inbuf))
		    fprintf(f, ",EOF");
		if (error(corpus->corpus.file.inbuf))
		    fprintf(f, ",ERR");
	    }
	}
	fprintf(f, ") ");
#endif
	break;
    case keyword_type:
	if (!obj.executable)
	    fputc('/', f);
	entity = entity_addr(obj);
	fprintf(f, "%.*s ",
 		((struct kwd_name *)entity)->namelen, 
		((struct kwd_name *)entity)->name);
	break;
    CaseStringType:
	{
	    register unsigned char *s = (unsigned char *)
		corpus->corpus.string.chars + obj.value.substring.start;
	    register    n = obj.value.substring.length;

	    {
		fputc('(', f);
		while (--n >= 0) {
		    switch (*s) {
		    case '\n': fprintf(f, "\\n"); break;
		    case '\f': fprintf(f, "\\f"); break;
		    case '\b': fprintf(f, "\\b"); break;
		    case '\r': fprintf(f, "\\r"); break;
		    case BACKSLASH:
		    case '(':
		    case ')': fprintf(f, "\\%c", *s); break;
		    default:
			if (*s < 040 || *s >= 0177) {
			    fprintf(f, "\\%03o", *s);
			}
			else
			    fputc(*s, f);
		    }
		    s++;
		}
		fputc(')', f);
		fputc(' ', f);
	    }
	}
	break;
    CasePackedarrayType:
    CaseArrayType:
	if (depth > 0) {
	    fputc((unsigned char)(obj.executable ? '{' : '['), f);
            cop = (unsigned char *)corpus->corpus.array.objects;
	    if (ispacked_array_corpus(corpus)) {
next_array_element:
                    switch(*cop) {
		    case packed_terminator:
			goto done;
		    case packed_executable_keyword:
			{
			unsigned a;
			address_copy((packed_address)&a, (packed_address)cop);
			set_executable_keyword_from_address(&o, a);
			cop += sizeof(unsigned);
			}
			break;
		    case packed_keyword:
			{
			unsigned a;
			address_copy((packed_address)&a, (packed_address)cop);
			set_keyword_from_address(&o, a);
			cop += sizeof(unsigned);
			}
			break;
		    case unpacked_object:
			++cop;
			object_copy((array_element_type)&o,
				(array_element_type)cop);
			cop += sizeof(struct object);
			break;
		    default:
			o = unpacked_objects[*cop++];
			if (o.type == maximum_type)
			    goto next_array_element;
			/* else fall through */
		    }
		    ref_decode(f, o, depth - 1);
		    /* Look ahead to next marker for formatting */
		    if (*cop != (unsigned int)packed_terminator)
			fputc(' ', f);
		    goto next_array_element;
	    } else {
		register int i = obj.value.substring.start;
		register int n;
		n = obj.value.substring.length;
		
		for (; --n >= 0; ++i) {
		    ref_decode(f, corpus->corpus.array.objects[i], depth - 1);
		    if (n)
		    	fputc(' ', f);
		}
	    }
done:
	    fputc((unsigned char)(obj.executable ? '}' : ']'), f);
	    fputc(' ', f);
	}
	else
	    fprintf(f, obj.executable ? "array{%d} " : "array[%d] ",
		    obj.value.substring.length);
	break;
    case dictionary_type: {
	register DICT *dict = (DICT *)entity;
	DictEnumState es;
	struct object key;
	struct object value;

	if (depth > 1) {
	    register    n;
	    register dumped = 0;

	    fprintf(f, "dict[\n    ");
	    
	    /* REMIND
	     * refdecode does not seem like adequate reason to heat a dict.
	     * If the cold pool seems badly polluted, revisit decision.
	     */
	    es = DictEnumInit(dict);
	    while (DictEnumNext(&key, &value, &es)) {
	        if (key.value.type != operator_type) {
		    if (++dumped > 15) {
		        fprintf(f, "... ");
		        break;
		    }
		    ref_decode(f, key, 1);
		    fprintf(f, ": ");
		    ref_decode(f, value, 1);
		    if (n)
		        fprintf(f, "\n    ");
                    }         
	    }

	    fputc(']', f);
	    fputc(' ', f);
	} else
	    fprintf(f, "dictionary[%d/%d] ", dict->used, dict->max_size);
	break;
	}
    case xn_canvas_type:
	{
	RCANVAS	cv = (RCANVAS) entity;

	fprintf(f, "Rooted canvas %dx%d, parent (0x%x) ",
	    cv->width, cv->height, entity_addr(cv->parent));
	}
	break;
    case orphan_canvas_type:
	{
	OCANVAS	cv = (OCANVAS) entity;

	fprintf(f, "Orphan canvas %dx%d ",
	    cv->width, cv->height);
	}
	break;
    case process_type: {
	struct execution_environment *ee =
		(struct execution_environment *)entity;
	fprintf(f, "process(%o", ee);
	if (ee)
	    fprintf(f, ", %s", process_event_name(ee));
	if (depth > 0 && ee) {
	    /*
	     * If ee->execee is array_type, it was a null executable array
	     * (if it wasn't null, the type would match the last thing
	     * executed in the array).  For a null array, the corpus has been
	     * freed, so the entity offset points to garbage - so don't 
	     * recurse to go look at it.  Print "null", and zero execee so
	     * no further processing does anything with it.
	     */
	    if (!is_array_type(ee->execee.type)) {
                fprintf(f, ", ");
                ref_decode(f, ee->execee, depth - 1);
            } else {
                fprintf(f, ", null");
                zero_ref(ee->execee);
            }
	} 
	fprintf(f, ") ");
	break;
    }
    case event_type:
	if (depth > 0) {
	    fprintf(f, "event(0x%x, [%d,%d]", corpus,
		    corpus->corpus.event.loc_x,
		    corpus->corpus.event.loc_y);
	    fprintf(f, ", name(");
	    ref_decode(f, corpus->corpus.event.name, depth - 1);
	    fprintf(f, "), action(");
	    ref_decode(f, corpus->corpus.event.action, depth - 1);
	    if (!is_ref_zero(corpus->corpus.event.canvas))
		fprintf(f, "), canvas(%dx%d@%d,%d",
			     cs_width(corpus->corpus.event.canvas),
			     cs_height(corpus->corpus.event.canvas),
			     cs_xpos(corpus->corpus.event.canvas),
			     cs_ypos(corpus->corpus.event.canvas));
	    if (corpus->corpus.event.is_interest)
		fprintf(f, ", INTEREST"); 
	    fprintf(f, ")) ");
	}
	else
	    fprintf(f, "event(0x%x) ", corpus);
	break;
    case shape_type:
	{
	    register PATH sh = corpus->corpus.shape;
	    if (sh) {
		fprintf(f, "shape ");
	    }
	    else {
		fprintf(f, "shape(null) ");
	    }
	}
	break;
    case monitor_type:
	fprintf(f, "monitor(");
	if (corpus->corpus.monitor.holder)
	    fprintf(f, "held");
	if (corpus->corpus.monitor.first)
	    fprintf(f, ", waiting");
	fprintf(f, ") ");
	break;
    case cs_gc_type:
    case x_gc_type:
	fprintf(f, "graphicsstate() ");
	break;
    case environ_type:
	fprintf(f, "environment(%s) ", corpus->corpus.environ->devname);
	break;
    case cs_font_type:
	{
	struct font *ft = (struct font *)entity;

	fprintf(f, "font(%s, %d, ", ft->fam.family->FamilyName, ft->fsize);
	if (ft->cached) fprintf(f, "CACHED) ");
	else		fprintf(f, "NOT cached) ");
	}
	break;
    case cs_fontfamily_type:
	{
	struct fontfamily *fam = (struct fontfamily *)entity;
	fprintf(f, "font family(%s) ", fam->FamilyName);
	}
	break;
    default:
	fprintf(f, "Unknown_type(%d) ", obj.type);
	break;
    }
}

#endif	/* REF_TRACE */

