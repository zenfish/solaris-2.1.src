#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_mark.c 1.10 92/01/17";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_mark.c	-- used for markers and caret position
 * 
 * 
 * These routines are used to manage the location of the current insert position
 * as well as maintaining and managing markers in the text of the buffer.
 * 
 */

#include	<xview_private/txt2_impl.h>


/*
 * this routine is used before doing any mark related things that need
 * absolute character positions. in the new implementation we are line based
 * and are still retaining the old character indexing methods for some of the
 * buffer positioning stuff. therefore we need to validate the integrity of
 * the per-line info regarding the character indecies.
 * 
 */
Pkg_private void
txt2_align_char_count(textsw)
    Textob         *textsw;
{
    TLine          *tline;
    int             char_count = 0;
    int             line_count = 0;

    /* this implied that it has already been done */
    if (textsw->is_numbered)
	return;

    /* align all the byte character indexes if not already done */
    for (tline = textsw->first_line;
	 tline != NULL && textsw->is_numbered == FALSE;
	 tline = tline->next) {

	tline->buf_index = char_count;
	tline->line_index = line_count++;

	/* bump the char_count into the buffer */
	if (!EXTENT(tline))	/* has implied newline */
	    char_count += tline->length + 1;
	else
	    char_count += tline->length;
    }

    /* this is set when there is correct numbering in place */
    textsw->is_numbered = TRUE;
    textsw->total_chars = char_count;
    textsw->total_lines = line_count;

    /* there are conditions where we don't yet have any lines created */
    if (textsw->first_vis != NULL)
	textsw->view_start = textsw->first_vis->line_index;
    else
	textsw->view_start = 0;
}

/*
 * get the current insert point relative to BOF if first_char is true,
 * interested in the offsets for the first character of the line rather than
 * cchar.
 */

Pkg_private int
txt2_get_insertion_point(textsw, first_char)
    Textob         *textsw;
    short           first_char;
{
    /* get correct byte index numbers */
    txt2_align_char_count(textsw);

    /* caret is current line index plus offset in line */
    return textsw->current->buf_index + (first_char ? 0 : textsw->cchar);
}

/*
 * set the current insert point relative to BOF to something visible.
 */
Pkg_private void
txt2_set_insertion_point(textsw, insert, first_char)
    Textob         *textsw;
    int             insert;
    short           first_char;
{
    TLine          *tline, *lline;
    int             char_index;

    /* get correct byte index numbers */
    txt2_align_char_count(textsw);

    /* find the correct line for it to go to */
    for (tline = textsw->first_line, lline = tline;
	 tline != NULL && tline->buf_index <= insert;
	 tline = tline->next)
	lline = tline;

    /* find the current line where the character insert lives */
    if (lline != NULL) {

	/* determine the first character of the line or cchar */
	if (first_char)
	    char_index = 0;
	else
	    char_index = insert - lline->buf_index;

	/* set the current place where it lives */
	txt2_place_current(textsw, lline, char_index);

	/* if the caret is no longer available onscreen, normalize */
	if (textsw->is_offscreen_caret)
	    txt2_normalize_caret(textsw);
    }
}

/*
 * set the top line by the character offset passed
 */
Pkg_private void
txt2_set_top_line_by_char(textsw, top_line_char)
    Textob         *textsw;
    int             top_line_char;
{
    TLine          *tline, *lline;

    /* get correct byte index numbers */
    txt2_align_char_count(textsw);

    /* find the correct line for it to go to */
    for (tline = textsw->first_line, lline = tline;
	 tline != NULL && tline->buf_index < top_line_char;
	 tline = tline->next)
	lline = tline;

    /* find the current line where the character top_line_char lives */
    if (lline != NULL)
	txt2_set_top_to_line(textsw, lline);
    else
	txt2_set_top_to_line(textsw, textsw->first_vis);
}




/*
 * the following routines do the mark management that is needed for the
 * procedural interface of add/find/remove_mark logic.
 */

