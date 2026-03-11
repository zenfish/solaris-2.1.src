#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_sel.c 1.18 92/03/03";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_sel.c  -- handle all interactions with primary and secondary selections
 * 
 */

#include <xview_private/txt2_impl.h>
#include <xview/sel_svc.h>

static int	txt2_acquire_selection();
static void	txt2_convert_xy_to_pos();
static int	txt2_in_range();
static void	txt2_invert_chars();
static int	txt2_is_multiclick();
static void	txt2_join_lines();
static void	txt2_match_word();
static void	txt2_sel_doc();
static void	txt2_sel_line();
static void	txt2_sel_word();
static int	txt2_select_next_level();
static void	txt2_set_sel_data();


static int
txt2_acquire_selection(textsw, sel_index)  /* returns XV_OK or XV_ERROR */
    Textob	   *textsw;
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
{
    int		    status;

    status = xv_set(textsw->sel_owner[sel_index],
		    SEL_OWN, TRUE,
		    0);
    if (status == XV_OK)
	return XV_OK;
    else {
	char	    error_string[32];

	sprintf(error_string, XV_MSG("Unable to acquire %s selection"),
		sel_index == TSEL_PRIMARY ? "PRIMARY" : "SECONDARY");
	xv_error(NULL,
		 ERROR_STRING, error_string,
		 ERROR_PKG, TEXTSW2,
		 0);
	return XV_ERROR;
    }
}


Pkg_private int
txt2_convert_proc(sel_owner, type, data, length, format)
    Selection_owner sel_owner;
    Atom	   *type;
    Xv_opaque	   *data;
    unsigned long  *length;
    int		   *format;
{
    Atom	    rank_atom;
    int		    sel_index;
    Textob	   *textsw;
    Textsw2	    textsw_public;

    textsw_public = xv_get(sel_owner, XV_KEY_DATA, TEXTSW2);
    textsw = TEXTSW_PRIVATE(textsw_public);
    rank_atom = (Atom) xv_get(sel_owner, SEL_RANK);
    if (*type == textsw->atom.delete) {

	if (rank_atom == textsw->atom.secondary)
	    sel_index = TSEL_SECONDARY; /* Quick Move */
	else
	    sel_index = TSEL_PRIMARY;  /* Drag and Drop */
	if (textsw->is_tty_mode)
	    txt2_clear_selection(textsw, sel_index);
	else
	    txt2_delete_selection(textsw, sel_index);

    } else if (*type == textsw->atom.selection_end) {

	/* Lose the Secondary Selection */
	xv_set(sel_owner, SEL_OWN, FALSE, 0);

    } else if (*type == textsw->atom.seln_yield) {

	/* Lose the Secondary Selection */
	xv_set(sel_owner, SEL_OWN, FALSE, 0);
        textsw->sel_yield_data = SELN_SUCCESS;
        *data = (Xv_opaque) &textsw->sel_yield_data;
        *length = 1;
        *format = 32;
        return TRUE;

    } else if (*type == textsw->atom.length) {
	/* This is only used by SunView1 selection clients for
	 * clipboard and secondary selections.
	 */
	if (rank_atom == textsw->atom.secondary) {
	    textsw->sel_length_data =
		(unsigned long) xv_get(textsw->sel_item[TSEL_SECONDARY],
				       SEL_LENGTH);
	} else {
	    textsw->sel_length_data =
		(unsigned long) xv_get(textsw->clipbd_item, SEL_LENGTH);
	}
	*data = (Xv_opaque) &textsw->sel_length_data;
	*length = 1;
	*format = 32;
	return TRUE;
    } else {
	/* Use default Selection Package convert procedure */
	return sel_convert_proc(sel_owner, type, data, (unsigned long *)length,
                                format);
    }

    *type = textsw->atom.null;
    *data = NULL;
    *length = 0;
    *format = 32;
    return TRUE;
}


Pkg_private void
txt2_lose_proc(sel_owner)
    Selection_owner sel_owner;
{
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
    Textob	   *textsw;
    Textsw2	    textsw_public;

    textsw_public = xv_get(sel_owner, XV_KEY_DATA, TEXTSW2);
    textsw = TEXTSW_PRIVATE(textsw_public);
    if ((int) xv_get(sel_owner, SEL_RANK) == XA_PRIMARY)
	sel_index = TSEL_PRIMARY;
    else
	sel_index = TSEL_SECONDARY;
    txt2_clear_selection(textsw, sel_index);
}


/*
 * Process an ADJUST-down event
 */
