#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_cmd_scr.c 1.8 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_cmd_scr.c	- this handles the scrolling that is needed for
 * programmatic scrolling actions.
 */

#include <xview_private/txt2_impl.h>

/*
 * these are boiler routines that scroll the screen. the caret that is
 * rendered after there has been a scroll is unknown, and needs to be
 * rethought in terms of rendering it.
 * 
 * these are different from the internal use of the scrolling mechanisms, as we
 * know that the scroll is programmatic and that the scrollbar (or
 * programmatic control) is performing the operation rather than it being a
 * side effect of the user textsw input. in the scroll routines the
 * "is_scroll_change" flag is normally set when the scroll is done, so we
 * clear it here and assure that the scrollbar update is not done again as a
 * side effect. additionaly, since the caret has changed after the scroll it
 * is unknown if it still remains on the screen or if it needs to be skipped
 * during the render.
 */
Pkg_private int
txt2_action_scroll_absolute(textsw)
    Textob         *textsw;
{
    txt2_scroll_absolute(textsw);

    textsw->is_caret_change = TRUE;
    textsw->is_scroll_change = FALSE;
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_action_scroll_line_down(textsw)
    Textob         *textsw;
{
    txt2_scroll_line_down(textsw, 1);

    textsw->is_caret_change = TRUE;
    textsw->is_scroll_change = FALSE;
    return TEXT_SUCCESS;
}


Pkg_private int
txt2_action_scroll_line_up(textsw)
    Textob         *textsw;
{
    txt2_scroll_line_up(textsw, 1);

    textsw->is_caret_change = TRUE;
    textsw->is_scroll_change = FALSE;
    return TEXT_SUCCESS;
}


/* The ACTION_PANE_DOWN key has been typed by the user */
Pkg_private int
txt2_action_pane_down(textsw)
    Textob         *textsw;
{
    if (textsw->cline ==
	textsw->last_vis->line_index - textsw->first_vis->line_index &&
	textsw->cchar == textsw->current->length) {
	/* Caret at last character in pane: scroll down one pane */
	txt2_scroll_page_down(textsw);
    }

    /* Move the caret to the end of the pane */
    txt2_cursor_to_pane_end(textsw);

    textsw->is_caret_change = TRUE;
    return TEXT_SUCCESS;
}


/* The ACTION_PANE_UP mouseless command has been entered by the user */
Pkg_private int
txt2_action_pane_up(textsw)
    Textob         *textsw;
{
    if (textsw->cline == 0 && textsw->cchar == 0) {
	/* Caret at first character in pane: scroll back one pane */
	txt2_scroll_page_up(textsw);
    }

    /* Move the caret to the top of the pane */
    txt2_place_cursor(textsw, 0, 0);

    textsw->is_caret_change = TRUE;
    return TEXT_SUCCESS;
}


/* The ACTION_SCROLL_PANE_DOWN key has been typed by the user */
Pkg_private int
txt2_action_scroll_pane_down(textsw)
    Textob         *textsw;
{
    txt2_scroll_page_down(textsw);

    textsw->is_caret_change = TRUE;
    return TEXT_SUCCESS;
}


/* The ACTION_SCROLL_PANE_UP mouseless command has been entered by the user */
Pkg_private int
txt2_action_scroll_pane_up(textsw)
    Textob         *textsw;
{
    txt2_scroll_page_up(textsw);

    textsw->is_caret_change = TRUE;
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_action_scroll_to_top(textsw)
    Textob         *textsw;
{
    txt2_scroll_to_top(textsw);

    textsw->is_caret_change = TRUE;
    textsw->is_scroll_change = FALSE;
    return TEXT_SUCCESS;
}


Pkg_private int
txt2_action_scroll_to_bottom(textsw)
    Textob         *textsw;
{
    txt2_scroll_to_bottom(textsw);

    textsw->is_caret_change = TRUE;
    textsw->is_scroll_change = FALSE;
    return TEXT_SUCCESS;
}
