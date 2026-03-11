/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * instb_cat_popup.c - Code to handle category popup window
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/termsw.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <xview/cms.h>
#include <xview/openmenu.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xview/frame.h>
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_info_file.h"
#include "instb_ui.h"
#include "instb_xview.h"
#include "instb_xview_extern.h"
#include "instb_extern.h"
#include "instb_strings.h"
#include "instb_errs.h"

/*
 * Initialize an instance of object `cat_popup'.
 */

void
instb_cat_popup_objects_initialize(ip, owner)
	instb_cat_popup_objects	*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_cat_pu_objects_initialize\n");
#endif DEBUG
	instb_cat_popup_create(ip, owner);
	instb_cat_cntrl_create(ip, ip->cat_popup);
	instb_cat_list_create(ip, ip->cat_cntrl);
	instb_cat_apply_bt_create(ip, ip->cat_cntrl);
	return;
}

/*
 * Create object `cat_popup' in the specified instance.
 */
void
instb_cat_popup_create(ip, owner)
	instb_cat_popup_objects	*ip;
	Xv_opaque	owner;
{
	
	ip->cat_popup = xv_create(owner, FRAME_CMD,
		XV_WIDTH, 420,
		XV_HEIGHT, 409,
		XV_LABEL, CAT_POPUP_TITLE,
		XV_SHOW, FALSE,
		FRAME_SHOW_FOOTER, TRUE,
		FRAME_SHOW_RESIZE_CORNER, TRUE,
		FRAME_CMD_PUSHPIN_IN, FALSE,
		0);
	xv_set(ip->cat_popup, XV_SHOW, FALSE, 0);
	return;
}

/*
 * Create object `cat_cntrl' in the specified instance.
 */
void
instb_cat_cntrl_create(ip, owner)
	instb_cat_popup_objects	*ip;
	Xv_opaque	owner;
{
	
	ip->cat_cntrl = xv_create(owner, PANEL,
		XV_X, 0,
		XV_Y, 0,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		WIN_BORDER, FALSE,
		0);
	return;
}

/*
 * Create object `cat_list' in the specified instance.
 */
void
instb_cat_list_create(ip, owner)
	instb_cat_popup_objects	*ip;
	Xv_opaque	owner;
{
	extern int		cat_list_hdlr();
	
	ip->cat_list = xv_create(owner, PANEL_LIST,
		XV_X, 0,
		XV_Y, 36,
		PANEL_LIST_WIDTH, 300,
		XV_HEIGHT, 200,
		PANEL_LABEL_STRING, CATEGORY_ITEM,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_LIST_DISPLAY_ROWS, 10,
		PANEL_READ_ONLY, TRUE,
		PANEL_CHOOSE_ONE, TRUE,
		PANEL_CHOOSE_NONE, FALSE,
		PANEL_NOTIFY_PROC, cat_list_hdlr,
		0);
	return;
}

/*
 * Create object `cat_apply_bt' in the specified instance.
 */
void
instb_cat_apply_bt_create(ip, owner)
	instb_cat_popup_objects	*ip;
	Xv_opaque	owner;
{
	extern void		cat_apply_hdlr();
	Xv_opaque	obj;
	
	ip->cat_apply_bt = xv_create(owner, PANEL_BUTTON,
		XV_X, 184,
		XV_Y, 312,
		XV_WIDTH, 53,
		XV_HEIGHT, 20,
		PANEL_LABEL_STRING, APPLY_BT,
		PANEL_NOTIFY_PROC, cat_apply_hdlr,
		0);
	return;
}
/*
 * Notify callback function for `cat_list'.
 *
 */
