#ident "@(#)refcheck.c	24.8 91/06/12 LIBCORE SMI"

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


/*
 * refcheck.c
 *
 * reference count tracing & logging functions
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>


#ifdef REF_TRACE
#include	<Core/core.h>
#include	<X11/X.h>
#include	<X11/Xproto.h>
#include	<X11server/X11.h>
#include	<X11/serverdixstruct.h>
#include	<cscript/cscript.h>
#include	<NeWS/PostScript.h>

#ifdef sparc
#include	<sys/param.h>
#include	<sun4/frame.h>
#include	<setjmp.h>
#endif

extern void	ref_decode();

static	int	log_actions;

static int	logging[BOUNDING_TYPE];

static int	ref_serial_number;

#define	CLEAR_FLAGS	-4
#define	INIT_FLAGS	-3
#define	OPEN_LOG	-2
#define	REF_HELP	-1
#define	TRACE_NONE	0
#define	TRACE_REF	0x1
#define	TRACE_REQ	0x2
#define	TRACE_SERIAL	0x4
#define TRACE_ALLOC	0x8

#define REF_CNT		2


#define	NO_INFO		0
#define	NORMAL_INFO	1
#define	HELP_INFO	-1

#define	STACK_TRACE	0x001
#define	ALL		0x002
#define	INCREFF		0x004
#define	DECREFF		0x008
#define	HARDENN		0x010
#define	SOFTENN		0x020
#define	DESTROY		0x040
#define	NEW		0x080
#define	OBSOLETE	0x100

#define	ALL_TYPES (INCREFF | DECREFF | HARDENN | SOFTENN | NEW | DESTROY | OBSOLETE)

typedef struct	_traced_obj	{
	int	flags;
	ENTITY	*ent;
	struct _traced_obj	*next;
}	traced_obj;

traced_obj	*list_head;

static	char	*request_names[]	=	{
	"None",
	"CreateWindow",
	"ChangeWindowAttributes",
	"GetWindowAttributes",
	"DestroyWindow",
	"DestroySubwindows",
	"ChangeSaveSet",
	"ReparentWindow",
	"MapWindow",
	"MapSubwindows",
	"UnmapWindow",
	"UnmapSubwindows",
	"ConfigureWindow",
	"CirculateWindow",
	"GetGeometry",
	"QueryTree",
	"InternAtom",
	"GetAtomName",
	"ChangeProperty",
	"DeleteProperty",
	"GetProperty",
	"ListProperties",
	"SetSelectionOwner",
	"GetSelectionOwner",
	"ConvertSelection",
	"SendEvent",
	"GrabPointer",
	"UngrabPointer",
	"GrabButton",
	"UngrabButton",
	"ChangeActivePointerGrab",
	"GrabKeyboard",
	"UngrabKeyboard",
	"GrabKey",
	"UngrabKey",
	"AllowEvents",
	"GrabServer",
	"UngrabServer",
	"QueryPointer",
	"GetMotionEvents",
	"TranslateCoordinates",
	"WarpPointer",
	"SetInputFocus",
	"GetInputFocus",
	"QueryKeymap",
	"OpenFont",
	"CloseFont",
	"QueryFont",
	"QueryTextExtents",
	"ListFonts",
	"ListFontsWithInfo",
	"SetFontPath",
	"GetFontPath",
	"CreatePixmap",
	"FreePixmap",
	"CreateGC",
	"ChangeGC",
	"CopyGC",
	"SetDashes",
	"SetClipRectangles",
	"FreeGC",
	"ClearArea",
	"CopyArea",
	"CopyPlane",
	"PolyPoint",
	"PolyLine",
	"PolySegment",
	"PolyRectangle",
	"PolyArc",
	"FillPoly",
	"PolyFillRectangle",
	"PolyFillArc",
	"PutImage",
	"GetImage",
	"PolyText8",
	"PolyText16",
	"ImageText8",
	"ImageText16",
	"CreateColormap",
	"FreeColormap",
	"CopyColormapAndFree",
	"InstallColormap",
	"UninstallColormap",
	"ListInstalledColormaps",
	"AllocColor",
	"AllocNamedColor",
	"AllocColorCells",
	"AllocColorPlanes",
	"FreeColors",
	"StoreColors",
	"StoreNamedColor",
	"QueryColors",
	"LookupColor",
	"CreateCursor",
	"CreateGlyphCursor",
	"FreeCursor",
	"RecolorCursor",
	"QueryBestSize",
	"QueryExtension",
	"ListExtensions",
	"ChangeKeyboardMapping",
	"GetKeyboardMapping",
	"ChangeKeyboardControl",
	"GetKeyboardControl",
	"Bell",
	"ChangePointerControl",
	"GetPointerControl",
	"SetScreenSaver",
	"GetScreenSaver",
	"ChangeHosts",
	"ListHosts",
	"SetAccessControl",
	"SetCloseDownMode",
	"KillClient",
	"RotateProperties",
	"ForceScreenSaver",
	"SetPointerMapping",
	"GetPointerMapping",
	"SetModifierMapping",
	"GetModifierMapping",
	"NoOperation"
};

static char	*types[] =	{
	"null_type",		/* object not refcounted */
	"integer_type",
	"fixed_type",
	"real_type",
	"boolean_type",
	"called_operator_type",
	"color_type",
	"save_type",
	"magic_variable_type",
	"marker_type",
	"operator_type",
	"keyword_type",

	"array_type",		/* nucleus level - CORPUS */
	"packedarray_type",
	"cmapentry_type",
	"environ_type",
	"event_type",
	"file_type",
	"monitor_type",
	"opaque_type",
	"shape_type",
	"string_type",
	"dictionary_type",
	"vm_type",

	"process_type",		/* nucleus level - non-CORPUS */
	"x_interest_type",
	"visual_type",
	"colormap_type",	

	"orphan_canvas_type",	/* multi-level */
	"xn_canvas_type",
	"cs_gc_type",
	"x_gc_type",

	"cursor_type",		/* cscript level; used/ref'ed elsewhere */
	"psfont_type",

	"cs_font_type",		/* cscript only; not used/ref'ed elsewhere */
	"cs_fontfamily_type",
	"cs_transfers_type",
	"cs_halftone_type",

	"maximum_type",
};

