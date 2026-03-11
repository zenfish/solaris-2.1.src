#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_wrap.c 1.17 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_wrap.c	-- code that is used for the wrapping of characters in lines
 */

#include <xview_private/txt2_impl.h>


static void     txt2_process_wrap(), txt2_wrap_from_line();

#ifdef DEBUG
static void	txt2_debug_check_line(), tprintf();
#endif /* DEBUG */

Pkg_private void
txt2_check_wrap(textsw)
    Textob         *textsw;
{
    TLine          *line = textsw->current;

    /* too long or is a wrapper */
    if ((int) line->length > textsw->view_width_chars) {

	txt2_process_wrap(textsw, line, textsw->cline);

	/* proceed to the next line ?? */
	if (textsw->cchar > (int) line->length) {

	    /* calculate new position on the line */
	    textsw->cchar = textsw->cchar - line->length;
	    textsw->cline++;

	    textsw->current = line->next;

	    if (textsw->cline == textsw->view_height_lines)
		txt2_scroll_line_down(textsw, 1);
	}
    } else if (EXTENT(line)) {
	/* determine if there is something that needs to come back */

    }
}

/*
 * look at the passed string, determine where a break is needed for fitting
 * into the current screen display. if needed, chop the string into two parts
 * and return the pointer to the second part.
 * 
 * this currently does the split on the word boundary. it will then take the
 * string and move out the right portion of the string by one, leaving a null
 * character divider between the resulting strings.
 */
static char *
txt2_split_line(textsw, sstring)
    Textob         *textsw;
    char           *sstring;
{
    int             len = strlen(sstring);
    int             i = MIN(textsw->view_width_chars - 1, len);
    char            clip[BUF_SIZE];
    char           *p = &sstring[i];
    char           *s;

    if (len == 0)
	return NULL;

    while (i > 0 && *p != ' ')
	p--;

    if (i == 0)
	return NULL;

    /* index to the right string start */
    s = p + 1;

    /* we want to split the right and the left out now */
    strcpy(clip, s);
    *s++ = '\0';
    strcpy(s, clip);

    return s;
}


/*
 * this does all the hard work of doing the wrap needed
 */
static void
txt2_process_wrap(textsw, wline, linenum)
    Textob         *textsw;
    TLine          *wline;
    int             linenum;
{
    TLine          *nline;
    char            clip[BUF_SIZE];
    char           *left, *right;
    short           cextent;
    short           need_more_wrap = FALSE;
    short           done = FALSE;
#ifdef DEBUG
    int             count = 0;
#endif /* DEBUG */

    /* this loops until done with the current extent   	 */
    /* (note that wline is reset before there is loop) 	 */
    /* ((there is a bit of overhead here to track bugs)) 	 */
    while (!done) {

	left = wline->text;
	right = txt2_split_line(textsw, wline->text);

	cextent = EXTENT(wline);
	nline = wline->next;
	wline->length = strlen(wline->text);

#ifdef DEBUG
	/* fail fast */
	txt2_debug_check_line(wline);
	txt2_debug_check_line(nline);

	tprintf("%-2d: %s \n  : %s\n",
		++count, wline->text, (nline ? nline->text : "NULL"));
#endif /* DEBUG */
	XV_BZERO(clip, sizeof(clip));

	/* problems if line is one long word.. */
	if (right != NULL) {
	    /* set the correct flag for extent.. */
	    wline->flags |= TEXT_EXTENT;

	    /* save away the right half */
	    XV_BZERO(clip, sizeof(clip));
	    strcpy(clip, right);

	    /* minimize repaint flash if possible */
	    if (linenum == textsw->cline &&
		textsw->cchar < (int) wline->length)
		txt2_paint_right(textsw, textsw->current, textsw->cchar);
	    else
		txt2_paint_line(textsw, wline, linenum);

	    /* determine what to do with the clip */
	    if (nline == NULL || nline->length == 0) {
		txt2_insert_line(textsw, wline, clip);
		done = TRUE;
	    } else {
		/* if there are really long lines, have to break up      */
		/* (this may cause problems -- under strange conditions) */
		strcat(clip, nline->text);

		while (strlen(clip) > (size_t) textsw->view_width_chars) {

		    left = clip;
		    right = txt2_split_line(textsw, clip);

#ifdef DEBUG
		    tprintf("insert (%s)<%s>\n", wline->text, left);
#endif /* DEBUG */
		    txt2_insert_line(textsw, wline, left);

		    /* was daddy already continued? */
		    if (cextent)
			wline->next->flags |= TEXT_EXTENT;

		    strcpy(clip, right);

		    linenum++;
		}

		XV_BZERO(nline->text, sizeof(nline->text));
		strcpy(nline->text, clip);
#ifdef DEBUG
		tprintf("set [%s]\n", clip);
#endif /* DEBUG */

		nline->length = strlen(nline->text);

		linenum++;

		/* was daddy already continued? */
		if (cextent)
		    nline->flags |= TEXT_EXTENT;

		if ((int) nline->length > textsw->view_width_chars)
		    wline = nline;	/* continue with next */
		else {
		    nline->flags |= TEXT_EXTENT;

		    txt2_paint_line(textsw, nline, linenum);
		    need_more_wrap = TRUE;
		    done = TRUE;
		}
	    }
	} else {

	    /*
	     * this is the case where there is no easy wrap possible because
	     * the token on the line is singular
	     */

	    /* this code currently loses the keystrokes */
	    if (textsw->cchar > textsw->view_width_chars)
		textsw->cchar = textsw->view_width_chars;

	    wline->text[wline->length--] = '\0';
	    txt2_paint_line(textsw, wline, linenum);

	    /* warn the user we are having problems */
	    window_bell(textsw->view);

	    done = TRUE;
	}
    }
#ifdef DEBUG
    tprintf("---\n");
#endif /* DEBUG */

    /* this is set if there could be additional fixup wrap needed */
    if (need_more_wrap) {
#ifdef DEBUG
	txt2_debug_check_line(nline);
	tprintf("need more wrapping : ");
#endif /* DEBUG */

	txt2_wrap_from_line(textsw, nline);

	/* have to repaint rest of the screen */
#ifdef DEBUG
	tprintf(" repaint from line %d\n", linenum);
#endif /* DEBUG */
	txt2_paint_from_line(textsw, linenum);
    }
}


