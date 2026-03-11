/*
 *	@(#)formatter.c 1.56 92/07/13 Copyright 1990-91 Sun Microsystems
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

#include <jot/jot.h>
#include <jot/selection.h>
#include "assert.h"
#include "jot_private.h"
#include "psinter.h"

#if defined(SUNOS41)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#else
#   include <libintl.h>
#endif 


/* The central part of the formatter is the routine scan_and_apply.  It
   scans a line of the text, applies formatting directives, and calls
   routines at key points in the line: when a substring is fully
   assembled; when the end of the line is reached; and to deal with
   eraseing rectangles.  Which routines get called is determined by a set
   of procedure pointers passed in to scan_and_apply. */

static int null_proc();
static int measure_handleeol();
static int output_handlestring();
static int null_handleeol();
static int output_handleeol();
static int tryrop();

static Jot_formatter_ops output_ops = {
    output_handlestring,
    null_proc,
    output_handleeol
};

static Jot_formatter_ops null_ops = {
    null_proc,
    null_proc,
    null_handleeol
};

static Jot_formatter_ops locate_ops = {
    null_proc,
    null_proc,
    null_handleeol
};

static Jot_formatter_ops measure_ops = {
    null_proc,
    null_proc,
    measure_handleeol
};

void
Jot_get_fi_parameters(Jot_lineinfo *lni, Jot_formatter_info *fi, int pos)
{
    Jot_font	*f;
    int		ascent, facecode;

    Jot_calculate_fi_parameters(lni->fs.v->text, fi, pos);
    f = fi->font;
    facecode = (fi->parameters[Jot_BOLD] ? Jot_FC_BOLD : 0) +
	       (fi->parameters[Jot_ITALIC] ? Jot_FC_ITALIC : 0);
    if (f->size != fi->parameters[Jot_FONT_SIZE] ||
	f->family != (JotFont *) fi->parameters[Jot_FONT] ||
	f->facecode != facecode)
	fi->font = f =
	    (Jot_font *) Jot_font_from_family(
	               (JotFont *) fi->parameters[Jot_FONT],
		       facecode,
		       fi->parameters[Jot_FONT_SIZE],
		       lni->fs.v->printer_match);
    lni->height.ascent = jot_max(fi->parameters[Jot_BASELINE_OFFSET] + roundfr(f->ascent),
			      lni->height.ascent);
    lni->height.descent = jot_max(-fi->parameters[Jot_BASELINE_OFFSET] + roundfr(f->descent),
			       lni->height.descent);
}


void
JotView_InitGS(JotView *v)
{
    v->gs.color = 0;
    v->gs.font = 0;
}

extern boolean	JotView_PartialUpdate(/* view */);

/* Scan a line and apply formatter ops at certain places.  Those
   places are (1) whenever there is a style change; (2) whenever
   there is a tab; (3) at the end of the line.  If POINT is not
   NULL, that is a buffer position that we care about, and if that
   position is encountered during the scan, information regarding
   the X/Y of that buffer position will be recorded in POINT.

   There are quite a few things to watch out for in this routine.
   The first is fi_accurate_since_last_break.  It's a bad name for
   what I am trying to do.  Basically, whenever a potential break
   is encountered (which is usually every Space character), we have
   to make sure that we know what the formatter_info was back when
   that break occurred, in case we end up backing up to that space
   when we reach the end of the line.  This depends on the kind of
   formatting we're doing, of course.  So, instead of copying the
   formatter_info every time a break character is reached, we copy
   only when we reach a new styleref.

   Also, there is savefi.  Whenever we calculate a new
   formatter_info, there is a chance that the character we're
   looking at right then doesn't fit on the line.  If that's the
   case, we have to restore the formatter_info to what it was
   before we encountered the new styleref.  So if we are about to
   break out of the loop because of the xlimit being reached, we
   check to see if we JUST calculated a new formatter_info, and if
   so, restore it.  */

#define check_pos_of_interest()					\
    if (pos == pos_of_interest) {				\
	point->where = li;					\
	point->p.x = li->fs.x;					\
	point->p.y = li->fs.y +					\
	    fixedi(fi->parameters[Jot_BASELINE_OFFSET]);	\
    }


