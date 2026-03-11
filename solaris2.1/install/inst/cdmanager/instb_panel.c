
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
 * instb_panel.c - Code for handling panel items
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
#include <xview/frame.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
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

/*
 * Create object `prop_menu' in the specified instance.
 */
Xv_opaque
instb_prop_menu_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	extern void	prop_item_hdlr();
	Xv_opaque	obj;
	
	ip->prop_menu = (Xv_opaque) xv_create(owner, MENU_COMMAND_MENU, 0);

	/*
	 * Need to add each item separately, because will often
	 * need to set some of the items as inactive
	 */
	ip->prop_menu_genitem = (Xv_opaque) xv_create(NULL, MENUITEM,
	    MENU_STRING, GENAPP_PROP,
	    MENU_NOTIFY_PROC, prop_item_hdlr,
	    0);
	ip->prop_menu_curappitem = (Xv_opaque) xv_create(NULL, MENUITEM,
	    MENU_STRING, CURAPP_PROP,
	/*
	 * Set this menu item to inactive until an application is selected
	 */
	    MENU_INACTIVE, TRUE,
	    MENU_NOTIFY_PROC, prop_item_hdlr,
	    0);
	xv_set(ip->prop_menu,
	    MENU_APPEND_ITEM, ip->prop_menu_genitem,
	    MENU_APPEND_ITEM, ip->prop_menu_curappitem,
	    MENU_DEFAULT, 1,
	    0);
	return(ip->prop_menu);
}

/*
 * Create object `drctry_menu' in the specified instance.
 */
Xv_opaque
instb_drctry_menu_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	extern Menu_item	drctry_menu_hdlr();
	char i;
	
	ip->drctry_menu = xv_create(owner, MENU_COMMAND_MENU,
		MENU_GEN_PROC, drctry_menu_hdlr,
		0);
	
	for(i = 0; i < NUMDIR; i++) {
		ip->drctry_item[i] = XV_NULL;
	}
	return(ip->drctry_menu);
}

/*
 * Create object `mncntrl' in the specified instance.
 */
void
instb_base_mncntrl_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	Xv_opaque	obj;
	
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_mncntrl_create\n");
#endif DEBUG
	ip->mncntrl = xv_create(owner, PANEL,
		XV_X, 0,
		XV_Y, 0,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, 92,
		WIN_BORDER, FALSE,
		0);
	return;
}

/*
 * Create object `app_opt_bt' in the specified instance.
 */
void
instb_base_app_opt_bt_create(ip, owner)
	instb_base_objects	*ip;
	Xv_opaque	owner;
{
	Xv_opaque	obj;
	
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_app_opt_create\n");
#endif DEBUG
	ip->app_opt_bt = xv_create(owner, PANEL_BUTTON,
		XV_X, 8,
		XV_Y, 20,
		XV_WIDTH, 80,
		XV_HEIGHT, 20,
		PANEL_LABEL_STRING, OPTIONS_BT,
		PANEL_ITEM_MENU, instb_app_menu_create(instb_app_menus, NULL),
		0);
	return;
}

/*
 * Create object `prop_bt' in the specified instance.
 */
void
instb_base_prop_bt_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	Xv_opaque	obj;
	
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_prop_bt_create\n");
#endif DEBUG
	ip->prop_bt = xv_create(owner, PANEL_BUTTON,
		XV_X, 114,
		XV_Y, 20,
		XV_WIDTH, 94,
		XV_HEIGHT, 20,
		PANEL_LABEL_STRING, PROP_BT,
		PANEL_ITEM_MENU, instb_prop_menu_create(ip, NULL),
		0);
	return;
}

/*
 * Create object `cat_bt' in the specified instance.
 */
void
instb_base_cat_bt_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	extern void		cat_bt_hdlr();
	Xv_opaque	obj;
	
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_cat_bt_create\n");
#endif DEBUG
	ip->cat_bt = xv_create(owner, PANEL_BUTTON,
		XV_X, 236,
		XV_Y, 20,
		XV_WIDTH, 91,
		XV_HEIGHT, 20,
		PANEL_LABEL_STRING, CATEGORY_BT,
		PANEL_NOTIFY_PROC, cat_bt_hdlr,
		0);
	return;
}

/*
 * Create object `drctry_bt' in the specified instance.
 */