/*
 * this function does wrapping of the line, with extent, that is passed in as
 * a parameter. there is no repaint, and no understanding of the lines having
 * visual representation.
 * 
 */
static void
txt2_silent_wrap(textsw, wline)
    Textob         *textsw;
    TLine          *wline;
{
    TLine          *nline;
    char           *right;
    short           cextent = EXTENT(wline);

    right = txt2_split_line(textsw, wline->text);

    /* problems if line is one long word.. */
    if (right != NULL) {

	/* set the correct flag for extent.. */
	wline->flags |= TEXT_EXTENT;
	wline->length = strlen(wline->text);

	/*
	 * this is a little inefficient, but should always work. insert the
	 * right as a new line then call the greater wrap function to
	 * determine what's needed
	 */

	txt2_insert_line(textsw, wline, right);

	nline = wline->next;

	if (cextent)
	    nline->flags |= TEXT_EXTENT;

	txt2_wrap_from_line(textsw, nline);
    } else {
	/* there is an extent of the line out of the bounds, 	 */
	/* but the line only contains a single token 		 */

	/* currently do nothing in this situation... 		 */
    }
}

/*
 * wrap from the line that is passed to end of it's extent. this fits the
 * current extended line into the window size.
 * 
 * this routine can be called a single time to wrap at the line/paragraph level
 * or can be called numerous times to rewrap the entire document after a
 * resize operation.
 */
static void
txt2_wrap_from_line(textsw, wline)
    Textob         *textsw;
    TLine          *wline;
{
    TLine          *nline;
    int             lastlen;
    char            clip[BUF_SIZE];
    int             j;

    /* determine if wrapping too short or long */
    if ((int) wline->length < textsw->view_width_chars) {
	while (EXTENT(wline) && wline->length > 0) {

	    nline = wline->next;
	    lastlen = wline->length;

	    /* each time this goes through the loop the next word	 */
	    /* word that is on the following line is copied to the 	 */
	    /* current line */

	    /* wrap on the word boundary to start */
	    for (j = 0;
		 j < (int) nline->length && nline->text[j] != ' ';
		 j++);

	    if (j > 0 &&
		((int) wline->length + j) < textsw->view_width_chars - 1) {

		/* convert trailing blanks to a single blank */
		/*
		 * while( wline->text[--wline->length] == ' ' )
		 * wline->text[wline->length] = '\0';
		 */
		XV_BZERO(clip, sizeof(clip));
		strcpy(clip, &nline->text[j + 1]);

		/* copy over the word */
		nline->text[j] = '\0';

		strcat(wline->text, nline->text);
		strcat(wline->text, " ");

		XV_BZERO(nline->text, sizeof(nline->text));
		strcpy(nline->text, clip);

		wline->length = strlen(wline->text);
		nline->length = strlen(nline->text);

		/* if the new line is at nothing then zap */
		if (nline->length == 0) {

		    /* is this the last line in extent? */
		    if (!EXTENT(nline))
			wline->flags &= ~TEXT_EXTENT;

		    txt2_kill_line(textsw, nline);
		}
	    }
	    /* when we are not making progress continue on */
	    if (wline->length == lastlen)
		wline = wline->next;
	}
    } else {
	/* process if too long or is already extended */
	if (EXTENT(wline) || (int) wline->length >= textsw->view_width_chars)
	    txt2_silent_wrap(textsw, wline);
    }
}


