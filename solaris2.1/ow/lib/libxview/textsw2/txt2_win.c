#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_win.c 1.9 92/01/17";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_win.c	-- perform needs for the window actions
 * 
 * All the actions and other commands that are processed at the window level are
 * managed within this file.
 * 
 * Many of these routines are grouped into pairs, depending on the specific
 * function.
 */

#include <xview_private/txt2_impl.h>
#include <xview/xv_xrect.h>

extern Xv_xrectlist *screen_get_clip_rects();



Pkg_private int
txt2_kbd_use(textsw)
    Textob         *textsw;
{

    textsw->is_active = TRUE;

    txt2_setup_cursor(textsw);

    return TEXT_SUCCESS;
}

Pkg_private int
txt2_kbd_done(textsw)
    Textob         *textsw;
{

    textsw->is_active = FALSE;

    txt2_setup_cursor(textsw);

    return TEXT_SUCCESS;
}


Pkg_private int
txt2_win_repaint(textsw)
    Textob         *textsw;
{
    TLine          *line;
    Xv_xrectlist   *clip_xrects;
    int             count;
    XRectangle     *rects;
    XRectangle     *rptr;
    short           line_visible[MAX_LINES];
    int             i, j;
    int             font_height = textsw->line_height;
    int             linenum;
    int             nlines, fline;

    /* determine what areas need to be repainted and do it selectivily */
    clip_xrects = screen_get_clip_rects(textsw->screen);
    count = clip_xrects->count;
    rects = clip_xrects->rect_array;
    rptr = rects;

    /* if there aren't clip rects, just repaint all */
    if (count == 0) {
	txt2_paint_all(textsw);
	return TEXT_SUCCESS;
    }

    /* Set clip rects on all the GC's that txt2_paint_line(),
     * txt2_clear_from_line() and txt2_paint_flush_ulines() use.
     */
    XSetClipRectangles(textsw->dpy, textsw->gc,	/* draw text */
		       0, 0, rects, count, Unsorted);
    XSetClipRectangles(textsw->dpy, txt2_gcc,	/* clear */
		       0, 0, rects, count, Unsorted);
    XSetClipRectangles(textsw->dpy, txt2_gci,	/* invert */
		       0, 0, rects, count, Unsorted);

    /* setup internal line clipping logic array */
    XV_BZERO(line_visible, sizeof(line_visible));

    for (i = 0, rptr = rects; i < count; i++, rptr++) {

	/* mark lines in the region as being paintable */
	fline = rptr->y / font_height;
	nlines = ((int) rptr->height + font_height) / font_height;

	/* set visible, include next line because of baseline calc */
	for (j = 0; j <= nlines; j++)
	    line_visible[j + fline] = (short) TRUE;
    }

    /* paint the lines needed within the clip mask areas */
    for (line = textsw->first_vis, linenum = 0;
	 line != NULL && linenum < textsw->view_height_lines;
	 line = line->next, linenum++) {

	/* paint the lines that are needed only */
	if (line_visible[linenum])
	    txt2_paint_line(textsw, line, linenum);
    }

    /* see if there is more to clear on the bottom */
    if (linenum < textsw->view_height_lines)
	txt2_clear_from_line(textsw, linenum);

    /* this flushes the underline specifications out there */
    if (textsw->is_ca_mode)
	txt2_paint_flush_ulines(textsw);

    /* Reset the clip mask to None on the affected GC's */
    XSetClipMask(textsw->dpy, textsw->gc, None);  /* draw text */
    XSetClipMask(textsw->dpy, txt2_gcc, None);  /* clear */
    XSetClipMask(textsw->dpy, txt2_gci, None);  /* invert */

    return TEXT_SUCCESS;
}


Pkg_private int
txt2_win_resize(textsw)
    Textob         *textsw;
{
    txt2_reset_size(textsw);
    return TEXT_SUCCESS;
}


Pkg_private int
txt2_win_map_notify(textsw)
    Textob         *textsw;
{
    textsw->is_mapped = TRUE;

    return TEXT_SUCCESS;
}


Pkg_private int
txt2_win_unmap_notify(textsw)
    Textob         *textsw;
{
    textsw->is_mapped = FALSE;

    return TEXT_SUCCESS;
}


Pkg_private int
txt2_win_refresh(textsw)
    Textob         *textsw;
{
    txt2_clear_all(textsw);
    txt2_paint_all(textsw);

    return TEXT_SUCCESS;
}

