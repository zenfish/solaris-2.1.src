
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
 * instb_curapp_pu.c - Current application pop-up window code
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
 * Initialize an instance of object `curapp_pu'.
 */
void
instb_curapp_pu_objects_initialize(ip, owner)
	instb_curapp_pu_objects	*ip;
	Xv_opaque	owner;
{
#ifdef DEBUG
	fprintf(Outfile, "Entering instb_curapp_pu_objects_initialize\n");
#endif DEBUG
	instb_curapp_pu_create(ip, owner);
	instb_curapp_cntrl_create(ip, ip->curapp_pu);
	instb_curapp_name_create(ip, ip->curapp_cntrl);
	instb_curapp_version_create(ip, ip->curapp_cntrl);
	instb_curapp_co_create(ip, ip->curapp_cntrl);
	instb_curapp_arch_create(ip, ip->curapp_cntrl);
	instb_curapp_os_create(ip, ip->curapp_cntrl);
	instb_curapp_demo_text_create(ip, ip->curapp_cntrl);
	return;
}

/*
 * Create object `curapp_pu' in the specified instance.
 */
void
instb_curapp_pu_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_pu = xv_create(owner, FRAME_CMD,
		XV_WIDTH, 480,
		XV_HEIGHT, 403,
		XV_LABEL, CURAPP_PROP_TITLE,
		XV_SHOW, FALSE,
		FRAME_SHOW_FOOTER, FALSE,
		FRAME_SHOW_RESIZE_CORNER, FALSE,
		FRAME_CMD_PUSHPIN_IN, FALSE,
		0);
	xv_set(ip->curapp_pu, XV_SHOW, FALSE, 0);
	return;
}

/*
 * Create object `curapp_cntrl' in the specified instance.
 */
void
instb_curapp_cntrl_create(ip, owner)
	instb_curapp_pu_objects		*ip;
	Xv_opaque	owner;
{
	
	ip->curapp_cntrl = xv_create(owner, PANEL,
		XV_X, 0,
		XV_Y, 0,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		WIN_BORDER, FALSE,
		0);
	return;
}

/*
 * Create object `curapp_name' in the specified instance.
 */
void
instb_curapp_name_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_name = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 40,
		XV_WIDTH, 115,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, NAME_TEXT,
		/* PANEL_VALUE_X, 130, */
		/* PANEL_VALUE_Y, 40, */
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 100,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}

/*
 * Create object `curapp_version' in the specified instance.
 */
void
instb_curapp_version_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_version = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 80,
		XV_WIDTH, 129,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, VERSION_TEXT,
		/* PANEL_VALUE_X, 130, */
		/* PANEL_VALUE_Y, 78, */
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 100,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}

/*
 * Create object `curapp_co' in the specified instance.
 */
void
instb_curapp_co_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_co = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 120,
		XV_WIDTH, 140,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, CO_TEXT,
		/* PANEL_VALUE_X, 130, */
		/* PANEL_VALUE_Y, 118, */
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 100,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}

/*
 * Create object `curapp_arch' in the specified instance.
 */
void
instb_curapp_arch_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_arch = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 160,
		XV_WIDTH, 160,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, ARCH_TEXT,
		/* PANEL_VALUE_X, 130, */
		/* PANEL_VALUE_Y, 154, */
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 30,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}

/*
 * Create object `curapp_os' in the specified instance.
 */
void
instb_curapp_os_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_os = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 200,
		XV_WIDTH, 156,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, OS_TEXT,
		/* PANEL_VALUE_X, 130, */
		/* PANEL_VALUE_Y, 186, */
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 30,
		PANEL_VALUE_STORED_LENGTH, 100,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}

/*
 * Create object `curapp_demo_text' in the specified instance.
 */
void
instb_curapp_demo_text_create(ip, owner)
	instb_curapp_pu_objects *ip;
	Xv_opaque	owner;
{
	
	ip->curapp_demo_text = xv_create(owner, PANEL_TEXT,
		XV_X, 30,
		XV_Y, 240,
		XV_WIDTH, 158,
		XV_HEIGHT, 15,
		PANEL_LABEL_STRING, DEMO_TEXT,
		/* PANEL_VALUE_X, 130, */
		/* PANEL_VALUE_Y, 232, */
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_VALUE_DISPLAY_LENGTH, 3,
		PANEL_VALUE_STORED_LENGTH, 3,
		PANEL_READ_ONLY, TRUE,
		0);
	return;
}
curapp_prop_show()
{

	char archstring[100];
	char len_arch;
	xv_set(instb_curapp_pu->curapp_name, PANEL_VALUE,
	    Apps[Curapp.index].name, 0);
	xv_set(instb_curapp_pu->curapp_version, PANEL_VALUE,
	    Curapp.version, 0);
	xv_set(instb_curapp_pu->curapp_co, PANEL_VALUE,
	    Curapp.company, 0);
	xv_set(instb_curapp_pu->curapp_os, PANEL_VALUE,
	    Curapp.osrequired, 0);
	if (Curapp.runlist[0].name[0] != 0)
		xv_set(instb_curapp_pu->curapp_demo_text, PANEL_VALUE,
		    INSTB_YES, 0);
	else
		xv_set(instb_curapp_pu->curapp_demo_text, PANEL_VALUE,
		    INSTB_NO, 0);
	archstring[0] = NULL; 
	if ((Curapp.arch & INSTB_SUN4) != 0) {
		strcat(archstring, INSTB_SUN4_ARCH);
		strcat(archstring, INSTB_COMMA_STRING);
	}
	if ((Curapp.arch & INSTB_SUN4C) != 0) {
		strcat(archstring, INSTB_SUN4C_ARCH);
		strcat(archstring, INSTB_COMMA_STRING);
	}
	if ((Curapp.arch & INSTB_SUN4M) != 0) {
		strcat(archstring, INSTB_SUN4M_ARCH);
		strcat(archstring, INSTB_COMMA_STRING);
	}
	if ((Curapp.arch & INSTB_SUN3) != 0) {
		strcat(archstring, INSTB_SUN3_ARCH);
		strcat(archstring, INSTB_COMMA_STRING);
	}
	if ((Curapp.arch & INSTB_SUN3X) != 0) {
		strcat(archstring, INSTB_SUN3X_ARCH);
		strcat(archstring, INSTB_COMMA_STRING);
	}
	/* Get rid of last 2 chars  - the excess comma and space */
	if ((len_arch = strlen(archstring)) != 0)
	archstring[len_arch -2] = NULL;
	xv_set(instb_curapp_pu->curapp_arch, PANEL_VALUE,
	    archstring, 0);
}