Pkg_private Textsw_mark
txt2_add_mark(textsw, position, flags, glyph)
    Textob         *textsw;
    int             position;
    unsigned        flags;
    TGlyph         *glyph;
{
    TMarker        *marker;
    TLine          *tline, *lline;
    short           move_at_insert = (flags == TEXTSW_MARK_MOVE_AT_INSERT);

    /*
     * printf(" add mark of type `%s' at position %d\n", (move_at_insert ?
     * "<moving>" : "*static*"), position );
     */
    marker = txt2_alloc(TMarker);

    if (textsw->marks_active == FALSE) {
	textsw->marks_active = TRUE;
	textsw->next_mark_num = MARKER_STARTNUM;
    }
    /* setup basic information for marker */
    marker->mark_id = textsw->next_mark_num++;
    marker->mindex = position;
    marker->move_at_insert = move_at_insert;

    /* find the current line and the index into it for position    */
    /* (note that this info can go invalid with re-wrap operation) */
    txt2_align_char_count(textsw);

    /* check for markers off the end */
    if (position >= textsw->total_chars) {
	tline = textsw->last_line;
	marker->tline = tline;
	marker->tindex = tline->length;
	marker->lindex = tline->line_index;
	marker->mindex = textsw->total_chars;
    } else {
	/* find the correct line and fill in the data */
	for (tline = lline = textsw->first_line;
	     tline != NULL && tline->buf_index < position;
	     tline = tline->next)
	    lline = tline;

	tline = lline;
	marker->tline = tline;
	marker->lindex = tline->line_index;
	marker->tindex = position - tline->buf_index;
    }

    /* tell the line logic there is a mark on this line */
    tline->flags |= TEXT_MARKED;

    /* add this marker to the current list (at head) */
    marker->next_mark = textsw->first_mark;
    textsw->first_mark = marker;

    /* if there is a glyph specified for this mark, add it */
    if (glyph != NULL) {
	marker->glyph = glyph;
	marker->is_glyph_mark = TRUE;

	tline->flags |= TEXT_GLYPHED;

	/* update the line on the screen if its visible */
	txt2_paint_if_visible(textsw, tline);
    }
    /* printf("inserted mark %d at %d\n", marker->mark_id, marker->mindex ); */

    return (Textsw_mark) marker->mark_id;
}

static TMarker *
txt2_find_mark_pointer(textsw, mark)
    Textob         *textsw;
    Textsw_mark     mark;
{
    TMarker        *marker;

    /* find the marker according to the mark id supplied by caller */
    for (marker = textsw->first_mark;
	 marker != NULL && marker->mark_id != (Xv_opaque) mark;
	 marker = marker->next_mark);

    return marker;
}

Pkg_private Textsw_index
txt2_find_mark(textsw, mark)
    Textob         *textsw;
    Textsw_mark     mark;
{
    TMarker        *marker = txt2_find_mark_pointer(textsw, mark);
    int             index;

    if (marker != NULL)
	index = marker->mindex;
    else
	index = 0;

    /* printf("mark %d is at index %d\n", mark, index ); */

    return index;
}

Pkg_private void
txt2_remove_mark(textsw, mark)
    Textob         *textsw;
    Textsw_mark     mark;
{
    TMarker        *marker, *lmarker;

    /* find the marker according to the mark id supplied by caller */
    for (marker = textsw->first_mark, lmarker = NULL;
	 marker != NULL && marker->mark_id != (Xv_opaque) mark;
	 marker = marker->next_mark)
	lmarker = marker;

    /* if found it, remove it's presence */
    if (marker != NULL && marker->mark_id == (Xv_opaque) mark) {

	if (lmarker == NULL)
	    textsw->first_mark = marker->next_mark;
	else
	    lmarker->next_mark = marker->next_mark;

	/* if there is a glyph associated, kill it */
	/*
	 * (note there is a potential dangling thingie of the pixrect, but
	 * that is in the domain of the programmer that created it)
	 */
	if (marker->is_glyph_mark) {
	    /* printf("kill the associated glyph\n"); */
	    xv_free(marker->glyph);

	    marker->is_glyph_mark = FALSE;
	    marker->glyph = NULL;

	    /* update the line on the screen if its visible */
	    txt2_paint_if_visible(textsw, marker->tline);
	}
	/* free up the actual marker data structure allocation */
	/* printf("remove mark %d\n", mark ); */
	xv_free(marker);
    }
}