int
cat_list_hdlr(item, string, client_data, op, event)
	Panel_item	item;
	char		*string;
	Xv_opaque	client_data;
	Panel_list_op	op;
	Event		*event;
{
	CAT_INDEX	newcat;
	switch(op) {
	case PANEL_LIST_OP_DESELECT:
	/*
	 * Assume this means that the item selected has been deselected.
	 * Thus, simply set the selected category to INSTB_NOTINUSE
	 */
		Catselected = INSTB_NOTINUSE;
		break;

	case PANEL_LIST_OP_SELECT:

	/*
	 * Get the string corresponding to the item selected
	 */
	/*
	 * Set the selected category to the index corresponding to it
	 */
		if((newcat = find_cat(string)) == INSTB_NOTINUSE) {
#ifdef DEBUG
			fprintf(Outfile, "Category %s in displayed list, not in category list\n", string);
#endif DEBUG
			dump_cat_list();
			newcat = INSTB_NOTINUSE;
			break;
		}
		if (newcat > Malloccats) {
#ifdef DEBUG
			fprintf(Outfile, "Category %d is out of range\n",
		    	    newcat);
#endif DEBUG
			newcat = INSTB_NOTINUSE;
			dump_cat_list();
			break;
			
		}
		/*
		 * Set the selected category.
		 * Don't change categories yet. Wait for the apply button to be
		 * pushed
		 */
		Catselected = newcat;
	
		break;

	case PANEL_LIST_OP_VALIDATE:
		/* Doesn't apply */
		break;

	case PANEL_LIST_OP_DELETE:
		/* Doesn't apply */
		break;
	}
	return XV_OK;
}

/*
 * Notify callback function for `cat_apply_bt'.
 *
 * If SELECT is pressed on this button, then we must switch categories
 * to the category selected in the scrolling list
 *
 * 2. Take away the "show" attribute of the popup
 * 3. If it is not the same as the current Curcat, call
 * change_cat to change the Curcat.
 */
void
cat_apply_hdlr(item, event)
	Panel_item	item;
	Event		*event;
{
	/*
	 * Only act on the event if the action is select and the 
	 * button has been released
	 */
	if ((event_action(event) == ACTION_SELECT) && event_is_up(event)) {

		/* Undisplay the popup window if pushpin is out */
		if((int)xv_get(instb_cat_popup->cat_popup,
		    FRAME_CMD_PUSHPIN_IN) == FALSE)
			xv_set(instb_cat_popup->cat_popup, XV_SHOW, FALSE, 0);

		/* Change Curcat */
		if (Catselected != Curcat) {
			xv_set(instb_base->base, FRAME_BUSY, TRUE, 0);
			change_cat(Catselected);
			xv_set(instb_base->base, FRAME_BUSY, FALSE, 0);
		}
	}
	return;
}
/*
 * add_cat_list
 *
 * Adds the current set of categories to the list of categories
 */
add_cat_list()
{

	short i;

	CAT_INDEX	cindex;

	cindex = Catused;
	i = 0;
	while (cindex != INSTB_NOTINUSE) {

		xv_set(instb_cat_popup->cat_list,
		    PANEL_LIST_INSERT, i,
		    PANEL_LIST_STRING, i, Cats[cindex].name,
		    0);
		cindex = Cats[cindex].next;
		i++;
	}
	/*
	 * Set the Current category selected to be the
	 * first category on the list, since this is where the cursor
	 * will go at first
	 */
	Catselected = Catused;
	return(INSTB_OK);
}


/*
 * clear_cat_list()
 *
 * Removes all entries from category list
 */
clear_cat_list()
{

	CAT_INDEX	cindex;

#ifdef DEBUG
	fprintf(Outfile, "Entering clear_cat_list\n");
#endif DEBUG

	cindex = Catused;

	while(cindex != INSTB_NOTINUSE) {

		/*
		 * Because of the way list entry numbering works,
		 * we should always be deleting list entry 0; i.e.,
		 * When entry 0 is deleted, entry 1 becomes entry 0...
		 */
		xv_set(instb_cat_popup->cat_list,
		    PANEL_LIST_DELETE, 0,
		    0);
		cindex = Cats[cindex].next;
	}
}
