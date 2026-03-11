#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_paint.c 1.15 92/03/03";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_paint.c	-- all the misc painting routines used for the different
 * screen rendering needs live here.
 */

#include	<xview_private/txt2_impl.h>
#include 	<xview_private/tty2_actions.h>

/* stuff used to buffer underlining of text */
#define	MAX_SEGMENTS	100
#define	yes		1
#define	no		0

static XSegment segments[MAX_SEGMENTS];
static int      sindex;

static void     txt2_paint_attr(), txt2_paint_select(),
                txt2_paint_underline(), txt2_paint_bold(),
                txt2_paint_glyphs();



/*
 * Code that is used for the painting needs of the lines.
 */

/*
 * This is the general routine that is used to paint whatever part of a line
 * is desired. this is intended to be the only call to the X text drawing
 * procedure(s).
 */
static void
txt2_paint(textsw, tline, linenum, firstc, lastc, rclear)
    Textob         *textsw;
    TLine          *tline;	/* line to paint */
    int             linenum;	/* line number, relative to top of view */
    int             firstc;	/* index of first character to paint */
    int		    lastc;	/* index of last character to paint */
    short           rclear;	/* clear to the right of the last character */
{
    int             x, y;	/* used for the render calculations */
    int             w, h;
    int             len;
    char            dtext[STEXT_LEN + 1];
    char           *ptext;

    /* Return if we are not doing something visual */
    if (textsw->is_nonvisible ||
	(linenum >= textsw->view_height_lines) ||
	(firstc > lastc + 1))
	return;

    /* render the text from the start of the line */
    x = textsw->lmargin + firstc * textsw->char_width;
    y = textsw->ascent + linenum * textsw->line_height;
    len = (lastc + 1 - firstc);

    /* possible that we just want to clear out this line */
    if (len > 0) {

	/* see if full line, as there is need for a blank at the beginning */
	if (firstc == 0) {

	    /* resynch the length of the line (paranoid programming) */
	    tline->length = strlen(tline->text);

	    /*
	     * the padding of the line with a blank is done to prevent those
	     * nasty caret turds when the caret is on the first character of
	     * the line. If this isn't done there is a partial caret
	     * remainder sometimes.
	     */

	    /* get rid of all the nasty old stuff around */
	    XV_BZERO(dtext, sizeof(dtext));
	    dtext[0] = ' ';

	    /* move over rest of line so only one X call */
	    strcpy(&dtext[1], tline->text);

	    ptext = dtext;
	    len += 1;
	    x -= textsw->char_width;
	} else {
	    strcpy(dtext, &tline->text[firstc]);
	    ptext = dtext;
	}

	/* in the event there are tabs, expand them out to spaces */
	if (txt2_check_for_tabs(tline))
	    txt2_convert_tabs(ptext);

	/* Output whatever text we want */
	XDrawImageString(textsw->dpy, textsw->win,
			 textsw->gc, x, y, ptext, len);

	if (textsw->line_height > textsw->char_height) {
	    /* Clear the interline spacing underneath the text */
	    XFillRectangle(textsw->dpy, textsw->win,
			   txt2_gcc, x, 
			   linenum * textsw->line_height + textsw->char_height,
			   len * textsw->char_width,
			   textsw->line_height - textsw->char_height);
	}

	/* determine if this line has character attributes to render */
	if (CHR_ATTR(tline))
	    txt2_paint_attr(textsw, tline, linenum, firstc, lastc);

	/* determine if there is a need to highlight this line */
	if (SELECTED(tline))
	    txt2_paint_select(textsw, tline, linenum, firstc, lastc);
    }
    /* clear to the right if we want to */
    if (rclear == yes) {
	/* clear to right of string */
	x += len * textsw->char_width;
	y -= textsw->ascent;
	w = textsw->w - x;
	h = textsw->line_height;

	XFillRectangle(textsw->dpy, textsw->win,
		       txt2_gcc, x, y, w, h);
    }
    if (txt_paint_debug)
	printf("\n");

    /* if there is a glyph on the associated line, overlay paint now */
    if (GLYPHED(tline))
	txt2_paint_glyphs(textsw, tline, linenum, firstc);

    /* from anywhere, disable buffering of line render */
    textsw->is_buf_line = FALSE;
}

/*
 * this paints the attributes of the line that are found.
 */
