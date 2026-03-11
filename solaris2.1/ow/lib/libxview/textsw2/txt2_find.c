#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_find.c 1.11 92/01/27";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_find.c	- this package does the find work that is needed.
 */

#include	<xview_private/txt2_impl.h>

/*
 * these are used for the pair matchs (historical)
 */
static char    *delimiter_pairs[2][8] = {
    {"(", "\"", "'", "`", "|>", "[", "{", "/*"},
    {")", "\"", "'", "`", "<|", "]", "}", "*/"}
};

static void txt2_restore_action_data();
static void txt2_save_action_data();

/*
 * find the defined strings, forward, backward and expanded.
 * 
 * in the setup for this, there may be both a find and a replace string that are
 * inserted into the action_text element in the textsw object. therefore, the
 * length of the valid number of characters in the search string is placed in
 * the data[0] element.
 * 
 * the current search algorithm is about the slowest in terms of doing a quick
 * scan thru the text. it does single character compares looking for a single
 * char match of the first character at that point it looks at the remainder
 * of the string to determine if there is complete match. there are other
 * algorithms that can be used if this is too slow, but in general this is
 * straightforward and understandable, the point of this entire project....
 * jcb
 */

Pkg_private int
txt2_find_forward(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    int             find_len = textsw->action_data[0];
    char            find_text[PTEXT_LEN];
    char            replace_text[PTEXT_LEN];
    register char   first_char;
    register char  *char_ptr = &tline->text[textsw->cchar];
    register short  done = FALSE;
    register short  found = FALSE;
    register int    char_index = textsw->cchar;
    int             status;

    /* skip if search string null */
    if (find_len == 0) {
	window_bell(textsw->view);
	return TEXT_FAILURE;
    }
    /* make string local */
    txt2_unpackage_find_replace(textsw, find_text, replace_text);

    /* make it easy to look at first character */
    first_char = find_text[0];

    /* look for first character matches starting at the current index */
    while (!done && !found) {

	/* next character.. */
	char_ptr++;
	char_index++;

	/* see if end of current line or all lines */
	if (*char_ptr == '\0') {

	    /* next line, or end of lines? */
	    tline = tline->next;
	    done = (tline == NULL);

	    if (!done) {
		char_ptr = tline->text;
		found = (*char_ptr == first_char);
		char_index = 0;
	    }
	} else
	    found = (*char_ptr == first_char);

	/* if the first character matched, check entire string */
	if (found)
	    found = (strncmp(char_ptr, find_text, find_len) == 0);
    }

    /* see if successful or not */
    if (found && !done) {

	/* align byte offsets */
	txt2_align_char_count(textsw);

	/*
	 * printf("found match on line %d at index %d: %s\n",
	 * tline->line_index, char_index, tline->text );
	 */
	/* deselect any selection */
	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    txt2_clear_selection(textsw, TSEL_PRIMARY);

	/* have to do programmatic selection absolute */
	char_index += tline->buf_index;
	textsw->action_data[0] = char_index;
	textsw->action_data[1] = char_index + find_len;

	status = txt2_programmatic_select(textsw);
    } else {
	window_bell(textsw->view);
	status = TEXT_FAILURE;
    }

    return status;
}

/*
 * same as above, in reverse
 */
Pkg_private int
txt2_find_backward(textsw)
    Textob         *textsw;
{
    TLine          *tline = textsw->current;
    int             find_len = textsw->action_data[0];
    char            find_text[PTEXT_LEN];
    char            replace_text[PTEXT_LEN];
    register char   first_char;
    register char  *char_ptr = &tline->text[textsw->cchar];
    register short  done = FALSE;
    register short  found = FALSE;
    register int    char_index = textsw->cchar;
    int             status;

    /* skip if search string null */
    if (find_len == 0) {
	window_bell(textsw->view);
	return TEXT_FAILURE;
    }
    /* make string local */
    txt2_unpackage_find_replace(textsw, find_text, replace_text);

    /* make it easy to look at first character */
    first_char = find_text[0];

    /* look for first character matches starting at the current index */
    while (!done && !found) {

	/* prior character.. */
	char_ptr--;
	char_index--;

	/* see if beginning of current line or all lines */
	if (char_index < 0) {

	    /* prior line, or end of lines? */
	    tline = tline->previous;
	    done = (tline == NULL);

	    if (!done) {
		char_ptr = &tline->text[tline->length];
		found = (*char_ptr == first_char);
		char_index = tline->length;
	    }
	} else
	    found = (*char_ptr == first_char);

	/* if the first character matched, check entire string */
	if (found)
	    found = (strncmp(char_ptr, find_text, find_len) == 0);
    }

    /* see if successful or not */
    if (found) {

	/* align byte offsets */
	txt2_align_char_count(textsw);

	/*
	 * printf("found match on line %d at index %d: %s\n",
	 * tline->line_index, char_index, tline->text );
	 */
	/* deselect any selection */
	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    txt2_clear_selection(textsw, TSEL_PRIMARY);

	/* have to do programmatic selection absolute */
	char_index += tline->buf_index;
	textsw->action_data[0] = char_index;
	textsw->action_data[1] = char_index + find_len;

	status = txt2_programmatic_select(textsw);
    } else {
	window_bell(textsw->view);
	status = TEXT_FAILURE;
    }

    return status;
}