Jot_scan_and_apply(Jot_lineinfo *li, Jot_formatter_info *fi, 
		Jot_formatter_ops *fo, fixed xlimit,
		Jot_view_coord *point)
{
    Bytestring		*b = li->text->owner->data;
    JotView		*v = li->fs.v;
    fixed		*widths;
    int			pos = JotSpan_QuickP(li->text);
    int			bufptr = 0;
    fixed		newx, spshim;
    char		buf[512];
    int			tabcount = 0;
    int			plimit = pos + li->linelength;
    int			pos_of_interest = -1;
    int			tabwidth, newpos;
    boolean		fi_at_last_break_accurate = FALSE;
    Jot_formatter_info	savefi;
    Jot_line_height	saveheight;

    if (plimit > b->size)
	plimit = b->size;
    li->fs.nsp = 0;
    li->modx = fixedi(2);

    li->fs.x = fixedi(v->bbox.xl + fi->parameters[Jot_LEFT_INDENT]) + li->fs.xoffset;
    if (pos == 0 || Bytestring_CharAt(b, pos - 1) == '\n')
	li->fs.x += fixedi(fi->parameters[Jot_FIRST_INDENT]);
    if (fo == &output_ops)
	li->cx0 = li->fs.x;
    li->fs.x0 = li->fs.x;
    widths = fi->font->width;
    if (li->fs.ntabs > 0)
	spshim = 0;
    else
	spshim = li->fs.spshim;
    newx = li->fs.x;

    if (point != 0)
	pos_of_interest = point->pos;
    savefi = *fi;
    saveheight = li->height;
    fi->next_style_pos = pos + li->first_style_offset;

    tabwidth = floorfr(widths[' '] * 8);
    for (; pos < plimit; pos += 1, li->fs.x = newx) {
	register int	c = Bytestring_CharAt(b, pos);

	if (pos == li->modpos) {
	    bufptr = 0;
	    li->modx = li->fs.x0 = li->fs.x;
	}
	if (pos == fi->next_style_pos) {
	    if (pos > li->modpos)
		(*fo->handlestring)(&li->fs, fi, buf, bufptr, spshim);
	    li->fs.x0 = li->fs.x;
	    bufptr = 0;
	    if (!fi_at_last_break_accurate) {
		li->fs.heightatlastbreak = li->height;
		li->fs.fiatlastbreak = *fi;
		fi_at_last_break_accurate = TRUE;
	    }
	    saveheight = li->height;
	    savefi = *fi;
	    Jot_get_fi_parameters(li, fi, pos);
	    widths = fi->font->width;
	}
	check_pos_of_interest();
	if (c <= ' ' || c == '\177') {
	    if (c == ' ' || c == '\n') {
		li->fs.posatlastbreak = pos;
		li->fs.xatlastbreak = li->fs.x;
		fi_at_last_break_accurate = FALSE;
		if (c == '\n') {
		    pos++;
		    break;
		}
		li->fs.nsp++;
		buf[bufptr++] = ' ';
		newx = li->fs.x + widths[' '] + spshim;
		goto xcheck;
	    } else if (c == '\t') {
		fi_at_last_break_accurate = FALSE;
		newx = li->fs.x +
		    fixedi(tabwidth - (floorfr(li->fs.x) - v->bbox.xl) % tabwidth);
		li->fs.posatlastbreak = -1;
		if (pos > li->modpos)
		    (*fo->handlestring)(&li->fs, fi, buf, bufptr, spshim);
		tabcount += 1;
		if (tabcount == li->fs.ntabs)
		    spshim = li->fs.spshim;
		li->fs.nsp = 0;
		li->fs.x0 = newx;
		bufptr = 0;
		goto xcheck;
	    } else {
		buf[bufptr++] = '^';
		newx += widths['^'];
		c = (c < ' ') ? c + '@' : '?';
	    }
	}
	newx += widths[c];
	if (widths[c] != 0)
	    buf[bufptr++] = c;
xcheck:	if (newx > xlimit) {
	    if (pos == savefi.next_style_pos) {
		*fi = savefi;
		li->height = saveheight;
	    }
	    if (fo == &locate_ops && (newx + li->fs.x) >> 1 < xlimit && pos + 1 < plimit)
		pos++;
	    break;
	}
    }

    check_pos_of_interest();

    if (pos == b->size || li->fs.posatlastbreak == -1) {
	li->fs.posatlastbreak = pos;
	li->fs.xatlastbreak = li->fs.x;
	fi_at_last_break_accurate = FALSE;
    }
    if (!fi_at_last_break_accurate) {
	li->fs.heightatlastbreak = li->height;
	li->fs.fiatlastbreak = *fi;
    }

    if (pos > li->modpos)
	(*fo->handlestring) (&li->fs, fi, buf, bufptr, li->fs.spshim);
    newpos = (*fo->handleeol) (&li->fs, fi, li, pos, tabcount);

    if (fo == &output_ops) {
	li->cx1 = li->fs.x;
	if (Bytestring_CharAt(b, newpos - 1) == '\n')
	    li->cx1 += widths[' '];
	if (li->cx1 > xlimit)
	    li->cx1 = xlimit;
    }
    /* If we encountered a style change between our position BEFORE
       we handle eol and our position AFTER we handle eol, make sure the
       next call to layoutline immediately calculates the formatter info. */
    if (pos <= fi->next_style_pos && newpos > fi->next_style_pos)
	fi->next_style_pos = newpos;

    return newpos;
}

static
null_proc()
{
}

static
null_handleeol(Jot_formatter_state *fs, Jot_formatter_info *fi,
	       Jot_lineinfo *li, int pos, int ntabs)
{
    return pos;
}

static
output_handleeol(Jot_formatter_state *fs, Jot_formatter_info *fi,
		 Jot_lineinfo *li, int pos, int ntabs)
{
    return li->text->pos + li->usedlength;
}

/* End-of-line handler when measuring & laying out a line.  It's major
   task is trimming trailing spaces & determining how much to add to the
   width of each space character (fs->spshim). */

static
measure_handleeol(Jot_formatter_state *fs, Jot_formatter_info *fi,
		  Jot_lineinfo *li, int pos, int tabcount)
{
    register Bytestring	*b;
    register int	c;

    b = li->text->owner->data;

    JotSpan_QuickSetL(li->text, (pos - JotSpan_QuickP(li->text)) +
		      (pos == Bytestring_Length(b)));
    li->fs.ntabs = tabcount;
    /* When checking out linestyle, use whatever linestyle was in effect
       at the beginning of the line.  Linestyle changes in the middle of
       the line don't make much sense I don't think. */
    if (li->fi.parameters[Jot_LINE_STYLE] < Jot_CHARACTER_WRAP) {
	register fixed	err;

	err = fixedi(fs->v->bbox.xr - fi->parameters[Jot_RIGHT_INDENT])
	    - fs->xatlastbreak;
	pos = fs->posatlastbreak;
	li->linelength = pos - JotSpan_QuickP(li->text);
	li->height = fs->heightatlastbreak;
	*fi = fs->fiatlastbreak;

	while (pos > 0 && (c = Bytestring_CharAt(b, pos - 1)) == ' ') {
	    pos--;
	    fs->nsp--;
	    err += fi->font->width[' '];
	}

	switch (li->fi.parameters[Jot_LINE_STYLE]) {
	case Jot_JUSTIFY:
	    if (fs->nsp > 1 && fs->posatlastbreak < b->size
		    && Bytestring_CharAt(b, fs->posatlastbreak) != '\n')
		fs->spshim = err / (short) (fs->nsp - 1);
	    break;

	case Jot_RIGHT_ALIGN:
 	    fs->xoffset = err;
	    break;

	case Jot_CENTER:
	    fs->xoffset = err / 2;
	    break;
	}
	pos = fs->posatlastbreak;
	if (li->modpos >= JotSpan_QuickP(li->text) + li->linelength)
	    li->modx = li->fs.xatlastbreak;
	c = -1;
	while (pos < b->size && (c = Bytestring_CharAt(b, pos)) == ' ')
	    pos++;
    } else {
	li->linelength = pos - JotSpan_QuickP(li->text);
	if (Bytestring_CharAt(b, pos - 1) == '\n')
	    li->linelength -= 1;
	if (li->modpos >= JotSpan_QuickP(li->text) + li->linelength)
	    li->modx = li->fs.x;
	if (fi->parameters[Jot_LINE_STYLE] == Jot_CHARACTER_CLIP) {
	    pos = fs->posatlastbreak;
	    while (pos < b->size && (c = Bytestring_CharAt(b, pos)) != '\n')
		pos++;
	}
    }
    if (c == '\n')
	pos++;

    li->usedlength = pos - JotSpan_QuickP(li->text);
    if (JotSpan_QuickL(li->text) < li->usedlength)
	JotSpan_QuickSetL(li->text, li->usedlength);
    return pos;
}

