/*
 * txt2_proc.c		-- procedural interface to textsw/ttysw
 * 
 * This is the implementation of the procedural interfaces that are available to
 * the programmer outside of the xv_set/get paridigm for the textsw/ttysw
 * code. These come from the SunView land and are in the initial version of
 * the textsw/ttysw code in XView as well as the rewrite (textsw). Note that
 * these routines are all named textsw2_*() to allow parallel usage within
 * XView-land.
 * 
 * the actual meaning and scope of these routines is well documented in the
 * Sunview and XView documentation. hence there is limited commenting within
 * this module.
 */

#include	<xview_private/txt2_impl.h>

extern Textsw_index	textsw2_erase();
extern unsigned int	textsw2_store_file();

static TLine   *txt2_tline_for_abs_line();



extern          Textsw_mark
textsw2_add_mark(textsw_pub, position, flags)
    Textsw          textsw_pub;
    Textsw_index    position;
    unsigned        flags;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_add_mark");

    return txt2_add_mark(textsw, position, flags, NULL);
}

/*ARGSUSED*/
extern int
textsw2_append_file_name(textsw_pub, name)	/* Not implemented */
    Textsw          textsw_pub;
    char           *name;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_append_file_name");

}

extern          Textsw_index
textsw2_delete(textsw_pub, first, last_plus_one)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_delete");

    return textsw2_erase(textsw_pub, first, last_plus_one);
}

extern          Textsw_index
textsw2_edit(textsw_pub, unit, count, direction)
    Textsw          textsw_pub;
    Textsw_edit_unit unit;
    unsigned        count, direction;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    int             total_chars;
    int	            (*r) () = NULL;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_edit");

    /*
     * determine what we are doing in terms of the routine to call, then do
     * it N times
     */

    /* forward or backward */
    if (direction == 0) {	/* forward */

	/* in what units are we deleting? */
	switch (unit) {
	  case TEXTSW_UNIT_IS_CHAR:
	    r = txt2_delete_char_right;
	    break;
	  case TEXTSW_UNIT_IS_WORD:
	    r = txt2_delete_word_right;
	    break;
	  case TEXTSW_UNIT_IS_LINE:
	    r = txt2_delete_line_right;
	    break;
	}
    } else {			/* backward */

	/* in what units are we deleting? */
	switch (unit) {
	  case TEXTSW_UNIT_IS_CHAR:
	    r = txt2_delete_char_left;
	    break;
	  case TEXTSW_UNIT_IS_WORD:
	    r = txt2_delete_word_left;
	    break;
	  case TEXTSW_UNIT_IS_LINE:
	    r = txt2_delete_line_left;
	    break;
	}
    }

    /* have to determine how many characters are deleted */
    txt2_align_char_count(textsw);
    total_chars = textsw->total_chars;

    /* do the operation N times */
    while (count-- > 0)
	(void) (*r) (textsw);

    /* determine how many characters have been deleted */
    txt2_align_char_count(textsw);
    total_chars = total_chars - textsw->total_chars;

    return total_chars;
}


extern          Textsw_index
textsw2_erase(textsw_pub, first, last_plus_one)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    int             delete_chars;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_erase");

    /* user error? */
    if (first >= last_plus_one)
	return 0;

    /* synch and set place to do operations */
    txt2_set_insertion_point(textsw, first, FALSE);

    if (last_plus_one == TEXTSW_INFINITY)
	delete_chars = textsw->total_chars - first - 1;
    else
	delete_chars = last_plus_one - first - 1;

    /* this is slow and painful for right now.. */
    while (delete_chars-- > 0)
	(void) txt2_delete_char_right(textsw);

    return 1;	/* BUG ALERT:  What is the correct value to return? */
}

extern void
textsw2_file_lines_visible(textsw_pub, top, bottom)
    Textsw          textsw_pub;
    int            *top, *bottom;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_file_lines_visible");

    /* have to realign for correct count */
    txt2_align_char_count(textsw);

    *top = textsw->first_line->line_index;

    *bottom = textsw->last_vis->line_index;
}

/*
 * this does a programmatic search through the text for the specified string.
 * if found, it returns the offsets for the found string and a successful
 * return status.
 */
