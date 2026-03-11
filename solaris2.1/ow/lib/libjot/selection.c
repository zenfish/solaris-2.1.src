/*
 *    @(#)selection.c 1.42 92/07/13 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <ctype.h>
#include <sys/stat.h>
#include <NeWS/psio.h>
#include <jot/jot.h>
#include <jot/cps.h>
#include <jot/selection.h>
#include "assert.h"
#include "jot_private.h"
#include "sel_cps.h"
#include "psinter.h"
#include "input.h"

#if defined(SUNOS41)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#else
#   include <libintl.h>
#endif 


/* There is one of these selection objects for each selection in
   existance.  There can only be at most one of each kind of selection
   per connection.  There can only ever be one selection inprogress for
   any connection at any given time.  That means that once we initiate
   a selection, we know that all subsequent mouse events are directed
   at that selection, until the mouse button is released, that is, until
   Preview? is false.  Since we know all mouse events on that connection
   should be directed to that selection, all we need to send up is x/y
   coordinates.  When Preview? goes false, we send up a different event,
   one which stops the selection (inprogress = FALSE). */

typedef struct selection {
    JotView	*view;		/* view this selection is being made on */
    JotSpan	*span;		/* selection contents */
    int		pivot_pos;	/* selection pivots around pivot_pos */
    short	rank;		/* PRIMARY or SECONDARY */
    short	level;		/* char, word, line, paragraph, etc. */
    unsigned	pd:1;		/* pending delete? */
    unsigned	style:2;	/* 0-2 (see below) */
    unsigned	inprogress:1;	/* is mouse button still down? */
} Selection;

static struct s_connection {
    Selection	selections[Jot_N_SELECTIONS];
    short	current;
    JotText	*shelf_text;
} *connection_info = 0;

/* different ways to attach the insertion point to a selection */
#define LOW_END	    0
#define HIGH_END    1
#define NEAR_END    2
#define FAR_END	    3
#define AT_POINT    4

/* selection highlighting style */
#define STYLE_DEFAULT		0
#define STYLE_UNDERSCORE	1
#define STYLE_STRIKETHRU	2
#define NSTYLES			3

#define	CONTENTS_ASCII	    0
#define CONTENTS_RTF	    1
#define SELECTION_OBJSIZE   2

static int  max_connection = 0;

static int t_selectat, t_adjustdown, t_adjustdrag, t_adjuststop,
	    t_deselect, t_inselection, t_attach, t_request,
	    t_deleteselection, t_querystart, t_reception,
	    t_incr_append, t_incr_stop, t_drag_text, t_internal,
	    t_checkpoint;

static void selection_start(), selection_adjust(),
	    selection_deselect(), selection_finish(),
	    selection_inselection(),
	    selection_attach_insertion_point(),
	    selection_request(), selection_delete(),
	    selection_querystart(), selection_reception(),
	    incr_append(), incr_stop(), drag_text(),
	    selection_internal_transfer(), selection_checkpoint();

struct tag_desc	selection_tags[] = {
    "SELECT_DOWN", &t_selectat, selection_start,
    "ADJUST_DOWN", &t_adjustdown, selection_start,
    "ADJUST_DRAG", &t_adjustdrag, selection_adjust,
    "ADJUST_STOP", &t_adjuststop, selection_finish,
    "ATTACH-INSERTION-POINT", &t_attach, selection_attach_insertion_point,
    "INSELECTION", &t_inselection, selection_inselection,
    "REQUEST", &t_request, selection_request,
    "DESELECT", &t_deselect, selection_deselect,
    "DELETESELECTION", &t_deleteselection, selection_delete,
    "SELECTION_QUERY_START", &t_querystart, selection_querystart,
    "RECEPTION", &t_reception, selection_reception,
    "INCRAPPEND", &t_incr_append, incr_append,
    "INCRSTOP", &t_incr_stop, incr_stop,
    "DRAGTEXT", &t_drag_text, drag_text,
    "INTERNALTRANSFER", &t_internal, selection_internal_transfer,
    "CHECKPOINT", &t_checkpoint, selection_checkpoint,
    0
};

static char SyntaxTable[256];
extern void JotSelection_BytesInserted(JotText *t, int *pos, int n);

Jot_selection_init()
{
    static int	beenhere = 0;

    if (!beenhere) {
	int i;

	beenhere = TRUE;
	Input_RegisterTags(selection_tags);
	for (i = 0; i < 256; i++)
	    SyntaxTable[i] = isspace(i) ? 0 : ispunct(i) ? 1 : 2;
    }
    Input_DefTags(selection_tags);
    cps_selection_startup();
}

static Selection *
get_selection(wire_Wire wire, int rank)
{
    Selection	*s;
    int		w;

    if ((w = wire_WireToInt(wire)) >= max_connection)
	return 0;
    if (rank < 0 || rank >= Jot_N_SELECTIONS)
	return 0;
    s = &connection_info[w].selections[rank];
    if (s->span == 0 || JotSpan_Text(s->span) == 0)
	return 0;
    return s;
}

static Selection *
active_selection(wire_Wire wire)
{
    Selection	*s;
    int		w, which;

    w = wire_WireToInt(wire);

    assert(w < max_connection);
    which = connection_info[w].current;
    assert(which != -1);

    return &connection_info[w].selections[which];
}

boolean
is_selection_active(wire_Wire wire, int rank)
{
    Selection	*s;
    int		w, which;

    w = wire_WireToInt(wire);

    return (w < max_connection && rank == connection_info[w].current);
}

