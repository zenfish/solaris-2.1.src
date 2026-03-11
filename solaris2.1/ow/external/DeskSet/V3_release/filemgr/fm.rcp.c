#ifndef lint
static char sccsid[]="@(#)fm.rcp.c	4.5 16 Jul 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <errno.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>

#include "fm.h"
#include "fm.extern.h"
#include "ds_popup.h"

static Frame Popup_frame;    /* Command popup window */
static Panel_item Source;    /* Text field */
static Panel_item Source_mc;    /* Text field */
static Panel_item Destination;    /* Destination text field */
static Panel_item Destination_mc;  /* Destination text field */

static char *Label[4] ;         /* Panel item labels */
static int i, maximum_len, Value_col;

static int done_copy_popup P(()) ;

static void proceed_button P((Panel_item, Event *)) ;


/*ARGSUSED*/
static void
proceed_button(pi, event)
Panel_item pi ;
Event *event ;
{
  char *source, *source_mc, *target, *target_mc ;
  char buffer[MAXPATHLEN*2+20], sname[MAXPATHLEN], tname[MAXPATHLEN] ;
  FILE *fp;      /* XXX Remove when rcp bug fixed */

  PANEL_PRESSED(pi, event) ;	/* for usability studies */

  if ((source = (char *) xv_get(Source, PANEL_VALUE)) &&
      (target = (char *) xv_get(Destination, PANEL_VALUE)))
  {
    source_mc = (char *) xv_get(Source_mc, PANEL_VALUE);
    if (EQUAL(source_mc, (char *) Fm.hostname) || isempty((WCHAR *) source_mc))
      source_mc = NULL ;
    if (source_mc) SPRINTF(sname, "%s:%s", source_mc, source) ;
    else           STRCPY(sname, source) ;

    target_mc = (char *) xv_get(Destination_mc, PANEL_VALUE);
    if (EQUAL(target_mc, (char *) Fm.hostname) || isempty((WCHAR *) target_mc))
      target_mc = NULL ;
    if (target_mc) SPRINTF(tname, "%s:%s", target_mc, target) ;
    else           STRCPY(tname, target) ;

    SPRINTF(buffer, "rcp %s %s > %s 2>&1", sname, tname, Fm.err_file) ;

    (void) fm_run_str(buffer, TRUE) ;
    buffer[0] = 0;
    if ((fp = fopen(Fm.err_file,"r")) != NULL)
    {
      if (fgets(buffer, 80, fp))
        fm_msg(TRUE, buffer);
      FCLOSE(fp);
    }

    /* Take popup down if no errors and not pinned */
    if (buffer[0] == NULL)
      {
	if (!xv_get(Popup_frame, FRAME_CMD_PUSHPIN_IN))
	  done_copy_popup();
	fm_msg(TRUE, "");
      }
  }
}


/*ARGSUSED*/
void
fm_remote_transfer(m, mi)
Menu m ;
Menu_item mi ;
{
  static done_copy_popup();
  char buffer[4096];
  Panel panel;
  Panel_item Copy_button;
  int len;

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  if (Popup_frame)
  {
    XV_SET(Popup_frame, XV_SHOW, TRUE, 0);
    return;
  }

  if ((Popup_frame = xv_create(Fm.frame[Fm.curr_wno], FRAME_CMD,
    XV_LABEL,  LGET("File Manager: Remote Copy"),
    WIN_IS_CLIENT_PANE,
    FRAME_SHOW_LABEL, TRUE,
    FRAME_DONE_PROC, done_copy_popup,
    FRAME_CMD_PUSHPIN_IN, TRUE,
    FRAME_NO_CONFIRM, TRUE, 0)) == NULL)
  {
    fm_msg(TRUE, Fm.msg[XV_CREATE_ERROR]);
    return;
  }

  if ((panel = xv_get(Popup_frame, FRAME_CMD_PANEL, 0)) == NULL)
  {
    xv_destroy_safe(Popup_frame);
    fm_msg(TRUE, EGET("Unable to get rcp command panel")) ;
    return;
  }

  XV_SET(panel, XV_HELP_DATA, "filemgr:Rcp_Panel", 
		WIN_CMS, Fm.cmd_cms, 0) ;

  buffer[0] = NULL;
  get_selections(ALL_WINDOWS, buffer, FALSE) ;

  if (Label[0] == NULL)
    {
      Label[0]  = LGET("Source Machine:");
      Label[1]  = LGET("Source Path:");
      Label[2]  = LGET("Destination Machine:");
      Label[3]  = LGET("Destination Path:");
    }

  maximum_len = strlen(Label[0]);
  for (i = 1; i <= 3; i++)
    {
      len = strlen(Label[i]);
      if (len > maximum_len)
	maximum_len = strlen(Label[i]);
    }
  Value_col = maximum_len + 2;

  Source_mc = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING, 	Label[0],
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE, 		( *buffer ? (char *)Fm.hostname : "" ),
    PANEL_VALUE_DISPLAY_LENGTH, 30,
    PANEL_VALUE_STORED_LENGTH, 	MAXHOSTNAMELEN,
    PANEL_ITEM_Y, 		xv_row(panel, 0),
    PANEL_VALUE_X, 		xv_col(panel, Value_col),
    XV_HELP_DATA,  		"filemgr:Rcp_Source",
    0);
  Source = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING,  	Label[1],
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE, 		buffer,
    PANEL_VALUE_DISPLAY_LENGTH, 30,
    PANEL_VALUE_STORED_LENGTH, 	255,
    PANEL_ITEM_Y, 		xv_row(panel, 1),
    PANEL_VALUE_X, 		xv_col(panel, Value_col),
    XV_HELP_DATA,  		"filemgr:Rcp_Source",
    0);
  Destination_mc = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING,  	Label[2],
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 30,
    PANEL_VALUE_STORED_LENGTH, 	MAXHOSTNAMELEN,
    PANEL_ITEM_Y, 		xv_row(panel, 2),
    PANEL_VALUE_X, 		xv_col(panel, Value_col),
    XV_HELP_DATA,  		"filemgr:Rcp_Destination",
    0);
  Destination = xv_create(panel, PANEL_TEXT,
    PANEL_LABEL_STRING,  	Label[3],
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 30,
    PANEL_VALUE_STORED_LENGTH, 	255,
    PANEL_ITEM_Y, 		xv_row(panel, 3),
    PANEL_VALUE_X, 		xv_col(panel, Value_col),
    XV_HELP_DATA,  		"filemgr:Rcp_Destination",
    0);
  Copy_button = xv_create(panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  	LGET("Copy"),
    PANEL_NOTIFY_PROC, 		proceed_button,
    PANEL_ITEM_Y, 		xv_row(panel, 4),
    XV_HELP_DATA,  		"filemgr:Rcp_Copy",
    0);

  window_fit(panel);
  window_fit(Popup_frame);
  ds_center_items(panel, 4, Copy_button, NULL);
  ds_position_popup(Fm.frame[0], Popup_frame, DS_POPUP_RIGHT);
  XV_SET(Popup_frame, XV_SHOW, TRUE, 0);
}


static int
done_copy_popup()
{
  xv_destroy_safe(Popup_frame),
  Popup_frame = NULL;
}
