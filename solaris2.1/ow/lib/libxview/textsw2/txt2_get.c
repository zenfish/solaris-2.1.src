#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_get.c 1.12 91/09/13";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_get.c     	-- routines for the xv_get() on textsw
 */

#include <xview_private/txt2_impl.h>
#include <xview_private/pw_impl.h>
#include <xview/frame.h>



/*ARGSUSED*/
Pkg_private Xv_opaque
txt2_xview_get(textsw_public, status, attr, valist)
    Textsw          textsw_public;
    int            *status;	/* XV_OK assumed.  Set to XV_ERROR on error. */
    Attr_attribute  attr;
    va_list	    valist;
{
    Textob         *textsw = TEXTSW_PRIVATE(textsw_public);

    /* fail fast if there is a problem */
    txt2_check_object_integrity(textsw, "txt2_xview_get");

    switch (attr) {

      case TEXTSW_ADJUST_IS_PENDING_DELETE:
        return (Xv_opaque) TRUE;

      case TEXTSW_AGAIN_RECORDING:
	return (Xv_opaque) textsw->again_recording;

      case TEXTSW_AUTO_INDENT:
	return (Xv_opaque) textsw->auto_indent;

      case TEXTSW_AUTO_SCROLL_BY:
	return (Xv_opaque) textsw->auto_scroll_by;

      case TEXTSW_BLINK_CARET:
	return (Xv_opaque) textsw->blink_caret;

      case TEXTSW_BROWSING:
	return (Xv_opaque) textsw->browsing;

      case TEXTSW_CHECKPOINT_FREQUENCY:
	return (Xv_opaque) textsw->checkpoint_frequency;

      case TEXTSW_CLIENT_DATA:
	return (Xv_opaque) textsw->client_data;

      case TEXTSW_CONFIRM_OVERWRITE:
	return (Xv_opaque) textsw->confirm_overwrite;

      case TEXTSW_CONTROL_CHARS_USE_FONT:
	return (Xv_opaque) textsw->control_chars_use_font;

      case TEXTSW_DISABLE_CD:
	return (Xv_opaque) textsw->disable_cd;

      case TEXTSW_DISABLE_LOAD:
	return (Xv_opaque) textsw->disable_load;

      case TEXTSW_EDIT_COUNT:
	return (Xv_opaque) textsw->edit_count;

      case TEXTSW_EXTRAS_CMD_MENU:
	return (Xv_opaque) txt2_menu_ptr(textsw, TXTSW_EXTRAS_SUB_MENU);

      case TEXTSW_FILE:
	return (Xv_opaque) textsw->file_name;

      case TEXTSW_FIRST: /* first character */
	return (Xv_opaque) txt2_get_insertion_point(textsw, TRUE);

      case TEXTSW_FIRST_LINE:
	*status = XV_ERROR;	/* not implemented */
	return (Xv_opaque) NULL;

      case TEXTSW_HISTORY_LIMIT:
	return (Xv_opaque) textsw->history_limit;

      case TEXTSW_IGNORE_LIMIT:
	return (Xv_opaque) textsw->ignore_limit;

      case TEXTSW_INSERTION_POINT:
	return (Xv_opaque) txt2_get_insertion_point(textsw, FALSE);

      case TEXTSW_INSERT_MAKES_VISIBLE:
	return (Xv_opaque) textsw->insert_makes_visible;

      case TEXTSW_LENGTH:
	*status = XV_ERROR;	/* not implemented */
	return (Xv_opaque) NULL;

      case TEXTSW_LINE_BREAK_ACTION:
	return (Xv_opaque) textsw->line_break_action;

      case TEXTSW_LOWER_CONTEXT:
	return (Xv_opaque) textsw->lower_context;

      case TEXTSW_MEMORY_MAXIMUM:
	return (Xv_opaque) textsw->memory_maximum;

      case TEXTSW_MODIFIED:
	return (Xv_opaque) textsw->modified;

      case TEXTSW_MULTI_CLICK_SPACE:
	return (Xv_opaque) textsw->multi_click_space;

      case TEXTSW_MULTI_CLICK_TIMEOUT:
	return (Xv_opaque) textsw->multi_click_timeout;

      case TEXTSW_NOTIFY_PROC:
	return (Xv_opaque) textsw->notify_proc;

      case TEXTSW_READ_ONLY:
	return (Xv_opaque) textsw->read_only;

      case TEXTSW_SUBMENU_EDIT:
	return (Xv_opaque) txt2_menu_ptr(textsw, TXTSW_EDIT_SUB_MENU);

      case TEXTSW_SUBMENU_FILE:
	return (Xv_opaque) txt2_menu_ptr(textsw, TXTSW_FILE_SUB_MENU);

      case TEXTSW_SUBMENU_FIND:
	return (Xv_opaque) txt2_menu_ptr(textsw, TXTSW_FIND_SUB_MENU);

      case TEXTSW_SUBMENU_VIEW:
	return (Xv_opaque) txt2_menu_ptr(textsw, TXTSW_VIEW_SUB_MENU);

      case TEXTSW_UPPER_CONTEXT:
	*status = XV_ERROR;	/* not implemented */
	return (Xv_opaque) NULL;

      case WIN_VERTICAL_SCROLLBAR:
	return (Xv_opaque) textsw->sbar;

      case XV_LEFT_MARGIN:
	return (Xv_opaque) textsw->lmargin;

      case XV_RIGHT_MARGIN:
	return (Xv_opaque) textsw->rmargin;

      default:
	*status = XV_ERROR;
	return (Xv_opaque) NULL;
    }

}