static Selection *
get_selection_ptr(wire_Wire wire, int rank)
{
    int	w;

    w = wire_WireToInt(wire);

    if (max_connection <= w) {
	int n;

	n = max_connection;
	max_connection = w + 1;
	connection_info = (struct s_connection *)
	    jot_realloc(connection_info,
			sizeof (struct s_connection) * max_connection);
	if (connection_info == 0) {
	    fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
			"libjot: Cannot allocate space for selection table.\n"));
	    abort();
	}
	memset((char *) &connection_info[n], 0,
	       sizeof (struct s_connection) * (max_connection - n));
    }
    return &connection_info[w].selections[rank];
}

static Selection *
set_active_selection(wire_Wire wire, int rank)
{
    Selection	*s;

    s = get_selection_ptr(wire, rank);
    connection_info[wire_WireToInt(wire)].current = rank;

    return s;
}

static void
unset_active_selection(wire_Wire wire)
{
    connection_info[wire_WireToInt(wire)].current = -1;
}

void
selection_expand(Selection *s, JotView *v)
{
    register int	pos0, pos1;

    pos0 = JotSpan_QuickP(s->span);
    pos1 = pos0 + JotSpan_QuickL(s->span);

    switch (s->level) {
    case Jot_WORD:
	{
	    Bytestring	*b = v->text->data;
	    int		ctype;

	    ctype = SyntaxTable[Bytestring_CharAt(b, pos0)];
	    while (pos0 > 0 &&
		   SyntaxTable[Bytestring_CharAt(b, pos0 - 1)] == ctype)
		pos0 -= 1;
	    if (pos1 > pos0)
		pos1 -= 1;
	    ctype = SyntaxTable[Bytestring_CharAt(b, pos1)];
	    while (pos1 < b->size &&
		   SyntaxTable[Bytestring_CharAt(b, pos1)] == ctype)
		pos1 += 1;
	    break;
	}

    case Jot_LINE:
	{
	    Jot_lineinfo    *l, *end;

	    l = v->lineinfo;
	    end = &v->lineinfo[v->vlines];

	    /* First find the line with pos0 in it, and expand it.  Then
	       find the line with pos1 in it.  This currently doesn't work
	       if either end point isn't currently visible. */
	    while (l < end && l->text != 0) {
		if (pos0 >= JotSpan_QuickP(l->text) && pos0 - JotSpan_QuickP(l->text) < l->usedlength) {
		    pos0 = JotSpan_QuickP(l->text);
		    break;
		}
		l++;
	    }
	    while (l < end && l->text != 0) {
		if (pos1 - JotSpan_QuickP(l->text) <= l->usedlength) {
		    pos1 = JotSpan_QuickP(l->text) + l->usedlength;
		    break;
		}
		l++;
	    }
	    break;
	}

    case Jot_BUFFER:
	pos0 = 0;
	pos1 = JotText_Characters(v->text);
	break;
    }
    JotSpan_QuickSet(s->span, pos0, pos1 - pos0);
}

static void
set_selection(Selection *selection, int pos, int action)
{
    JotSpan *span;

    span = selection->span;
    if (action == t_selectat) {		/* select down */
	JotSpan_QuickSet(span, pos, 0);
	selection->pivot_pos = pos;
    } else {
	if (action == t_adjustdown) {
	    selection->pivot_pos = JotSpan_QuickP(span);
	    if (pos < selection->pivot_pos + (JotSpan_QuickL(span) >> 1))
		selection->pivot_pos += JotSpan_QuickL(span);
	}
	/* If we're adjusting, and the selection length is 0, make it
	   be length = 1, with the caret to the right of the selected
	   character. */
	if (pos == selection->pivot_pos)
	    pos += 1;

	if (pos < selection->pivot_pos)
	    JotSpan_QuickSet(span, pos, selection->pivot_pos - pos);
	else
	    JotSpan_QuickSet(span, selection->pivot_pos,
			     pos - selection->pivot_pos);
    }
    selection_expand(selection, selection->view);
    if (selection->view->controllers.selection_alter != JotView_SelectionAlterDefault)
	(*selection->view->controllers.selection_alter)(selection->view, selection->rank);

    JotText_ModifyViews(JotSpan_Text(span));
}

static int  CurrentMouseButton = 0;

/* start or continue a selection */
static void
selection_start(int action, caddr_t data)
{
    JotView	*view;
    wire_Wire	wire;
    int		canvas, rank, pd, level, pos, style;
    fixed	x, y;
    Selection	*selection;

    cps_selection_initiate(&canvas, &CurrentMouseButton, &rank, &level,
			   &pd, &style, &x, &y);
    wire = wire_Current();
    view = JotView_View(wire, canvas);
    selection = set_active_selection(wire, rank);
    selection->view = view;
    selection->rank = rank;
    selection->level = level;
    selection->pd = pd;
    selection->style = style;
    selection->inprogress = 1;
    if (action == t_adjustdown)
	pos = Jot_locate_mouse(view, x, y, TRUE);
    else
	pos = Jot_locate_mouse(view, x, y, FALSE);
    if (selection->span == 0)
	selection->span = JotSpan_NewI(view->text, pos, 0);
    else if (JotSpan_Text(selection->span) != view->text)
	JotSpan_SetText(selection->span, view->text, pos, 0);
    set_selection(selection, pos, action);
    if (rank == Jot_PRIMARY)
	view->display_caret = 0;
    if (view->controllers.mouse != JotView_MouseDefault)
	(*view->controllers.mouse)(view, CurrentMouseButton, Jot_BUTTONDOWN, pos);
}

