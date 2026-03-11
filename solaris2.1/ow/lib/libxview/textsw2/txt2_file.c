#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_file.c 1.10 91/09/13";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_file.c	-- perform needs for the file system interaction
 * 
 * This is the module that is used as the load/save file system interface. All
 * access to the file system is intended to go through this codeset.
 */

#include	<xview_private/txt2_impl.h>
#include	<stdio.h>


Pkg_private int
txt2_include_file(textsw)
    Textob         *textsw;
{
    FILE           *file;
    char            loadline[MAX_SIZE];
    char            expandline[MAX_SIZE];

    file = fopen(textsw->action_text, "r");

    if (file == NULL) {
	char error_string[256];
	sprintf(error_string, XV_MSG("File \"%s\" cannot be opened for read"),
		textsw->action_text);
	xv_error(NULL,
		 ERROR_STRING, error_string,
		 ERROR_PKG, TEXTSW2,
		 0);
	return TEXT_ERR_LOAD_FILE;
    }
    /* reset the internal buffer to nothing */
    /* txt2_clear_buffer( textsw ); */

    /* read and append lines to the buffer content */
    while (fgets(loadline, sizeof(loadline), file) != NULL) {

	/* remove the trailing line delimiter */
	loadline[strlen(loadline) - 1] = '\0';

	/* tab expand the line to spaces (for now!) */
	txt2_expand_tabs(textsw, loadline, expandline);

	/* append this to the current buffer */
	txt2_append_line(textsw, expandline);
    }

    fclose(file);

    /* fill in the bottom line that is showing */
    txt2_set_last_showing(textsw);

    /* paint the entire screen, clear it first */
    txt2_clear_all(textsw);
    txt2_paint_all(textsw);

    /* have to reset the modified flag here */
    textsw->modified = FALSE;

    return TEXT_SUCCESS;
}


Pkg_private int
txt2_save_file(textsw)
    Textob         *textsw;
{
    FILE           *file;
    TLine          *tline;
    short           error;
    register char  *p;

    file = fopen(textsw->action_text, "w");

    if (file == NULL) {
	char error_string[256];
	sprintf(error_string,
		XV_MSG("File \"%s\" cannot be opened for write"),
		textsw->action_text);
	xv_error(NULL,
		 ERROR_STRING, error_string,
		 ERROR_PKG, TEXTSW2,
		 0);
	return TEXT_ERR_SAVE_FILE;
    }
    /* output the buffer, a line at a time, to the file 	 */
    /* (there are currently no error conditions)		 */
    for (tline = textsw->first_line, error = FALSE;
	 tline != NULL && error == FALSE;
	 tline = tline->next) {

	/* have to avoid outputting the tab characters */
	for (p = tline->text; *++p;) {

	    if (*p != TTabFiller)
		fputc(*p, file);
	}

	if (!EXTENT(tline))
	    fputs("\n", file);
    }

    fclose(file);

    /* have to reset the modified flag here */
    textsw->modified = FALSE;

    return TEXT_SUCCESS;
}

/*ARGSUSED*/
Pkg_private int
txt2_insert(textsw)
    Textob         *textsw;   /* Not implemented. ??? What is ACTION_INSERT?  */
{
    return TEXT_UNIMPLM;
}

/*
 * zero out that in the buffer
 */
Pkg_private int
txt2_reset_buffer(textsw)
    Textob         *textsw;
{
    /* have to reset the modified flag here */
    textsw->modified = FALSE;

    txt2_clear_buffer(textsw);
    return TEXT_SUCCESS;
}
