#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_scroll.c 1.17 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_scroll.c  - this does scrolling of textsw via commands that are
 * 		    dispatched.
 */

#include <xview_private/txt2_impl.h>

Xv_private void	    win_set_no_focus();
#ifdef COMPUTE_SCROLL_PROC
static int          txt2_compute_scrollbar();
static int	    txt2_mouse_button_down();
#endif /* COMPUTE_SCROLL_PROC */

/*
 * this creates the XView level scrollbar object, and inits it.
 */
Pkg_private void
txt2_init_scrollbar(textsw)
    Textob         *textsw;
{
    /* create and set up the scrollbar */
    textsw->sbar = xv_create(textsw->public_self, SCROLLBAR,
	   SCROLLBAR_OBJECT_LENGTH, 1,
	   SCROLLBAR_VIEW_START, 0,
	   SCROLLBAR_VIEW_LENGTH, 0,
#ifdef COMPUTE_SCROLL_PROC
	   SCROLLBAR_COMPUTE_SCROLL_PROC, txt2_compute_scrollbar,
#endif /* COMPUTE_SCROLL_PROC */
	   0);

    /* The textsw's scrollbar may not take the keyboard input focus */
    win_set_no_focus(textsw->sbar, TRUE);
}

Pkg_private void
txt2_set_scrollbar(textsw)
    Textob         *textsw;
{
    /* skip all the logic if we aren't updating scrollbar */
    if (textsw->enable_scrollbar) {

	/* if this flag is set, we have to realign settings for start */
	if (textsw->is_scroll_recalc) {
	    txt2_align_char_count(textsw);
	    textsw->is_scroll_recalc = FALSE;
	}
	if (textsw->sbar) {
	    xv_set(textsw->sbar,
		   SCROLLBAR_VIEW_START, textsw->view_start,
		   SCROLLBAR_VIEW_LENGTH, textsw->view_height_lines,
		   /*SCROLLBAR_PAGE_LENGTH, textsw->view_height_lines - 1,*/
		   SCROLLBAR_OBJECT_LENGTH, textsw->total_lines,
		   0);
	}
    }
    textsw->is_line_change = FALSE;
    textsw->is_scroll_change = FALSE;
}


/*
 * The Textsw View window has received a SCROLLBAR_REQUEST event,
 * which means that either 1) the user has performed some action
 * in the scrollbar, or 2) an xv_set has been made on the SCROLLBAR
 * that affects the view start or view length.
 * Process the scrollbar request.
 */
Pkg_private int
txt2_scrollbar_request(textsw)
    Textob	   *textsw;
{
    int		    sb_object_length;
    int		    sb_view_length;
    int		    sb_view_start;

    sb_object_length = (int) xv_get(textsw->sbar, SCROLLBAR_OBJECT_LENGTH);
    sb_view_length = (int) xv_get(textsw->sbar, SCROLLBAR_VIEW_LENGTH);
    sb_view_start = (int) xv_get(textsw->sbar, SCROLLBAR_VIEW_START);
    if (sb_view_start == textsw->view_start &&
	sb_view_length == textsw->view_height_lines &&
	sb_object_length == textsw->total_lines)
	return TEXT_SUCCESS;

    /* Scroll view window to new view start */
    printf("(txt2_scrollbar_request) scroll view window to:\n\
view_start= %d, view_length= %d, object_length= %d\n",
	sb_view_start, sb_view_length, sb_object_length);

    textsw->action_data[0] = sb_view_start;
    txt2_scroll_absolute(textsw);
    textsw->is_caret_change = TRUE;	/* caret status needs updating */
    textsw->is_scroll_change = FALSE;	/* scrollbar is up to date */

    return TEXT_SUCCESS;
}


#ifdef COMPUTE_SCROLL_PROC
/*
 * this is called from the notifier to tell us that the user is modifying
 * the scrollbar. we decode what has happened and determine what to do next.
 */