/* adjust the current selection */
static void
selection_adjust()
{
    JotView	*v;
    Selection	*s;
    fixed	fx, fy;
    int		pos, y;

    cps_selection_adjust(&fx, &fy);
    y = floorfr(fy);
    s = active_selection(wire_Current());
    v = s->view;
    pos = Jot_locate_mouse(v, fx, fy, TRUE);
    if (y >= v->bbox.yt) {
	if (pos > 0) {
	    JotView_ScrollAbsolute(v, JotSpan_QuickP(v->top),
				   JotView_LinePosition(v, 0) -
				    (y - v->bbox.yt));
	    JotView_Update(v);
	    pos = Jot_locate_mouse(v, fx,
				   fixedi(JotView_LinePosition(v, 0)),
				   FALSE);
	}
    } else if (y < 0) {
	if (pos < JotText_Characters(v->text)) {
	    JotView_ScrollAbsolute(v,
				   Jot_locate_mouse(v, 0, fixedi(JotView_LinePosition(v, 0) + y), FALSE),
				   JotView_LinePosition(v, 0));
	    JotView_Update(v);
	    pos = Jot_locate_mouse(v, fx, fixedi(JotView_LinePosition(v, JotView_Lines(v) - 1)), FALSE);
	}
    }
    set_selection(s, pos, t_adjustdrag);
    if (v->controllers.mouse != JotView_MouseDefault)
	(*v->controllers.mouse)(v, CurrentMouseButton, Jot_MOUSEDRAGGED, pos);
}

static void
selection_finish()
{
    JotView	*v;
    Selection	*s;
    fixed	x, y;
    wire_Wire	wire;
    int		pos;

    cps_selection_adjust(&x, &y);
    s = active_selection(wire = wire_Current());
    v = s->view;
    pos = Jot_locate_mouse(v, x, y, TRUE);
/*
    set_selection(s, pos, t_adjustdrag);
 */
    s->inprogress = 0;
    unset_active_selection(wire);
    if (v->controllers.mouse != JotView_MouseDefault)
	(*v->controllers.mouse)(v, CurrentMouseButton, Jot_BUTTONUP, pos);
    CurrentMouseButton = 0;
}

static void
clear_selection(wire_Wire wire, int rank)
{
    Selection	*s;

    s = get_selection(wire, rank);
    JotText_ModifyViews(JotSpan_Text(s->span));
    s->view = 0;
}

static void
selection_deselect()
{
    wire_Wire	wire;
    int		rank;

    wire = wire_Current();	
    cps_deselect(&rank);
    clear_selection(wire, rank);
}

#define INCR_SELECTION_THRESH	0x2000

/* In this case, ROCK is a file descriptor. */

static int
rtf_incr_feeder(boolean first, char *buffer, int rock)
{
    return read(rock, buffer, INCR_SELECTION_THRESH);
}

/* In this case, ROCK is a JotSpan. */

static int
ascii_incr_feeder(boolean first, char *buffer, int rock)
{
    static int	offset;
    JotSpan	*selection_span, *span;
    int		left, last_pos, bytes;

    selection_span = (JotSpan *) rock;

    if (first)
	offset = 0;
    left = JotSpan_Length(selection_span) - offset;
    last_pos = JotSpan_Position(selection_span) + offset;
    bytes = jot_min(left, INCR_SELECTION_THRESH);

    span = JotSpan_New(JotSpan_Text(selection_span), last_pos, bytes);
	offset += bytes;
	JotSpan_Contents(span, buffer);
    JotSpan_Free(span);

    return bytes;
}

static void
send_incr_selection(int holder, int estimated_size, char *buffer,
		      int (*data)(boolean first, char *buffer, int rock),
		      int rock)
{
    static int	incr_start_tag = -1;
    boolean first = TRUE;
    boolean ok = FALSE;
    int	    length;

    if (incr_start_tag == -1)
	incr_start_tag = wire_AllocateTags(1);

    while ((length = (*data)(first, buffer, rock)) > 0) {
	if (first) {
	    cps_incrementstart(holder, estimated_size, &ok, incr_start_tag);
	    if (!ok)
		return;
	    first = FALSE;
	}
	cps_incrementappend(holder, buffer, length);
    }
    cps_incrementstop(holder);
}

int
jot_span_to_tmp_file(JotSpan *span, char *filename, int type)
{
    PSFILE  *psf;
    int	    length;

    sprintf(filename, "/tmp/jotXXXXXX");
    mktemp(filename);

    if ((psf = psio_open(filename, "w")) == 0)
	return -1;
    if (type == CONTENTS_RTF)
	length = Jot_write_rtf(JotSpan_Text(span), JotSpan_Position(span),
			       JotSpan_Length(span), psf);
    else
	length = JotText_Write(JotSpan_Text(span), JotSpan_Position(span),
			       JotSpan_Length(span), psio_fileno(psf));
    psio_close(psf);

    return length;
}

static void
send_contents_rtf(int holder, JotSpan *span)
{
    struct stat	stbuf;
    char	filename[256], buffer[INCR_SELECTION_THRESH];
    PSFILE	*psf;
    int		fd, length;

    length = jot_span_to_tmp_file(span, filename, CONTENTS_RTF);
    if (length < 0) {
fail:	cps_sendcontents(holder, "", 0);
	return;
    }

    if (length <= 0)
	goto fail;

    fd = open(filename, 0);
    if (length >= INCR_SELECTION_THRESH)
	send_incr_selection(holder, length, buffer, rtf_incr_feeder, fd);
    else {
	read(fd, buffer, length);
	cps_sendcontents(holder, buffer, length);
    }
    close(fd);
    unlink(filename);
}