static void
txt2_paint_attr(textsw, tline, linenum, firstc, lastc)
    Textob         *textsw;
    TLine          *tline;
    int             linenum;
    int             firstc;	/* index of first character */
    int		    lastc;	/* index of last character */
{
    int             start, span;
    short           found = FALSE;

#define	CSET(i,a)	(tline->attr[(i)] & (a))

    /* make separate passes thru the line for different attributes */

    /*
     * for each of the attributes that are set we go thru all the character
     * attributes that are in the line. if there are bytes that have this
     * attribute set then we render the needed graphics for the character
     * style. if there are no more characters in the line that have the
     * attribute that is set in the flags we correct the flag setting. (when
     * there are edits inter-line the characters that have the style
     * characteristics may have been deleted, but it is at this time that we
     * determine if there are other characters in the same line that need to
     * be checked for the same attributes that were selected by the deleted
     * characters.)
     */

    /* insure there are some attributes attached.. */
    if (tline->attr == NULL)
	return;

    /* do underline first */
    if (tline->flags & TEXT_UNDERLINE) {
	start = firstc;

	/* find the ranges for the lines and paint */
	while (start <= lastc) {

	    while (!CSET(start, TEXT_UNDERLINE) && (start <= lastc))
		start++;

	    if (start <= lastc) {
		for (span = start;
		     CSET(span, TEXT_UNDERLINE) && (span <= lastc);
		     span++);

		txt2_paint_underline(textsw, linenum, start, span);

		start = span;
		found = TRUE;
	    }
	}
    }
    /* skip italic for now */
    if (tline->flags & TEXT_ITALIC && FALSE) {
	start = firstc;

	while (start <= lastc) {
	}
    }
    /* if bold then render overlaid text offset by one */
    if (tline->flags & TEXT_BOLD) {
	start = firstc;

	while (start <= lastc) {

	    while (!CSET(start, TEXT_BOLD) && (start <= lastc))
		start++;

	    if (start <= lastc) {
		for (span = start;
		     CSET(span, TEXT_BOLD) && (span <= lastc);
		     span++);

		txt2_paint_bold(textsw, tline, linenum, start, span);

		start = span;
		found = TRUE;
	    }
	}
    }
    /* do inversion (standout) */
    if (tline->flags & TEXT_INVERSE) {
	start = firstc;

	while (start <= lastc) {
	    while (!CSET(start, TEXT_INVERSE) && (start <= lastc))
		start++;

	    if (start <= lastc) {
		for (span = start;
		     CSET(span, TEXT_INVERSE) && (span <= lastc);
		     span++);

		txt2_invert_area(textsw, linenum, start, span - start);

		start = span;
		found = TRUE;
	    }
	}
    }
    /* if there wasn't any of the attr bits found, rescan string for validity */
    if (found == FALSE) {
	/* start from scratch and reset all */
	tline->flags &= ~TEXT_CHR_ATTR;

	for (span = 0, lastc = tline->length; span < lastc;)
	    tline->flags |= tline->attr[span++];
    }
}

/*
 * hilight the part of the line that is selected
 */
static void
txt2_paint_select(textsw, tline, linenum, firstc, lastc)
    Textob         *textsw;
    TLine          *tline;
    int             linenum;
    int             firstc;	/* index of first character to paint */
    int		    lastc;	/* index of last character to paint */
{
    int             start;	/* character index */
    int             end;	/* character index */

    /* The primary and the secondary highlighting are handled separately
     * because the same line may have both a primary and secondary selection.
     */

    /* Is there a primary selection on this line? */
    if (PRIMARY(tline)) {
	if (tline == textsw->sel_start[TSEL_PRIMARY].tline)
	    start = MAX(textsw->sel_start[TSEL_PRIMARY].index, firstc);
	else
	    start = firstc;
	if (tline == textsw->sel_end[TSEL_PRIMARY].tline)
	    end = MIN(textsw->sel_end[TSEL_PRIMARY].index, lastc);
	else
	    end = lastc;
	txt2_invert_area(textsw, linenum, start, end - start + 1);
    }
    /* Is there a secondary selection on this line? */
    if (SECONDARY(tline)) {
	if (tline == textsw->sel_start[TSEL_SECONDARY].tline)
	    start = MAX(textsw->sel_start[TSEL_SECONDARY].index, firstc);
	else
	    start = firstc;
	if (tline == textsw->sel_end[TSEL_SECONDARY].tline)
	    end = MIN(textsw->sel_end[TSEL_SECONDARY].index, lastc);
	else
	    end = lastc;
	if (QUICK_MOVE(tline))
	    txt2_invert_strikethru(textsw, linenum, start, end - start + 1);
	else
	    txt2_invert_underline(textsw, linenum, start, end - start + 1);
    }
}