/*ARGSUSED*/
static int
txt2_compute_scrollbar(sbar, position, length, motion, offset, obj_length)
    Scrollbar       sbar;
    int             position, length;
    Scroll_motion   motion;
    long unsigned  *offset, *obj_length;
{
    static Scrollbar last_scrollbar = NULL;
    static Textob  *textsw;
    short           repeat_scroll = FALSE;
    int             count;
    int             action = TEXT_ACTION_NULL;

    /* cache the last scrollbar textsw object in the event we can */
    if (last_scrollbar != sbar) {
	Xv_Window	view_window;

	/*
	 * The scrollbar notifier client is the view window.
	 * The parent of the view window is the Openwin, which is the Textsw.
	 * Get the textsw private data handle.
	 */
	view_window = xv_get(sbar, SCROLLBAR_NOTIFY_CLIENT);
	textsw = TEXTSW_PRIVATE(xv_get(view_window, WIN_PARENT));

	last_scrollbar = sbar;

	/* paranoid check to make sure we have correct pointers */
	txt2_check_object_integrity(textsw, "txt2_compute_scrollbar");
    }
    /* switch depending on type of motion */
    switch (motion) {
      case SCROLLBAR_ABSOLUTE:
	textsw->action_data[0] = position;
	action = TEXT_ACTION_SCROLL_ABSOLUTE;
	break;
      case SCROLLBAR_POINT_TO_MIN:
      case SCROLLBAR_MIN_TO_POINT:
	printf("point to min not implemented yet\n");
	break;
      case SCROLLBAR_PAGE_FORWARD:
	action = TEXT_ACTION_SCROLL_PANE_UP;
	break;
      case SCROLLBAR_PAGE_BACKWARD:
	action = TEXT_ACTION_SCROLL_PANE_DOWN;
	break;
      case SCROLLBAR_LINE_FORWARD:
	action = TEXT_ACTION_SCROLL_LINE_UP;
	repeat_scroll = TRUE;
	break;
      case SCROLLBAR_LINE_BACKWARD:
	action = TEXT_ACTION_SCROLL_LINE_DOWN;
	repeat_scroll = TRUE;
	break;
      case SCROLLBAR_TO_START:
	action = TEXT_ACTION_SCROLL_TO_TOP;
	break;
      case SCROLLBAR_TO_END:
	action = TEXT_ACTION_SCROLL_TO_BOTTOM;
	break;
      default:
	break;
    }

    /* dispatch the action thru the standard mechanism */
    if (action != TEXT_ACTION_NULL)
	txt2_perform_action(textsw, NULL, action);

    /*
     * we are going to do a poll of the user in the event of the single line
     * scrolls. if the user still has the mouse down we are going to repeat
     * the scroll operation. this is a shortcut in the attempt to get faster
     * performance. (which works)
     */
    if (repeat_scroll) {

	count = textsw->view_height_lines >> 1;	/* every half screen */
	while (txt2_mouse_button_down(textsw, Button1Mask) &&
	       count-- > 0)
	    txt2_perform_action(textsw, NULL, action);
    }
    /* set the new sizes and offsets */
    *offset = textsw->view_start;
    *obj_length = textsw->total_lines + textsw->view_height_lines;

    return (XV_OK);
}
#endif /* COMPUTE_SCROLL_PROC */


Pkg_private void
txt2_scroll_absolute(textsw)
    Textob         *textsw;
{
    TLine          *line = NULL;
    int             num = textsw->action_data[0];
    int             delta = num - textsw->view_start;
    int             margin = textsw->view_height_lines/2;

    /* determine relativity of where we are going from current */
    if (delta == 0) {
	return;  /* do nothing! */
    } else if (delta < 0) {
	if (-delta < margin) {
	    txt2_scroll_line_up(textsw, -delta);
	} else {
	    if (!textsw->is_numbered)
		txt2_align_char_count(textsw);

	    for (line = textsw->first_vis;
		 line != NULL && line->line_index > num;
		 line = line->previous);
	}
    } else if (delta < margin) {
	txt2_scroll_line_down(textsw, delta);
    } else {
	if (!textsw->is_numbered)
	    txt2_align_char_count(textsw);

	for (line = textsw->first_vis;
	     line != NULL && line->line_index < num;
	     line = line->next);
    }

    /* Set this line to the top line if so far so good! */
    if (line != NULL && line->line_index == num) {

	txt2_set_top_to_line(textsw, line);

	textsw->view_start = line->line_index;
	textsw->is_scroll_change = TRUE;
    }
}

/*
 * Scroll down (i.e., towards the last line) by the defined number of lines,
 * one line at a time.
 */
Pkg_private void
txt2_scroll_line_down(textsw, num)
    Textob         *textsw;
    int             num;
{
    TLine          *line;

    if (textsw->first_vis == textsw->last_line)
	/* First line in view is last line in buffer:
	 * can't scroll down any more.
	 */
	return;

    /* Determine if scrolling partial screen or not */
    if (textsw->last_vis->next == NULL) {
	/* Single line scroll when onscreen already */
	textsw->first_vis = textsw->first_vis->next;

	txt2_copy_lines(textsw, 1, 0, textsw->view_height_lines - 1);
	txt2_clear_line_rect(textsw, textsw->view_height_lines - 1);

	textsw->cline--;
	textsw->view_start++;
    } else {
	/* rotate the entire display lines */
	for (line = textsw->last_vis->next;
	     line != NULL && num > 0;
	     line = line->next, num--) {
	    textsw->first_vis = textsw->first_vis->next;
	    textsw->last_vis = textsw->last_vis->next;

	    txt2_copy_lines(textsw, 1, 0, textsw->view_height_lines - 1);
	    txt2_paint_line(textsw, textsw->last_vis,
			    textsw->view_height_lines - 1);
	    textsw->cline--;

	    textsw->view_start++;
	}
    }

    textsw->is_scroll_change = TRUE;
}

