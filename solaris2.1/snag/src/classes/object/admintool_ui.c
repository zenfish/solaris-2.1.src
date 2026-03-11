/*
 * admintool_ui.c - User interface object initialization functions.
 * Modified 16 Oct 91 by Paul Sawyer - add icon masks, fix button names & widths
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/termsw.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <xview/xv_xrect.h>
/* #include <gcm.h> */
#include "admintool_ui.h"
#include "cl_object_parms.h"
#include "cl_object_errs.h"
#include "cl_object_impl.h"

#define METHOD_NAME OBJ_ADMINTOOL_UI_MTHD

/*
 * Initialize an instance of object `basewin'.
 */
admintool_basewin_objects *
admintool_basewin_objects_initialize(ip, owner)
	admintool_basewin_objects	*ip;
	Xv_opaque	owner;
{
if (!ip && !(ip = (admintool_basewin_objects *) 
	calloc(1, sizeof (admintool_basewin_objects))))
		return (admintool_basewin_objects *) NULL;
if (!ip->basewin)
	ip->basewin = admintool_basewin_basewin_create(ip, owner);
if (!ip->admintool_control)
	ip->admintool_control = 
		admintool_basewin_admintool_control_create(ip, ip->basewin);
if (!ip->toollist)
	ip->toollist = 
		admintool_basewin_toollist_create(ip, ip->admintool_control);
if (!ip->run_button)
	ip->run_button = 
		admintool_basewin_run_button_create(ip, ip->admintool_control);
if (!ip->getinfo_button)
	ip->getinfo_button = 
	    admintool_basewin_getinfo_button_create(ip, ip->admintool_control);
if (!ip->help_button)
	ip->help_button = 
	    admintool_basewin_help_button_create(ip, ip->admintool_control);
if (!ip->comment_button)
	ip->comment_button = 
	    admintool_basewin_comment_button_create(ip, ip->admintool_control);
return ip;
}

/*
 * Create object `basewin' in the specified instance.

 */
Xv_opaque
admintool_basewin_basewin_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
Xv_opaque		obj;
Xv_opaque		basewin_image;
Xv_opaque		basewin_image_mask;

static unsigned short	basewin_bits[] = {
#include "admintool.mono.icon"
	};
static unsigned short	basewin_mask_bits[] = {
#include "admintool.mask.icon"
	};
	
	basewin_image = xv_create(XV_NULL, SERVER_IMAGE,
		SERVER_IMAGE_BITS, basewin_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 64,
		XV_HEIGHT, 64,
		NULL);
	basewin_image_mask = xv_create(XV_NULL, SERVER_IMAGE,
		SERVER_IMAGE_BITS, basewin_mask_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 64,
		XV_HEIGHT, 64,
		NULL);
	obj = xv_create(owner, FRAME,
		XV_KEY_DATA, INSTANCE, ip,
		XV_WIDTH, 404,
		XV_HEIGHT, 210,
		XV_X, 50,
		XV_Y, 50,
		XV_LABEL, "Distributed Systems Manager (DSM)",
		FRAME_CLOSED, FALSE,
		FRAME_SHOW_FOOTER, TRUE,
		FRAME_SHOW_RESIZE_CORNER, FALSE,
		FRAME_ICON, xv_create(XV_NULL, ICON,
			ICON_IMAGE,      basewin_image,
			ICON_MASK_IMAGE, basewin_image_mask,
			NULL),
		NULL);
	return obj;
}

/*
 * Create object `admintool_control' in the specified instance.

 */
Xv_opaque
admintool_basewin_admintool_control_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	Xv_opaque	obj;
	
	obj = xv_create(owner, PANEL,
		XV_KEY_DATA, INSTANCE, ip,
		XV_HELP_DATA, "admintool:admintool_control",
		XV_X, 0,
		XV_Y, 0,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		WIN_BORDER, FALSE,
		NULL);
	return obj;
}

/*
 * Create object `toollist' in the specified instance.

 */
Xv_opaque
admintool_basewin_toollist_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	extern int		toollist_notify();
	Xv_opaque	obj;
	
	obj = xv_create(owner, PANEL_LIST,
		XV_KEY_DATA, INSTANCE, ip,
		XV_HELP_DATA, "admintool:toollist",
		XV_X, 56,
		XV_Y, 30,
		PANEL_LIST_WIDTH, 300,
		XV_HEIGHT, 127,
		PANEL_LABEL_STRING, "Select One:",
		PANEL_LAYOUT, PANEL_VERTICAL,
		PANEL_LIST_DISPLAY_ROWS, 5,
		PANEL_READ_ONLY, TRUE,
		PANEL_CHOOSE_ONE, TRUE,
		PANEL_CHOOSE_NONE, FALSE,
		PANEL_NOTIFY_PROC, toollist_notify,
		NULL);
	return obj;
}

/*
 * Create object `run_button' in the specified instance.

 */
Xv_opaque
admintool_basewin_run_button_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	extern void		usetool_button_notify();
	Xv_opaque	obj;
	
	obj = xv_create(owner, PANEL_BUTTON,
		XV_KEY_DATA, INSTANCE, ip,
		XV_HELP_DATA, "admintool:run_button",
		XV_X, 56,
		XV_Y, 180,
		PANEL_LABEL_WIDTH, 72,
		PANEL_LABEL_STRING, "    Open...",
		PANEL_NOTIFY_PROC, usetool_button_notify,
		NULL);
	return obj;
}

/*
 * Create object `getinfo_button' in the specified instance.

 */
Xv_opaque
admintool_basewin_getinfo_button_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	extern void		getinfo_button_notify();
	Xv_opaque	obj;
	
	obj = xv_create(owner, PANEL_BUTTON,
		XV_KEY_DATA, INSTANCE, ip,
		XV_HELP_DATA, "admintool:getinfo_button",
		XV_X, 164,
		XV_Y, 180,
		PANEL_LABEL_WIDTH, 72,
		PANEL_LABEL_STRING, "Tell About...",
		PANEL_NOTIFY_PROC, getinfo_button_notify,
		NULL);
	return obj;
}

/*
 * Create object `help_button' in the specified instance.

 */
Xv_opaque
admintool_basewin_help_button_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	extern void		help_button_notify();
	Xv_opaque	obj;
	
	obj = xv_create(owner, PANEL_BUTTON,
		XV_KEY_DATA, INSTANCE, ip,
		XV_HELP_DATA, "admintool:help_button",
		XV_X, 272,
		XV_Y, 180,
		PANEL_LABEL_WIDTH, 72,
		PANEL_LABEL_STRING, "     Help",
		PANEL_NOTIFY_PROC, help_button_notify,
		NULL);
	return obj;
}

/*
 * Create object `help_button' in the specified instance.

 */
Xv_opaque
admintool_basewin_comment_button_create(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	extern void		comment_button_notify();
	Xv_opaque	obj;
	
	obj = xv_create(owner, PANEL_BUTTON,
		XV_KEY_DATA, INSTANCE, ip,
		XV_HELP_DATA, "admintool:comment_button",
		XV_X, 300,
		XV_Y, 10,
		PANEL_LABEL_STRING, "Comment",
		PANEL_NOTIFY_PROC, comment_button_notify,
		NULL);
	return obj;
}