static void
send_contents_ascii(int holder, JotSpan *span)
{
    char    buffer[INCR_SELECTION_THRESH];
    int	    length, bytes;

    length = JotSpan_Length(span);
    if (length >= INCR_SELECTION_THRESH) {
	send_incr_selection(holder, length, buffer, ascii_incr_feeder, (int) span);
	return;
    }
    bytes = JotSpan_Contents(span, buffer);
    if (bytes < 0)
	bytes = 0;
    cps_sendcontents(holder, buffer, bytes);
}

static void
selection_internal_transfer()
{
    wire_Wire	wire;
    int		x, y, rank, dest_token, src_token, canvas_token, dest_pos;
    JotText	*src, *dest;
    JotView	*dest_view;
    Selection	*s;
    char	filename[512];
    int		fd;
    PSFILE	*psf;

    wire = wire_Current();
    dest_token = wire_ReadInt();
    x = wire_ReadInt();
    y = wire_ReadInt();
    rank = wire_ReadInt();
    src_token = wire_ReadInt();
    canvas_token = wire_ReadInt();

    dest = (JotText *) JotText_text(wire, dest_token);
    src = (JotText *) JotText_text(wire, src_token);
    dest_view = JotView_View(wire, canvas_token);
    if (x == -1 && y == -1)
	dest_pos = JotText_Caret(dest);
    else
	dest_pos = Jot_locate_mouse(dest_view, fixedi(x), fixedi(y), FALSE);

    s = get_selection(wire, rank);
    if (s == 0 || s->span == 0 || JotSpan_Text(s->span) != src) {
err:	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"libjot: internal selection transfer error\n"));
	cps_return_boolean(dest_token, FALSE);
	return;
    }

    /* Pasting region to itself? */
    if (dest == src && dest_pos >= JotSpan_Position(s->span) &&
	dest_pos <= JotSpan_Position(s->span) + JotSpan_Length(s->span)) {
	cps_return_boolean(dest_token, FALSE);
	return;
    }
    if (jot_span_to_tmp_file(s->span, filename,
			     (src->nstylerefs > 0 ?
			      CONTENTS_RTF : CONTENTS_ASCII)) < 0)
	goto err;
    if ((psf = psio_open(filename, "r")) == NULL)
	goto err;
    /* delete the pending delete primary selection, if it exists,
       and we're pasting into it */
    JotSelection_BytesInserted(dest, &dest_pos, 0);

    if (src->nstylerefs > 0)
	Jot_read_rtf(dest, dest_pos, psf);
    else
	JotText_Read(dest, dest_pos, psio_fileno(psf));

    unlink(filename);
    cps_return_boolean(dest_token, TRUE);
}

Selection *
init_shelf_selection(wire_Wire wire)
{
    JotText		*new;
    Selection		*s;
    struct s_connection	*c;

    c = &connection_info[wire];
    s = &c->selections[Jot_SHELF];
    if (c->shelf_text == 0) {
	if ((c->shelf_text = JotText_New(0)) == 0)
	    return 0;
	s->span = JotSpan_New(c->shelf_text, 0, 0);
    }
    assert(s->span != 0);
    JotSpan_SetText(s->span, c->shelf_text, 0, 0);
    s->rank = Jot_SHELF;

    return s;
}

static void
selection_checkpoint()
{
    wire_Wire	wire;
    int		src_token, length, src_rank;
    JotText	*src, *shelf_text;
    Selection	*s, *shelf;
    char	filename[512];
    int		fd;
    PSFILE	*psf;
    
    src_token = wire_ReadInt();
    src_rank = wire_ReadInt();
    wire = wire_Current();
    src = (JotText *) JotText_text(wire, src_token);

    s = get_selection(wire, src_rank);
    if (s == 0 || s->span == 0 || JotSpan_Text(s->span) != src) {
err:	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"libjot: checkpoint selection error\n"));
	cps_resume(src_token, "null");
	return;
    }

    if ((length = jot_span_to_tmp_file(s->span, filename,
				       (src->nstylerefs > 0 ?
					CONTENTS_RTF : CONTENTS_ASCII))) < 0)
	goto err;
    if ((psf = psio_open(filename, "r")) == NULL)
	goto err;

    shelf = init_shelf_selection(wire);
    shelf_text = JotSpan_Text(shelf->span);
    JotText_Clear(shelf_text);
    JotText_SetDefaultRuler(shelf_text, JotText_DefaultRuler(src));
    if (src->nstylerefs > 0)
	Jot_read_rtf(shelf_text, 0, psf);
    else
	JotText_Read(shelf_text, 0, psio_fileno(psf));
    JotSpan_Set(shelf->span, 0, JotText_Characters(JotSpan_Text(shelf->span)));
    unlink(filename);

    cps_return_selection(src_token, JotText_Holder(shelf_text, wire));
}

static void
selection_request()
{
    wire_Wire		wire;
    int			holder, rank, request;
    Selection		*s;

    wire = wire_Current();
    cps_selectionrequest(&holder, &rank, &request);
    s = get_selection(wire, rank);
    switch (request) {
    case CONTENTS_ASCII:
    case CONTENTS_RTF:
	if (JotSpan_Length(s->span) <= 0) {
	    cps_sendcontents(holder, "", 0);
	    return;
	}

	if (request == CONTENTS_ASCII)
	    send_contents_ascii(holder, s->span);
	else
	    send_contents_rtf(holder, s->span);
	break;

    case SELECTION_OBJSIZE:
	cps_return_integer(holder, JotSpan_Length(s->span));
	break;

    default:
	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"libjot: unknown selection request: %d\n"), request);
	break;
    }
}