static char	*help_info =
"set_ref_trace() changes global ref traciung attributes\n"
"it takes a single argument:\n"
"	-4	clear all options\n"
"	-3	reset to defaults\n"
"	-2	open and pureg log file\n"
"	-1	help (this info)\n"
"	 0	off\n"
"	 1	log references\n"
"	 2	log X requests\n"
"	 4	give action serial number\n"
"	 8	trace palloc/pfree calls\n"
;

static char	*values_help_info =
"set_ref_trace_opt() modifies the ref tracing options for an entity or\n"
"type of entity.  it takes two args, the first being the type or entity\n"
"and the second the values to be set to.\n"
"Legal values for type are any of the legal core types, a specific entity\n"
"address, or -1 for this help.  'null_type' affects all types.\n"
"legal values are:\n"
"	 -1	show all current settings\n"
"	  0	clear all values\n\n"
"	  2	all options\n"
"	  4	incref\n"
"	  8	decref\n"
"	 16	harden\n"
"	 32	soften\n"
"	 64	destroy\n"
"	128	new\n"
"	256	obsolete\n"
;

/* name of log files */
static	char	trace_fname[256];
#define	DEFAULT_FILENAME	"./trace-log-file"
extern char	*serverpath;

static	FILE	*trace_file;
int mem_trace;		/* Used in palloc.c as a tracing flag */