/* Output a completely assembled substring of the current line */
static
output_handlestring(Jot_formatter_state *fs, Jot_formatter_info *fi,
		    char *buf, int n, fixed spshim)
{
    JotColor	*c;

    while (1) {
	if (n <= 0)
	    return;
	if (buf[n - 1] != ' ')
	    break;
	n--;
    }
    JotView_moveto(fs->v, fs->x0, fs->y + fixedi(fi->parameters[Jot_BASELINE_OFFSET]));
    if (fi->font != fs->v->gs.font) {
	JotView_usefont(fs->v, fi->font);
	fs->v->gs.font = fi->font;
    }
    if ((c = (JotColor *) fi->parameters[Jot_FG_COLOR]) != fs->v->gs.color) {
	JotView_setcolor(fs->v, c);
	fs->v->gs.color = c;
    }
    if (spshim == 0)
	JotView_show(fs->v, buf, n);
    else
	JotView_widthshow(fs->v, buf, n, spshim);
    if (fi->parameters[Jot_UNDERLINE] == Jot_ON) {
	fixed	y;

	y = fs->y + fixedi(fi->parameters[Jot_BASELINE_OFFSET]);
	/* Underline should appear just underneath the base line,
	   with one space appearing between the base line and the
	   underline. */
	y -= fixedi(2);
	JotView_moveto(fs->v, fs->x0, y);
	JotView_lineto(fs->v, fs->x, y);
	JotView_stroke(fs->v);
    }
    if (fi->parameters[Jot_STRIKETHRU] == Jot_ON) {
	fixed	y;

	y = fs->y + fixedi(fi->parameters[Jot_BASELINE_OFFSET]) -
	    fs->v->gs.font->descent + 
	    fs->v->gs.font->bbheight / 2;
	JotView_moveto(fs->v, fs->x0, y);
	JotView_lineto(fs->v, fs->x, y);
	JotView_stroke(fs->v);
    }
}

static
layoutline(Jot_lineinfo *li, Jot_lineinfo *oli, fixed y,
	   JotView *v, Jot_formatter_info *fi)
{
    int	next;

    li->fs.v = v;
    li->fs.y = y;
    li->fs.spshim = 0;
    li->fs.ntabs = 1 << 30;	/* more than can fit on one line */
    li->fs.xoffset = 0;
    li->fs.posatlastbreak = -1;
    JotSpan_QuickSetL(li->text, 1 << 30);
    li->linelength = 0x7FFF;

    if (JotSpan_QuickP(li->text) == fi->next_style_pos) {
	li->height.ascent = li->height.descent = 0;
	Jot_get_fi_parameters(li, fi, JotSpan_QuickP(li->text));
	li->first_style_offset = fi->next_style_pos - JotSpan_QuickP(li->text);
    } else {
	li->height.ascent = fi->parameters[Jot_BASELINE_OFFSET] + roundfr(fi->font->ascent);
	li->height.descent = -fi->parameters[Jot_BASELINE_OFFSET] + roundfr(fi->font->descent);
    }
    li->fi = *fi;

    next = Jot_scan_and_apply(li, fi, &measure_ops,
			      fixedi(li->fs.v->bbox.xr -
				     fi->parameters[Jot_RIGHT_INDENT]),
			      (Jot_view_coord *) 0);

    /* NOTE:  If a line is being redrawn and it's not in the same
       place as the last time it was drawn, we can't do the
       just-to-eol optimization. */

    if (li->fs.spshim != 0 ||
	li->fs.spshim != oli->fs.spshim ||
	li->fs.xoffset != 0 ||
	li->fs.xoffset != oli->fs.xoffset) {
	li->modx = fixedi(2);
	li->modpos = -1;
    }

    return next;
}

/* Layout the entire document until we consume POS, and return that
   line number. */

int
JotView_LineFromPosition(JotView *v, int pos)
{
    Jot_lineinfo	    li;
    static JotSpan	    *span = 0;
    register int	    lines, scanned_pos;
    Jot_formatter_info	    fi;

    if (pos < 0 || pos > JotText_Characters(v->text))
	return_error(-1, Jot_ERANGECHECK);
    if (v->text == 0)
	return_error(-1, Jot_ETEXT);
    if (span == 0) {
	span = JotSpan_NewI(v->text, 0, 0);
	if (span == 0)
	    return -1;	    /* REMIND: This is not a documented error. */
    } else
	JotSpan_SetText(span, v->text, 0, 0);
    lines = 0;
    scanned_pos = 0;
    li.text = span;
    li.fs.v = v;
    Jot_get_fi_parameters(&li, &fi, JotSpan_QuickP(li.text));
    for (;;) {
	if (scanned_pos == pos)
	    break;
	JotSpan_QuickSetP(span, scanned_pos);
	scanned_pos = layoutline(&li, &li, 0, v, &fi);
	if (scanned_pos > pos)
	    break;
	lines += 1;
    }

    return lines;
}

int
JotView_PositionFromLine(JotView *v, int line)
{
    if (!JotView_PartialUpdate(v))
	return -1;
    if (line < 0 || line >= v->vlines)
	return_error(-1, Jot_ERANGECHECK);
    return JotSpan_Position(v->validinfo[line].text);
}

boolean
JotView_LineBoundingBox(JotView *v, JotBoundingBox *r, int line)
{
    Jot_lineinfo	*li;
    Jot_formatter_info	fi;

    if (!JotView_PartialUpdate(v))
	return FALSE;
    if (line < 0 || line >= v->vlines)
	return_error(FALSE, Jot_ERANGECHECK);
    li = &v->newinfo[line];
    fi = li->fi;
    Jot_scan_and_apply(li, &fi, &null_ops, FIXED_HUGE,
		       (Jot_view_coord *) 0);

    r->x = li->fi.parameters[Jot_LEFT_INDENT] + floorfr(li->fs.xoffset);
    r->y = floorfr(li->fs.y) - li->height.descent;
    r->width = (floorfr(li->fs.x) + 2) - r->x;
    r->height = li->height.descent + li->height.ascent;
    
    return TRUE;
}