static boolean	    selection_done;
static int	    selection_type;
static Bytestring   *selection_data = 0;

static void
incr_append()
{
    JotView *view;
    JotText *text;
    int	    canvas, length, pos;

    canvas = wire_ReadInt();
    length = wire_ReadInt();
    view = JotView_View(wire_Current(), canvas);
    text = JotView_Text(view);

    if (!Bytestring_RoomFor(selection_data, length)) {
	fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"jot: unable to allocate %d bytes for selection.\n"),
		length);
	wire_SkipEvent();
	return;
    }

    pos = Bytestring_Length(selection_data);
    Bytestring_MoveGap(selection_data, pos);
    wire_ReadString((char *) &Bytestring_CharAt(selection_data, pos - 1) + 1);
    Bytestring_BytesInserted(selection_data, pos, length);

    if (selection_type == CONTENTS_ASCII) {
	JotText_InsertCharacters(text, JotText_Caret(text),
				 (char *) &Bytestring_CharAt(selection_data, pos - 1) + 1,
				 length);
	Bytestring_Delete(selection_data, 0,
			  Bytestring_Length(selection_data));
    }
}

static void
incr_stop()
{
    JotView *view;
    int	    canvas;
    PSFILE  *psf;

    canvas = wire_ReadInt();
    view = JotView_View(wire_Current(), canvas);
    selection_done = TRUE;
    if (selection_type == CONTENTS_RTF) {
	psf = psio_sopen(&Bytestring_CharAt(selection_data, 0),
			 Bytestring_Length(selection_data), "r");
	Jot_read_rtf(view->text, JotText_Caret(view->text), psf);
	psio_close(psf);
    }
}

static void
drag_text()
{
    Selection	*s;
    wire_Wire	wire;
    char	buffer[10];
    int		canvas, length;

    canvas = wire_ReadInt();
    wire = wire_Current();

    s = get_selection(wire, Jot_PRIMARY);
    buffer[0] = '\0';
    length = 0;
    if (s != 0 && s->span != 0) {
	JotSpan	*span;
	
	length = jot_min(sizeof buffer, JotSpan_Length(s->span));
	span = JotSpan_New(s->view->text, JotSpan_Position(s->span), length);
	JotSpan_Contents(span, buffer);
	JotSpan_Free(span);
    }
    cps_sendcontents(canvas, buffer, length);
}

static void
selection_reception()
{
    register JotView	*v;
    register PSFILE	*psf;
    int			canvas, w, x, y;
    struct timeval	timeout_tv;

    w = wire_WireToInt(wire_Current());
    canvas = wire_ReadInt();
    x = wire_ReadInt();
    y = wire_ReadInt();
    selection_type = wire_ReadInt();

    selection_data = Bytestring_New(1024);

    v = JotView_View(w, canvas);
    if (x > 0 && y > 0)
	JotText_SetCaret(v->text, Jot_locate_mouse(v, fixedi(x), fixedi(y),
						   FALSE));
    timeout_tv.tv_sec = 5;
    timeout_tv.tv_usec = 0;
    selection_done = B_FALSE;
    while (!selection_done) {
	if (!wire_Notify(&timeout_tv)) {
	    fprintf(stderr, dgettext (LIBJOT_TEXTDOMAIN,
		"jot: selection timed out\n"));
	    cps_reactivate_canvas(JotView_Canvas(v));
	    break;
	}
    }
    Bytestring_Free(selection_data);
    selection_data = 0;
}

static void
selection_delete()
{
    register Selection	    *s;
    wire_Wire		    wire;
    int			    rank;

    wire = wire_Current();
    rank = wire_ReadInt();
    s = get_selection(wire, rank);
    if (s != 0 && (s->view == 0 || !s->view->readonly))
	JotSpan_DeleteContents(s->span);
}

static void
selection_attach_insertion_point()
{
    JotView	*v;
    JotSpan	*sp;
    wire_Wire	wire;
    int		canvas, rank, where, point;
    fixed	x, y;

    cps_insertion_point(&canvas, &rank, &x, &y, &where);
    v = JotView_View(wire = wire_Current(), canvas);
    sp = get_selection(wire, rank)->span;
    switch (where) {
    case LOW_END:
	point = JotSpan_QuickP(sp);
	break;

    case HIGH_END:
	point = JotSpan_QuickP(sp) + JotSpan_QuickL(sp);
	break;

    case NEAR_END:
    case FAR_END:
	{
	    int pos0, pos1;

	    point = Jot_locate_mouse(v, x, y, TRUE);
	    pos0 = JotSpan_QuickP(sp);
	    pos1 = pos0 + JotSpan_QuickL(sp);
	    if ((where == NEAR_END && point - pos0 < pos1 - point) ||
		(where == FAR_END && point - pos0 > pos1 - point))
		point = pos0;
	    else
		point = pos1;
	    break;
	}

    case AT_POINT:
	point = Jot_locate_mouse(v, x, y, FALSE);
	break;
    }
    JotText_SetCaret(v->text, point);
    /* This is necessary in case the caret hasn't moved, yet we want
       the view updated.  Often this means the difference between
       displaying the caret and not displaying it, because of a
       race condition between updating after
       ATTACH-INSERTION-POINT, and the immediately following
       ADJUST_STOP, which no longer updates like it used to. */

    JotText_ModifyViews(v->text);
    v->display_caret = 1;
}