static void
open_log_file()
{
    if ((trace_file != (FILE *) NULL) && (trace_file != stderr))
	fclose(trace_file);
    if (strcmp(trace_fname, "stderr") == 0)
	trace_file = stderr;
    else if ((trace_file = fopen(trace_fname, "w")) == NULL)	{
	osi_server_message(MESSAGE_WARNING, "can't open ref trace log file %s: %m", trace_fname);
    }
    if (trace_file) setlinebuf(trace_file);
}

void
init_all_flags()
{
    int	i;
    traced_obj	*n, *l;
    static read_symbols = 0;

    if (read_symbols == 0) {
	getsymbols(serverpath);
    	++read_symbols;
    }

    for (i = 0; i < BOUNDING_TYPE; i++)
	logging[i] = 0;

    log_actions = TRACE_NONE;

    ref_serial_number = 0;

    strcpy(trace_fname, DEFAULT_FILENAME);

    for (l = list_head, n = l; l != (traced_obj *) 0; )	{
	n = l;
	l = l->next;
	pfree(n);
    }

    if (l)
	pfree(l);

    list_head = (traced_obj *) 0;

    open_log_file();
}

static int
reject(ent, flag)
    ENTITY	*ent;
    int	flag;
{
    int	ret = TRUE;
    traced_obj	*l;

    if (!(log_actions & TRACE_REF))
	return ret;

    if (logging[ent->type] & flag)
	ret = FALSE;

    for (l = list_head; l != (traced_obj *) 0; l = l->next)	{
	if ((l->ent == ent) && (l->flags & flag))
	    ret = FALSE;
    }

    return ret;
}

void
set_ref_trace(value)
    int	value;
{
    int 	i;
    traced_obj	*l, *n;

    switch (value)	{
			/* Alloc()s are traced in palloc.c */
    case INIT_FLAGS:	init_all_flags();			break;
    case OPEN_LOG:	open_log_file();			break;
    case TRACE_NONE:	log_actions  = 0;			break;
    case TRACE_ALLOC:	mem_trace    = !mem_trace;		break;
    case TRACE_REF:	log_actions ^= TRACE_REF;		break;
    case TRACE_REQ:	log_actions ^= TRACE_REQ;		break;
    case TRACE_SERIAL:	log_actions ^= TRACE_SERIAL;		break;
    case CLEAR_FLAGS:	for (i = null_type; i < maximum_type; i++)
	    		    logging[i] = 0;
			for (l = list_head, n = l; l != (traced_obj *) 0; ) {
			    n = l;
			    l = l->next;
			    pfree(n);
			}
			if (l)
			    pfree(l);
			list_head = (traced_obj *) 0;
			ref_serial_number = 0;
			break;
    default:
	Printf("illegal value for set_ref_trace(): %d\n", value);
    case REF_HELP:
	Printf("%s", help_info);
	Printf("Currently tracing:");
	if (log_actions == 0)		Printf("Nothing");
	if (log_actions & TRACE_REF)	Printf(" reference counting");
	if (log_actions & TRACE_REQ)	Printf(" X requests");
	if (log_actions & TRACE_SERIAL) Printf(" with serial number");
	Printf("\n");
    }	 /* switch */
}