Pkg_private int
txt2_find_replace(textsw)
    Textob         *textsw;
{
    int             status = TEXT_SUCCESS;
    int             action_data[PDATA_LEN];

    txt2_save_action_data(textsw, action_data);

    /* find forward then replace */
    status = txt2_find_forward(textsw);

    if (status == TEXT_SUCCESS) {
	txt2_restore_action_data(textsw, action_data);
	status = txt2_replace(textsw);
    }
    return status;
}

/*
 * have to look for the specified pair either forward, backward or expanded.
 * dispatch accordingly to subroutine.
 */
Pkg_private int
txt2_find_pair(textsw)
    Textob         *textsw;
{
    int             status = TEXT_SUCCESS;
    int             index = textsw->action_data[0];
    char           *left_pair = delimiter_pairs[0][index];
    char           *right_pair = delimiter_pairs[1][index];
    Textsw_find_dir direction = textsw->find_direction;

    /* branch on direction logic */
    switch (direction) {
      case FindForward:
	status = txt2_find_pair_forward(textsw, left_pair, right_pair);
	break;
      case FindBackward:
	status = txt2_find_pair_backward(textsw, left_pair, right_pair);
	break;
      case FindExpand:
	status = txt2_find_pair_expand(textsw, left_pair, right_pair);
	break;
    }

    /* if there isn't correct operation, insure there isn't partial selection */
    if (status != TEXT_SUCCESS) {

	if (textsw->sel_start[TSEL_PRIMARY].tline)
	    txt2_clear_selection(textsw, TSEL_PRIMARY);
    }
    return status;
}

/*
 * look forward for the pair
 */