static
outputline(Jot_lineinfo *li, Jot_formatter_ops *ops)
{
    Jot_formatter_info	fi;

    fi = li->fi;
    return Jot_scan_and_apply(li, &fi, ops, FIXED_HUGE,
			      (Jot_view_coord *) 0);
}

static 
update_selection_flags(JotView *v)
{
    Jot_view_region *r;
    Jot_lineinfo    *li, *end;
    register int    i;

    for (i = 0; i < Jot_N_SELECTIONS; i++) {
	if ((r = &v->highlights[i])->begin.where == 0)
	    continue;
	for (li = v->newinfo, end = &v->newinfo[v->vlines - 1];
	     li <= end; li++)
	    if (li->modified && li->hasselection &&
		(JotSpan_QuickP(li->text) < r->begin.pos ||
		 JotSpan_QuickP(li->text) > r->end.pos))
		li->hasselection = 0;
    }
}

static void
JotView_EraseDirtyLines(JotView *v)
{
    Jot_lineinfo   *nli, *first, *end;
    fixed	    y;
    boolean	    something_to_erase = FALSE;

    for (nli = v->newinfo, end = &v->newinfo[v->vlines]; nli < end; nli++)
	if (nli->modified && nli->hasselection) {
	    JotView_EraseHighlights(v);
	    break;
	}

    for (first = 0, nli = v->newinfo; nli < end; nli++) {
	if (nli->modified) {
	    if (first == 0) {
		first = nli;
		continue;
	    } else if (first->modx == nli->modx)
		continue;
	} else if (first == 0)
	    continue;
	y = nli[-1].fs.y - fixedi(nli[-1].height.descent);
	cps_rectpath(first->modx, y,
		     fixedi(v->width) - first->modx,
		     (first->fs.y + fixedi(first->height.ascent)) - y);
	first = nli->modified ? nli : 0;
	something_to_erase = TRUE;
    }
    if (first != 0) {
	y = nli[-1].fs.y - fixedi(nli[-1].height.descent);
	cps_rectpath(first->modx, y,
		     fixedi(v->width) - first->modx,
		     (first->fs.y + fixedi(first->height.ascent)) - y);
	something_to_erase = TRUE;
    }

    y = end[-1].fs.y - fixedi(end[-1].height.descent);
    if (v->lowest_y < y) {
	cps_rectpath(fixedi(v->bbox.xl), v->lowest_y,
		     fixedi(v->width - v->bbox.xl),
		     y - v->lowest_y);
	something_to_erase = TRUE;
    }
    v->lowest_y = y;

    if (something_to_erase) {
	JotView_setcolor(v, v->bgcolor);
	cps_fill();
    }
}

#define Y_TOP(v)    fixedi((v)->bbox.yt - 1)
#define Y_BOTTOM(v) fixedi((v)->bbox.yb)

/* If we're scrolling, chances are the line we're trying to lay out
   has already been layed out, by the previous redisplay.  So what
   this does is search through the lines from the previous redisplay
   looking for lines that begin with the same pos we're laying out
   this new line with.

   This is only called if there are no modifications to the text
   object that we're displaying.  So, basically, if we find a line
   that begins with the right pos, we can just it and it's
   formatting parameters and everything. */

static int
line_layed_out_already(Jot_lineinfo *new, fixed y, JotView *v)
{
    Jot_lineinfo    *old;
    JotSpan	    *save_span;
    int		    target_pos;
    int		    n;

    target_pos = JotSpan_QuickP(new->text);
    for (n = v->vlines, old = v->lineinfo;
	 --n >= 0 && old->text != 0; old += 1)
	if (JotSpan_QuickP(old->text) == target_pos)
	    break;
    if (old->text == 0 || n < 0)
	return -1;
    save_span = new->text;
    *new = *old;
    new->text = save_span;
    JotSpan_QuickSet(new->text, JotSpan_QuickP(old->text),
		     JotSpan_QuickL(old->text));
    return JotSpan_QuickP(new->text) + new->usedlength;
}

/* Layout the lines in a view.  This returns the number of lines
   that were different, or -1 if there was some sort of error, e.g.,
   run out of memory. */