extern int
textsw2_find_bytes(textsw_pub, first, last_plus_one, buf, buf_len, flags)
    Textsw          textsw_pub;
    Textsw_index   *first, *last_plus_one;
    char           *buf;
    unsigned        buf_len, flags;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    char            action_text[PTEXT_LEN];
    int             start, end;
    int             status;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_find_bytes");

    /* set the current insert point */
    txt2_set_insertion_point(textsw, first, FALSE);

    /* truncate really long search strings (yes, this can cause problems..) */
    if (buf_len > PTEXT_LEN - 1)
	buf_len = PTEXT_LEN - 1;

    XV_BZERO(action_text, sizeof(action_text));

    strncpy(action_text, buf, buf_len);

    /* package up the find string */
    txt2_package_find_replace(textsw, action_text, "");

    if (flags == 0)
	status = txt2_find_forward(textsw);
    else
	status = txt2_find_backward(textsw);

    if (status == TEXT_SUCCESS) {

	start = SEL_START_INDEX(textsw, TSEL_PRIMARY);
	end = SEL_END_INDEX(textsw, TSEL_PRIMARY);

	/* printf("found it! `%s' at %d to %d\n", action_text, start, end ); */

	*first = start;
	*last_plus_one = end + 1;

	return 1;
    } else
	return -1;
}

extern          Textsw_index
textsw2_find_mark(textsw_pub, mark)
    Textsw          textsw_pub;
    Textsw_mark     mark;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_find_mark");

    return txt2_find_mark(textsw, mark);
}

extern          Textsw
textsw2_first(textsw_pub)
    Textsw          textsw_pub;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_first");

    return textsw_pub;
}

extern          Textsw_index
textsw2_index_for_file_line(textsw_pub, line)
    Textsw          textsw_pub;
    int             line;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    TLine          *tline;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_index_for_file_line");

    txt2_align_char_count(textsw);

    if (textsw->total_lines < line)
	return TEXTSW_CANNOT_SET;

    for (tline = textsw->first_line;
	 tline->line_index < line && tline != NULL;
	 tline = tline->next);

    if (tline == NULL)
	return TEXTSW_CANNOT_SET;
    else
	return tline->buf_index;
}

extern          Textsw_index
textsw2_insert(textsw_pub, buf, buf_len)
    Textsw          textsw_pub;
    char           *buf;
    int             buf_len;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    char           *ichars = buf;
    int             nchars = buf_len;
    char           *nxtchar;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_insert");

    /* if there are characters in the buffer, insert then using */
    /* the buffered insert routines that are in the core engine */
    if (nchars > 0) {

	/* determine the character type and insert as needed */
	for (nxtchar = ichars;
	     nchars > 0;
	     nxtchar++, nchars--) {

	    txt2_insert_char(textsw, *nxtchar);
	}

	txt2_insert_done(textsw);
    }
    return XV_OK;
}

extern int
textsw2_match_bytes(textsw_pub, first, last_plus_one,
		 start_sym, start_sym_len, end_sym, end_sym_len, field_flag)
    Textsw          textsw_pub;
    Textsw_index   *first, *last_plus_one;
    char           *start_sym, *end_sym;
    int             start_sym_len, end_sym_len;
    unsigned        field_flag;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    char            left[PTEXT_LEN];
    char            right[PTEXT_LEN];
    int             start, end;
    int             status = TEXT_FAILURE;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_match_bytes");

    txt2_set_insertion_point(textsw, first, FALSE);

    /* truncate really long search strings (yes, this can cause problems..) */
    if (start_sym_len > PTEXT_LEN - 1)
	start_sym_len = PTEXT_LEN - 1;

    XV_BZERO(left, sizeof(left));
    strncpy(left, start_sym, start_sym_len);

    /* truncate really long search strings (yes, this can cause problems..) */
    if (end_sym_len > PTEXT_LEN - 1)
	end_sym_len = PTEXT_LEN - 1;

    XV_BZERO(right, sizeof(right));
    strncpy(right, end_sym, end_sym_len);

    /* find the strings depending on the orientation selected */
    switch (field_flag) {
      case TEXTSW_DELIMITER_FORWARD:
	status = txt2_find_pair_forward(textsw, left, right);
	break;
      case TEXTSW_DELIMITER_BACKWARD:
	status = txt2_find_pair_backward(textsw, left, right);
	break;
      case TEXTSW_DELIMITER_ENCLOSE:
	status = txt2_find_pair_expand(textsw, left, right);
	break;
    }

    if (status == TEXT_SUCCESS) {

	start = SEL_START_INDEX(textsw, TSEL_PRIMARY);
	end = SEL_END_INDEX(textsw, TSEL_PRIMARY);

	/* printf("found `match_bytes' at %d to %d\n", start, end ); */

	*first = start;
	*last_plus_one = end + 1;

	return start;
    } else
	return -1;
}