void
instb_base_drctry_bt_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	Xv_opaque	obj;
	
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_drctry_bt_create\n");
#endif DEBUG
	ip->drctry_bt = xv_create(owner, PANEL_BUTTON,
		XV_X, 352,
		XV_Y, 20,
		XV_WIDTH, 60,
		XV_HEIGHT, 20,
		PANEL_LABEL_STRING, GOTO_BT,
		PANEL_ITEM_MENU, instb_drctry_menu_create(ip, NULL),
		0);
	return;
}

/*
 * Create object `drctry_text' in the specified instance.
 */
void
instb_base_drctry_text_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_drctry_textcreate\n");
#endif DEBUG
	
	ip->drctry_text = xv_create(owner, PANEL_TEXT,
		XV_X, 416,
		XV_Y, 24,
		XV_WIDTH, 203,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, DIRECTORY_FIELD,
		PANEL_VALUE_X, 491,
		PANEL_VALUE_Y, 24,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 16,
		PANEL_VALUE_STORED_LENGTH, 1024,
		PANEL_NOTIFY_LEVEL, PANEL_NONE,
		PANEL_READ_ONLY, FALSE,
		0);
	return;
}

/*
 * Create object `curcat_msg' in the specified instance.
 */
void
instb_base_curcat_msg_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_curcat_msg_create\n");
#endif DEBUG
	
	ip->curcat_msg = xv_create(owner, PANEL_TEXT,
		XV_X, 24,
		XV_Y, 68,
		XV_HEIGHT, 13,
		PANEL_LABEL_STRING, DEFAULTCURCATMSG,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 30,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}
/*
 * Create object `app_msg' in the specified instance.
 */
void
instb_base_app_msg_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_app_msg_create\n");
#endif DEBUG
	
	ip->app_msg = xv_create(owner, PANEL_TEXT,
		XV_X, 430,
		XV_Y, 68,
		XV_HEIGHT, 13,
		PANEL_LABEL_STRING, DEFAULTAPPMSG,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 5,
		PANEL_VALUE_STORED_LENGTH, 5,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}

/*
 * Create object `curdrctry_msg' in the specified instance.
 */
void
instb_base_curdrctry_msg_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_base_curdrctry_msg_create\n");
#endif DEBUG
	ip->curdrctry_msg = xv_create(owner, PANEL_TEXT,
		XV_X, 24,
		XV_Y, 50,
		XV_HEIGHT, 13,
		PANEL_LABEL_STRING, DEFAULTCADSTRING,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 50,
		PANEL_VALUE_STORED_LENGTH, 1024,
		PANEL_READ_ONLY, TRUE,
		0);
	
	return;
}

/*
 * Menu handler for `prop_menu'.
 *
 * Check which item has been selected.
 * If GENAPP_PROP has been selected, display the general properties pop-up
 * If CURAPP_PROP has been selected, display the current application pop-up
 * To do this, set XV_SHOW to TRUE for frame
 */
void
prop_item_hdlr(menu, item)
	Menu		menu;
	Menu_item	item;
{
	char *menu_choice = (char *) xv_get(item, MENU_STRING);

	if(strcmp(menu_choice, CURAPP_PROP) == 0) {
		xv_set(instb_curapp_pu->curapp_pu, XV_SHOW, TRUE, 0);
	}
	else {
		xv_set(instb_genprop_pu->genprop_pu, XV_SHOW, TRUE, 0);
	}
	clear_error();
}
/*
 * Menu handler for `Properties' on application menu
 *
 * CURAPP_PROP has been selected, display the current application pop-up
 * To do this, set XV_SHOW to TRUE for frame
 */
app_prop_hdlr(menu, item)
	Menu		menu;
	Menu_item	item;
{
	xv_set(instb_curapp_pu->curapp_pu, XV_SHOW, TRUE, 0);
	clear_error();
}

/*
 * Menu handler for `drctry_menu (listed)'.
 */
