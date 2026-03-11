/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)loadsave_xv.c	1.24	92/03/19 SMI"


#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>

#include "atool_i18n.h"

#include "ds_popup.h"		/* for deskset popup layout code */

#include "loadsave_panel_impl.h"
#include "loadsave_panel.h"

#include <multimedia/audio_hdr.h>

#ifdef USE_GFM
#include <gfm.h>
#else
#include "loadsave_ui.h"
#endif

Attr_attribute	INSTANCE;	/* Devguide global key */
Attr_attribute	FILEKEY;	/* Global key for local storage */

#ifdef USE_GFM
static int load_cb(gfm_popup_objects *ip, char *directory, char *file);
static int save_cb(gfm_popup_objects *ip, char *directory, char *file);
static int insert_cb(gfm_popup_objects *ip, char *directory, char *file);
static int file_filter_cb(gfm_popup_objects *ip, char *path);
#endif

static int encoding_to_setting(struct file_panel_encodings *ep, int encoding);
static int setting_to_encoding(struct file_panel_encodings *ep, int setting);

static struct file_panel_encodings EncodingTable[] = {
	AUDIO_ENCODING_ULAW,	1,
	AUDIO_ENCODING_G721,	0,
	0		   ,	-1,
};

/* Create a File Panel */
ptr_t
FilePanel_INIT(ptr_t owner, ptr_t dp)
{
#ifdef USE_GFM
	gfm_popup_objects		*ip;
#else
	loadsave_Popup_objects		*ip;
#endif

	/* Init global keys, if necessary */
	if (INSTANCE == 0)
		INSTANCE = xv_unique_key();
	if (FILEKEY == 0)
		FILEKEY = xv_unique_key();

#ifdef USE_GFM
	if ((ip = gfm_initialize(NULL, (Xv_opaque)owner,
				 MGET("AudioTool: File Operations")
				 )) == NULL)	     
	    return (NULL);
	
	xv_set(ip->popup, XV_KEY_DATA, FILEKEY, dp, NULL);
	return ((ptr_t) ip->popup);
#else
	/* Initialize XView status panel */
	if ((ip = loadsave_Popup_objects_initialize(NULL, 
	    (Xv_opaque)owner)) == NULL)
		return (NULL);

	window_fit(ip->Controls);
	window_fit(ip->Popup);

	/* Save the address of local storage */
	xv_set(ip->FILE_PANEL, XV_KEY_DATA, FILEKEY, dp, NULL);
	return ((ptr_t) ip->FILE_PANEL);
#endif
}

/* Set the File Panel Label */
void
FilePanel_SETLABEL(ptr_t fp, char *str)
{
	xv_set((Xv_opaque)fp, FRAME_LABEL, str, NULL);
}

/* set left footer label */
void
FilePanel_SETLEFTFOOTER(ptr_t fp, char *str)
{
	xv_set((Xv_opaque)fp, FRAME_LEFT_FOOTER, str, NULL);
}

/* Pop up the File Panel */
void
FilePanel_SHOW(ptr_t fp, FilePanel_Mode mode)
{
#ifdef USE_GFM
	gfm_popup_objects *ip;
	struct file_panel_data	*dp;
	static int mapped = FALSE;
	
	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp, 
		XV_KEY_DATA, INSTANCE);
	dp = (struct file_panel_data *)xv_get((Xv_opaque)ip->popup, 
		XV_KEY_DATA, FILEKEY);

	/* position it */
	if (dp->owner && (mapped == FALSE)) {
		ds_position_popup(dp->owner, dp->panel, DS_POPUP_LOR);
		mapped = TRUE;
	}

	switch(mode) {
	      case LS_Save:
		FilePanel_SETLABEL((ptr_t)ip->popup, 
			   MGET("AudioTool: Save File"));
		gfm_activate(ip, NULL, NULL, file_filter_cb, save_cb,
			     NULL, GFM_SAVE);
		break;
	      case LS_Insert:
		FilePanel_SETLABEL((ptr_t)ip->popup, 
			   MGET("AudioTool: Include File"));
		gfm_activate(ip, NULL, NULL, file_filter_cb, insert_cb,
			     NULL, GFM_LOAD);
		gfm_set_action(ip, MGET("Include"));
		break;
	      case LS_Load:
	      default:
		FilePanel_SETLABEL((ptr_t)ip->popup, 
			   MGET("AudioTool: Load File"));
		gfm_activate(ip, NULL, NULL, file_filter_cb, load_cb,
			     NULL, GFM_LOAD);
		break;
	}