Pkg_private int
txt2_action_adjust(textsw)
    Textob	   *textsw;
{
    int		    char_index;	/* ADJUST event, relative to start of line */
    int		    end_char_index; /* relative to start of line */
    int		    end_line_index; /* relative to start of buffer */
    int		    end_pt_moved;   /* new end point == old end point? */
    int		    line_index;	/* ADJUST event, relative to top of view */
    int		    old_end_char_index;  /* -1 => no previous selection */
    int		    old_end_line_index;  /* -1 => no previous selection */
    int		    old_start_char_index; /* -1 => no previous selection */
    int		    old_start_line_index; /* -1 => no previous selection */
    int		    quick_move;
    unsigned short  sel_flag;	/* TEXT_SELECTP or TEXT_SELECTS */
    int		    sel_flag_change; /* new state == old state ? */
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
    int		    start_char_index; /* relative to start of line */
    int		    start_line_index; /* relative to start of buffer */
    int		    start_pt_moved;   /* new start point == old start point? */
    Textob_index    anchor;	/* anchor point */
    TLine	   *tline;	/* ADJUST event position */

    /* Find line and character index from event's X and Y */
    txt2_convert_xy_to_pos(textsw, event_x(textsw->event),
			   event_y(textsw->event), &tline,
			   &line_index, &char_index);

    quick_move = event_is_quick_move(textsw->event);
    if (!event_is_quick_copy(textsw->event) && !quick_move) {
	/* Primary selection */
	sel_flag = TEXT_SELECTP;
	sel_index = TSEL_PRIMARY;
    } else {
	/* Secondary selection */
	sel_flag = TEXT_SELECTS;
	if (quick_move)
	    sel_flag |= TEXT_QUICK_MOVE;
	sel_index = TSEL_SECONDARY;
    }

    if (textsw->click_level >= TEXT_SEL_CHAR) {
	/*
	 * Extend the selection
	 *
	 * Determine if the adjust point is before the anchor or after the
	 * anchor.  If before, then adjust the selection start point.  If
	 * after, then adjust the selection end point.
	 *
	 * On a primary selection, set the insert and anchor point to the
	 * new start or end point.
	 */

	/* Save the current start and end points of the selection, if any. */
	if (textsw->sel_start[sel_index].tline) {
	    old_start_line_index =
		textsw->sel_start[sel_index].tline->line_index;
	    old_start_char_index = textsw->sel_start[sel_index].index;
	    old_end_line_index = textsw->sel_end[sel_index].tline->line_index;
	    old_end_char_index = textsw->sel_end[sel_index].index;
	} else {
	    old_start_line_index = -1;  /* no previous selection */
	    old_start_char_index = -1;  /* no previous selection */
	    old_end_line_index = -1;  /* no previous selection */
	    old_end_char_index = -1;  /* no previous selection */
	}

	/* Determine the start and end character indices */
	if (textsw->click_level == TEXT_SEL_WORD) {
	    txt2_match_word(tline, char_index, &start_char_index,
			    &end_char_index);
	} else if (textsw->click_level == TEXT_SEL_LINE) {
	    start_char_index = 0;
	    end_char_index = EXTENT(tline) ? tline->length - 1 : tline->length;
	} else {
	    start_char_index = char_index;
	    end_char_index = char_index - 1;
	}

	anchor = textsw->sel_anchor[sel_index];
	if (tline->line_index < anchor.tline->line_index) {
	    /*
	     * ADJUST on a line before the line containing the anchor point.
	     *
	     * Adjust the selection start point.
	     */
	    textsw->sel_start[sel_index].tline = tline;
	    textsw->sel_start[sel_index].index = start_char_index;
	} else if (tline->line_index == anchor.tline->line_index) {
	    /*
	     * ADJUST on the line containing the anchor point.
	     */
	    if (char_index < anchor.index) {
		/* Before: adjust selection start point */
		textsw->sel_start[sel_index].tline = tline;
		textsw->sel_start[sel_index].index = start_char_index;
	    } else if (char_index > anchor.index) {
		/* After: adjust selection end point */
		textsw->sel_end[sel_index].tline = tline;
		textsw->sel_end[sel_index].index = end_char_index;
	    } else {
		/*
		 * On the anchor point.
		 */
		if (textsw->sel_start[sel_index].tline == NULL)
		    /* No selection yet: ignore the ADJUST click */
		    return TEXT_SUCCESS;
	    }
	} else {
	    /*
	     * ADJUST on a line after the line containing the anchor point.
	     *
	     * Adjust the selection end point.
	     */
	    if (end_char_index < 0) {
		/* ADJUST clicked before the first character.  Set the end
		 * point to the last character in the previous line.
		 */
		textsw->sel_end[sel_index].tline = tline->previous;
		textsw->sel_end[sel_index].index =
		    tline->previous->length;
		if (EXTENT(tline->previous))
		    /* Previous line has no NEWLINE */
		    textsw->sel_end[sel_index].index--;
	    } else {
		/* ADJUST clicked after the first character.  Set the end
		 * point to the character to the left of the cursor.
		 */
		textsw->sel_end[sel_index].tline = tline;
		textsw->sel_end[sel_index].index = end_char_index;
	    }
	}

	/*
	 * If the selection start or end point is undefined at this point,
	 * then determine the proper start or end point.
	 */
	if (textsw->sel_start[sel_index].tline == NULL) {
	    /* This was an ADJUST after the anchor point. */
	    textsw->sel_start[sel_index] = anchor;
	}
	if (textsw->sel_end[sel_index].tline == NULL) {
	    /* This was an ADJUST before the anchor point. */
	    if (anchor.index > 0) {
		/* Last selection character is character before anchor point */
		textsw->sel_end[sel_index].tline = anchor.tline;
		textsw->sel_end[sel_index].index = anchor.index - 1;
	    } else {
		/* Last selection character is last character on previous
		 * line.
		 */
		textsw->sel_end[sel_index].tline = anchor.tline->previous;
		textsw->sel_end[sel_index].index =
		    anchor.tline->previous->length;
		if (EXTENT(anchor.tline->previous))
		    /* Previous line has no NEWLINE */
		    textsw->sel_end[sel_index].index--;
	    }
	}

	/* Update the value of the primary or secondary selection item */
	txt2_set_sel_data(textsw, sel_index);

	/*
	 * Set the selection flag for each line in the selection,
	 * and clear the flag for each line not in the selection.
	 * If the line has gained or lost a selection, or the
	 * line contained or contains the start or end of the selection
	 * which has changed, then repaint the line.
	 */
	start_line_index = textsw->sel_start[sel_index].tline->line_index;
	end_line_index = textsw->sel_end[sel_index].tline->line_index;
	start_pt_moved = old_start_line_index != start_line_index ||
	    old_start_char_index != textsw->sel_start[sel_index].index;
	end_pt_moved = old_end_line_index != end_line_index ||
	    old_end_char_index != textsw->sel_end[sel_index].index;
	for (tline = textsw->first_line; tline; tline = tline->next) {
	    if (tline->line_index >= start_line_index &&
		tline->line_index <= end_line_index) {
		sel_flag_change = tline->flags & sel_flag ? FALSE : TRUE;
		tline->flags |= sel_flag;
	    } else {
		sel_flag_change = tline->flags & sel_flag ? TRUE : FALSE;
		tline->flags &= ~sel_flag;
	    }
	    if (tline->line_index >= textsw->first_vis->line_index &&
		tline->line_index <= textsw->last_vis->line_index &&
		/* Line is visible */
		(sel_flag_change || /* Line has lost or gained a selection */
		 ((tline->line_index == old_start_line_index ||
		   tline->line_index == start_line_index) && start_pt_moved) ||
		 ((tline->line_index == old_end_line_index ||
		   tline->line_index == end_line_index) && end_pt_moved))) {
		txt2_paint_line(textsw, tline,
		    tline->line_index - textsw->first_vis->line_index);
	    }

	}

    } else {
    	/* No selection: Acquire the primary or secondary selection */
	if (txt2_acquire_selection(textsw, sel_index) == XV_ERROR) {
	    /* Unable to acquire the selection */
	    textsw->click_level = TEXT_SEL_NONE;
	    return TEXT_FAILURE;
	}

	/* Set click level to "character" */
	textsw->click_level = TEXT_SEL_CHAR;

	/* Set the anchor point */
	textsw->sel_anchor[sel_index].tline = tline;
	textsw->sel_anchor[sel_index].index = char_index;

	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY) {
	    /* Primary selection: set the insert point */
	    textsw->current = tline;
	    textsw->cline = line_index;
	    textsw->cchar = char_index;
	    textsw->is_offscreen_caret = FALSE;

	    /* If we landed on a Tab Filler, then move right to the first
	     * character which is not a Tab Filler.
	     */
	    if (textsw->current->text[char_index] == TTabFiller)
		txt2_cursor_right(textsw);
	}
    }

    return TEXT_SUCCESS;
}