Menu
drctry_menu_hdlr(item, op)
	Menu	item;
	Menu_generate	op;
{
	extern instb_base_objects *instb_base;
	char textdir[MAXPATHLEN + 1];
	char *textptr;
	BOOLEAN	unselectable;
	Menu_item itemno;
	int i, j;
	
	switch (op) {
	case MENU_DISPLAY:
/*
 * Get the latest application directory from the drctry_text field 
 */
		textptr = (char *) xv_get(instb_base->drctry_text, PANEL_VALUE);
		strcpy(textdir, textptr);
		
		if(getfield(Printdir, textdir, 0, INSTB_BLANK,
		    MAXPATHLEN) < 0) {
			Printdir[0] = NULL;
		}
		
		if(Printdir[0] == NULL) {
			unselectable = TRUE;
			strcpy(Printdir, LASTSTRING);
		}
		else {
			unselectable = FALSE;

		}
		if (instb_base->drctry_item[0] == XV_NULL) {
			instb_base->drctry_item[0] =
			    (Menu_item) xv_create(NULL, MENUITEM,
			    MENU_STRING, Printdir,
			    MENU_INACTIVE, unselectable,
			    0);
			xv_set(instb_base->drctry_menu,
			    MENU_APPEND_ITEM, instb_base->drctry_item[0],
	    		    MENU_DEFAULT, 1,
			    0);
		}
		else {
			xv_set(instb_base->drctry_item[0],
			    MENU_STRING, Printdir,
			    MENU_INACTIVE, unselectable,
			    0);
		}
/*
 * Now display 2 of the last 3 cads
 */
		j = 1;
		for(i = 0; i < NUMDIR; i++) {
			if (strlen(&(Prevcads[i][0])) != 0 &&
			    strcmp(&(Prevcads[i][0]), Printdir) != 0) {
			
				if(instb_base->drctry_item[j] == XV_NULL)  {
					instb_base->drctry_item[j] =
					    (Menu_item) xv_create(NULL,
					    MENUITEM,
					    MENU_STRING, &(Prevcads[i][0]),
					    MENU_INACTIVE, FALSE,
					    0);
					xv_set(instb_base->drctry_menu,
			    		    MENU_APPEND_ITEM,
					    instb_base->drctry_item[j],
					    0);
				}
				else  
					xv_set(instb_base->drctry_item[j],
					    MENU_STRING, &(Prevcads[i][0]),
					    MENU_INACTIVE, FALSE,
					    0);
				j++;
				if (j >= NUMDIR)
					break;
			}
		}
		for (; j < NUMDIR; j++) {
			if(instb_base->drctry_item[j])  {
				xv_destroy(instb_base->drctry_item[j]);
				instb_base->drctry_item[j] = XV_NULL;
			}
		}
		clear_error();
		break;
		
	case MENU_DISPLAY_DONE:
		break;

	case MENU_NOTIFY:
/*
 * Determine the item selected.
 */
		itemno = (int) xv_get(item, MENU_SELECTED_ITEM);
		textptr = (char *) xv_get(itemno, MENU_STRING);
		/*
		 * Just in case, check for NULL string
		 */
		if(strlen(textptr) != 0) {
			/*
			 * Call change_cad to change
			 * the current directory to the new directory
			 */
			xv_set(instb_base->base, FRAME_BUSY, TRUE, 0);
			change_cad(textptr);
			xv_set(instb_base->base, FRAME_BUSY, FALSE, 0);
		}
		break;

	case MENU_NOTIFY_DONE:
		break;
	}
	return(instb_base->drctry_menu);
}

/*
 * Notify callback function for `cat_bt'.
 *
 */
void
cat_bt_hdlr(item, event)
	Panel_item	item;
	Event		*event;
{
/*
 * If the event that occurred is "SELECT", then display the
 * popup window containing the category list
 */
	if ((event_action(event) == ACTION_SELECT) && event_is_up(event)) {

		/* Display the popup window if pushpin is out */
		xv_set(instb_cat_popup->cat_popup, XV_SHOW, TRUE, 0);
	}
	clear_error();
	return;

/* Ignore any other events */
}

/* Displays the message about the cad */
disp_cadmsg()
{

	xv_set(instb_base->curdrctry_msg, PANEL_VALUE, Cad, 0);
	xv_set(instb_genprop_pu->drctry_cur, PANEL_VALUE, Cad, 0);
}
/* displays the message about the curcat and its applications*/
disp_curcatmsg()
{

	char numapps[10];

        xv_set(instb_base->curcat_msg, PANEL_VALUE, Cats[Curcat].name, 0);
	sprintf(numapps, "%d", Cats[Curcat].numapps);
        xv_set(instb_base->app_msg, PANEL_VALUE, numapps, 0);
}