static void
selection_inselection()
{
    Selection	*s;
    JotSpan	*sp;
    JotView	*view;
    wire_Wire	wire;
    int		rank, canvas, pos;
    boolean	is_in;
    fixed	x, y;

    cps_inselection(&canvas, &rank, &x, &y);
    wire = wire_Current();
    view = JotView_View(wire, canvas);
    s = get_selection(wire, rank);
    pos = Jot_locate_mouse(view, x, y, FALSE);
    sp = s->span;
    is_in = (pos >= JotSpan_QuickP(sp) &&
	     pos < JotSpan_QuickP(sp) + JotSpan_QuickL(sp));
    cps_return_boolean(canvas, is_in);
}

static void
selection_querystart()
{
    JotView *v;
    fixed   x, y;
    int	    cv;

    cps_selection_querystart(&cv, &x, &y);
    v = JotView_View(wire_Current(), cv);
    if ((*v->controllers.selection_start)(v, Jot_locate_mouse(v, x, y, FALSE)))
	cps_return_boolean(cv, TRUE);
    else
	cps_return_boolean(cv, FALSE);
}

static void
update_caret(JotView *v)
{
    if (v->caret.where)
	cps_caretat(v->caret.p.x, v->caret.p.y);
    v->caret = v->new_caret;
    if (v->caret.where)
	cps_caretat(v->caret.p.x, v->caret.p.y);
    memset((char *) &v->new_caret, 0, sizeof (v->new_caret));
}

static void
default_middle(Jot_lineinfo *li, fixed x, fixed y, fixed w)
{
    cps_rectpath(x, y - fixedi(li->height.descent),
		 w, fixedi(li->height.ascent + li->height.descent));
}

static void
underscore_middle(Jot_lineinfo *li, fixed x, fixed y, fixed w)
{
    cps_fmoveto(x, y);
    cps_flineto(x + w - fixedi(1), y);
}

static void
strikethru_middle(Jot_lineinfo *li, fixed x, fixed y, fixed w)
{
    y = y - fixedi(li->height.descent) +
	    fixedi(li->height.ascent + li->height.descent) / 2;
    cps_fmoveto(x, y);
    cps_flineto(x + w - fixedi(1), y);
}

static void
highlight_fill(JotView *v)
{
    cps_setpixel(v->xor_pixel);
    v->gs.color = 0;
    cps_sel_fill();
}

static void
highlight_stroke(JotView *v)
{
    cps_setpixel(v->xor_pixel);
    v->gs.color = 0;
    cps_sel_stroke();
}

static struct highlighting {
    void    (*proc)();
    void    (*commit)();
} highlight_ops[NSTYLES] = {
    default_middle, highlight_fill,
    underscore_middle, highlight_stroke,
    strikethru_middle, highlight_stroke,
};

static
highlight_region(JotView *v, Jot_view_coord *start,
		 Jot_view_coord *end, int style)
{
    if (start->where == 0)
	return;
    assert(start->where->fs.y >= end->where->fs.y);
    if (start->where->fs.y == end->where->fs.y) {
	if (start->p.x == end->p.x)
	    return;
	(*highlight_ops[style].proc)(start->where, start->p.x,
				     start->where->fs.y,
				     end->p.x - start->p.x);
    } else {
	Jot_lineinfo	*li = start->where;

	/* first line */
	(*highlight_ops[style].proc) (li, start->p.x,
				      start->where->fs.y,
				      li->cx1 - start->p.x);

	/* the middle lines */
	for (li = li + 1; li->fs.y > end->where->fs.y; li += 1)
	    (*highlight_ops[style].proc)(li, li->cx0, li->fs.y,
					 li->cx1 - li->cx0);

	/* the last line */
	(*highlight_ops[style].proc)(li, li->cx0, li->fs.y,
				     end->p.x - li->cx0);
    }
}

static void
update_highlight(JotView *v, int rank)
{
    Jot_lineinfo	*li;
    Jot_view_coord	begin, end;
    Jot_view_region	*new, *old;
    int			style;

    new = &v->new_highlights[rank];
    old = &v->highlights[rank];
    style = new->style;
    if (new->begin.where == 0 || old->begin.where == 0 ||
	new->end.pos < old->begin.pos || old->end.pos < new->begin.pos) {
	highlight_region(v, &old->begin, &old->end, old->style);
	(*highlight_ops[old->style].commit)(v);
	highlight_region(v, &new->begin, &new->end, new->style);
	(*highlight_ops[new->style].commit)(v);
    } else {
	if (old->begin.pos < new->begin.pos)
	    highlight_region(v, &old->begin, &new->begin, style);
	else
	    highlight_region(v, &new->begin, &old->begin, style);

	if (old->end.pos > new->end.pos)
	    highlight_region(v, &new->end, &old->end, style);
	else
	    highlight_region(v, &old->end, &new->end, style);
	(*highlight_ops[style].commit)(v);
    }
    *old = *new;
}

static void
update_highlights(JotView *v)
{
    Jot_lineinfo    *li, *end;
    register int    i;

    for (i = 0; i < Jot_N_SELECTIONS; i++) {
	if (v->new_highlights[i].begin.where == 0 &&
	    v->highlights[i].begin.where == 0)
	    continue;
	update_highlight(v, i);
    }
    memset((char *) v->new_highlights, 0, sizeof (v->new_highlights));
}

static
null_proc()
{
}