#else
	xv_set((Xv_opaque)fp, XV_SHOW, TRUE, NULL);
#endif
}

/* Dismiss the File Panel */
void
FilePanel_UNSHOW(ptr_t fp)
	       			   	/* loadsave panel */
{
      xv_set((Xv_opaque)fp, FRAME_CMD_PUSHPIN_IN, FALSE, XV_SHOW, FALSE, 0);
}

/* set file field */
void
FilePanel_SETFILE(ptr_t fp, char *file)
	       			   	/* loadsave panel */
	    			      
{
#ifdef USE_GFM
	gfm_popup_objects		*ip;

	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp, XV_KEY_DATA, INSTANCE);
	xv_set(ip->file, PANEL_VALUE, file, NULL);
#else
	loadsave_Popup_objects		*ip;

	ip = (loadsave_Popup_objects *) xv_get((Xv_opaque)fp, 
		XV_KEY_DATA, INSTANCE);
	xv_set(ip->FILE_STR, PANEL_VALUE, file, NULL);
#endif
}

/* get file field */
void
FilePanel_GETFILE(ptr_t fp, char *file)
{
	char				*fname;
#ifdef USE_GFM
	gfm_popup_objects		*ip;

	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp, XV_KEY_DATA, INSTANCE);
	fname = (char *) xv_get(ip->file, PANEL_VALUE);
#else
	loadsave_Popup_objects		*ip;

	ip = (loadsave_Popup_objects *) xv_get((Xv_opaque)fp,
		XV_KEY_DATA, INSTANCE);
	fname = (char *) xv_get(ip->FILE_STR, PANEL_VALUE);
#endif

	/* XXX - BAD idea - pass length & use strncpy */
	(void) strcpy(file, fname);
}

/* set directory field */
void
FilePanel_SETDIR(ptr_t fp, char *dir)
{
#ifdef USE_GFM
	gfm_popup_objects		*ip;

	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp, XV_KEY_DATA, INSTANCE);
	xv_set(ip->directory, PANEL_VALUE, dir, NULL);
#else
	loadsave_Popup_objects		*ip;

	ip = (loadsave_Popup_objects *) xv_get((Xv_opaque)fp,
		XV_KEY_DATA, INSTANCE);
	xv_set(ip->DIR_STR, PANEL_VALUE, dir, NULL);
#endif
}

/* get directory field */
void
FilePanel_GETDIR(ptr_t fp, char *dir)
	       			   	/* loadsave panel */
	    			     
{
	char				*fname;
#ifdef USE_GFM
	gfm_popup_objects		*ip;

	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp, XV_KEY_DATA, INSTANCE);
	fname = (char *) xv_get(ip->directory, PANEL_VALUE);
#else
	loadsave_Popup_objects		*ip;

	ip = (loadsave_Popup_objects *) xv_get((Xv_opaque)fp,
		XV_KEY_DATA, INSTANCE);
	fname = (char *) xv_get(ip->DIR_STR, PANEL_VALUE);
#endif
	(void) strcpy(dir, fname);
}


/* set encoding setting (shown during Save As... only) */
void
FilePanel_SETENCODING(ptr_t fp, int encoding)
{
#ifdef USE_GFM
	gfm_popup_objects		*ip;
	int				setting;

	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp,
		XV_KEY_DATA, INSTANCE);

	if ((setting = encoding_to_setting(EncodingTable, encoding)) != -1) {
		xv_set(ip->format, PANEL_VALUE, setting, NULL);
	} else {
		/* XXX - should warn. ignore for now */
	}