/*
 * Process a LOC_DRAG event
 */
Pkg_private int
txt2_loc_drag(textsw)
    Textob	   *textsw;
{
    /* If the SELECT-down occurred inside a selection, then track the cursor
     * to see if we SELECT-drag the selection past the drag threshold.  If so,
     * then initiate a drag and drop operation.
     */

    /* We didn't SELECT-down inside a selection: adjust the selection */
    txt2_action_adjust(textsw);
    return TEXT_SUCCESS;
}


/*
 * Process a SELECT-down event
 */
Pkg_private int
txt2_action_select(textsw)
    Textob	   *textsw;
{
    int		    char_index;	/* relative to start of line */
    int		    line_index;	/* relative to top of view */
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
    TLine	   *tline;

    if (txt2_is_multiclick(textsw)) {
	/* The previous SELECT-down occurred before the multiclick timeout.
	 * Select the next level (word or document).  On the fifth multiclick,
	 * treat the SELECT-down as if it was the first SELECT-down.
	 */
	if (txt2_select_next_level(textsw) == TEXT_SUCCESS)
	    return TEXT_SUCCESS;
    }

    /*
     * This is the first SELECT-down.
     */

    if (!event_is_quick_copy(textsw->event) &&
	!event_is_quick_move(textsw->event))
	/* Primary selection */
	sel_index = TSEL_PRIMARY;
    else
	/* Secondary selection */
	sel_index = TSEL_SECONDARY;

    /* Clear the current primary or secondary selection, if any */
    txt2_clear_selection(textsw, sel_index);

    /* Acquire the primary or secondary selection */
    if (txt2_acquire_selection(textsw, sel_index) == XV_ERROR) {
	/* Unable to acquire the selection */
	textsw->click_level = TEXT_SEL_NONE;
	return TEXT_FAILURE;
    }

    /* Set click level to "character" */
    textsw->click_level = TEXT_SEL_CHAR;

    /* Find line and character index from event's X and Y */
    txt2_convert_xy_to_pos(textsw, event_x(textsw->event),
			   event_y(textsw->event), &tline,
			   &line_index, &char_index);

    if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY) {
	/* Primary selection: set the insert point */
	textsw->current = tline;
	textsw->cline = line_index;
	textsw->cchar = char_index;
	textsw->is_offscreen_caret = FALSE;

	/* If we landed on a Tab Filler, then move right to the first
	 * character which is not a Tab Filler.
	 */
	if (textsw->current->text[char_index] == TTabFiller)
	    txt2_cursor_right(textsw);
    }

    /* Set the anchor point */
    textsw->sel_anchor[sel_index].tline = tline;
    textsw->sel_anchor[sel_index].index = char_index;
    return TEXT_SUCCESS;
}


