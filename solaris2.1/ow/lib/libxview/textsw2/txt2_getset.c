/*
 *	txt_getset.c	-- dual purpose routines for getting/setting values
 *
 *	These are the routines which coorespond to the functions and attributes
 *	defined in the XView API as being either/or xv_set() or xv_get'able. 
 *	
 *	This is a different approach to the problem than other places in the `
 *	XView code. What has been done is to cluster the logic that accesses 
 *	the different parts of the changable things and branch depending on 
 *	the set/get nature within the routines themselves. This centralizes 
 *	the functionality to prevent mis-aligned logic.
 */

#include <xview_private/txt2_impl.h>
#include <xview_private/pw_impl.h>
#include <xview/frame.h>
#include <xview/font.h>

extern	int	text_notify_event();
extern	int	text_notify_view_event();
extern	int	textsw_notify_proc();
extern	void	text_set_input_mask();

/*	font sizing macros	*/
#define	WIDTH(finfo)	\
		(finfo->max_bounds.width)

#define	HEIGHT(finfo)	\
		(finfo->max_bounds.ascent+finfo->max_bounds.descent)

/*
 *	the following are the main dispatched routines that handle the
 *	set or get functions performed. they are all called with the same para-
 *	meter set and return both status and the value of "advance". "advance" is
 *	the number of attributes that were consumed by the routine, default 1.
 */