/*
 * paint line at offset +1 from original for bold
 */
static void
txt2_paint_bold(textsw, line, linenum, firstc, lastc)
    Textob         *textsw;
    TLine          *line;
    int             linenum;
    int             firstc, lastc;
{
    int             x = textsw->lmargin + firstc * textsw->char_width + 1;
    int             y = linenum * textsw->line_height + textsw->ascent;

    XDrawString(textsw->dpy, textsw->win, textsw->gc, x, y,
		&line->text[firstc], (lastc - firstc));
}

/*
 * this applies any of the glyphs on the current line to screen
 */
static void
txt2_paint_glyphs(textsw, line, linenum, firstc)
    Textob         *textsw;
    TLine          *line;
    int             linenum;
    int             firstc;
{
    TMarker        *marker;
    TGlyph         *glyph;
    Pixrect        *pixdata;
    int             x = textsw->lmargin + firstc * textsw->char_width + 1;
    int             y = linenum * textsw->line_height + textsw->ascent;

    for (marker = textsw->first_mark;
	 marker != NULL;
	 marker = marker->next_mark) {

	/* is this marker for the current line */
	if (marker->tline == line && marker->is_glyph_mark) {

	    /* printf("marker for line %d\n", linenum ); */

	    /* since we have a handle that is actually a pixrect */
	    /* beast that the user has specified for the glyph,  */
	    /* we are going to hand all this stuff off to the rop */
	    /* routines for painting using all the underlying stuff */

	    glyph = marker->glyph;
	    pixdata = glyph->pixdata;
	    x += glyph->x;
	    y += glyph->y;

	    xv_rop( textsw->view, x, y, pixdata->pr_size.x,
		pixdata->pr_size.y, glyph->operation, pixdata, 0, 0 );
	}
    }
}

/*
 * following two routines are used to buffer the drawing of the underlines
 * note that these currently assume that the lines are all being drawn to a
 * single window. if there is need to expand this with the multi-window model
 * of multiple views then this needs to cache the window that was last used
 * with the call to this routine.
 */
static void
txt2_paint_underline(textsw, linenum, firstc, lastc)
    Textob         *textsw;
    int             linenum;
    int             firstc, lastc;
{
    int             x = textsw->lmargin + firstc * textsw->char_width;
    int             y = linenum * textsw->line_height + textsw->ascent + 1;
    int             len = (lastc - firstc) * textsw->char_width;

    /* prevent overflow of the array */
    if (sindex >= MAX_SEGMENTS)
	txt2_paint_flush_ulines(textsw);

    segments[sindex].x1 = x;
    segments[sindex].y1 = y;
    segments[sindex].x2 = x + len;
    segments[sindex++].y2 = y;

    textsw->is_line_pending = TRUE;
}


/*
 * this is called from the text action dispatcher, to output all the lines
 * with a single call if possible. called before textsw returns control.
 */
Pkg_private void
txt2_paint_flush_ulines(textsw)
    Textob         *textsw;
{
    if (sindex > 0) {
	XDrawSegments(textsw->dpy, textsw->win,
		      textsw->gc, segments, sindex);

	/* zap everything */
	XV_BZERO(segments, sizeof(segments));
	sindex = 0;
    }
    textsw->is_line_pending = FALSE;
}


/*
 * paint a single line, this is the major routine used for this.
 */
Pkg_private void
txt2_paint_line(textsw, tline, linenum)
    Textob         *textsw;
    TLine          *tline;	/* line to paint */
    int             linenum;	/* line number, relative to top of view */
{
    txt2_paint(textsw,
	tline,  /* line to paint */
	linenum, /* line number, relative to top of view */
	0,  /* first character index */
	EXTENT(tline) ? tline->length - 1 : tline->length, /* last char index */
	yes); /* clear to the right of the last character */
}


