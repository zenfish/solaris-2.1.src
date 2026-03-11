#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_cmd_go.c 1.9 92/01/22";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_cmd_go.c	-- perform the `go' related commands
 * 
 * These are the text_go* commands. They implement the positioning related
 * functions that are available to the user.
 * 
 * 
 */

#include <xview_private/txt2_impl.h>


Pkg_private int
txt2_go_char_backward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_left(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_char_forward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_right(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_column_backward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_up(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_column_forward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_down(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_document_end(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_to_bottom(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_document_start(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_to_top(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_line_backward(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_beg_line(textsw);
    return TEXT_SUCCESS;
}

Pkg_private int
txt2_go_line_end(textsw)
    Textob         *textsw;
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    txt2_cursor_end_line(textsw);
    return TEXT_SUCCESS;
}

/*ARGSUSED*/
Pkg_private int
txt2_go_line_forward(textsw)
    Textob         *textsw;	/* Not implemented */
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_go_word_backward(textsw)
    Textob         *textsw;	/* Not implemented */
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_go_word_end(textsw)
    Textob         *textsw;	/* Not implemented */
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    return TEXT_UNIMPLM;
}

/*ARGSUSED*/
Pkg_private int
txt2_go_word_forward(textsw)
    Textob         *textsw;	/* Not implemented */
{
    if (textsw->sel_start[TSEL_PRIMARY].tline)
	txt2_clear_selection(textsw, TSEL_PRIMARY);
    return TEXT_UNIMPLM;
}