static int
JotView_LayoutLines(JotView *v)
{
    Jot_lineinfo	    *lni, *nlni;
    Bytestring		    *b = v->text->data;
    JotSpan		    *m;
    int			    pos, startpos, endpos, ln, i;
    fixed		    y;
    Jot_formatter_info	    fi;
    boolean		    fi_accurate, out_of_y;
    int			    mod_line_count = 0;

again:
    ln = 0;
    out_of_y = FALSE;
    y = Y_TOP(v);
    if (v->constrain)
	JotSpan_QuickSetP(v->top, 0);
    pos = JotSpan_QuickP(v->top);
    startpos = pos;
    fi_accurate = FALSE;

    /* first we make a pass over the lines in the view to lay them out */
    while (y > Y_BOTTOM(v)) {
	int new_pos;

	/* entend the line table if the view has grown */
	if (v->alines <= ln) {
	    int	sz;

	    if (v->alines == 0) {
		v->alines = 10;
		sz = v->alines * sizeof(Jot_lineinfo);
		v->lineinfo = (Jot_lineinfo *) jot_alloc(sz);
		v->newinfo = (Jot_lineinfo *) jot_alloc(sz);
	    } else {
		register    nnl = ln * 3 / 2;
		v->lineinfo = (Jot_lineinfo *) jot_realloc(v->lineinfo,
					      nnl * sizeof(Jot_lineinfo));
		v->newinfo = (Jot_lineinfo *) jot_realloc(v->newinfo,
					      nnl * sizeof(Jot_lineinfo));
		sz = (nnl - v->alines) * sizeof(Jot_lineinfo);
		v->alines = nnl;
	    }
	    if (v->lineinfo == 0 || v->newinfo == 0)
		return -1;
	    memset(&v->lineinfo[ln], 0, sz);
	    memset(&v->newinfo[ln], 0, sz);
	}

	lni = &v->lineinfo[ln];
	nlni = &v->newinfo[ln];
	if ((m = lni->text) == 0) {
	    m = lni->text = JotSpan_NewI(v->text, 0, 0);
	    if (m == 0)
		return -1;
	    JotSpan_QuickSetP(m, -1);
	}
	if (nlni->text == 0) {
	    nlni->text = JotSpan_NewI(v->text, 0, 0);
	    if (nlni->text == 0)
		return -1;
	    JotSpan_QuickSetP(nlni->text, -1);
	}

	if (m->modified || JotSpan_QuickP(m) != pos) {
	    nlni->modpos = -1;
	    if (m->modified && JotSpan_QuickP(m) == pos) {
		if (lni->linelength < m->mod_offset)
		    nlni->modpos = pos + lni->linelength;
		else
		    nlni->modpos = pos + m->mod_offset;
	    }
	    JotSpan_QuickSetP(nlni->text, pos);

	    new_pos = -1;
	    if (v->text->modified == v->lasttextmodified)
		new_pos = line_layed_out_already(nlni, y, v);
	    if (new_pos == -1) {
		if (!fi_accurate) {
		    nlni->fs.v = v;
		    Jot_get_fi_parameters(nlni, &fi, pos);
		    fi_accurate = TRUE;
		}
		nlni->first_style_offset = fi.next_style_pos - pos;
		new_pos = layoutline(nlni, lni, y, v, &fi);
	    }

	    if (y - fixedi(nlni->height.ascent + nlni->height.descent) < Y_BOTTOM(v)) {
		out_of_y = TRUE;
		break;
	    }

	    nlni->cx0 = lni->cx0;
	    nlni->cx1 = lni->cx1;
	    nlni->modified = 1;
	    nlni->hascaret = lni->hascaret;
	    nlni->hasselection = lni->hasselection;
	} else {
	    /* Don't have to redraw this line, but also, let's make sure
	       it still fits. */

	    fi_accurate = FALSE;

	    if (y - fixedi(lni->height.ascent + lni->height.descent) < Y_BOTTOM(v)) {
		out_of_y = TRUE;
		break;
	    }

	    m = nlni->text;
	    *nlni = *lni;
	    nlni->text = m;

	    JotSpan_ClearModified(nlni->text);
	    JotSpan_QuickSet(nlni->text, JotSpan_QuickP(lni->text),
			     JotSpan_QuickL(lni->text));
	    new_pos = JotSpan_QuickP(lni->text) + lni->usedlength;
	}
	ln++;
	assert(new_pos >= pos);

	y -= fixedi(nlni->height.ascent);
	if (!nlni->modified && nlni->fs.y != y)
	    nlni->modified = 1;
	nlni->fs.y = y;
	y -= fixedi(nlni->height.descent);
	if (nlni->fs.y != lni->fs.y) {
	    nlni->modpos = -1;		/* can't do this optimization */
	    nlni->modx = fixedi(2);
	}
	if (y < Y_BOTTOM(v))
	    nlni->partially_visible = TRUE;
	else
	    nlni->partially_visible = FALSE;

	if (nlni->modified)
	    mod_line_count += 1;
	if ((new_pos == b->size) &&
	    (Bytestring_CharAt(b, new_pos - 1) != '\n')) {
	    pos = new_pos;
	    break;
	} else if (new_pos == pos)
	    break;
	pos = new_pos;
    }

    v->validinfo = v->newinfo;

    if (v->alines == 0)
	return 0;
    v->vlines = ln;	/* vlines reflects lineinfo when a full update
			   is done, and reflects newinfo when only a
			   partial (logical) update is completed */

    if (out_of_y && pos > 0 || pos > b->size)
	pos -= 1;   /* pos is now the last character we displayed, not
		       the first character NOT displayed */
    v->bottom = endpos = pos;

    /* Now delete any lines which are no longer being used, which
       happens when we change the size of the window, or when we
       run out of text to display. */

    if (ln < v->alines && v->newinfo[ln].text != 0) {
	Jot_lineinfo	*lp = &v->newinfo[ln];
	int		i = ln;

	while (i++ < v->alines && lp->text != 0) {
	    JotSpan_Free(lp->text);
	    lp->text = 0;
	    lp += 1;
	}
    }

    /* Now make sure we hit dot (if we are forcing it to be visible). */
    if (v->frame_pos >= 0 &&
	(startpos > v->frame_pos || endpos < v->frame_pos)) {

	scroll_automatically(v, v->frame_pos);
	if (startpos != JotSpan_QuickP(v->top))
	    goto again;
	/* otherwise, don't bother, we'll only end up here again */
    }
    return mod_line_count;
}

/* Next, run through all the lines looking for any that can be copied
   from elsewhere.  First setup lni to be the last valid line from the
   previous redisplay. */

static boolean
JotView_BitBlitLines(JotView *v)
{
    Jot_lineinfo    *lni;
    boolean	    success;
    int		    i;

    i = v->vlines;
    lni = &v->lineinfo[i];
    while (i < v->alines && lni->text != 0) {
	i++;
	lni++;
    }
    if (success = tryrop(v->lineinfo, v->newinfo,
			 lni - 1, &v->newinfo[v->vlines - 1]))
	update_selection_flags(v);

    /* free unused lineinfo lines */
    i = v->vlines;
    lni = &v->lineinfo[i];
    while (i++ < v->alines && lni->text != 0) {
	JotSpan_Free(lni->text);
	lni->text = 0;
	lni += 1;
    }

    return success;
}

/* run through all the lines and redraw those that need it */

static void
JotView_DrawFormattedLines(JotView *v)
{
    Jot_lineinfo    *lni, *nlni;
    int		    i;

    lni = v->lineinfo;
    nlni = v->newinfo;
    for (i = v->vlines; --i >= 0; lni++, nlni++) {
	if (lni->text != 0)
	    JotSpan_ClearModified(lni->text);
	if (nlni->text != 0) {
	    if (nlni->modified || nlni->partially_visible) {
		JotSpan_ClearModified(nlni->text);
		outputline(nlni, &output_ops);
		nlni->modpos = -1;
		nlni->modified = 0;
	    }
	}
    }
}

/* Format all the lines of a text visible in a view.  Each view
   has an array of lineinfo structs that describe the visible
   lines.  A line is redraw if the contents of the line has
   changed or if a change in a previous line has caused some
   ripple-through. */

