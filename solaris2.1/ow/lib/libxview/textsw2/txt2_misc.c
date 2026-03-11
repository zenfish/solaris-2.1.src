#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_misc.c 1.15 92/01/27";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_misc.c	-- misc support routines needed for textsw.
 */


/* include files			 */
#include 	<xview_private/txt2_impl.h>
#include 	<xview/notice.h>
#include	<X11/Xutil.h>
#include	<X11/keysym.h>

Xv_private void expand_path();

static int	txt2_expand_filename();

/*
 * allocate a string space and copy into it
 */
Pkg_private char *
txt2_new_string(string)
    char           *string;
{
    char           *p;

    if (string == NULL)
	return NULL;

    p = (char *) txt2_calloc(strlen(string) + 1, 1);
    strcpy(p, string);
    return p;
}


/*
 * highlight the defined area as a block (primary selection)
 */
Pkg_private void
txt2_invert_area(textsw, sline, sindex, nchars)
    Textob         *textsw;
    int             sline, sindex;
    int             nchars;
{
    /* this GC is setup to invert the area */
    XFillRectangle(textsw->dpy, textsw->win, txt2_gci,
		   sindex * textsw->char_width + textsw->lmargin,
		   sline * textsw->line_height,
		   nchars * textsw->char_width,
		   textsw->line_height);
}


/*
 * Invert underline of area as a line (quick copy form of secondary selection)
 */
Pkg_private void
txt2_invert_underline(textsw, sline, sindex, nchars)
    Textob         *textsw;
    int             sline, sindex;
    int             nchars;
{
    /* this GC is setup to invert the area */
    XFillRectangle(textsw->dpy, textsw->win, txt2_gci,
		   sindex * textsw->char_width + textsw->lmargin,
		   sline * textsw->line_height + textsw->ascent,
		   nchars * textsw->char_width,
		   1);
}


/*
 * Invert strikethru of area as a line (quick move form of secondary selection)
 */
Pkg_private void
txt2_invert_strikethru(textsw, sline, sindex, nchars)
    Textob         *textsw;
    int             sline, sindex;
    int             nchars;
{
    /* this GC is setup to invert the area */
    XFillRectangle(textsw->dpy, textsw->win, txt2_gci,
		   sindex * textsw->char_width + textsw->lmargin,
		   sline * textsw->line_height + textsw->ascent/2,
		   nchars * textsw->char_width,
		   1);
}


/*
 * clear the window before a major repaint
 */
Pkg_private void
txt2_clear_all(textsw)
    Textob         *textsw;
{
    if (textsw->is_initialized)
	XClearWindow(textsw->dpy, textsw->win);
}


/*
 * return the visible line that corresponds to the line pointer that is
 * passed, or NULL.
 */
Pkg_private int
txt2_line_for_tline(textsw, tline)
    Textob         *textsw;
    TLine          *tline;
{
    TLine          *cline = textsw->first_vis;
    int             lineno = 0;

    if (tline == NULL) {
	xv_error(NULL,
		 ERROR_STRING,
 XV_MSG("internal error: NULL text line pointer passed to txt2_line_for_line"),
		 ERROR_PKG, TEXTSW2,
		 0);
	return TEXT_NOMATCH;
    }
    while (cline != NULL && cline != tline && lineno < textsw->view_height_lines) {
	cline = cline->next;
	lineno++;
    }

    if (tline == cline)
	return lineno;
    else
	return TEXT_NOMATCH;
}


/*
 * set the line that is passed to be the current top line displayed in the
 * window. repaint the screen fully.
 */
Pkg_private void
txt2_set_top_to_line(textsw, line)
    Textob         *textsw;
    TLine          *line;
{
    /* change top visible line, repaint after clearing */
    textsw->first_vis = line;
    textsw->is_scroll_change = TRUE;
    textsw->is_scroll_recalc = TRUE;

    txt2_set_last_showing(textsw);

    txt2_paint_all(textsw);
}


#ifdef NOTUSED
/*
 * this is called to insure that the line that is set to be the current line
 * is on the screen. the line offset (cline) is arranged, as well as the rest
 * needed, to insure that the line is onscreen.
 */
int
txt2_normalize_current(textsw)
    Textob         *textsw;
{
    TLine          *xline = textsw->current;
    TLine          *tline = textsw->first_vis;
    int             result = TEXT_SUCCESS;
    int             i;

    /* this assumes that there is alignment of buffer indecies */

    /* is it above? */
    while (tline != NULL && xline->buf_index < tline->buf_index) {
	txt2_scroll_line_up(textsw, 1);
	tline = tline->last_line;
    }

    /* is it below? */
    tline = textsw->last_vis;
    while (tline != NULL && xline->buf_index > tline->buf_index) {
	txt2_scroll_line_down(textsw, 1);
	tline = tline->next_line;
    }

    /* set the current index on the page of line */
    for (tline = textsw->first_vis, i = 0;
	 tline != xline && tline != NULL;
	 tline = tline->next_line, i++);

    /* hopefully we have found it! */
    if (tline == xline)
	textsw->cline = i;
    else {
	xv_error(NULL,
		 ERROR_STRING, XV_MSG("internal error: normalization error"),
		 ERROR_PKG, TEXTSW2,
		 0);
	result = TEXT_FAILURE;
    }

    return result;
}
#endif /* NOTUSED */

