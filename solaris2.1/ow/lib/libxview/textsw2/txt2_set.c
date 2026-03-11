#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_set.c 1.16 92/01/22";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_set.c     	-- routines for the xv_set() on textsw
 * 
 */

#include <xview_private/txt2_impl.h>
#include <xview_private/pw_impl.h>
#include <xview/xview.h>
#include <xview/font.h>
#include <xview/frame.h>

static Xv_opaque txt2_xv_end_create();

/* font sizing macros	 */
#define	WIDTH(finfo)	\
		(finfo->max_bounds.width)
#define	HEIGHT(finfo)	\
		(finfo->max_bounds.ascent+finfo->max_bounds.descent)


Pkg_private Xv_opaque
txt2_xview_set(textsw_public, avlist)
    Textsw          textsw_public;
    Attr_avlist     avlist;
{
    Textob         *textsw = TEXTSW_PRIVATE(textsw_public);
    Attr_avlist     attrs;
    int		    line_spacing;	/* # of pixels between lines */
    int		    percent;		/* Text.LineSpacing, in percent of
					 * maximum character height */
    int             status = TEXT_SUCCESS;

    /* fail fast if there is a problem */
    txt2_check_object_integrity(textsw, "txt2_xview_set");

    /*
     * this logic determines what the user wants to set and dispatches a
     * named routine based on the attribute name. trying to be clean..
     */
    for (attrs = avlist; *attrs; attrs = attr_next(attrs)) {

	switch (attrs[0]) {

	  case TEXTSW_ADJUST_IS_PENDING_DELETE:
	    /* SunView1 compatibility attribute: ignored.  As per OPEN LOOK,
	     * all highlighted text is pending-delete.
	     */
	    break;

	  case TEXTSW_AGAIN_RECORDING:
	    textsw->again_recording = (short) attrs[1];
	    break;

	  case TEXTSW_AUTO_INDENT:
	    textsw->auto_indent = (short) attrs[1];
	    break;

	  case TEXTSW_AUTO_SCROLL_BY:
	    textsw->auto_scroll_by = (int) attrs[1];
	    break;

	  case TEXTSW_BLINK_CARET:
	    textsw->blink_caret = (short) attrs[1];
	    break;

	  case TEXTSW_BROWSING:
	    textsw->browsing = (short) attrs[1];
	    break;

	  case TEXTSW_CHECKPOINT_FREQUENCY:
	    textsw->checkpoint_frequency = (int) attrs[1];
	    break;

	  case TEXTSW_CLIENT_DATA:
	    textsw->client_data = (Xv_opaque) attrs[1];
	    break;

	  case TEXTSW_CONFIRM_OVERWRITE:
	    textsw->confirm_overwrite = (short) attrs[1];
	    break;

	  case TEXTSW_CONTENTS:
	    textsw2_insert(textsw_public, (char *) attrs[1], (int) attrs[2]);
	    break;

	  case TEXTSW_CONTROL_CHARS_USE_FONT:
	    textsw->control_chars_use_font = (short) attrs[1];
	    break;

	  case TEXTSW_DISABLE_CD:
	    textsw->disable_cd = (short) attrs[1];
	    break;

	  case TEXTSW_DISABLE_LOAD:
	    textsw->disable_load = (short) attrs[1];
	    break;

	  case TEXTSW_EDIT_COUNT:
	    textsw->edit_count = (int) attrs[1];
	    break;

	  case TEXTSW_FILE:
	    if (attrs[1]) {
		txt2_set_filename(textsw, attrs[1]);
		if (!textsw->is_initialized) {
		    /* Save filename and set a flag to tell the initialization
		     * code to load the file.
		     */
		    textsw->is_load_pending = TRUE;
		} else {
		    /* Load the specified file */
		    strcpy(textsw->action_text, (char *) attrs[1]);
		    status = txt2_perform_action(textsw, NULL, ACTION_LOAD);
		}
	    }
	    break;

	  case TEXTSW_FIRST:
	    txt2_set_insertion_point(textsw, (int) attrs[1], TRUE);
	    break;

	  case TEXTSW_HISTORY_LIMIT:
	    textsw->history_limit = (int) attrs[1];
	    break;

	  case TEXTSW_IGNORE_LIMIT:
	    textsw->ignore_limit = (short) attrs[1];
	    break;

	  case TEXTSW_INSERTION_POINT:
	    txt2_set_insertion_point(textsw, (int) attrs[1], FALSE);
	    break;

	  case TEXTSW_INSERT_FROM_FILE:
	    strcpy(textsw->action_text, (char *) attrs[1]);
	    status = txt2_perform_action(textsw, NULL, ACTION_INCLUDE_FILE);
	    break;

	  case TEXTSW_INSERT_MAKES_VISIBLE:
	    textsw->insert_makes_visible = (short) attrs[1];
	    break;

	  case TEXTSW_LENGTH:
	    break;	/* Not implemented */

	  case TEXTSW_LINE_BREAK_ACTION:
	    textsw->line_break_action = (short) attrs[1];
	    break;

	  case TEXTSW_LOWER_CONTEXT:
	    textsw->lower_context = (int) attrs[1];
	    break;

	  case TEXTSW_MEMORY_MAXIMUM:
	    textsw->memory_maximum = (int) attrs[1];
	    textsw->max_nbr_lines = textsw->memory_maximum / STEXT_LEN;
	    break;

	  case TEXTSW_MODIFIED:
	    textsw->modified = (short) attrs[1];
	    break;

	  case TEXTSW_MULTI_CLICK_SPACE:
	    textsw->multi_click_space = (int) attrs[1];
	    break;

	  case TEXTSW_MULTI_CLICK_TIMEOUT:
	    textsw->multi_click_timeout = (int) attrs[1];
	    break;

	  case TEXTSW_NOTIFY_PROC:
	    textsw->notify_proc = (void (*)()) attrs[1];
	    break;

	  case TEXTSW_READ_ONLY:
	    textsw->read_only = (short) attrs[1];
	    break;

	  case TEXTSW_STATUS:
	    /* Not implemented */
	    break;

	  case TEXTSW_STORE_CHANGES_FILE:
	    /* Not implemented */
	    break;

	  case TEXTSW_UPPER_CONTEXT:
	    /* Not implemented */
	    break;

	  case WIN_FONT:
	    if (attrs[1] == NULL)
		break;
	    textsw->pixfont = (Xv_opaque) attrs[1];
	    textsw->font_info = (XFontStruct *) xv_get(attrs[1], FONT_INFO);

	    /* Calculate info pertaining to the font that is neccessary */
	    textsw->char_width = WIDTH(textsw->font_info);
	    textsw->char_height = HEIGHT(textsw->font_info);
	    percent = defaults_get_integer("text.lineSpacing",
					   "Text.LineSpacing", 0);
	    if (percent > 0) {
		line_spacing = textsw->char_height * percent / 100;
		if ((textsw->char_height * percent) % 100 > 0 ||
		    line_spacing == 0) {
		    /* Round up, or enforce a minimum of 1 pixel */
		    line_spacing++;  
		}
	    } else
		line_spacing = 0;
	    textsw->line_height = textsw->char_height + line_spacing;
	    xv_set(textsw->public_self, WIN_ROW_HEIGHT, textsw->line_height, 0);
	    textsw->fid = textsw->font_info->fid;
	    textsw->ascent = textsw->font_info->ascent;

	    /* Setup understanding of the number of lines and chars */
	    txt2_reset_size(textsw);

	    if (textsw->is_initialized)
		XSetFont(textsw->dpy, textsw->gc, textsw->fid);
	    break;

	  case WIN_SET_FOCUS:
	    win_set_kbd_focus(textsw->view,	/* Xv_Window handle */
			      textsw->win);	/* XID of window */
	    break;

	  case XV_LEFT_MARGIN:
	    textsw->lmargin = (int) attrs[1];
	    break;

	  case XV_RIGHT_MARGIN:
	    textsw->rmargin = (int) attrs[1];
	    break;

	  case XV_END_CREATE:
	    return txt2_xv_end_create(textsw);

	  default:
	    break;
	}

    }

    return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR);
}