boolean
JotView_Redisplay(JotView *v, boolean just_format)
{
    Jot_lineinfo    *lni, *nlni;
    Bytestring	    *b;
    boolean	    update_scrollbar = FALSE;
    int		    mod_line_count;

    if (v->text == 0) {
	JotView_Unmodify(v);
	return_error(FALSE, Jot_ETEXT);
    }
    if (v->type == Jot_NeWS && !wire_SetCurrent(JotView_Wire(v)))
	return FALSE;
    b = v->text->data;
    /* make sure there is something there */
    if (b->bytes == 0) {
	Bytestring_Insert(b, 0, " ", 1);
	Bytestring_Delete(b, 0, 1);
    }
    if ((mod_line_count = JotView_LayoutLines(v)) < 0)
	return FALSE;
    if (just_format ||
	((v->type == Jot_NeWS && JotView_Canvas(v) == -1) ||
	 (v->type == Jot_Printer && JotView_File(v) == NULL))) {
	if (!just_format)
	    JotView_Unmodify(v);
	return TRUE;
    }

    v->frame_pos = -1;
    JotView_Unmodify(v);

    if (v->newinfo == 0)
	/* Then we did nothing, because the view was too small to
	   fit anything in it.  So just return now, there's no
	   point in continuing, AND, some of the code below
	   expects there to be at least newinfo and lineinfo
	   pointing at something. */
	return TRUE;

    JotView_UseDevice(v);
    JotView_InitGS(v);

    if (v->type == Jot_NeWS) {
	if (v->text->modified != v->lasttextmodified) {
	    JotView_EraseHighlights(v);
	    v->lasttextmodified = v->text->modified;
	}
	JotView_EraseCaret(v);
	if (mod_line_count > 0)
	    update_scrollbar = JotView_BitBlitLines(v);

	if (v->scrollable) {
	    int startpos = JotSpan_QuickP(v->top);
	    int endpos = v->bottom;

	    if ((update_scrollbar ||
		 (startpos != v->scrollbar.top) ||
		 (abs(endpos - v->scrollbar.bottom) > 20) ||
		 (abs(JotText_Characters(v->text) - v->scrollbar.size) > 20))) {
		if (!v->sbar_abs) {
		    cps_setscrollbar(JotView_Canvas(v), startpos, endpos - startpos,
				     JotText_Characters(v->text));
		    if (v->sbarwarp)
			cps_warpsbar(JotView_Canvas(v));
		    v->scrollbar.top = startpos;
		    v->scrollbar.bottom = endpos;
		    v->scrollbar.size = JotText_Characters(v->text);
		}
	    }
	    v->sbarwarp = FALSE;
	    v->sbar_abs = FALSE;
	}

	JotView_EraseDirtyLines(v);
    }
    JotView_DrawFormattedLines(v);
    if (v->type == Jot_NeWS) {
	JotView_CalculateSelection(v);
	JotView_DrawSelection(v);
    }

    lni = v->lineinfo;
    v->lineinfo = v->newinfo;
    v->newinfo = lni;

    JotView_UnuseDevice(v);

    return TRUE;
}

void
JotView_HandleDamage(JotView *v, int y1, int y2)
{
    Jot_lineinfo    *lni;
    int		    ln;

    if (!v->valid)
	return;
    JotView_InitGS(v);
    lni = v->lineinfo;
    for (ln = 0; ln < v->vlines; ln++, lni++)
	if (floorfr(lni->fs.y) - lni->height.descent <= y2)
	    break;
    while (ln < v->vlines && floorfr(lni->fs.y) + lni->height.ascent >= y1) {
	outputline(lni, &output_ops);
	lni += 1;
	ln += 1;
    }

    /* This little tidbit here causes the entire selection and the
       caret to be redrawn.  The reason they need to be completely
       redrawn is that we are repairing damage, and if part of the
       damaged area was in the selection or caret, it has to be
       repainted. */

    memcpy((char *) v->new_highlights, (char *) v->highlights,
	   sizeof (v->new_highlights));
    v->new_caret = v->caret;
    Selection_ViewDamaged(v);
    JotView_DrawSelection(v);
}

/* Scroll POS to the right place as defined by frame_how. */

static
scroll_automatically(JotView *v, int pos)
{
    int	ytarget, forward;

    if (v->frame_how == 0)
	ytarget = v->bbox.yt / 2;
    else {
	if (pos < JotSpan_QuickP(v->top)) {	    /* going backwards */
	    if (v->frame_how < 0)
		ytarget = v->bbox.yb;
	    else
		ytarget = v->bbox.yt;
	    ytarget -= v->frame_how;
	} else {
	    if (v->frame_how < 0)
		ytarget = v->bbox.yt;
	    else
		ytarget = v->bbox.yb;
	    ytarget += v->frame_how;
	}
    }
    JotView_ScrollAbsolute(v, pos, ytarget);
}
	
boolean
JotView_PartialUpdate(JotView *v)
{
    if (v->modified)
	return JotView_Redisplay(v, TRUE);
    return TRUE;
}

boolean
JotView_Update(JotView *v)
{
    return JotView_Redisplay(v, FALSE);
}

static int
tryrop(Jot_lineinfo *old, Jot_lineinfo *new,
       Jot_lineinfo *olimit, Jot_lineinfo *nlimit)
{
    register JotView	*v = new->fs.v;
    int			success = 0;

    while (1) {
	register int	span = 0;

	while (1) {		/* skip lines that are already in the right
				 * place */
	    if (new > nlimit || old > olimit)
		return success;
	    if (new->modified)
		break;
	    new++;
	    old++;
	}

	/* Now get new and old pointing to same buffer position. */
	while (1) {
	    if (new > nlimit)
		return success;
	    if (JotSpan_QuickP(new->text) >= JotSpan_QuickP(old->text))
		break;
	    new++;
	}

	while (1) {
	    if (old > olimit)
		return success;
	    if (JotSpan_QuickP(old->text) >= JotSpan_QuickP(new->text))
		break;
	    old++;
	}
	while (new <= nlimit && old <= olimit &&
	       JotSpan_QuickP(new->text) == JotSpan_QuickP(old->text) &&
		new->modified &&
		!old->text->modified && new->linelength == old->linelength &&
		new->fs.y != old->fs.y) {
	    span++;
	    new++;
	    old++;

	    if (new > nlimit || old > olimit)
		break;
	}
	if (span > 0) {		/* we've found a block that can be moved */
	    register fixed ymin;

	    success = 1;

	    if (new[-1].fs.y > old[-1].fs.y)
		(void) tryrop(old, new, olimit, nlimit);

	    JotSelection_LinesMoved(v, new, old, span);

	    ymin = old[-1].fs.y - fixedi(old[-1].height.descent);
	    cps_moverect(ymin,
			 old[-span].fs.y - ymin + fixedi(old[-span].height.ascent),
			 new[-1].fs.y - old[-1].fs.y);

	    while (span > 0) {
		new[-span].modified = 0;
		new[-span].cx0 = old[-span].cx0;
		new[-span].cx1 = old[-span].cx1;
		new[-span].partially_visible = old[-span].partially_visible;
		span--;
	    }

	    if (new[-1].fs.y < old[-1].fs.y)
		(void) tryrop(old, new, olimit, nlimit);
	} else
	    new++, old++;
    }
    /* NOTREACHED */
}