#else
	/* XXX not needed here yet .... */
#endif
}

/* get file encoding (format) from loadsave box */
int
FilePanel_GETENCODING(ptr_t fp)
{
	int				encoding = 0;
#ifdef USE_GFM
	gfm_popup_objects		*ip;

	ip = (gfm_popup_objects *) xv_get((Xv_opaque)fp, 
		XV_KEY_DATA, INSTANCE);

	encoding = setting_to_encoding(EncodingTable,
		(int)xv_get(ip->format, PANEL_VALUE));
#else
	/* XXX - not needed here yet .... */
#endif
	return(encoding);
}

static int
encoding_to_setting(struct file_panel_encodings *ep, int encoding)
{
	for (; ep && ep->encoding; ep++) {
		if (encoding == ep->encoding)
			return (ep->setting);
	}

	return (-1);		/* settings can't be -1 */
}

static int
setting_to_encoding(struct file_panel_encodings *ep, int setting)
{
	for (; ep && ep->encoding; ep++) {
		if (setting == ep->setting)
			return (ep->encoding);
	}
	return (0);		/* encoding's can't be 0 */
}

#ifdef USE_GFM
/* call backs for gfm */
int
file_filter_cb(gfm_popup_objects *ip, char *path)
{
	struct file_panel_data *dp;
	char fullpath[MAXPATHLEN];

	dp = (struct file_panel_data *)xv_get(ip->popup, XV_KEY_DATA, FILEKEY);

	if (dp->filt_proc) {
		/* XXX - tmp hack - should pass FULL path, only passes part */
		if (*path != '/') {
			strncpy(fullpath, 
				(char *) xv_get(ip->directory, PANEL_VALUE), 
				MAXPATHLEN);
			strncat(fullpath, "/", MAXPATHLEN);
			strncat(fullpath, path, MAXPATHLEN);
		} else {
			strncpy(fullpath, path, MAXPATHLEN);
		}
		return (*dp->filt_proc)(fullpath);
	} else
	    return(1);
}	

int
load_cb(gfm_popup_objects *ip, char *directory, char *file)
{
	struct file_panel_data *dp;

	dp = (struct file_panel_data *)xv_get(ip->popup, XV_KEY_DATA, FILEKEY);

	return (((*dp->load_proc)(dp) == TRUE) ? GFM_OK : GFM_ERROR);
}

int
save_cb(gfm_popup_objects *ip, char *directory, char *file)
{
	struct file_panel_data *dp;

	dp = (struct file_panel_data *)xv_get(ip->popup, XV_KEY_DATA, FILEKEY);

	return (((*dp->save_proc)(dp) == TRUE) ? GFM_OK : GFM_ERROR);
}

int
insert_cb(gfm_popup_objects *ip, char *directory, char *file)
{
	struct file_panel_data *dp;

	dp = (struct file_panel_data *)xv_get(ip->popup, XV_KEY_DATA, FILEKEY);

	return (((*dp->import_proc)(dp) == TRUE) ? GFM_OK : GFM_ERROR);
}

#endif /* !USE_GFM */

#ifndef USE_GFM
/* none of this stuff necessary if using devguide file chooser */

/*
 * Menu handler for `file_list_menu'.
 */
Menu
file_list_menu_notify(Menu menu, Menu_generate op)
{
	loadsave_Popup_objects	*ip;
	
	ip = (loadsave_Popup_objects *) xv_get(menu, XV_KEY_DATA, INSTANCE);
	switch (op) {
	case MENU_DISPLAY:
		break;

	case MENU_DISPLAY_DONE:
		break;

	case MENU_NOTIFY:
		break;

	case MENU_NOTIFY_DONE:
		break;
	}
	return menu;
}

/*
 * Menu handler for `file_list_menu (Afile1)'.
 */