/*
 * given a passed line, if it's onscreen repaint it (this is used when
 * creating and destroying glyphs).
 */
Pkg_private void
txt2_paint_if_visible(textsw, line)
    Textob         *textsw;
    TLine          *line;
{
    TLine          *tline;
    int             linenum = 0;
    short           done = FALSE;
    short           found = FALSE;

    for (tline = textsw->first_vis;
	 tline != NULL && !done && !found;
	 tline = tline->next, linenum++) {

	if (tline == line)
	    found = TRUE;
	else
	    done = (tline == textsw->last_vis);
    }

    if (found) {
	txt2_paint_line(textsw, line, --linenum);
    }
}



/*
 * Blindly repaint the entire window, there is no current understanding of
 * intelligent repaint due to clipping and other regions.
 */
Pkg_private void
txt2_paint_all(textsw)
    Textob         *textsw;
{
    TLine          *line;
    int             linenum;

    if (!textsw->is_initialized)
	return;

    /* Render all the lines w/o clearing the screen */
    for (line = textsw->first_vis, linenum = 0;
	 line != NULL && linenum < textsw->view_height_lines;
	 line = line->next, linenum++) {
	txt2_paint_line(textsw, line, linenum);
    }

    /* see if there is more to clear on the bottom */
    if (linenum < textsw->view_height_lines)
	txt2_clear_from_line(textsw, linenum);
}

Pkg_private void
txt2_paint_from_line(textsw, first_linenum)
    Textob         *textsw;
    int             first_linenum;
{
    TLine          *line;
    int             linenum;

    /* render all the lines w/o clearing the screen */
    for (line = textsw->first_vis, linenum = 0;
	 line != NULL && linenum < textsw->view_height_lines;
	 line = line->next, linenum++) {

	/* skip painting until get to desired line */
	if (linenum >= first_linenum)
	    txt2_paint_line(textsw, line, linenum);
    }
}


/*
 * Paint from the specified character to the end of the line
 */
Pkg_private void
txt2_paint_right(textsw, tline, char_index)
    Textob         *textsw;
    TLine	   *tline;	/* line to paint */
    int		    char_index; /* starting character index */
{
    txt2_paint(textsw,
	       tline,
	       tline->line_index - textsw->first_vis->line_index,
	       char_index,
	       EXTENT(tline) ? tline->length - 1 : tline->length,
	       yes);
}

/*
 * clear a single line
 */
Pkg_private void
txt2_clear_line_rect(textsw, linenum)
    Textob         *textsw;
    int             linenum;
{
    XFillRectangle(textsw->dpy, textsw->win, txt2_gcc,
		   0, linenum * textsw->line_height,
		   textsw->w, textsw->line_height);
}

/*
 * clear from specified line to end of screen
 */
Pkg_private void
txt2_clear_from_line(textsw, linenum)
    Textob         *textsw;
    int             linenum;
{
    int             y = linenum * textsw->line_height;
    int             h = (textsw->view_height_lines - linenum) * textsw->line_height;

    XFillRectangle(textsw->dpy, textsw->win, txt2_gcc,
		   0, y, textsw->w, h);
}


/*
 * ===== Routines that are used with ttysw mode text entry =====
 */

/*
 * this is used for the quick update of the current line that is in the text.
 * this routine is used by the ttysw mode of the logic in that it is
 * determined (at this time) that we aren't going further than simple
 * rendering of the text. this is intended to be fast, rather than
 * featureful, for the initial release. (to change in the future).
 */
Pkg_private void
txt2_paint_current(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;

    /* is there partial rendering of this line specified? */
    if (textsw->is_buf_line)
	txt2_paint(textsw, tline, textsw->cline,
		  textsw->bchar,
		  textsw->cchar,  /* ??? */
		  no);
    else
	txt2_paint_line(textsw, tline, textsw->cline);
}


/*
 * blit some lines around
 */
Pkg_private void
txt2_copy_lines(textsw, srcline, dstline, numlines)
    Textob         *textsw;
    int             srcline, dstline;
    int             numlines;
{
    XCopyArea(textsw->dpy,
	      textsw->win, textsw->win, txt2_gcb,
	      0,
	      srcline * textsw->line_height,
	      textsw->w,
	      numlines * textsw->line_height,
	      0,
	      dstline * textsw->line_height);
}