/*
 * Clear the highlighting of the specified selection
 */
Pkg_private void
txt2_clear_selection(textsw, sel_index)
    Textob	   *textsw;
    int		    sel_index;		/* TSEL_PRIMARY or TSEL_SECONDARY */
{
    int		    end_char_index;	/* relative to start of line */
    int		    end_line_index;	/* relative to start of buffer */
    unsigned short  sel_flag;		/* TEXT_SELECTP or TEXT_SELECTS */
    int		    start_char_index;	/* relative to start of line */
    int		    start_line_index;	/* relative to start of buffer */
    TLine	   *tline;
    int		    view_line_index;	/* relative to top of view */

    if (textsw->sel_start[sel_index].tline == NULL)
	return;	/* no selection present */

    if (sel_index == TSEL_PRIMARY)
	sel_flag = TEXT_SELECTP;
    else 
	sel_flag = TEXT_SELECTS | TEXT_QUICK_MOVE;

    /* Clear all highlighting */
    tline = textsw->first_vis;
    view_line_index = 0;
    start_line_index = textsw->sel_start[sel_index].tline->line_index;
    end_line_index = textsw->sel_end[sel_index].tline->line_index;
    do {
	if ((tline->line_index >= start_line_index) &&
	    (tline->line_index <= end_line_index)) {
	    if (tline->line_index == start_line_index)
		start_char_index = textsw->sel_start[sel_index].index;
	    else
		start_char_index = 0;
	    if (tline->line_index == end_line_index)
		end_char_index = textsw->sel_end[sel_index].index;
	    else if (EXTENT(tline) || tline == textsw->last_line)
		/* No NEWLINE, or last line */
		end_char_index = tline->length - 1;
	    else
		/* NEWLINE and not last line: include NEWLINE character */
		end_char_index = tline->length;
	    txt2_invert_chars(textsw, view_line_index, start_char_index,
			      end_char_index - start_char_index + 1,
			      sel_index, QUICK_MOVE(tline));
	}
	if (tline == textsw->last_vis)
	    break;
	tline = tline->next;
	view_line_index++;
    } while (TRUE);

    /* Clear selection flags for this selection rank (= sel_index) */
    for (tline = textsw->sel_start[sel_index].tline;
	 tline && tline->line_index <= end_line_index;
	 tline = tline->next)
	tline->flags &= ~sel_flag;

    /* Clear selection information */
    textsw->click_level = TEXT_SEL_NONE;
    textsw->sel_anchor[sel_index].tline = NULL;
    textsw->sel_anchor[sel_index].index = 0;
    textsw->sel_start[sel_index].tline = NULL;  /* => no selection present */
    textsw->sel_start[sel_index].index = 0;
    textsw->sel_end[sel_index].tline = NULL;
    textsw->sel_end[sel_index].index = 0;

}


/*
 * Convert event X, Y to text buffer tline, line_index and char_index
 */
static void
txt2_convert_xy_to_pos(textsw, x, y, tline_out, linenum, charnum)
    Textob         *textsw;
    int             x, y;
    TLine	  **tline_out;	/* output parameter */
    int            *linenum, *charnum; /* output parameter */
{
    TLine          *tline, *lline;
    int             count;

    *linenum = y / textsw->line_height;
    *charnum = (x - textsw->lmargin + (textsw->char_width >> 1))
	/ textsw->char_width;

    *linenum = txt2_in_range(*linenum, 0, textsw->view_height_lines - 1);
    *charnum = txt2_in_range(*charnum, 0, textsw->view_width_chars - 1);

    /* Insure that a line exists where the point is at */
    for (count = 0, lline = tline = textsw->first_vis;
	 count < *linenum && tline != NULL;
	 count++, tline = tline->next)
	lline = tline;

    if (tline == NULL) {
	*linenum = --count;
	*charnum = lline->length;
	*tline_out = lline;
    } else {
	*charnum = MIN(*charnum, (int) tline->length);
	*tline_out = tline;
    }
}


/*
 * Delete the characters making up the specified selection
 *
 * Note: This routine is not called in tty mode.
 */