/*
 * Scroll up (i.e., towards the first line) by the defined number of lines,
 * one line at a time.
 */
Pkg_private void
txt2_scroll_line_up(textsw, num)
    Textob         *textsw;
    int             num;
{
    TLine          *line;

    if (textsw->first_vis == textsw->first_line)
	/* First line in view is first line in buffer:
	 * can't scroll up any more.
	 */
	return;

    for (line = textsw->first_vis->previous;
	 line != NULL && num > 0;
	 line = line->previous, num--) {
	textsw->first_vis = textsw->first_vis->previous;
	textsw->last_vis = textsw->last_vis->previous;
	txt2_copy_lines(textsw, 0, 1, textsw->view_height_lines - 1);
	txt2_paint_line(textsw, textsw->first_vis, 0);

	textsw->cline++;
	textsw->view_start--;
    }

    textsw->is_scroll_change = TRUE;
}


/*
 * Scroll up (i.e., towards the first line) one page
 */
Pkg_private void
txt2_scroll_page_up(textsw)
    Textob         *textsw;
{
    TLine          *line;
    int             count;

    if (textsw->first_vis == textsw->first_line)
	/* First line in view is first line in buffer:
	 * can't scroll up any more.
	 */
	return;

    line = textsw->first_vis;
    count = textsw->view_height_lines;
    while (line != textsw->first_line && count-- > 0)
	line = line->previous;

    /* set new first line */
    txt2_set_top_to_line(textsw, line);

    textsw->view_start -= textsw->view_height_lines - count;

    /* check too far */
    if (textsw->view_start < 0)
	textsw->view_start = 0;

    textsw->is_scroll_change = TRUE;
}


/*
 * Scroll down (i.e., towards the last line) one page
 */
Pkg_private void
txt2_scroll_page_down(textsw)
    Textob         *textsw;
{
    if (textsw->last_vis == textsw->last_line)
	/* Last line in view is last line in buffer:
	 * can't scroll down any more.
	 */
	return;

    if (textsw->view_start + 2*textsw->view_height_lines
	> textsw->total_lines) {
	/* Can't page down another full pane:
	 * Scroll to the end of the document
	 */
	txt2_scroll_to_bottom(textsw);
    } else {
	/* Scroll down one full pane:
	 * Set new first line to the last line in the view.
	 */
	txt2_set_top_to_line(textsw, textsw->last_vis);
	textsw->view_start += textsw->view_height_lines;
	textsw->is_scroll_change = TRUE;
    }
}


Pkg_private void
txt2_scroll_to_top(textsw)
    Textob         *textsw;
{
    /* do it if we are not already there */
    if (textsw->first_vis != textsw->first_line) {

	/* move to top, set end, place to start and repaint */
	txt2_set_top_to_line(textsw, textsw->first_line);

	textsw->view_start = 0;
	textsw->is_scroll_change = TRUE;
    }
}

Pkg_private void
txt2_scroll_to_bottom(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->last_line;
    int             num = textsw->view_height_lines;

    /* Normalize the end of the buffer to the bottom of the screen */
    while (line != NULL && line != textsw->first_line && --num > 0)
	line = line->previous;

    /* determine if the screen needs adjustment */
    if (line != textsw->first_vis) {

	/* set the new bottom */
	txt2_set_top_to_line(textsw, line);
    }
    /* recalculate the number of lines that have been scrolled */
    txt2_align_char_count(textsw);

    textsw->view_start = line->line_index;
    textsw->is_scroll_change = TRUE;
}


#ifdef COMPUTE_SCROLL_PROC
static int
txt2_mouse_button_down(textsw, button)
    Textob	   *textsw;
    int		    button;
{
    Window	    root, child;
    int		    rootX, rootY;
    int		    X, Y;
    unsigned int    state;

    (void) XQueryPointer(textsw->dpy, textsw->win, &root, &child,
			 &rootX, &rootY, &X, &Y, &state);

    return (((state & button) != 0) ? TRUE : FALSE);
}
#endif /* COMPUTE_SCROLL_PROC */