extern          Textsw
textsw2_next(textsw_pub)
    Textsw          textsw_pub;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_next");

    /* currently there is only the first view in the textsw land */
    return NULL;
}


extern void
textsw2_normalize_view(textsw_pub, position)
    Textsw          textsw_pub;
    Textsw_index    position;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_normalize_view");

    /* normalize the caret */
    txt2_set_top_line_by_char(textsw, position);
}


/*
 * this is the routine that is used to handle and process the client
 * interested notifier events. the user can supply his/her own client handler
 * for all this, and watch what goes on. there is currently nothing that is
 * done in this routine for the textsw2 implementation.
 * 
 */
Pkg_private void
textsw2_notify_proc(textsw_pub, avlist)
    Textsw          textsw_pub;
    Attr_avlist     avlist;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    Textsw_action   attr;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_notify_proc");

    /*
     * this logic determines what the user wants to set and dispatches a
     * named routine based on the attribute name. trying to be clean..
     */
    for (attr = (Textsw_action) * avlist; attr != NULL;
	 attr = (Textsw_action) * avlist) {

	switch (attr) {
	  case TEXTSW_ACTION_CAPS_LOCK:
	    break;
	  case TEXTSW_ACTION_CHANGED_DIRECTORY:
	    break;
	  case TEXTSW_ACTION_EDITED_FILE:
	    break;
	  case TEXTSW_ACTION_EDITED_MEMORY:
	    break;
	  case TEXTSW_ACTION_FILE_IS_READONLY:
	    break;
	  case TEXTSW_ACTION_LOADED_FILE:
	    break;
	  case TEXTSW_ACTION_TOOL_CLOSE:
	    break;
	  case TEXTSW_ACTION_TOOL_DESTROY:
	    break;
	  case TEXTSW_ACTION_TOOL_QUIT:
	    break;
	  case TEXTSW_ACTION_TOOL_MGR:
	    break;
	  case TEXTSW_ACTION_USING_MEMORY:
	    break;
	}
    }
}

extern void
textsw2_possibly_normalize(textsw_pub, position)
    Textsw          textsw_pub;
    Textsw_index    position;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    short           normalize = FALSE;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_possibly_normalize");

    /* determine if normalization is needed */
    txt2_align_char_count(textsw);

    if (textsw->first_vis->buf_index > position)
	normalize = TRUE;

    if (textsw->last_vis->buf_index < position)
	normalize = TRUE;

    /* check to see if we gotta do it or not.. */
    if (normalize)
	txt2_set_top_line_by_char(textsw, position);
}

extern void
textsw2_remove_mark(textsw_pub, mark)
    Textsw          textsw_pub;
    Textsw_mark     mark;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_remove_mark");

    txt2_remove_mark(textsw, mark);
}

extern          Textsw_index /* ??? */
textsw2_replace_bytes(textsw_pub, first, last_plus_one, buf, buf_len)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
    char           *buf;
    unsigned        buf_len;
{
#ifdef REWRITE
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    TSelect         sel_buf;
    int             status = TEXT_SUCCESS;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_replace_bytes");

    /* delete the specified section as a selection */
    textsw->action_data[0] = first;
    textsw->action_data[1] = last_plus_one;

    txt2_programmatic_select(textsw);

    /* now insert the buffer specified as a selection */
    if (textsw->is_selected) {

	txt2_delete_selection(textsw);

	sel_buf.buffer = buf;
	sel_buf.buflen = buf_len;

	status = txt2_paste_selection(textsw, &sel_buf);
    }
    return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR);
#endif /* REWRITE */
}


extern void
textsw2_reset(textsw_pub)
    Textsw          textsw_pub;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_reset");

    txt2_clear_buffer(textsw);
}

extern unsigned
textsw2_save(textsw_pub, x, y)
    Textsw          textsw_pub;
    int             x, y;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_save");

    return textsw2_store_file(textsw_pub, textsw->file_name, x, y);
}

extern int
textsw2_screen_line_count(textsw_pub)
    Textsw          textsw_pub;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_screen_line_count");

    return textsw->view_height_lines;
}