extern	int
text_textsw_adjust_is_pending_delete(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->adjust_is_pending_delete;
		break;
	case TEXT_SET:
		textsw->adjust_is_pending_delete = (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_again_recording(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->again_recording;
		break;
	case TEXT_SET:
		textsw->again_recording	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_auto_indent(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->auto_indent;
		break;
	case TEXT_SET:
		textsw->auto_indent	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_auto_scroll_by(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->auto_scroll_by;
		break;
	case TEXT_SET:
		textsw->auto_scroll_by	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_blink_caret(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->blink_caret;
		break;
	case TEXT_SET:
		textsw->blink_caret	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_browsing(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->browsing;
		break;
	case TEXT_SET:
		textsw->browsing	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_checkpoint_frequency(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->checkpoint_frequency;
		break;
	case TEXT_SET:
		textsw->checkpoint_frequency	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_client_data(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->client_data;
		break;
	case TEXT_SET:
		textsw->client_data	= (Xv_opaque)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_confirm_overwrite(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->confirm_overwrite;
		break;
	case TEXT_SET:
		textsw->confirm_overwrite	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_contents(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		status	= textsw_insert( textsw->public_self, 
					 (char *)avlist[1], (int)avlist[2] );
		break;
	}

	return status;
}

extern	int
text_textsw_control_chars_use_font(  textsw, avlist, 
				    advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->control_chars_use_font;
		break;
	case TEXT_SET:
		textsw->control_chars_use_font	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_disable_cd(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->disable_cd;
		break;
	case TEXT_SET:
		textsw->disable_cd	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_disable_load(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->disable_load;
		break;
	case TEXT_SET:
		textsw->disable_load	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_edit_count(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->edit_count;
		break;
	case TEXT_SET:
		textsw->edit_count	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_extras_cmd_menu(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= text_menu_ptr( textsw, TXTSW_EXTRAS_SUB_MENU );
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_file(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->file_name;
		break;
	case TEXT_SET:

		/* there is the case where the user could enter either a
		   null value for this, where we do nothing, or the user
		   enters a valid filename but there is not yet a created
		   textsw object. If there is no textsw object initialized
		   we will setup a special wart to tell the initialization
		   code we need to go do something after we're all loaded.
		   */
		if( avlist[1] != NULL ) {

			if( textsw->is_initialized == NULL ) {
				text_set_filename( textsw, avlist[1] );
				textsw->is_load_pending = TRUE;
			}
			else {
				txt_strcpy( textsw->action_text, (char *)avlist[1] );
				text_perform_action( textsw, NULL, ACTION_LOAD );
			}
		}
		break;
	}

	return status;
}

extern	int
text_textsw_file_contents(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:

		/* this is because of a (used) hack in textsw1 */
		if( avlist[1] != NULL ) {
			txt_strcpy( textsw->action_text, (char *)avlist[1] );
			text_perform_action( textsw, NULL, ACTION_LOAD );
		}
		break;
	}

	return status;
}

extern	int
text_textsw_first(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		text_get_insertion_point( textsw, &status, TRUE );
		break;
	case TEXT_SET:
		text_set_insertion_point( textsw, (int)avlist[1], TRUE );
		break;
	}

	return status;
}

extern	int
text_textsw_first_line(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_history_limit(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->history_limit;
		break;
	case TEXT_SET:
		textsw->history_limit	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_ignore_limit(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->ignore_limit;
		break;
	case TEXT_SET:
		textsw->ignore_limit	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_insertion_point(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		text_get_insertion_point( textsw, &status, FALSE );
		break;
	case TEXT_SET:
		text_set_insertion_point( textsw, (int)avlist[1], FALSE );
		break;
	}

	return status;
}

extern	int
text_textsw_insert_from_file(  textsw, avlist, 
			      advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		
		txt_strcpy( textsw->action_text, (char *)avlist[1] );
		text_perform_action( textsw, NULL, ACTION_INCLUDE_FILE );
		break;
	}

	return status;
}

extern	int
text_textsw_insert_makes_visible(  textsw, avlist, 
				  advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->insert_makes_visible;
		break;
	case TEXT_SET:
		textsw->insert_makes_visible	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_length(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_line_break_action(  textsw, avlist, 
			       advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->line_break_action;
		break;
	case TEXT_SET:
		textsw->line_break_action	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_lower_context(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->lower_context;
		break;
	case TEXT_SET:
		textsw->lower_context	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_memory_maximum(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->memory_maximum;
		break;
	case TEXT_SET:
		textsw->memory_maximum	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_modified(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status			= (int)textsw->modified;
		break;
	case TEXT_SET:
		textsw->modified	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_multi_click_space(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->multi_click_space;
		break;
	case TEXT_SET:
		textsw->multi_click_space	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_multi_click_timeout(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->multi_click_timeout;
		break;
	case TEXT_SET:
		textsw->multi_click_timeout	= (int)avlist[1];
		break;
	}

	return status;
}

/* 
 * 	this has to descern which mode we are in, view or object
 */
extern	int
text_textsw_notify_proc(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:

		status			= (int)textsw->notify_proc;

/*		printf("get the notify proc for %s is %x\n",
		       (textsw->is_view_getset? "view" : "object"), status);
*/
		break;
	case TEXT_SET:
/*		printf("set the notify proc for %s to %x\n", 
		       (textsw->is_view_getset? "view" : "object"), (int)avlist[1]);
*/
		textsw->notify_proc	= (Xv_opaque)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_read_only(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->read_only;
		break;
	case TEXT_SET:
		textsw->read_only	= (short)avlist[1];
		break;
	}

	return status;
}

extern	int
text_textsw_status(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		/* dma: This should be replaced with real status information */
		*((Textsw_status *)avlist[1]) = TEXTSW_STATUS_OKAY;
		status = XV_OK;
		break;
	}

	return status;
}

extern	int
text_textsw_store_changes_file(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_submenu_edit(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= text_menu_ptr( textsw, TXTSW_EDIT_SUB_MENU );
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_submenu_file(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= text_menu_ptr( textsw, TXTSW_FILE_SUB_MENU );
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_submenu_find(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= text_menu_ptr( textsw, TXTSW_FIND_SUB_MENU );
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_submenu_view(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= text_menu_ptr( textsw, TXTSW_VIEW_SUB_MENU );
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_update_scrollbar(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_textsw_upper_context(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_termsw_mode(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_OK;
	Termsw_mode		mode 	= (Termsw_mode) avlist[1];

	switch( mode ) {
	case TERMSW_MODE_TYPE:
		if( txt_view_debug )
			txt_dprintf("changing to termsw mode\n");
/* we don't want to disable, just change scrollbar
		if( textsw->is_tty_mode )
			text_perform_action( textsw, NULL, ACTION_TTY_DISABLE );
*/
		break;
	case TTYSW_MODE_TYPE:
		if( txt_view_debug )
			txt_dprintf("changing to ttysw  mode\n");

		if( !textsw->is_tty_inited )
			text_perform_action( textsw, NULL, ACTION_TTY_INITIALIZE );

		if( !textsw->is_tty_mode )
			text_perform_action( textsw, NULL, ACTION_TTY_ENABLE );
		break;
	}

	return status;
}

extern	int
text_tty_input(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_win_cms_change(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		break;
	}

	return status;
}

extern	int
text_win_font(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;
	Xv_opaque		pixfont= (Xv_opaque)avlist[1];

	switch( which ) {
	case TEXT_GET:
		status		= (int)textsw->pixfont;
		break;
	case TEXT_SET:

		textsw->font_name= "*Unknown*";
		textsw->pixfont	 = pixfont;

/* not yet working
		textsw->font_info = (XFontStruct *)xv_get(pixfont, FONT_INFO);
*/
		/* calculate info pertaining to the font that is neccessary */
/*		textsw->cwidth	= WIDTH(textsw->font_info);
		textsw->cheight	= HEIGHT(textsw->font_info);
		textsw->fid	= textsw->font_info->fid;
		textsw->ascent	= textsw->font_info->ascent;
*/
		/* setup understanding of the number of lines and chars */
		txt_reset_size( textsw );

		if( textsw->is_initialized )
			XSetFont( textsw->dpy, textsw->gc, textsw->fid );

		status	= XV_OK;
		break;
	}

	return status;
}

extern	int
text_win_menu(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
/*		status	= (int)textsw_get_unique_menu( textsw ); */
		break;
	case TEXT_SET:
		textsw->menu		= avlist[1];
		break;
	}

	return status;
}

extern	int
text_win_set_focus(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		break;
	case TEXT_SET:
		win_set_kbd_focus( textsw->public_self, textsw->parent_win );
		break;
	}

	return status;
}

extern	int
text_xv_left_margin(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->lmargin;
		break;
	case TEXT_SET:
		textsw->lmargin	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_xv_right_margin(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	int			status	= XV_ERROR;

	switch( which ) {
	case TEXT_GET:
		status	= (int)textsw->rmargin;
		break;
	case TEXT_SET:
		textsw->rmargin	= (int)avlist[1];
		break;
	}

	return status;
}

extern	int
text_xv_end_create(  textsw, avlist, advance, which )
Textob			*textsw;
Attr_avlist		avlist;
int			*advance;
int			which;
{
	Xv_Drawable_info	*info;
	Display			*display;
	Window			window;
	int			status	= XV_ERROR;

	/* determine if we have a view active already */
	if( txt_view_debug ) {
	    /* dma: needed to make sure this checks for which xv_end_create
	     *      this is
	     */
		if( textsw->is_view_getset || textsw->c_view == NULL ) {
			txt_dprintf("end_create called without a view created\n");
			return XV_OK;
		}
		else if( textsw->sbar != NULL ) {
			txt_dprintf("end_create again after created\n");
			text_set_view_input_mask( textsw->c_view->public_self ); 
/*			text_set_input_mask( textsw->c_view->public_self );  */
			return XV_OK;
		}
		else
			txt_dprintf("end_create called with the view created\n");
	}

	/* set the default notify procs, retain in object */
	textsw->notify_proc	= (Xv_opaque)textsw_notify_proc;
	textsw->view_notify_proc= (Xv_opaque)textsw_notify_proc;

	/* set the event proc to something we can handle */
	xv_set(textsw->public_self,
	       WIN_X_PAINT_WINDOW, 	TRUE,

	       WIN_NOTIFY_SAFE_EVENT_PROC, 		text_notify_event,
	       WIN_NOTIFY_IMMEDIATE_EVENT_PROC, 	text_notify_event,

	       OPENWIN_VIEW_ATTRS, 
	           WIN_NOTIFY_SAFE_EVENT_PROC, 		text_notify_view_event,
	           WIN_NOTIFY_IMMEDIATE_EVENT_PROC, 	text_notify_view_event,
	           0, 
	       0);

	/* if the view gets the events, we don't do it to the parent */
	if( txt_view_debug == FALSE )
		text_set_input_mask( textsw->public_self );

	/* for some reason (?) this has to be separate to function correctly */
	xv_set( textsw->public_self, OPENWIN_AUTO_CLEAR, FALSE,	0);

	/* now actually create the content */
	DRAWABLE_INFO_MACRO(textsw->public_self, info);

	display			= xv_display(info);
	textsw->parent_win	= xv_xid(info);
	window			= text_child_window( display, xv_xid(info) );
	/* dma: set the initial colors from the xview window information */
	textsw->foreground	= xv_fg(info);
	textsw->background	= xv_bg(info);
	textsw->border		= xv_fg(info);
	textsw->pointer		= xv_fg(info);

	status	= text_init_textsw( textsw, display, window );

	if( status != TEXT_SUCCESS ) {
		txt_eprintf("can't initialize textsw content, status %d\n", status );
		return XV_ERROR;
	}

	/* 
	 * dma:
	 * The scrollbar must be created on the xv_end_create of the textsw, 
	 * not the first view window.  Therefore we check is_view_getset to
	 * tell if this is for the view window.  Not pretty, but it works ;-).
	 */
	if (!textsw->is_view_getset) {
	    	status	= text_init_scrollbar( textsw );

		/* BUG: The openwin package will set this to the view window on create
		 * Remove this if/xv_set statement when view debugging is gone.
		 */
		if (!txt_view_debug)
		  xv_set(textsw->sbar, SCROLLBAR_NOTIFY_CLIENT, textsw->public_self, 0);
		
		if( status != TEXT_SUCCESS ) {
			txt_eprintf("can't initialize textsw scrollbar, status %d\n", status );
	    		return XV_ERROR;
		}
	}

	if( status != TEXT_SUCCESS ) {
		txt_eprintf("can't initialize textsw scrollbar, status %d\n", status );
		return XV_ERROR;
	}

	/* if there is a filename setup already, the user wants it loaded */
	if( textsw->is_load_pending ) {

		txt_strcpy( textsw->action_text, textsw->file_name );
		text_perform_action( textsw, NULL, ACTION_LOAD );

		textsw->is_load_pending	= FALSE;
	}

	/* if it's to be tty mode, init now */
	if( textsw->is_tty_mode ) {
		text_perform_action( textsw, NULL, ACTION_TTY_INITIALIZE );
		text_perform_action( textsw, NULL, ACTION_TTY_ENABLE );
	}

	return (status == TEXT_SUCCESS ? XV_OK : XV_ERROR );
}


/*
 *	this sets the input mask we desire on the object passed
 */
extern	void
text_set_input_mask( textsw_pub )
Textsw		*textsw_pub;
{
	/* this is done once at initialization */
	xv_set(textsw_pub,
	       /* these are all the SunView/XView format events */
	       WIN_CONSUME_EVENTS,
	           WIN_NO_EVENTS, 
		   LOC_WINENTER, LOC_WINEXIT, 

		   WIN_REPAINT, WIN_RESIZE, WIN_MAP_NOTIFY, WIN_UNMAP_NOTIFY,
	           WIN_CLIENT_MESSAGE,
		   WIN_GRAPHICS_EXPOSE, WIN_NO_EXPOSE, WIN_VISIBILITY_NOTIFY,
		   WIN_CREATE_NOTIFY, WIN_DESTROY_NOTIFY, 
		   WIN_REPARENT_NOTIFY, WIN_GRAVITY_NOTIFY, 
		   WIN_ASCII_EVENTS, WIN_MOUSE_BUTTONS, 

	           WIN_CIRCULATE_NOTIFY, WIN_PROPERTY_NOTIFY,
		   WIN_COLORMAP_NOTIFY, MAPPING_NOTIFY, WIN_STOP,

/*			if this is enabled the scrollbars don't get input!
		   KBD_USE, KBD_DONE, KBD_MAP, */

/*		   LOC_DRAG, LOC_MOVE, */

/*		   WIN_RESIZE_REQUEST, WIN_CONFIGURE_REQUEST, 
		   WIN_CIRCULATE_REQUEST, WIN_MAP_REQUEST,
*/ 

/*		   SHIFT_CAPSLOCK, SHIFT_LOCK, SHIFT_LEFT, SHIFT_RIGHT,
		   SHIFT_LEFTCTRL, SHIFT_RIGHTCTRL, SHIFT_META, SHIFT_TOP,
		   SHIFT_CMD, SHIFT_ALTG, SHIFT_ALT, SHIFT_NUMLOCK, SHIFT_BREAK, 
	           WIN_TOP_KEYS, WIN_LEFT_KEYS, WIN_RIGHT_KEYS, WIN_META_EVENTS,
		   SEL_CLEAR, SEL_REQUEST, SEL_NOTIFY, 
*/
	       NULL, 
	       NULL);
/*
	xv_set( textsw_pub, WIN_IGNORE_EVENT, 	WIN_SUBSTRUCTURE_NOTIFY, 0, 0);
	xv_set( textsw_pub, WIN_BIT_GRAVITY, 	ForgetGravity, 0);
	xv_set( textsw_pub, WIN_COLLAPSE_EXPOSURES, TRUE, 0);
	xv_set( textsw_pub, OPENWIN_AUTO_CLEAR, FALSE,	0);
*/

	xv_set( textsw_pub,
/*		if this is on the scrollbar hangs up and doesn't get events.
	       WIN_IGNORE_EVENT, 	WIN_SUBSTRUCTURE_NOTIFY, 0,
*/
	       WIN_BIT_GRAVITY, 	ForgetGravity, 
	       WIN_COLLAPSE_EXPOSURES, 	TRUE, 
	       WIN_WIDTH,		WIN_EXTEND_TO_EDGE,
	       WIN_HEIGHT,		WIN_EXTEND_TO_EDGE,
	       OPENWIN_AUTO_CLEAR, 	FALSE,
	       OPENWIN_ADJUST_FOR_VERTICAL_SCROLLBAR, TRUE, 
	       0);

	xv_set( textsw_pub, OPENWIN_ADJUST_FOR_VERTICAL_SCROLLBAR, TRUE, 0);
	xv_set( textsw_pub, OPENWIN_AUTO_CLEAR, FALSE,	0);
}

/*
 *	this sets the input mask we desire on the view passed. this
 *	differs from the above in that it's for the view rather than
 *	the entire object.
 */
extern	int
text_set_view_input_mask( textsw_view )
Textob_view		*textsw_view;
{
	/* this is done once at initialization */
	xv_set(textsw_view,
	       /* these are all the SunView/XView format events */
	       WIN_CONSUME_EVENTS,
	           WIN_NO_EVENTS, 
		   LOC_WINENTER, LOC_WINEXIT, 

		   WIN_REPAINT, WIN_RESIZE, WIN_MAP_NOTIFY, WIN_UNMAP_NOTIFY,
	           WIN_CLIENT_MESSAGE,
		   WIN_GRAPHICS_EXPOSE, WIN_NO_EXPOSE, WIN_VISIBILITY_NOTIFY,
		   WIN_CREATE_NOTIFY, WIN_DESTROY_NOTIFY, 
		   WIN_REPARENT_NOTIFY, WIN_GRAVITY_NOTIFY, 
		   WIN_ASCII_EVENTS, WIN_MOUSE_BUTTONS, 

	           WIN_CIRCULATE_NOTIFY, WIN_PROPERTY_NOTIFY,
		   WIN_COLORMAP_NOTIFY, MAPPING_NOTIFY, WIN_STOP,

/*
		   WIN_REPAINT, WIN_RESIZE,
	           WIN_MOUSE_BUTTONS,
		   WIN_GRAPHICS_EXPOSE, WIN_NO_EXPOSE, WIN_VISIBILITY_NOTIFY,
*/
		   KBD_USE, KBD_DONE, KBD_MAP,
	       NULL, 
	       NULL);

	xv_set( textsw_view,
	       WIN_NOTIFY_SAFE_EVENT_PROC, 		text_notify_view_event,
	       WIN_NOTIFY_IMMEDIATE_EVENT_PROC, 	text_notify_view_event,

/* sb hangs..       WIN_IGNORE_EVENT, 	WIN_SUBSTRUCTURE_NOTIFY, 0,*/
	       WIN_BIT_GRAVITY, 	ForgetGravity, 
	       WIN_COLLAPSE_EXPOSURES, 	TRUE, 
	       WIN_WIDTH,		WIN_EXTEND_TO_EDGE,
	       WIN_HEIGHT,		WIN_EXTEND_TO_EDGE,
	       OPENWIN_AUTO_CLEAR, 	FALSE,
	       OPENWIN_ADJUST_FOR_VERTICAL_SCROLLBAR, TRUE, 
	       0);
}