/*
 * this one is called when the window size changes or other happens that
 * causes the rewrap to be for the entire document that is in the buffer.
 * 
 * this routine has to do something pretty tricky, as when there is a re-wrap of
 * the entire buffer the potential exists for any of the existing lines to be
 * changed/deleted. Therefore, the logic pins down the caret and the top line
 * by character offset from the beginning of the text. after the wrap has
 * been done we attempt to reset the state so the top is the same, and the
 * caret is correct. If the caret would no longer be onscreen with the top
 * char index then we normalize to insure that the caret is onscreen.
 * 
 */
Pkg_private void
txt2_rewrap_all(textsw)
    Textob         *textsw;
{
    TLine          *tline;
    int             caret_char;	/* char offset of the insert point */
    int             top_line_char;	/* char offset of the first  line  */

    /* disable the rendering of the text to the screen */
    textsw->is_nonvisible = TRUE;

    /* get the current caret offset, as wrap will change it	 */
    caret_char = txt2_get_insertion_point(textsw, FALSE);

    top_line_char = textsw->first_vis->buf_index;

    /* loop thru the entire document until the end comes  	 */
    /* this will loop for each logical line in the buffer 	 */
    /* lines that do not need to be wrapped are skipped	 */
    for (tline = textsw->first_line;
	 tline != NULL;) {

	/* find the next line that needs wrap */
	while (tline != NULL &&
	       !EXTENT(tline) &&
	       (int) tline->length <= textsw->view_width_chars)
	    tline = tline->next;

	/* wrap this extent */
	if (tline != NULL) {
	    txt2_wrap_from_line(textsw, tline);

	    /* find the end of the current extent */
	    while (tline != NULL && EXTENT(tline))
		tline = tline->next;
	}
    }

    /* enable the screen rendering */
    textsw->is_nonvisible = FALSE;

    /* set the current top line by character offset */
    txt2_set_top_line_by_char(textsw, top_line_char);

    /* set the current caret offset, gotten above	 */
    txt2_set_insertion_point(textsw, caret_char, FALSE);
}


#ifdef DEBUG
/*
 * this checks the line to try to bring out memory faults as fast as possible
 * THIS ROUTINE SHOULD BE USED FOR DEBUGGING, BUT NOT IN THE RELEASE CODE
 * UNLESS WE WANT TO FAIL IN NASTY WAYS. currently it's only used by the
 * text_process_wrap() function
 */
static void
txt2_debug_check_line(tline)
    TLine          *tline;
{
    TLine           dline;
    int             len;

    if (tline == NULL)
	return;

    dline = *tline;
    len = strlen(dline.text);
    if (dline.length != len) {
	fprintf(stderr, "bad length for line `%s'\n", tline->text);
	abort();
    }
    if (tline->next) {
	dline = *tline->next;
	len = strlen(dline.text);
	if (dline.length != len) {
	    fprintf(stderr, "bad length for next line `%s'\n", tline->text);
	    abort();
	}
    }
    if (tline->previous) {
	dline = *tline->previous;
	len = strlen(dline.text);
	if (dline.length != len) {
	    fprintf(stderr, "bad length for last line `%s'\n", tline->text);
	    abort();
	}
    }
}


/*
 * This is a routine used for more informal printf() type debugging. It's
 * just like printf() except the TEXTDEBUG environment variable is used as
 * the overriding filter.
 */
/*VARARGS*/
static void
tprintf(string, a, b, c, d, e, f, g, h, i)
    char           *string;
    int             a, b, c, d, e, f, g, h, i;
{
    static short    firstcall = TRUE;
    static short    output_flag;

    if (firstcall) {
	output_flag = (getenv("TEXTDEBUG") != NULL);
	firstcall = FALSE;
    }
    if (output_flag) {
	fprintf(stdout, string, a, b, c, d, e, f, g, h, i);
	fflush(stdout);
    }
}

#endif DEBUG