void
set_ref_trace_opt(type, value)
    enum type	type;
    int	value;
{
    int	i;
    ENTITY	*ent;
    traced_obj	*l;

    if (type == HELP_INFO)	{
	Printf("%s\n", values_help_info);
	return;
    }

    if (value == HELP_INFO)	{
	Printf("Current settings:\n");
	for (i = 0; i < BOUNDING_TYPE; i++)	{
	    if (logging[i])	{
		Printf("Logging: %s for", types[i]);
		if (logging[i] & INCREFF)	Printf(" incref ");
		if (logging[i] & DECREFF)	Printf(" decref ");
		if (logging[i] & HARDENN)	Printf(" harden ");
		if (logging[i] & SOFTENN)	Printf(" soften ");
		if (logging[i] & NEW)		Printf(" new ");
		if (logging[i] & DESTROY)	Printf(" destroy ");
		if (logging[i] & OBSOLETE)	Printf(" obsolete ");
		Printf("\n");
	    }
	}
	for (l = list_head; l != (traced_obj *) 0; l = l->next)	{
	    Printf("Logging: %s (0x%x) for", types[l->ent->type],
		l->ent);
	    if (l->flags & INCREFF)	Printf(" incref ");
	    if (l->flags & DECREFF)	Printf(" decref ");
	    if (l->flags & HARDENN)	Printf(" harden ");
	    if (l->flags & SOFTENN)	Printf(" soften ");
	    if (l->flags & NEW)		Printf(" new ");
	    if (l->flags & DESTROY)	Printf(" destroy ");
	    if (l->flags & OBSOLETE)	Printf(" obsolete ");
	    Printf("\n");
	}
	return;
    }

    if (type > maximum_type || type < HELP_INFO)	{
	traced_obj	*last;

	ent = (ENTITY *) type;
	last = list_head;
	for (l = list_head; l != (traced_obj *) 0; l = l->next)	{
	    if (l->ent == ent)	{
		if (value == NO_INFO)	{
		    if (l == list_head)
			list_head = l->next;
		    else 
			last->next = l->next;
		    pfree(l);
		    return;
		}
		if (value == ALL)
		    l->flags = ALL_TYPES;
		else
		    l->flags ^= value;
		return;
	    }
	    last = l;
	}
	/* must not have found an existing one */
	l = (traced_obj *) palloc(NO_POOL, sizeof(traced_obj));
	l->next = list_head;
	l->ent = ent;
	if (value == ALL)
	    l->flags = ALL_TYPES;
	else
	    l->flags = value;
	list_head = l;
    } else	{
	if (type == null_type || type == 0)	{
	    if (value == NO_INFO)
		for (i = 0; i < BOUNDING_TYPE; i++)
	            logging[i] = 0;
	    else if (value == ALL)
		for (i = 0; i < BOUNDING_TYPE; i++)
	            logging[i] = ALL_TYPES;
	    else
		for (i = 0; i < BOUNDING_TYPE; i++)
	            logging[i] ^= value;
	} else	{
	    if (value == NO_INFO)
	        logging[type] = 0;
	    else if (value == ALL)
	        logging[type] = ALL_TYPES;
	    else
	        logging[type] ^= value;
	}
    }
}

#ifdef sparc
void
pstack_trace(addr, size)
register unsigned addr, size;
{
    register char *fmt, *fmt0 = "m %u f ", *fmt1 = "m %u %u ";
    jmp_buf     l;
    setjmp(l);

    fmt = (size == 0xffffffff) ? fmt0 : fmt1;
    fprintf(trace_file, ((size == 0xffffffff) ? fmt0:fmt1), addr, size);
    traceback((caddr_t) l[2]);
    putc('\n', trace_file);
}

void
stack_trace()
{
    jmp_buf	l;


    setjmp(l);
    traceback((caddr_t) l[2]);
}

traceback(sp)
    caddr_t	sp;
{
    struct frame	*fp;
    u_int		tospage;
    FILE *f = trace_file;

    asm("ta 3");		/* flush windows */

    tospage = (uint) btoc(sp);
    fp = (struct frame *) sp;

    while (btoc((u_int)fp) == tospage)	{
	if (fp == fp->fr_savfp)	{
	    fprintf(f, "FP loop at 0x%x ", fp->fr_savfp);
	    break;
	}
	if(findsym(fp->fr_savpc, f) == 0)
 	    break;
	fp = fp->fr_savfp;
	if (fp == 0)
	    break;
    }
}
#else