static
scan_handleeol(Jot_formatter_state *fs, Jot_formatter_info *fi,
	       Jot_lineinfo *li, int pos, int ntabs)
{
    return pos;
}

static Jot_formatter_ops scan_ops = {
    null_proc,
    null_proc,
    scan_handleeol
};

/* Calculate the selection.  This means find the begin and end points of each
   visible selection, and then figure out how to highlight it, given what
   is currently highlighted (if anything).  If we're lucky, this view isn't
   even part of the selection! */

void
JotView_CalculateSelection(JotView *v)
{
    Jot_lineinfo	*li, *end;
    JotSpan		*span;
    Selection		*s;
    Jot_view_coord	*points[1 + Jot_N_SELECTIONS * 2];
    int			npoints = 0;
    int			top, bottom, rank, point;

    if (v->vlines == 0)
	return;
    top = JotSpan_QuickP(v->top);
    bottom = v->bottom;

    v->new_caret.pos = JotText_Caret(v->text);
    if (v->display_caret && !v->readonly)
	points[npoints++] = &v->new_caret;

    for (li = v->newinfo, end = &v->newinfo[v->vlines]; li <= end; li++)
	li->hasselection = li->hascaret = 0;

    for (rank = 0; rank < Jot_N_SELECTIONS; rank++) {
	Jot_view_region	*r;
	int		pos0, pos1;

	s = get_selection(JotView_Wire(v), rank);
	if (s == 0 || s->view == 0 || s->view->text != v->text)
	    continue;
	r = &v->new_highlights[rank];
	r->style = s->style;

	span = s->span;
	pos0 = JotSpan_QuickP(span);
	pos1 = pos0 + JotSpan_QuickL(span);
	r->begin.pos = pos0;
	r->end.pos = pos1;
	if (pos1 <= top)
	    continue;
	if (pos0 > bottom)
	    continue;
	if (pos0 < top) {
	    r->begin.where = v->newinfo;
	    r->begin.p.x = v->newinfo[0].cx0;
	    r->begin.p.y = v->newinfo[0].fs.y;
	    r->begin.pos = top;
	}
	if (pos1 > bottom) {
	    Jot_lineinfo    *li;

	    li = &v->newinfo[v->vlines - 1];
	    r->end.where = li;
	    r->end.p.x = li->cx1;
	    r->end.p.y = li->fs.y;
	    r->end.pos = bottom;
	}
	if (r->begin.where == 0)
	    points[npoints++] = &r->begin;
	if (r->end.where == 0)
	    points[npoints++] = &r->end;
    }

    /* now find the lines which contain those points, and
       call scan_and_apply */
    for (point = 0; point < npoints; point++) {
	register int    pos, i;
	Jot_view_coord	*p;

	p = points[point];
	pos = p->pos;
	for (li = v->newinfo, i = v->vlines; --i >= 0; li++) {
	    if (pos < JotSpan_QuickP(li->text) || pos > bottom)
		break;
	    if (JotSpan_QuickP(li->text) <= pos &&
		JotSpan_QuickP(li->text) + li->usedlength >= pos) {
		Jot_formatter_info  fi;

/*		Jot_get_fi_parameters(li, &fi, JotSpan_QuickP(li->text)); */
		fi = li->fi;
		p->where = li;
		p->p.x = li->cx1;
		p->p.y = li->fs.y;
		Jot_scan_and_apply(li, &fi, &scan_ops,
				   FIXED_HUGE, points[point]);
	    }
	}
    }

    for (rank = 0; rank < Jot_N_SELECTIONS; rank++) {
	if ((li = v->new_highlights[rank].begin.where) == 0)
	    continue;
	end = v->new_highlights[rank].end.where;
	for (; li <= end; li++)
	    li->hasselection = 1;
    }
    if (v->new_caret.where != 0)
	v->new_caret.where->hascaret = 1;
}

JotView_DrawSelection(JotView *v)
{
    update_caret(v);
    update_highlights(v);
}

void
Selection_ViewDamaged(JotView *v)
{
    int	i;

    v->caret.where = 0;
    for (i = 0; i < Jot_N_SELECTIONS; i++)
	v->highlights[i].begin.where = 0;
}

void
JotView_EraseHighlights(JotView *v)
{
    update_highlights(v);
}

void
JotView_EraseCaret(JotView *v)
{
    update_caret(v);
}

void
JotSelection_BytesInserted(JotText *t, int *pos, int n)
{
    JotSpan *sp;

    if (is_selection_active(wire_Current(), Jot_PRIMARY))
	return;
    if ((sp = JotSelection_Span(t, Jot_PRIMARY)) != 0 &&
	JotSpan_Text(sp) == t &&
	(*pos >= JotSpan_Position(sp) && *pos <= JotSpan_Position(sp) + JotSpan_Length(sp)) &&
	(Jot_selection_pendingdelete(t, Jot_PRIMARY) == TRUE)) {
	JotSpan_DeleteContents(sp);
	JotSelection_Clear(t, Jot_PRIMARY);
	*pos = JotSpan_Position(sp);
    }
}