Menu_item
file_list_menu_select(Menu_item item, Menu_generate op)
{
	loadsave_Popup_objects	*ip;
	
	ip = (loadsave_Popup_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	switch (op) {
	case MENU_DISPLAY:
		break;

	case MENU_DISPLAY_DONE:
		break;

	case MENU_NOTIFY:
		break;

	case MENU_NOTIFY_DONE:
		break;
	}
	return item;
}

/*
 * Background event callback function for `Controls'.
 * This is a function generated by guide to handle popup 
 * menu file_list_menu for control area Controls.
 */
void
Controls_background_handler(Xv_opaque panel, Event *event)
{
	loadsave_Popup_objects	*ip;
	struct file_panel_data	*dp;
	char			*dropname;	/* drop file name */

	ip = (loadsave_Popup_objects *) xv_get(panel, XV_KEY_DATA, INSTANCE);
	dp = (struct file_panel_data *) 
	    xv_get(ip->FILE_PANEL, XV_KEY_DATA, FILEKEY);

#ifdef nobug
	if (event_action(event) == ACTION_MENU && event_is_down(event)) {
		Menu	menu = (Menu) xv_get(panel, WIN_MENU);

		if (menu)
			menu_show(menu, panel, event, 0);
		return;
	}
#endif
	if (event_action(event) == ACTION_DRAG_LOAD) {
		char	name[MAXPATHLEN];
		char	*n;

		if (gdd_get_drag_name(panel, name) != -1) {
			n = name;
			/* 
			 * only use first path name, currently separators
			 * are possibly any of the following 
			 */
			while ((*n != '\0') && (*n != '\n') && 
			    (*n != '\t') && (*n != ' '))
				n++;
			*n = '\0';

			FilePanel_Setpath(dp, name);
		}
	} else if (event_action(event) == ACTION_MENU && event_is_down(event)) {
		Menu	menu = (Menu) xv_get(panel, WIN_MENU);

		if (menu)
			menu_show(menu, panel, event, 0);
	}
}

/*
 * Notify callback function for `Dir_field'.
 */
Panel_setting
dir_field_notify(Panel_item item, Event *event)
{
	loadsave_Popup_objects	*ip;
	char			*value;
	
	ip = (loadsave_Popup_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	value = (char *) xv_get(item, PANEL_VALUE);

	return panel_text_notify(item, event);
}

/*
 * Notify callback function for `File_field'.
 */
Panel_setting
file_field_notify(Panel_item item, Event *event)
{
	loadsave_Popup_objects	*ip;
	struct file_panel_data	*dp;
	char			*path;
	
	ip = (loadsave_Popup_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (struct file_panel_data *) 
		xv_get(ip->FILE_PANEL, XV_KEY_DATA, FILEKEY);

	path = FilePanel_Getpath(dp);

	return panel_text_notify(item, event);
}

/*
 * Notify callback function for `Save_button'.
 */
void
save_button_notify(Panel_item item, Event *event)
{
	loadsave_Popup_objects	*ip;
	struct file_panel_data	*dp;
	
	ip = (loadsave_Popup_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (struct file_panel_data *) 
		xv_get(ip->FILE_PANEL, XV_KEY_DATA, FILEKEY);
	
	(*dp->save_proc)(dp);
}

/*
 * Notify callback function for `Load_button'.
 */
void
load_button_notify(Panel_item item, Event *event)
{
	loadsave_Popup_objects	*ip;
	struct file_panel_data	*dp;
	
	ip = (loadsave_Popup_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (struct file_panel_data *) 
		xv_get(ip->FILE_PANEL, XV_KEY_DATA, FILEKEY);
	
	(*dp->load_proc)(dp);
}

/*
 * Notify callback function for `Import_button'.
 */
void
import_button_notify(Panel_item item, Event *event)
{
	loadsave_Popup_objects	*ip;
	struct file_panel_data	*dp;
	
	ip = (loadsave_Popup_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (struct file_panel_data *) 
		xv_get(ip->FILE_PANEL, XV_KEY_DATA, FILEKEY);
	
	(*dp->import_proc)(dp);
}

#endif /* USE_GFM */