/* Remove marks in view so that line gets completely redraw.
   This removes the marks as opposed to just setting the mark
   modified because if the mark is still there then tryrop
   may try something (which is wrong if damage has occurred,
   since /fix clears the damaged region automatically), and
   the end of the loop which clears any extra lines may clear
   what's just been drawn if the window is smaller than it used
   to be (trust me ...) */

void
JotView_DamageView(JotView *v)
{
    register int    ln;

    for (ln = 0; ln < v->alines; ln++) {
	Jot_lineinfo	*li = &v->lineinfo[ln];

	if (li->text != 0) {
	    JotSpan_Free(li->text);
	    li->text = 0;
	}
    }
    v->vlines = 0;
    Selection_ViewDamaged(v);
    JotView_Modify(v);
}

static
print_info(JotView *v)
{
    Jot_lineinfo    *li, *ni;
    int		    i;
    JotSpan	    dummy_mark;
    char	    li_contents[256], ni_contents[256];

    dummy_mark.pos = -1;
    dummy_mark.length = -1;

    for (i = 0, li = v->lineinfo, ni = v->newinfo; i < v->alines; i++, li++, ni++) {
	JotSpan	*mli, *mni;

	mli = li->text;
	mni = ni->text;
	if (mli == 0 || mni == 0) {
	    printf(dgettext (LIBJOT_TEXTDOMAIN, "Rest are empty\n"));
	    break;
	}
	if (mli == 0)
	    mli = &dummy_mark;
	if (mni == 0)
	    mni = &dummy_mark;
	memset(ni_contents, 0, 256);
	memset(li_contents, 0, 256);
	JotSpan_Contents(mni, ni_contents);
	JotSpan_Contents(mli, li_contents);
	printf(dgettext (LIBJOT_TEXTDOMAIN,
		"[%d: pos0=%d/%d, pos1=%d/%d, y=%d/%d, next_style_pos=%d/%d\n"),
	       i,
	       JotSpan_QuickP(mli), JotSpan_QuickP(mni),
	       JotSpan_QuickP(mli) + JotSpan_QuickL(mli),
	       JotSpan_QuickP(mni) + JotSpan_QuickL(mni),
	       li->fs.y / 65536, ni->fs.y / 65536,
	       li->fi.next_style_pos, ni->fi.next_style_pos);
	printf(dgettext (LIBJOT_TEXTDOMAIN,
		"\tBEFORE:%s\n\tAFTER:%s\n"), li_contents, ni_contents);
    }
}

/* locate a mouse hit in a view */

int
Jot_locate_mouse(JotView *v, fixed x, fixed y, boolean include_newline)
{
    Jot_lineinfo	*ln = v->validinfo;
    Jot_formatter_info	fi;
    register int	i;

    if (ln == 0)
	return 0;
    for (i = 0; i < v->vlines; i++, ln++) {
	if (ln->fs.y - fixedi(ln->height.descent) < y) {
	    fi = ln->fi;
	    if (include_newline && (x > ln->cx1))
		return JotSpan_QuickP(ln->text) + ln->usedlength;
	    return Jot_scan_and_apply(ln, &fi, &locate_ops, x,
				      (Jot_view_coord *) 0);
	}
    }
    if (v->vlines > 0) {
	ln = &v->lineinfo[v->vlines - 1];
	return JotSpan_QuickP(ln->text) + ln->usedlength;
    }
    return 0;
}

int
JotView_PositionFromXY(JotView *v, int x, int y)
{
    return Jot_locate_mouse(v, fixedi(x), fixedi(y), FALSE);
}

boolean
JotView_XYFromPosition(JotView *v, int pos, int *x, int *y)
{
    Jot_view_coord	point;
    Jot_formatter_info	fi;
    int			line;

    line = JotView_RelativeLineFromPosition(v, pos);
    if (line < 0)
	return FALSE;
    point.pos = pos;
    fi = v->validinfo[line].fi;
    Jot_scan_and_apply(&v->validinfo[line], &fi, &null_ops,
		       FIXED_HUGE, &point);
    *x = floorfr(point.p.x);
    *y = floorfr(point.p.y);
    return TRUE;
}

static void
settoppos(JotView *v, int pos)
{
    if (pos != JotSpan_QuickP(v->top)) {
	JotSpan_QuickSetP(v->top, pos);
	JotView_Modify(v);
    }
}

/* Try to scroll the text so that the line containing POS is at
   coordinate YTARGET in the canvas. */