void
JotSelection_LinesMoved(JotView *v, Jot_lineinfo *new,
			Jot_lineinfo *old, int span)
{
    Jot_view_region *r;
    Jot_lineinfo    *n, *o;
    int		    i;

    for (i = 0; i < Jot_N_SELECTIONS; i++) {
	if ((r = &v->highlights[i])->begin.where == 0)
	    continue;

	n = new - span;
	for (o = old - span; o < old; o++)
	    if (o->hasselection)
		break;
	if (o == old) {
	    o = old - span;
	    if ((o->fs.y < r->end.p.y && n->fs.y >= r->begin.p.y) ||
		(o->fs.y > r->begin.p.y && new[-1].fs.y <= r->end.p.y))
		r->begin.where = 0;
	    continue;
	} else {
	    /* if we're scrolling half a selection, take the thing down */
	    if (o > v->lineinfo && o[-1].hasselection && o[-1].text->modified) {
		JotView_EraseHighlights(v);
		return;
	    }
	}

	o = old - span;

	/* check for beginning of selection */
	for (o = old - span; n < new && o < r->begin.where; n++, o++)
	    ;
	if (o > r->begin.where)
	    r->begin.p.x = o->cx0;	/* x is same, y is different */
	r->begin.p.y = n->fs.y;
	r->begin.where = n;

	/* now check the end */
	for (; n < new && o < r->end.where; n++, o++)
	    ;
	if (o == old) {
	    o -= 1;	    /* = old - 1 */
	    n -= 1;
	}
	if (o < r->end.where)
	    r->end.p.x = o->cx1;	/* x is same, y is different */
	r->end.p.y = n->fs.y;
	r->end.where = n;
    }
    update_caret(v);
}

boolean
JotSelection_SetLevel(JotView *view, int rank, int level)
{
    Selection	*s;

    s = get_selection(JotView_Wire(view), rank);
    if (s == 0 || level < Jot_CHARACTER || level > Jot_BUFFER ||
	s->view->text != view->text)
	return_error(FALSE, Jot_ERANGECHECK);
    s->level = level;
    selection_expand(s, view);

    return TRUE;
}

boolean
JotSelection_Clear(JotText *text, int rank)
{
    Selection	*s;
    wire_Wire	wire;

    wire = wire_Current();
    if (is_selection_active(wire, Jot_PRIMARY))
	return_error(FALSE, Jot_ESELECTION);
    s = get_selection(wire, rank);
    if (s == 0)
	return_error(FALSE, Jot_ESELECTION);
    if (s->view->text != text)
	return_error(FALSE, Jot_ERANGECHECK);
    cps_clear_selection(rank);

    return TRUE;
}

JotSpan *
JotSelection_Span(JotText *text, int rank)
{
    Selection	*s;

    s = get_selection(wire_Current(), rank);
    if (s == 0)
	return_error((JotSpan *) 0, Jot_ERANGECHECK);
    if (s->view == 0 || JotSpan_Text(s->span) != text)
	return_error((JotSpan *) 0, Jot_ESELECTION);
    return s->span;
}

boolean
JotSelection_Set(JotSpan *span, int rank, int pending)
{
    Selection	*s;
    JotText	*text;
    JotView	*view;
    wire_Wire	wire;

    if (rank != Jot_PRIMARY)
	return_error(FALSE, Jot_ERANGECHECK);
    if ((text = JotSpan_Text(span)) == 0)
	return_error(FALSE, Jot_ETEXT);

    view = text->views;
    s = get_selection_ptr(JotView_Wire(view), rank);
    s->level = Jot_CHARACTER;
    s->view = view;
    s->rank = rank;
    s->pd = pending;
    s->style = STYLE_DEFAULT;	    /* REMIND: this needs work */
    s->inprogress = 0;
    if (s->span == 0)
	s->span = JotSpan_NewI(text, 0, 0);
    else if (JotSpan_Text(s->span) != text)
	JotSpan_SetText(s->span, text, 0, 0);
    wire = wire_Current();
	wire_SetCurrent(JotView_Wire(view));
	set_selection(s, JotSpan_QuickP(span), t_selectat);
	set_selection(s, JotSpan_QuickP(span) + JotSpan_QuickL(span),
		      t_adjustdown);
	cps_own_selection(JotText_Holder(text, JotView_Wire(view)), rank);
    wire_SetCurrent(wire);
}

/* Returns the contents of a selection in a malloc'd string.  It's
   up to the user to free this up. */
char *
JotSelection_Contents(JotText *text, int rank)
{
    static int	    tag = -1;
    char	    *cp, *contents;
    int		    nbytes = 0;
    PSFILE	    *psin;    
    JotSpan	    *s;

    if ((s = JotSelection_Span(text, rank)) != 0) {
	contents = jot_alloc(JotSpan_Length(s) + 1);
	JotSpan_Contents(s, contents);
	contents[JotSpan_Length(s)] = '\0';
	return contents;
    }

    if (tag == -1)
	tag = wire_AllocateTags(1);

    cps_get_selection(rank, &nbytes, tag);
    if (nbytes == -1)
	return NULL;
    cp = contents = jot_alloc(nbytes + 1);
    psin = wire_PSinput(wire_Current());
    while (--nbytes >= 0) {
	int c;

	c = psio_getc(psin);
	if (cp != 0)
	    *cp++ = c;
    }
    if (cp != 0)
	*cp++ = '\0';

    return contents;
}

boolean
Jot_selection_pendingdelete(JotText *text, int rank)
{
    Selection	*s;

    s = get_selection(wire_Current(), rank);
    if (s == 0 || s->view == 0)
	return_error(FALSE, Jot_ESELECTION);
    if (s->view->text != text)
	return_error(FALSE, Jot_ERANGECHECK);

    return (s->pd == 1) ? TRUE : FALSE;
}

void
Jot_selection_WireReopened(wire_Wire wire)
{
    if (wire >= max_connection)
	return;

    memset(&connection_info[wire], 0, sizeof (connection_info[0]));
}

	