extern void
textsw2_scroll_lines(textsw_pub, count)
    Textsw          textsw_pub;
    int             count;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_scroll_lines");

    if (count > 0)
	txt2_scroll_line_down(textsw, count);
    else
	txt2_scroll_line_up(textsw, -count);
}

extern int
textsw2_set_selection(textsw_pub, first, last_plus_one)
    Textsw          textsw_pub;
    Textsw_index    first, last_plus_one;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    int             status;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_set_selection");

    textsw->action_data[0] = first;
    textsw->action_data[1] = last_plus_one;

    status = txt2_perform_action(textsw, NULL, TEXT_ACTION_PROG_SELECT);

    return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR);
}

extern unsigned int
textsw2_store_file(textsw_pub, filename, x, y)
    Textsw          textsw_pub;
    char           *filename;
    int             x, y;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    int             status;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_store_file");

    /* tuck in the info about the file to save */
    strcpy(textsw->action_text, filename);
    textsw->action_data[0] = x;
    textsw->action_data[1] = y;

    status = txt2_perform_action(textsw, NULL, TEXT_ACTION_SAVE_FILE);

    return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR);
}


extern int
ttysw2_input(textsw_pub, buf, buf_len)
    Textsw          textsw_pub;
    char           *buf;
    int             buf_len;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    Ttysw          *ttysw;
    int             status = 0;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "ttysw2_input");

    ttysw = textsw->tty_object;

    /* insure that there isn't user error of the mode */
    if (textsw->is_tty_mode) {
	status = tty2_write_bytes(ttysw, buf, buf_len);

	if (status != TTY_SUCCESS)
	    status = 0;
	else
	    status = buf_len;
    }
    return status;
}

/*ARGSUSED*/
extern int
ttysw2_output(textsw_pub, buf, buf_len)
    Textsw          textsw_pub;
    char           *buf;
    int             buf_len;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    /* Ttysw          *ttysw; */

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "ttysw2_output");

    /* ttysw = textsw->tty_object; */

    /* have to dump this stuff into the read buffer -- yet to be completed */

    return XV_OK;
}



/*
 * here are the two routines that are used for the (unsupported!) glyph
 * handling that was in the original textsw code. These take the same
 * arguments, and use the mark logic to apply the glyphs to the lines.
 */

extern          Textsw_mark
textsw2_add_glyph_on_line(textsw_pub, lineno, pixdata,
			  operation, xoffset, yoffset, flags)
    Textsw          textsw_pub;
    int             lineno;
    Pixrect        *pixdata;
    int             operation;
    int             xoffset, yoffset;
    int             flags;
{
    TGlyph         *glyph;
    Textsw_mark     retmark;
    TLine          *tline;
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw_add_glyph_on_line");

    /* the glyph is created and hung off a marker structure */
    glyph = txt2_alloc(TGlyph);

    /* fail fast if there is an allocation error */
    if (glyph == NULL)
	return NULL;

    /* fill in the glyph fields that the user passed */
    glyph->pixdata = pixdata;
    glyph->x = xoffset;
    glyph->y = yoffset;
    glyph->operation = operation;
    glyph->flags = flags;

    /*
     * valid flags  are as follows: TEXTSW_GLYPH_DISPLAY
     * 001 TEXTSW_GLYPH_LINE_START		0x0000002
     * TEXTSW_GLYPH_WORD_START		0x0000004 TEXTSW_GLYPH_LINE_END
     * x0000008
     */

    /* get the tline for the absolute line number */
    tline = txt2_tline_for_abs_line(textsw, lineno);

    /* create the new marker with the specified glyph info */
    retmark = txt2_add_mark(textsw, tline->buf_index, 0, glyph);

    return retmark;
}

extern void
textsw2_remove_glyph(textsw_pub, mark)
    Textsw          textsw_pub;
    Textsw_mark    *mark;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "textsw2_remove_glyph");

    txt2_remove_mark(textsw, mark);
}


/*
 * return pointer to the line at the specified position in the entire
 * document. or NULL.
 */
static TLine *
txt2_tline_for_abs_line(textsw, lineno)
    Textob         *textsw;
    int             lineno;
{
    TLine          *tline = textsw->first_line;

    /* convert the linenumber into the byte offset needed */
    txt2_align_char_count(textsw);

    while (tline != NULL && lineno-- > 0)
	tline = tline->next;

    return tline;
}