static Xv_opaque
txt2_xv_end_create(textsw)
    Textob         *textsw;
{
    int             status;

    /* Set the event proc to something we can handle */
    xv_set(textsw->public_self,
	   WIN_X_PAINT_WINDOW, TRUE,
	   OPENWIN_VIEW_ATTRS,
	       WIN_NOTIFY_SAFE_EVENT_PROC, txt2_notify_view_event,
	       WIN_NOTIFY_IMMEDIATE_EVENT_PROC, txt2_notify_view_event,
	       0,
	   0);

    status = txt2_init_textsw(textsw);
    if (status != TEXT_SUCCESS) {
	xv_error(NULL,
		 ERROR_STRING, XV_MSG("Textsw initialization failed"),
		 ERROR_PKG, TEXTSW2,
		 0);
	return XV_ERROR;
    }

    /* Set the input event mask and window attributes of the view window */
    xv_set(textsw->view,
	   WIN_CONSUME_EVENTS,
	       WIN_ASCII_EVENTS, WIN_MOUSE_BUTTONS, LOC_DRAG,
	       KBD_USE, KBD_DONE,
	       WIN_REPAINT, WIN_RESIZE,
	       WIN_MAP_NOTIFY, WIN_UNMAP_NOTIFY,
	       NULL,
	   WIN_BIT_GRAVITY, ForgetGravity,
	   WIN_COLLAPSE_EXPOSURES, TRUE,
	   WIN_WIDTH, WIN_EXTEND_TO_EDGE,
	   WIN_HEIGHT, WIN_EXTEND_TO_EDGE,
	   WIN_ROW_HEIGHT, textsw->line_height,
	   0);

    /* Initialize the size information for the textsw (and ttysw, if any) */
    txt2_reset_size(textsw);

    txt2_init_scrollbar(textsw);

    /* if there is a filename setup already, the user wants it loaded */
    if (textsw->is_load_pending) {
	strcpy(textsw->action_text, textsw->file_name);
	status = txt2_perform_action(textsw, NULL, ACTION_LOAD);
	textsw->is_load_pending = FALSE;
    }
    /* if it's to be tty mode, init now */
    if (textsw->is_tty_mode) {
	status = txt2_perform_action(textsw, NULL, TEXT_ACTION_TTY_INITIALIZE);
	if (status != TEXT_SUCCESS)
	    return XV_ERROR;
	status = txt2_perform_action(textsw, NULL, TEXT_ACTION_TTY_ENABLE);
    }
    return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR);
}