/*
 * returns pointer to a blank filled line of the length specified
 */
Pkg_private void
txt2_blanks(len, bptr, attr)
    int             len;
    char          **bptr;
    char          **attr;
{
    static char     blanks[STEXT_LEN];
    static char     txattr[STEXT_LEN];
    static int      lastlen;
    int             i;

    /* try not to do this all that often */
    if (len != lastlen) {
	/* create a sample text string with blanks */
	XV_BZERO(blanks, sizeof(blanks));
	XV_BZERO(txattr, sizeof(txattr));

	for (i = 0; i < len; i++) {
	    blanks[i] = ' ';
	    txattr[i] = TEXT_PLAIN;
	}

	lastlen = len;
    }
    *bptr = blanks;
    *attr = txattr;
}

/*
 * The situation with tabs is that they are expanded in the lines to consume
 * the correct character count for the tabs.
 */
Pkg_private void
txt2_expand_tabs(textsw, source, destination)
    Textob         *textsw;
    char           *source;
    char           *destination;
{
    char           *s, *d;
    char            dindex;
    int             tab_width = textsw->tab_width;

    s = source;
    d = destination;

    dindex = 1;

    do {
	while (*s && *s != TTab) {
	    *d++ = *s++;
	    dindex++;
	}

	/* for tabs we put in the tab character and fillers after */
	while (*s && *s == TTab) {

	    *d++ = *s++;

	    /* insert filler to the next tab stop */
	    while (dindex++ % tab_width) {
		*d++ = TTabFiller;
	    }
	}
    }
    while (*s != '\0');

    *d = '\0';
}

/*
 * this sets or clears the flag indicating tabs potentially in a line. there
 * is extra work that has to be done with tabs during painting so we want to
 * insure this is correct.
 */
Pkg_private int
txt2_check_for_tabs(line)
    TLine          *line;
{
    if (TAB_INVALID(line)) {
	if (strchr(line->text, (int) TTab) == NULL)
	    line->flags &= ~TEXT_TAB_PRESNT;
	else
	    line->flags |= TEXT_TAB_PRESNT;

	line->flags &= ~TEXT_TAB_INVLD;
    }
    return TAB_PRESENT(line);
}

/*
 * used by the paint routine, this converts tabs and tab fillers in the
 * output string to spaces. the output string content is modified in the
 * caller's dataspace.
 */
Pkg_private void
txt2_convert_tabs(text)
    char           *text;
{
    char           *p = text;

    do {
	if (*p == TTab || *p == TTabFiller)
	    *p = ' ';
    } while (*++p);
}


/*
 * set the filename specified. will do expansion when needed.
 */
Pkg_private void
txt2_set_filename(textsw, filename)
    Textob         *textsw;
    char           *filename;
{

    if (textsw->file_name)
	xv_free(textsw->file_name);

    textsw->file_name = txt2_new_string(filename);
}

/*
 * this does some checking to see if we are using a valid textsw object. If
 * it looks bad, there is an error message and failure right here.
 */
Pkg_private void
txt2_check_object_integrity(textsw, where)
    Textob         *textsw;
    char           *where;
{
    static char     old_where[STEXT_LEN];

    /* a side use of this routine is to track procedural entry */
    /* (this is useful for trying to figure out failure points) */
    if (txt_trace_int_checks) {

	/* surpress the repeat of the same thing over and over */
	if (strcmp(old_where, where) != 0) {
	    printf("/ %s", where);
	    strcpy(old_where, where);
	} else
	    printf(".");
    }
    /* it still have to be intact or we die */
    if (textsw->Magic1 != TEXTSW_MAGIC_NUMBER ||
	textsw->Magic2 != TEXTSW_MAGIC_NUMBER ||
	textsw->Magic3 != TEXTSW_MAGIC_NUMBER) {

	char error_string[128];
	sprintf(error_string,
    		XV_MSG("internal error: Textsw private data corrupted, detected in routine %s"), where);
	xv_error(NULL,
		 ERROR_STRING, error_string,
		 ERROR_SEVERITY, ERROR_NON_RECOVERABLE,
		 ERROR_PKG, TEXTSW2,
		 0);
    }
}

/*
 * construct a path given the names entered.
 */