Pkg_private int
txt2_find_pair_forward(textsw, left_pair, right_pair)
    Textob         *textsw;
    char           *left_pair, *right_pair;
{
    int             status = TEXT_SUCCESS;
    int             start, end;

    txt2_package_find_replace(textsw, left_pair, "");

    status = txt2_find_forward(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    start = SEL_START_INDEX(textsw, TSEL_PRIMARY);

    txt2_package_find_replace(textsw, right_pair, "");

    status = txt2_find_forward(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    end = SEL_END_INDEX(textsw, TSEL_PRIMARY);

    /* do the programmatic selection of start to end */
    textsw->action_data[0] = start;
    textsw->action_data[1] = end;

    status = txt2_programmatic_select(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    end = SEL_END_INDEX(textsw, TSEL_PRIMARY);

    txt2_set_insertion_point(textsw, end, FALSE);

    return status;
}

/*
 * look backward for the pair
 */
Pkg_private int
txt2_find_pair_backward(textsw, left_pair, right_pair)
    Textob         *textsw;
    char           *left_pair, *right_pair;
{
    int             status = TEXT_SUCCESS;
    int             start, end;

    /* set the insert point before current selection, if needed 	 */
    /* (otherwise we will re-select same selection as current)	 */
    if (textsw->sel_start[TSEL_PRIMARY].tline) {

	start = SEL_START_INDEX(textsw, TSEL_PRIMARY);

	txt2_set_insertion_point(textsw, start, FALSE);
    }
    txt2_package_find_replace(textsw, right_pair, "");

    status = txt2_find_backward(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    end = SEL_END_INDEX(textsw, TSEL_PRIMARY);

    txt2_package_find_replace(textsw, left_pair, "");

    status = txt2_find_backward(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    start = SEL_START_INDEX(textsw, TSEL_PRIMARY);

    /* do the programmatic selection of start to end */
    textsw->action_data[0] = start;
    textsw->action_data[1] = end;

    status = txt2_programmatic_select(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    /* set insert after the selection */
    txt2_set_insertion_point(textsw, end, FALSE);

    return status;
}

/*
 * look outward for the pair
 */
Pkg_private int
txt2_find_pair_expand(textsw, left_pair, right_pair)
    Textob         *textsw;
    char           *left_pair, *right_pair;
{
    int             status = TEXT_SUCCESS;
    int             start, end, current;

    /* set the insert point before current selection, if needed 	 */
    /* (otherwise we will re-select same selection as current)	 */
    if (textsw->sel_start[TSEL_PRIMARY].tline) {

	start = SEL_START_INDEX(textsw, TSEL_PRIMARY);

	txt2_set_insertion_point(textsw, start, FALSE);
    }
    /* get current insert point */
    txt2_align_char_count(textsw);

    current = textsw->current->buf_index + textsw->cchar;

    /* go backward for the start pair */
    txt2_package_find_replace(textsw, left_pair, "");

    status = txt2_find_backward(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    start = SEL_START_INDEX(textsw, TSEL_PRIMARY);

    /* set insert back to where we started */
    txt2_set_insertion_point(textsw, current, FALSE);

    txt2_package_find_replace(textsw, right_pair, "");

    status = txt2_find_forward(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    end = SEL_END_INDEX(textsw, TSEL_PRIMARY);

    /* do the programmatic selection of start to end */
    textsw->action_data[0] = start;
    textsw->action_data[1] = end;

    status = txt2_programmatic_select(textsw);

    if (status != TEXT_SUCCESS)
	return status;

    /* set insert after the selection */
    txt2_set_insertion_point(textsw, end, FALSE);

    return status;

}


Pkg_private int
txt2_find_selection(textsw)
    Textob         *textsw;
{
    int             status = TEXT_SUCCESS;
#ifdef REWRITE
    TSelect         selectb;
    int             maxlen = sizeof(textsw->action_text) - 2;
    char           *finds, *repls;

    /* nothing to do if there is no selection! */
    if (textsw->sel_start[TSEL_PRIMARY].tline) {

	/* make local copy of selection buffer */
	txt2_copy_selection(textsw, &selectb);

	/* have to restrict due to existing architecture.. */
	if (selectb.buflen > maxlen)
	    selectb.buffer[maxlen] = '\0';

	finds = selectb.buffer;
	repls = "";

	txt2_package_find_replace(textsw, finds, repls);

	/* free the selection buffer copy */
	txt2_free_selection(&selectb);

	/* look for selection forward */
	if (textsw->find_direction == FindForward)
	    status = txt2_find_forward(textsw);
	else if (textsw->find_direction == FindBackward)
	    status = txt2_find_backward(textsw);
    } else {
	window_bell(textsw->view);
	status = TEXT_FAILURE;
    }

#endif /* REWRITE */
    return status;
}

/*
 * insert passed pair of delimiters in either current insert position (if
 * there is no existing selection), or at the beginning and the end of the
 * selection if one exists.
 */
Pkg_private int
txt2_insert_pair(textsw)
    Textob         *textsw;
{
    int             status = TEXT_SUCCESS;
    int             index = textsw->action_data[0];
    char           *left_pair = delimiter_pairs[0][index];
    char           *right_pair = delimiter_pairs[1][index];
    int             start, end;

    /* if selected, have to munge selection */
    if (textsw->sel_start[TSEL_PRIMARY].tline) {

	/*
	 * need to insert pairs before and after the current selection. have
	 * to end up with caret after the selection.
	 */

	/* this is all done with absolute caret management */
	txt2_align_char_count(textsw);

	start = SEL_START_INDEX(textsw, TSEL_PRIMARY);
	end = SEL_END_INDEX(textsw, TSEL_PRIMARY) + strlen(left_pair);

	/* deselect selection then add characters */
	txt2_clear_selection(textsw, TSEL_PRIMARY);

	txt2_set_insertion_point(textsw, start, FALSE);

	txt2_add_string(textsw, left_pair);

	txt2_set_insertion_point(textsw, end, FALSE);

	txt2_add_string(textsw, right_pair);
    } else {
	/* this becomes simple insert of the pair into current location */
	txt2_add_string(textsw, left_pair);
	txt2_add_string(textsw, right_pair);
    }

    return status;
}

Pkg_private int
txt2_remove_pair(textsw)
    Textob         *textsw;
{
    int             status = TEXT_SUCCESS;
    int             index = textsw->action_data[0];
    char           *left_pair = delimiter_pairs[0][index];
    char           *right_pair = delimiter_pairs[1][index];
    TLine          *tline;
    int             start, end, cindex, count;
    short           match;

    /* if selected, have to munge selection */
    if (textsw->sel_start[TSEL_PRIMARY].tline) {

	/*
	 * need to insert pairs before and after the current selection. have
	 * to end up with caret after the selection.
	 */

	/* this is all done with absolute caret management */
	txt2_align_char_count(textsw);

	start = SEL_START_INDEX(textsw, TSEL_PRIMARY);
	end = SEL_END_INDEX(textsw, TSEL_PRIMARY) - strlen(right_pair);

	/* if end on same line, we have to adjust for deletion */
	if (textsw->sel_end[TSEL_PRIMARY].tline ==
	    textsw->sel_start[TSEL_PRIMARY].tline)
	    end -= strlen(left_pair);

	/* deselect selection then add characters */
	txt2_clear_selection(textsw, TSEL_PRIMARY);

	txt2_set_insertion_point(textsw, start, FALSE);

	/* if there is a match, remove the string */
	tline = textsw->current;
	cindex = textsw->cchar;
	count = strlen(left_pair);
	match = (strncmp(left_pair, &tline->text[cindex], count) == 0);

	/* has to be a true match to do something */
	if (match) {

	    while (count-- > 0)
		(void) txt2_delete_char_right(textsw);

	    /* do the other end, we are commited now! */
	    txt2_set_insertion_point(textsw, end, FALSE);

	    tline = textsw->current;
	    cindex = textsw->cchar;
	    count = strlen(left_pair);
	    match = (strncmp(right_pair, &tline->text[cindex], count) == 0);

	    if (match) {
		while (count-- > 0)
		    (void) txt2_delete_char_right(textsw);
	    }
	}
    } else {
	window_bell(textsw->view);
	status = TEXT_FAILURE;
    }

    return status;
}


Pkg_private int
txt2_replace(textsw)
    Textob         *textsw;
{
    int             status = TEXT_SUCCESS;
#ifdef REWRITE
    TSelect         sel_buf;
    char            find_text[PTEXT_LEN];
    char            replace_text[PTEXT_LEN];
    int             replace_len = textsw->action_data[1];

    /* make string local */
    txt2_unpackage_find_replace(textsw, find_text, replace_text);

    /* delete current selection and insert something new */
    if (textsw->sel_start[TSEL_PRIMARY].tline) {

	txt2_delete_selection(textsw, TSEL_PRIMARY);

	sel_buf.buffer = replace_text;
	sel_buf.buflen = replace_len;

	status = txt2_paste_selection(textsw, &sel_buf);
    } else {
	window_bell(textsw->view);
	status = TEXT_FAILURE;
    }

#endif /* REWRITE */
    return status;
}

Pkg_private int
txt2_replace_find(textsw)
    Textob         *textsw;
{
    int             action_data[PDATA_LEN];
    int             status = TEXT_SUCCESS;

    /* tuck away original data for find/replace */
    txt2_save_action_data(textsw, action_data);

    status = txt2_replace(textsw);

    if (status == TEXT_SUCCESS) {
	txt2_restore_action_data(textsw, action_data);
	status = txt2_find_forward(textsw);
    }
    return status;
}

Pkg_private int
txt2_replace_all(textsw)
    Textob         *textsw;
{
    short           alltext = (textsw->action_data[2] == 0);
    int             action_data[PDATA_LEN];
    int             status = TEXT_SUCCESS;

    /* disable intermediate repainting */
    textsw->is_nonvisible = TRUE;

    /* set the cursor insert point to the beginning if all */
    if (alltext)
	txt2_cursor_to_top(textsw);

    /* do the find_replace while it works */

    /* save off the original data */
    txt2_save_action_data(textsw, action_data);

    while (status == TEXT_SUCCESS) {

	/* find forward then replace */
	status = txt2_find_forward(textsw);

	if (status == TEXT_SUCCESS) {
	    txt2_restore_action_data(textsw, action_data);
	    status = txt2_replace(textsw);
	}
    }

    /* enable painting */
    textsw->is_nonvisible = FALSE;

    /* reset the cursor to be beginning of the display */
    txt2_cursor_to_top(textsw);

    return status;
}


/*
 * save and restore the state of the action data
 */
static void
txt2_save_action_data(textsw, action_data)
    Textob         *textsw;
    int            *action_data;
{
    int             i;

    for (i = 0; i < PDATA_LEN; i++)
	action_data[i] = textsw->action_data[i];
}

static void
txt2_restore_action_data(textsw, action_data)
    Textob         *textsw;
    int            *action_data;
{
    int             i;

    for (i = 0; i < PDATA_LEN; i++)
	textsw->action_data[i] = action_data[i];
}