Pkg_private int
txt2_delete_selection(textsw, sel_index)
    Textob	   *textsw;
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
{
    char	    buffer[STEXT_LEN];
    int		    caret_view_line_index; /* relative to top of view */
    TLine	   *first_tline;
    TLine	   *next_tline;
    int		    same_line;	/* start and end points on the same line? */
    Textob_index    sel_start;	/* selection start point */
    Textob_index    sel_end;	/* selection end point */
    TLine	   *tline;

    if (textsw->sel_start[sel_index].tline == NULL)
	return TEXT_SUCCESS;	/* no selection present */

    /* Save start and end points of selection */
    sel_start = textsw->sel_start[sel_index];
    sel_end = textsw->sel_end[sel_index];

    /* Clear the selection highlighting */
    txt2_clear_selection(textsw, sel_index);

    same_line = sel_start.tline == sel_end.tline;

    /* Save the current view line index and character index of the caret */
    caret_view_line_index = sel_start.tline->line_index -
	textsw->first_vis->line_index;

    if (same_line) {
	/*
	 * Selection spans just one line
	 */

	/* Is this the entire line or a partial? */
	if (sel_end.index - sel_start.index ==
	    sel_start.tline->length -
	    (EXTENT(sel_start.tline) ? 1 : 0)) {
	    /*
	     * Entire line selected
	     * 
	     * Note: Since the selection logic prohibits the selection
	     *       of the entire last line (i.e., including NEWLINE),
	     *       then we know that there must a next line in the buffer.
	     */
	    if (sel_index == TSEL_PRIMARY)
		textsw->current = sel_start.tline->next;
	    txt2_kill_line(textsw, sel_start.tline);
	} else {
	    /*
	     * Partial line selected: copy over the rest of the line.
	     *
	     * Note: On a primary selection, the caret remains on this line.
	     */
	    XV_BZERO(buffer, sizeof(buffer));
	    strncpy(buffer, sel_start.tline->text, sel_start.index);
	    if (sel_end.index + 1 < (int) sel_start.tline->length)
		strcat(buffer, &sel_start.tline->text[sel_end.index+1]);
	    XV_BZERO(sel_start.tline->text, sizeof(sel_start.tline->text));
	    strcpy(sel_start.tline->text, buffer);
	    if (sel_end.index == sel_start.tline->length) {
		/* The NEWLINE was selected */
		txt2_join_lines(textsw, sel_start);
	    } else {
		sel_start.tline->length = strlen(sel_start.tline->text);

		/* Repaint the line */
		txt2_paint_line(textsw, sel_start.tline,
		    sel_start.tline->line_index -
		    textsw->first_vis->line_index);
	    }

	    /* See if there is a need to rewrap */
	    txt2_check_wrap(textsw);
	}

    } else {
	/*
	 * Selection spans multiple lines
	 */

	next_tline = sel_start.tline->next;
	if (sel_start.index == 0) {
	    /* Entire line selected: kill line */
	    first_tline = sel_start.tline->previous;
	    txt2_kill_line(textsw, sel_start.tline);
	} else {
	    /*
	     * Partial line selected: delete the selected characters from
	     * the first selected line.
	     */
	    first_tline = sel_start.tline;
	    sel_start.tline->text[sel_start.index] = '\0';
	    sel_start.tline->length = strlen(sel_start.tline->text);
	    txt2_paint_line(textsw, sel_start.tline,
		sel_start.tline->line_index - textsw->first_vis->line_index);
	}

	/* Kill any intermediate lines */
	for (tline = next_tline;
	     tline != NULL && tline != sel_end.tline;
	     tline = next_tline) {
	    next_tline = tline->next;
	    txt2_kill_line(textsw, tline);
	}

	/* Delete the selected characters from the last selected line */
	if (tline == sel_end.tline) {
	    if (sel_end.index == tline->length - (EXTENT(tline) ? 1 : 0)) {
		/* Entire line selected */
		txt2_kill_line(textsw, tline);
	    } else {
		/* Partial line selected */
		XV_BZERO(buffer, sizeof(buffer));
		if (sel_end.index + 1 < (int) sel_end.tline->length)
		    strcpy(buffer, &sel_end.tline->text[sel_end.index+1]);
		XV_BZERO(sel_end.tline->text, sizeof(sel_end.tline->text));
		strcpy(sel_end.tline->text, buffer);
		sel_end.tline->length = strlen(sel_end.tline->text);
		txt2_paint_line(textsw, sel_end.tline,
		    sel_end.tline->line_index - textsw->first_vis->line_index);
		if (sel_start.index > 0) {
		    /*
		     * Delete the line break between the first line and the
		     * final line, and check for the correct wrapping.
		     */
		    txt2_join_lines(textsw, sel_start);
		}
	    }
	}

	if (sel_index == TSEL_PRIMARY)
	    /* Primary selection: update caret TLine pointer */
	    textsw->current = first_tline;
    }


    if (!textsw->is_tty_mode) {
	/*
	 * Place the caret.
	 */
	if (caret_view_line_index < textsw->view_height_lines)
	    txt2_place_cursor(textsw, caret_view_line_index, sel_start.index);
	else {
	    textsw->cchar = sel_start.index;
	    textsw->is_offscreen_caret = TRUE;
	}
    }

    return TEXT_SUCCESS;
}


/*
 * Insure that the value is within the specified bounds
 */
static int
txt2_in_range(value, low, high)
    int             value;
    int             low, high;
{
    if (value < low)
	return low;
    else if (value > high)
	return high;
    else
	return value;
}