Pkg_private int
txt2_construct_path(dir, file, path)
    char           *dir, *file, **path;
{
    static char     pathname[STEXT_LEN];
    char            dirname[STEXT_LEN];
    char            filename[STEXT_LEN];
    int             len;
    int             status;

    /* clear out the arrays to start */
    XV_BZERO(pathname, sizeof(pathname));
    XV_BZERO(dirname, sizeof(dirname));
    XV_BZERO(filename, sizeof(filename));

    /* expand the two parts, then put 'em back together */

    /* if there isn't a directory, use "." */
    if (strlen(dir) == 0)
	status = txt2_expand_filename(".", dirname);
    else
	status = txt2_expand_filename(dir, dirname);

    if (status != TEXT_SUCCESS)
	return status;

    status = txt2_expand_filename(file, filename);

    if (status != TEXT_SUCCESS)
	return status;

    /* put the two together */
    strcpy(pathname, dirname);

    len = strlen(dirname);

    if (len > 0 && pathname[len - 1] != '/')
	strcat(pathname, "/");

    strcat(pathname, filename);

    *path = pathname;

    return TEXT_SUCCESS;
}

static int
txt2_expand_filename(abbr, full)
    char           *abbr, *full;
{
    /* this is magically somewhere in viewland */
    expand_path(abbr, full);

    return TEXT_SUCCESS;
}


/*
 * this is used to package the find/replace pair into the action_text/data in
 * a consistent manner. next one does the unpackage.
 */
Pkg_private void
txt2_package_find_replace(textsw, find_string, replace_string)
    Textob         *textsw;
    char           *find_string, *replace_string;
{
    XV_BZERO(textsw->action_text, sizeof(textsw->action_text));

    /* these shouldn't be null, but just in case */
    if (find_string != NULL) {

	strcpy(textsw->action_text, find_string);
	textsw->action_data[0] = strlen(find_string);
    } else
	textsw->action_data[0] = 0;

    if (replace_string != NULL) {

	strcat(textsw->action_text, replace_string);
	textsw->action_data[1] = strlen(replace_string);
    } else
	textsw->action_data[1] = 0;
}

Pkg_private void
txt2_unpackage_find_replace(textsw, find_string, replace_string)
    Textob         *textsw;
    char           *find_string, *replace_string;
{
    strncpy(find_string, &textsw->action_text[0],
		textsw->action_data[0]);

    strncpy(replace_string, &textsw->action_text[textsw->action_data[0]],
		textsw->action_data[1]);

    find_string[textsw->action_data[0]] = '\0';
    replace_string[textsw->action_data[1]] = '\0';
}


/*
 * this packages the delimiter and the direction. the delimiters are fixed.
 * ugh. this is questionable value in a generic editor...
 */
Pkg_private void
txt2_package_delim_direction(textsw, delim, direct)
    Textob         *textsw;
    int             delim;
    int             direct;
{
    /* set the direction in the textsw object */
    switch (direct) {
      case 0:
	textsw->find_direction = FindForward;
	break;

      case 1:
	textsw->find_direction = FindBackward;
	break;

      case 2:
	textsw->find_direction = FindExpand;
	break;
    }

    textsw->action_data[0] = delim;
}


/*
 * this checks the current action to determine if it is not allowed because
 * the textsw is readonly. if we detect an erroneous action for this state we
 * blip the user with a notice and return failure status. Otherwise return
 * success.
 */
Pkg_private int
txt2_check_for_readonly(textsw)
    Textob         *textsw;
{
    short           is_allowed;

    /* switch is easiest method of grouping here */
    /* (this list is probably incomplete, add more as needed) */
    switch (textsw->action) {
      case ACTION_AGAIN:
      case ACTION_CUT:
      case ACTION_EMPTY:
      case ACTION_ERASE_CHAR_BACKWARD:
      case ACTION_ERASE_CHAR_FORWARD:
      case ACTION_ERASE_LINE_BACKWARD:
      case ACTION_ERASE_LINE_END:
      case ACTION_ERASE_WORD_BACKWARD:
      case ACTION_ERASE_WORD_FORWARD:
      case ACTION_INCLUDE_FILE:
      case ACTION_LOAD:
      case ACTION_PASTE:
      case ACTION_REDO:
      case ACTION_REPLACE:
	/* case ACTION_STOP:  */
	/* case ACTION_STORE: */
      case ACTION_UNDO:
      case TEXT_ACTION_INSERT_CHAR:
	/* case TEXT_ACTION_TTY_PROCESS: */

	is_allowed = FALSE;
	break;
      default:
	is_allowed = TRUE;
	break;
    }

    if (is_allowed == FALSE) {

	notice_prompt(textsw->frame,
		      (Event *) 0,
		      NOTICE_BUTTON_YES, "Continue",
		      NOTICE_TRIGGER, ACTION_STOP,
		      NOTICE_MESSAGE_STRINGS,
		      "The text is for reading only, non-modifiable;",
		      "specified operation is not permitted",
		      0,
		      0);


    }
    return (is_allowed ? TEXT_SUCCESS : TEXT_FAILURE);
}
