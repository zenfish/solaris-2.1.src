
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
 * instb_genprop_pu.c
 *
 * Code to initialize the general properties popup window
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
 * Initialize an instance of object `genprop_pu'.
 */
void
instb_genprop_pu_objects_initialize(ip, owner)
	instb_genprop_pu_objects	*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_genprop_pu_objects_initialize\n");
#endif DEBUG
	instb_genprop_pu_create(ip, owner);
	instb_genprop_pu_cntrl_create(ip, ip->genprop_pu);
	instb_genprop_pu_tool_version_create(ip,
	    ip->genprop_cntrl);
	instb_genprop_pu_drctry_cur_create(ip,
	    ip->genprop_cntrl);
	return;
}

/*
 * Create object `genprop_pu' in the specified instance.
 */
void
instb_genprop_pu_create(ip, owner)
	instb_genprop_pu_objects	*ip;
	Xv_opaque	owner;
{
	
	ip->genprop_pu = xv_create(owner, FRAME_CMD,
		XV_WIDTH, 480,
		XV_HEIGHT, 403,
		XV_LABEL, GENPROP_TITLE,
		XV_SHOW, FALSE,
		FRAME_SHOW_FOOTER, FALSE,
		FRAME_SHOW_RESIZE_CORNER, FALSE,
		FRAME_CMD_PUSHPIN_IN, FALSE,
		0);
	xv_set(ip->genprop_pu, XV_SHOW, FALSE, 0);
	return;
}

/*
 * Create object `genprop_cntrl' in the specified instance.
 */
void
instb_genprop_pu_cntrl_create(ip, owner)
	instb_genprop_pu_objects	*ip;
	Xv_opaque	owner;
{
	
	ip->genprop_cntrl = xv_create(owner, PANEL,
		XV_X, 0,
		XV_Y, 0,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		WIN_BORDER, FALSE,
		0);
	return;
}

/*
 * Create object `tool_version' in the specified instance.
 */
void
instb_genprop_pu_tool_version_create(ip, owner)
	instb_genprop_pu_objects	*ip;
	Xv_opaque	owner;
{
	
	ip->tool_version = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 40,
		XV_WIDTH, 129,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, VERSION_TEXT,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 50,
		PANEL_VALUE, Instb_version,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}
/*
 * Create object `drctry_cur' in the specified instance.
 */
void
instb_genprop_pu_drctry_cur_create(ip, owner)
	instb_genprop_pu_objects	*ip;
	Xv_opaque	owner;
{
	
	ip->drctry_cur = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 80,
		XV_WIDTH, 254,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, DEFAULTCADSTRING,
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 1024,
		PANEL_READ_ONLY, TRUE,
		0);
}