/*
 * Invert the specified range of characters in the specified line
 */
static void
txt2_invert_chars(textsw, line_index, char_index, nchars, sel_index, quick_move)
    Textob         *textsw;
    int             line_index;	/* line index from top of view */
    int             char_index;	/* character index from start of line */
    int             nchars;	/* number of characters to invert */
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
    int		    quick_move;	/* nonzero: TRUE, zero: FALSE */
{
    switch (sel_index) {
      case TSEL_PRIMARY:
	txt2_invert_area(textsw, line_index, char_index, nchars);
	return;
      case TSEL_SECONDARY:
	if (quick_move)
	    txt2_invert_strikethru(textsw, line_index, char_index, nchars);
	else
	    txt2_invert_underline(textsw, line_index, char_index, nchars);
	return;
    }
}


/*
 * Check if multiclick timeout msec has elapsed since the last button event.
 */
static int
txt2_is_multiclick(textsw)
    Textob         *textsw;
{
    Time            curtime = textsw->xevent->xbutton.time;
    int		    is_multiclick;

    is_multiclick =
	(curtime - textsw->last_click_time) <= textsw->click_timeout;
    textsw->last_click_time = curtime;

    return is_multiclick;
}


static void
txt2_join_lines(textsw, position)
    Textob	   *textsw;
    Textob_index    position; /* Join this line to the next line */
{
    TLine	   *next_tline;

    /* Join the the text of the current and next line together */
    next_tline = position.tline->next;
    strcat(position.tline->text, next_tline->text);
    position.tline->length = strlen(position.tline->text);

    /* Repaint the rest of the line */
    txt2_paint_right(textsw, position.tline, position.index);

    /* Kill the next line */
    txt2_kill_line(textsw, next_tline);
}


static void
txt2_match_word(tline, char_index, start, end)
    TLine	   *tline;	/* line containing the text */
    int		    char_index;	/* index of character in the word to match */
    int		   *start;	/* OUTPUT: index of first char in word */
    int		   *end;	/* OUTPUT: index of last char in word */
{
    char            c;
    short	    c_match_type;  /* TRUE = visible graphic character */
    short           start_match_type; /* TRUE = visible graphic character */

    /* Set the start and end points equal to the character index */
    *start = char_index;
    *end = char_index;

    /* Determine whether we're matching visible graphic characters or not */
    start_match_type = isgraph((u_char) tline->text[*start]) ? TRUE : FALSE;

    /* Find the beginning of the word */
    for (; *start > 0; (*start)--) {
	c = tline->text[*start-1];
	c_match_type = isgraph((u_char) c) ? TRUE : FALSE;
	if (c_match_type != start_match_type) {
	    break;
	}
    }

    /* Find the end of the word */
    for (; *end < (int) tline->length; (*end)++) {
	c = tline->text[*end+1];
	c_match_type = isgraph((u_char) c) ? TRUE : FALSE;
	if (c_match_type != start_match_type) {
	    break;
	}
    }
}


/*
 * Make a primary selection via the Application Programming Interface (API)
 */
Pkg_private int
txt2_programmatic_select(textsw)
    Textob	   *textsw;
{
}


/*
 * Selection at level: entire document
 *
 */
static void
txt2_sel_doc(textsw)
    Textob         *textsw;
{
    TLine	   *current_tline; /* line currently inverted */
    int		    line_index;	/* relative to top of view */
    int		    quick_move;
    unsigned short  sel_flag;	/* TEXT_SELECTP or TEXT_SELECTS */
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
    TLine	   *tline;

    quick_move = event_is_quick_move(textsw->event);
    if (!event_is_quick_copy(textsw->event) && !quick_move) {
	sel_flag = TEXT_SELECTP;
	sel_index = TSEL_PRIMARY;
    } else {
	sel_flag = TEXT_SELECTS;
	if (quick_move)
	    sel_flag |= TEXT_QUICK_MOVE;
	sel_index = TSEL_SECONDARY;
    }

    /* Define the selection range to be the entire document.
     *
     * Note: The last line in the document does not have an implicit NEWLINE.
     */
    current_tline = textsw->sel_anchor[sel_index].tline;
    textsw->sel_start[sel_index].tline = textsw->first_line;
    textsw->sel_end[sel_index].tline = textsw->last_line;
    textsw->sel_end[sel_index].index =
	textsw->sel_end[sel_index].tline->length - 1;

    /* Change the highlight of the visible lines, except for the
     * currently highlighted line.
     */
    tline = textsw->first_vis;
    line_index = 0;
    do {
	if (tline != current_tline)
	    txt2_invert_chars(textsw, line_index, 0,
		(EXTENT(tline) || tline == textsw->last_line) ?
		tline->length : tline->length + 1, sel_index, quick_move);
	if (tline == textsw->last_vis)
	    break;
	tline = tline->next;
	line_index++;
    } while (TRUE);

    /* Flag all lines as having a selection */
    for (tline = textsw->first_line; tline; tline = tline->next)
	tline->flags |= sel_flag;

    /* Update the value of the primary or secondary selection item */
    txt2_set_sel_data(textsw, sel_index);

    /* Set the anchor (and if primary selection) the insert point */
    if (current_tline->line_index >= textsw->total_lines / 2) {
	textsw->sel_anchor[sel_index].tline = textsw->last_line;
	textsw->sel_anchor[sel_index].index = textsw->last_line->length - 1;
	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY) {
	    /* Put the insert point at the end of the buffer */
	    textsw->current = textsw->last_line;
	    textsw->cchar = textsw->last_line->length;
	}
    } else {
	/* Put the anchor before the first character in the buffer */
	textsw->sel_anchor[sel_index].tline = textsw->first_line;
	textsw->sel_anchor[sel_index].index = 0;
	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY) {
	    /* Put the insert point at the start of the buffer */
	    textsw->current = textsw->first_line;
	    textsw->cchar = 0;
	}
    }
    if (sel_index == TSEL_PRIMARY) {
	/* New caret location may be offscreen. */
	textsw->is_caret_change = TRUE;
    }
}