#define	fp(xx)	((unsigned long *)(xx))
void
pstack_trace(addr, size)
register unsigned addr, size;
{
    char *fmt, *fmt0 = "m %u f ", *fmt1 = "m %u %u ";
    FILE *f = trace_file;
    unsigned long	raddr;	/* return address */
    unsigned long	*frame;	/* ptr top addr of prev stack frame */

    fmt = (size == 0xffffffff) ? fmt0 : fmt1;
    fprintf(f, ((size == 0xffffffff) ? fmt0:fmt1), addr, size);

    for (frame = fp(4+(unsigned long)&raddr); *frame; frame = fp(*frame)) {
	raddr = frame[1];
	if(findsym(raddr, f) == 0)
	    break;
    }
    putc('\n', f);
}
void
stack_trace()
{
    FILE *f = trace_file;
    unsigned long	raddr;	/* return address */
    unsigned long	*frame;	/* ptr top addr of prev stack frame */

    for (frame = fp(4+(unsigned long)&raddr); *frame; frame = fp(*frame)) {
	raddr = frame[1];
	if(findsym(raddr, f) == 0)
	    break;
    }
}
#endif


static void
dump_type_info(ent)
    ENTITY	*ent;
{
    FILE *f = trace_file;
    struct object	obj;

    fprintf(f, "(0x%x) %s %d (%d): ", ent, types[ent->type],
	ent->refcount, ent->softcount);
#if 0	/*  old  */
    switch (ent->type)	{
    case orphan_canvas_type:
	{
	OCANVAS	cv = (OCANVAS)ent;

	fprintf(f, "Orphan canvas %dx%d ", cv->width, cv->height);
	break;
	}
    case xn_canvas_type:
	{
	RCANVAS	cv = (RCANVAS)ent;

	fprintf(f, "Rooted canvas %dx%d, parent (0x%x) ", 
	    cv->width, cv->height, entity_addr(cv->parent));
	break;
	}
    /* types we have no extra data on */
    case event_type:
	{
	struct corpus	*corp = (struct corpus *) ent;



	break;
	}
    default:
	break;
    }
#else
    set_typed_entity_object(&obj, ent->type, ent);
    ref_decode(f, obj, 1);
#endif
    fprintf(f, "r ");
    stack_trace();
    fprintf(f, "\n");
}

void
trace_incref(ent)
    ENTITY	*ent;
{
    if (reject(ent, INCREFF))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "Incref: ");
    dump_type_info(ent);
}

void
trace_decref(ent)
    ENTITY	*ent;
{
    if (reject(ent, DECREFF))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "Decref: ");
    dump_type_info(ent);
}

void
trace_harden(ent)
    ENTITY	*ent;
{
    if (reject(ent, HARDENN))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "Harden: ");
    dump_type_info(ent);
}

void
trace_soften(ent)
    ENTITY	*ent;
{
    if (reject(ent, SOFTENN))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "Soften: ");
    dump_type_info(ent);
}

void
trace_new(ent)
    ENTITY	*ent;
{
    if (reject(ent, NEW))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "New: ");
    dump_type_info(ent);
}

void
trace_destroy(ent)
    ENTITY	*ent;
{
    if (reject(ent, DESTROY))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "Destroy: ");
    /* decref doesn't worry about this since its about to die anyways, so 
     * force it to 0 to keep from panicing people reading the output */
    ent->softcount = 0;
    dump_type_info(ent);
}

void
trace_obsolete(ent)
    ENTITY	*ent;
{
    if (reject(ent, DESTROY))
	return;

    if (log_actions & TRACE_SERIAL)
	fprintf(trace_file, "# %d ", ref_serial_number++);
    fprintf(trace_file, "Obsolete: ");
    dump_type_info(ent);
}

void
dump_X_req(client, request)
    ClientPtr	client;
    xReq	*request;
{
    if (!(log_actions & TRACE_REQ))
	return;

    fprintf(trace_file,"X Request: client: %d #: %d type: %s (%d)\n",
	client->index, client->sequence, request_names[request->reqType], 
	request->reqType);
}

#endif