static void
scroll_to(JotView *v, int pos, fixed ytarget)
{
    Jot_formatter_info	fi;
    register Bytestring	*b = v->text->data;
    int			lastpos;
    fixed		targetheight;

    if (pos < 0)
	pos = 0;
    if (pos > b->size)
	pos = b->size;
    lastpos = pos;

    fi = v->text->defaultinfo;	/* REMIND: this is not quite right */
    targetheight = Y_TOP(v) - (ytarget - fi.font->descent);
    if (targetheight < 0)
	return;

    while (1) {
	if (pos > 0)
	    do
		pos--;
	    while (pos > 0 && Bytestring_CharAt(b, pos - 1) != '\n');
	{
	    struct scrollinfo {
		int         pos;
		fixed	    height;
	    };
	    static struct scrollinfo	*info;
	    static int			infosize;
	    static JotSpan		text_span;
	    static Jot_lineinfo		lni;
	    register int		ln = 0;
	    register int		fpos = pos;
	    fixed			height = 0;

	    lni.fs.v = v;
	    Jot_get_fi_parameters(&lni, &fi, fpos);
	    while (fpos < lastpos) {
		int new_pos;

		if (infosize <= ln) {	/* Entend the line table since the
					 * view has grown */
		    if (infosize == 0) {
			infosize = 10;
			info = (struct scrollinfo *) malloc(infosize * sizeof(struct scrollinfo));
		    } else {
			infosize = ln * 3 / 2;
			info = (struct scrollinfo *) realloc(info,
				       infosize * sizeof(struct scrollinfo));
		    }
		}
		if (lni.text == 0)
		    lni.text = &text_span;
		text_span.owner = v->text;	/* THIS IS IMPORTANT! */
		JotSpan_QuickSetP(lni.text, fpos);
		info[ln].pos = fpos;
		info[ln].height = height;
		new_pos = layoutline(&lni, &lni, 0, v, &fi);
		if (new_pos == fpos)
		    break;
		fpos = new_pos;
		height += fixedi(lni.height.ascent + lni.height.descent);
		ln++;
	    }
	    if (height >= targetheight) {
		while (ln > 0) {
		    ln--;
		    if ((height - info[ln].height) >= targetheight)
			break;
		    fpos = info[ln].pos;
		}
		settoppos(v, fpos);
		return;
	    }
	    targetheight -= height;
	    lastpos = pos;
	}
	if (pos <= 0) {
	    settoppos(v, 0);
	    return;
	}
    }
}

static void
scroll_to_line(JotView *v, int pos, int line)
{
    static JotSpan	*text_span;
    Jot_formatter_info	fi;
    Bytestring		*b = v->text->data;
    int			lastpos;

    if (line < 0)
	return;
    if (pos < 0)
	pos = 0;
    if (pos > b->size)
	pos = b->size;
    lastpos = pos;

    if (text_span == 0)
	text_span = JotSpan_New(NULL, 0, 0);

    while (1) {
	if (pos > 0)
	    do
		pos--;
	    while (pos > 0 && Bytestring_CharAt(b, pos - 1) != '\n');
	{
	    struct scrollinfo {
		int pos;
	    };
	    static struct scrollinfo	*info;
	    static int			infosize;
	    Jot_lineinfo		lni;
	    int				ln = 0, fpos = pos;

	    lni.fs.v = v;
	    Jot_get_fi_parameters(&lni, &fi, fpos);
	    while (fpos < lastpos) {
		int new_pos;

		if (infosize <= ln) {	/* Entend the line table since the
					 * view has grown */
		    if (infosize == 0) {
			infosize = 10;
			info = (struct scrollinfo *) malloc(infosize * sizeof(struct scrollinfo));
		    } else {
			infosize = ln * 3 / 2;
			info = (struct scrollinfo *) realloc(info,
				       infosize * sizeof(struct scrollinfo));
		    }
		}
		lni.text = text_span;
		if (!JotSpan_SetText(text_span, v->text, fpos, 0))
		    printf(dgettext (LIBJOT_TEXTDOMAIN,
			"Stupid settext failed!\n"));
		info[ln].pos = fpos;
		new_pos = layoutline(&lni, &lni, 0, v, &fi);
		if (new_pos == fpos)
		    break;
		fpos = new_pos;
		ln += 1;
	    }
	    if (ln >= line) {
		assert(ln >= line);
		settoppos(v, info[ln - line].pos);
		return;
	    }
	    /* If we reach here, this means that the paragraph we
	       just backed over wasn't enough lines to position POS
	       at the specified line on the screen.  Say the previous
	       paragraph was only 3 lines, yet we wanted to put POS
	       at the 20'th line.  One paragraph isn't enough.  So
	       this works by noting that we can put POS at line 20,
	       OR, acheive the same thing by putting the POS N lines
	       back at line 20 - N.  That's what the two lines below
	       mean. */
	    line -= ln;
	    lastpos = pos;
	}
	if (pos <= 0) {
	    settoppos(v, 0);
	    return;
	}
    }
}

boolean
JotView_ScrollRelative(JotView *v, int units, int count)
{
    int	top;

    if (v->text == 0)
	return_error(FALSE, Jot_ETEXT);

    top = JotSpan_QuickP(v->top);

    switch (units) {
    case Jot_LINES:
	if (count > 0) {
	    if (count < v->vlines)
		settoppos(v, JotSpan_QuickP(v->lineinfo[count].text));
	    else {
		Jot_lineinfo	li;
		static JotSpan	*span = 0;
		register int	lines, scanned_pos;
		Jot_formatter_info	fi;

		if (span == 0)
		    span = JotSpan_NewI(v->text, 0, 0);
		else
		    JotSpan_SetText(span, v->text, 0, 0);
		scanned_pos = JotSpan_QuickP(v->top);
		li.text = span;
		li.fs.v = v;
		Jot_get_fi_parameters(&li, &fi, scanned_pos);
		while (--count >= 0) {
		    JotSpan_QuickSetP(span, scanned_pos);
		    scanned_pos = layoutline(&li, &li, 0, v, &fi);
		    if (scanned_pos == JotSpan_QuickP(span))
			break;
		}
		settoppos(v, scanned_pos);
	    }
	} else
	    scroll_to_line(v, JotSpan_QuickP(v->top), -count);
	break;

    case Jot_PAGES:
	if (count > 0) {
	    register int	ln;

	    for (ln = 0; ln < v->alines && v->lineinfo[ln].text != 0; ln++)
		;
	    ln -= 1;
	    if (ln > 0)
		settoppos(v, JotSpan_QuickP(v->lineinfo[ln].text));
	} else {
	    count = -count;
	    while (--count >= 0) {
		int pos;

		if (JotSpan_QuickP(v->top) == 0)
		    break;
		if (v->vlines >= 2)
		    pos = JotSpan_QuickP(v->lineinfo[1].text);
		else
		    pos = JotSpan_QuickP(v->top);
		scroll_to(v, pos, 0);
		JotView_Redisplay(v, FALSE);
	    }
	}
	break;
    }
    return (top != JotSpan_QuickP(v->top));
}

void
JotView_ScrollAbsolute(JotView *v, int pos, int y)
{
    if (y == Jot_TOP)
	settoppos(v, pos);
    else {
	if (y == Jot_BOTTOM)
	    y = Y_BOTTOM(v);
	scroll_to(v, pos, fixedi(y));
    }
}