/*
 * Selection at level: line
 */
static void
txt2_sel_line(textsw)
    Textob         *textsw;
{
    int		    line_index;	/* relative to top of view */
    int		    line_length;/* nbr of characters in line */
    int		    quick_move;
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */

    quick_move = event_is_quick_move(textsw->event);
    if (!event_is_quick_copy(textsw->event) && !quick_move)
	sel_index = TSEL_PRIMARY;
    else
	sel_index = TSEL_SECONDARY;

    /* Clear the highlighting from the currently selected word */
    line_index = textsw->sel_start[sel_index].tline->line_index -
	textsw->view_start;
    txt2_invert_chars(textsw,
	line_index,
	textsw->sel_start[sel_index].index,
	textsw->sel_end[sel_index].index - textsw->sel_start[sel_index].index
	+ 1, sel_index, quick_move);

    /* Define the selection range to be the entire line */
    textsw->sel_start[sel_index].index = 0;
    line_length = textsw->sel_end[sel_index].tline->length - 1;
    if (!EXTENT(textsw->sel_end[sel_index].tline) &&
	textsw->sel_end[sel_index].tline->next) {
	/* There is a NEWLINE at the end of the text in this line,
	 * and this line is not the last line in the buffer: include
	 * the NEWLINE character in the selection.
	 */
	line_length++;
    }
    textsw->sel_end[sel_index].index = line_length;

    /* Highlight the line */
    txt2_invert_chars(textsw, line_index, 0, line_length + 1,
		      sel_index, quick_move);

    /* Update the value of the primary or secondary selection item */
    txt2_set_sel_data(textsw, sel_index);

    /* Update anchor and (if primary selection) the insert point
     *
     * Note: We already know that textsw->current points to the line
     *       containing the primary selection.
     */
    if (line_length - textsw->cchar < textsw->cchar) {
	/* Put anchor before last selected character */
	textsw->sel_anchor[sel_index].index = line_length;
	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY) {
	    /* Put caret after last selected character */
	    if (EXTENT(textsw->current) || textsw->current->next == NULL)
		/* No NEWLINE or next line: put caret after last character
		 * in line.
		 */
		textsw->cchar = textsw->current->length;
	    else {
		/* NEWLINE: put caret at start of next line */
		textsw->current = textsw->current->next;
		textsw->cline = textsw->current->line_index -
		    textsw->first_vis->line_index;
		textsw->cchar = 0;
	    }
	}
    } else {
	/* Put anchor before first selected character */
	textsw->sel_anchor[sel_index].index = 0;
	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY)
	    /* Put caret before first selected character */
	    textsw->cchar = 0;
    }
}


/*
 * Selection at level: word
 */
static void
txt2_sel_word(textsw)
    Textob         *textsw;
{
    int		    quick_move;
    unsigned short  sel_flag;	/* TEXT_SELECTP or TEXT_SELECTS */
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
    int             start, end;	/* character indices */
    TLine          *tline;

    quick_move = event_is_quick_move(textsw->event);
    if (!event_is_quick_copy(textsw->event) && !quick_move) {
	sel_flag = TEXT_SELECTP;
	sel_index = TSEL_PRIMARY;
    } else {
	sel_flag = TEXT_SELECTS;
	if (quick_move)
	    sel_flag |= TEXT_QUICK_MOVE;
	sel_index = TSEL_SECONDARY;
    }

    /* Determine the boundaries of the word */
    tline = textsw->sel_anchor[sel_index].tline;
    txt2_match_word(tline, textsw->sel_anchor[sel_index].index, &start, &end);

    /* Set the selection start to the beginning of the word.
     *
     * Note: Setting textsw->sel_start[sel_index].tline to non-NULL is
     * a flag to other TEXTSW2 code that a selection exists.
     */
    textsw->sel_start[sel_index].tline = tline;
    textsw->sel_start[sel_index].index = start;

    /* Set the selection end to the end of the word */
    textsw->sel_end[sel_index].tline = tline;
    textsw->sel_end[sel_index].index = end;

    /* Set the value of the primary or secondary selection */
    txt2_set_sel_data(textsw, sel_index);

    /* Flag the line to indicate that it has a selection */
    tline->flags |= sel_flag;

    /* Highlight the selection */
    txt2_invert_chars(textsw,
	textsw->sel_start[sel_index].tline->line_index - textsw->view_start,
	textsw->sel_start[sel_index].index,
	textsw->sel_end[sel_index].index - textsw->sel_start[sel_index].index
	+ 1, sel_index, quick_move);

    if ((end - textsw->cchar) < (textsw->cchar - start)) {
	/* Put anchor before last character of word */
	textsw->sel_anchor[sel_index].index = end;
	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY) {
	    /* Put caret after last selected character */
	    textsw->cchar = end + 1;
	}
    } else {
	/* Put anchor before first character of word */
	textsw->sel_anchor[sel_index].index = start;
	if (!textsw->is_tty_mode && sel_index == TSEL_PRIMARY)
	    /* Put caret before first selected character */
	    textsw->cchar = start;
    }
}


/*
 * Select the next level of text: character -> word -> line -> document.
 * Returns TEXT_SUCCESS for word, line and document levels;
 * TEXT_FAILURE for character level.
 */
static int
txt2_select_next_level(textsw)
    Textob         *textsw;
{
    /* Bump the click level.  Cycle back to "none" on the fifth multiclick. */
    if (++textsw->click_level > TEXT_SEL_DOC) {
	textsw->click_level = TEXT_SEL_CHAR;
	return TEXT_FAILURE;
    }

    /*
     * Dispatch to the appropriate routine.
     */
    switch (textsw->click_level) {
      case TEXT_SEL_WORD:
	txt2_sel_word(textsw);
	break;
      case TEXT_SEL_LINE:
	txt2_sel_line(textsw);
	break;
      case TEXT_SEL_DOC:
	txt2_sel_doc(textsw);
	break;
    }
    return TEXT_SUCCESS;
}


/*
 * Copy the contents of the primary selection to the clipboard.
 */
Pkg_private int
txt2_set_clipboard(textsw)	/* returns TEXT_SUCCESS or TEXT_FAILURE */
    Textob	   *textsw;
{
    int		    sel_format;	/* size of data element: 8, 16 or 32 bits */
    long	    sel_length; /* # of elements in selection (excluding any
				 * NULL terminating character) */
    char	   *sel_string;	/* contents of selection */
    int		    status;

    xv_set(textsw->sel_req,
	   SEL_RANK, XA_PRIMARY,
	   SEL_TYPE, XA_STRING,
	   0);
    sel_string = (char *) xv_get(textsw->sel_req, SEL_DATA,
				 &sel_length, &sel_format);
    if (sel_length == SEL_ERROR)
	return TEXT_FAILURE;
    status = xv_set(textsw->clipbd_owner, SEL_OWN, TRUE, 0);
    if (status == XV_OK) {
	xv_set(textsw->clipbd_item,
	       SEL_DATA, sel_string,
	       SEL_LENGTH, sel_length,
	       SEL_TYPE, XA_STRING,
	       0);
	return TEXT_SUCCESS;
    } else
	return TEXT_FAILURE;
}


/*
 * Set the selection data
 */
static void
txt2_set_sel_data(textsw, sel_index)
    Textob	   *textsw;
    int		    sel_index;	/* TSEL_PRIMARY or TSEL_SECONDARY */
{
    char	   *buffer;
    int		    length;
    Textob_index    sel_end;	/* selection start point */
    Textob_index    sel_start;  /* selection end point */
    TLine	   *tline;

    sel_start = textsw->sel_start[sel_index];
    sel_end = textsw->sel_end[sel_index];

    /* Allocate enough space to hold entire selection */
    buffer = xv_malloc(STEXT_LEN *
	(sel_end.tline->line_index - sel_start.tline->line_index + 1));
    if (!buffer)
	return;	/* Unable to set selection: insufficient memory available */

    if (sel_start.tline == sel_end.tline) {
	length = sel_end.index - sel_start.index + 1;
	XV_BCOPY(&sel_start.tline->text[sel_start.index], buffer, length);
    } else {
	/* Copy first line of selection to buffer */
	strcpy(buffer, &sel_start.tline->text[sel_start.index]);
	length = sel_start.tline->length - sel_start.index;
	if (!EXTENT(sel_start.tline)) {
	    strcat(buffer, "\n");
	    length++;
	}

	/* Copy intermediate lines of selection */
	for (tline = sel_start.tline->next;
	     tline->line_index < sel_end.tline->line_index;
	     tline = tline->next) {
	    strcat(buffer, tline->text);
	    length += tline->length;
	    if (!EXTENT(tline)) {
		strcat(buffer, "\n");
		length++;
	    }
	}

	/* Copy last line of selection */
	strncat(buffer, sel_end.tline->text, sel_end.index + 1);
	length += sel_end.index + 1;
	if (!EXTENT(tline) && sel_end.index == sel_end.tline->length) {
	    strcat(buffer, "\n");
	    length++;
	}
    }

    /* Set the Selection_item data */
    xv_set(textsw->sel_item[sel_index],
	   SEL_DATA, buffer,	/* Note: buffer is copied */
	   SEL_LENGTH, length,
	   0);

    /* Free the buffer */
    xv_free(buffer);
}

