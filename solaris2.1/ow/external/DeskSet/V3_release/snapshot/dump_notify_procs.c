#ifndef lint
static char     sccsid[] = "@(#)dump_notify_procs.c 1.4 87/05/17 Copyr 1985 Sun Micro";
#endif

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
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
	NASA FAR Supplement. */

#include	"snapshot.h"
#include	<xview/notice.h>
#include	<xview/xview.h>
#include	<X11/Xlib.h>

/*
**	Rect to be dumped
*/
Rect	box;

void
dumpscreen()
{
    struct stat stat_buf;
    Rect	*tmp_rect = (Rect *) xv_get(root_frame, WIN_RECT);
    Rect	root_rect;
    Fullscreen	view_fullscreen;
    
    root_rect = *tmp_rect;

    message(" ");

    if (change_dir() == -1)
        return;
    if ((stat(panel_get_value(snap_filename_item), &stat_buf) == 0) &&
    		!(confirm("File already exists, confirm overwrite."))) {
	message(" Snap aborted.");
        return;	
    }   
      
    if (panel_get_value(snap_hide_window_item)) 
      {
	message("Be right back...");
	xv_set(snapshot_frame, XV_SHOW, FALSE, 0);
      } 
    message("Copying Screen...");

    xv_set(XV_SERVER_FROM_WINDOW(snapshot_frame),SERVER_SYNC,FALSE,0);

    view_fullscreen = xv_create(0, FULLSCREEN, 
				FULLSCREEN_GRAB_SERVER, TRUE,
				FULLSCREEN_GRAB_POINTER, FALSE,
				FULLSCREEN_GRAB_KEYBOARD, FALSE,
				0);

    rect_construct(&box, 0, 0, root_rect.r_width, root_rect.r_height);

    /* make a copy of the screen (happens quickly) */

    dump_pr = mem_create(box.r_width, box.r_height,
			 xv_get(root_frame, WIN_DEPTH));
    if (dump_pr == NULL) {
        xv_destroy(view_fullscreen);
	if (panel_get_value(snap_hide_window_item))
	  {
	    xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	  }
	message("Out of memory!");
	return;
    }

    xv_destroy(view_fullscreen);

    if (snapshot_delay > 0)
        start_timer();
    else
	copyrect();
}

void
dumpwindow(item, event)
     Panel_item item;
     Event *event;
{
  struct stat	stat_buf;
  int		toolnum, winfd, x, y;
  char		win_name[MAXPATHLEN];
  int		alert_result;
  Fullscreen	view_fullscreen;
  XID		snap_xid;
  XID		child;
  XID             frame_xid;
  XEvent          *press_event ;
  XWindowAttributes	xwin_attr;
  extern	Xv_opaque	xv_default_display;
  Inputmask   inmask;
  Rect	*tmp_rect = (Rect *) xv_get(root_frame, WIN_SCREEN_RECT);

  message("SELECT - Select Window.  ADJUST or MENU - Cancel.");

  if (change_dir() == -1)
    return;

  if ((stat(xv_get(snap_filename_item, PANEL_VALUE), &stat_buf) == 0) &&
      !(confirm("File already exists, confirm overwrite.")))
    {
      message("Snap aborted.");
      return;	
    }   

  xv_set(XV_SERVER_FROM_WINDOW(snapshot_frame),SERVER_SYNC,FALSE,0);
  XFlush(xv_default_display);

  win_setinputcodebit(&inmask, MS_LEFT);
  win_setinputcodebit(&inmask, MS_MIDDLE);
  win_setinputcodebit(&inmask, MS_RIGHT);
  win_setinputcodebit(&inmask, LOC_MOVE);
	
  view_fullscreen = xv_create(snapshot_frame, FULLSCREEN,
			      WIN_CONSUME_EVENTS, 
			          WIN_MOUSE_BUTTONS, LOC_MOVE, 0,
			      0);

  while (xv_input_readevent(snapshot_frame, event, TRUE, TRUE, &inmask) != -1)
    {
      if (event_id(event) == MS_LEFT)
	break;
      else if (event_id(event) == MS_RIGHT || 
	       event_id(event) == MS_MIDDLE) 
	{
	  xv_destroy(view_fullscreen);	  
	  message("Screen Capture Cancelled.");
	  return;
	}
    }

  win_translate_xy(snapshot_frame, root_frame, 
		   event_x(event), event_y(event), &x, &y);

  snap_xid = win_pointer_under(root_frame, x, y);
	
  if (snap_xid)
    {
      if (xv_get(snap_hide_window_item, PANEL_VALUE))
	{
	  message("Be right back...");
	  xv_set(snapshot_frame, XV_SHOW, FALSE, 0);
	}

      /*
       **	Lock screen during copy
       */

      XGetWindowAttributes(xv_default_display, snap_xid, &xwin_attr);

      /* translate from the parent coordinate space to the 
	 screen coordinate space */
      XTranslateCoordinates(xv_default_display, snap_xid, xv_get(root_frame, XV_XID), 0, 0, &x, &y, &child);
      /* if window is partially off the screen, get what's on the screen */
      if (x < 0)
	{
	  xwin_attr.width += x;
	  x = 0;
	}

      if (y < 0)
	{
	  xwin_attr.height += y;
	  y = 0;
	}
      if (xwin_attr.width > (*tmp_rect).r_width - x)
	{
	  xwin_attr.width = (*tmp_rect).r_width - x;
	}
      
      if (xwin_attr.height > (*tmp_rect).r_height - y)
	{
	  xwin_attr.height = (*tmp_rect).r_height - y;
	}
      box.r_left = x;
      box.r_top = y;
      box.r_width = xwin_attr.width;
      box.r_height = xwin_attr.height;

      dump_pr = mem_create(box.r_width, box.r_height,
			   xv_get(root_frame, WIN_DEPTH));
      
      if(dump_pr == NULL)
	{
	  xv_destroy(view_fullscreen);
	  if (panel_get_value(snap_hide_window_item))
	    {
	      xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	    }
	  message("Out of memory!");
	  return;
	}
      
      xv_destroy(view_fullscreen);
      
      if (snapshot_delay > 0)
	start_timer();
      else 
	{
	  copyrect();
	}
    }
  else
    {
      xv_destroy(view_fullscreen);
      if (panel_get_value(snap_hide_window_item))
	{
	  xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	}
      message(" No window under mouse.");
    }
}

void
dumprect(item, event)
     Panel_item item;
     Event *event;
{
  int		button_down = 0, grasp;
  struct stat 	stat_buf;
  int		alert_result;
  Fullscreen	view_fullscreen;
  int		x_offset, y_offset;
  int		x, y;
  Inputmask     inmask;
  
  message("SELECT-Position Rectangle. ADJUST-Snap Image. MENU-Cancel.");

  if (change_dir() == -1)
    return;
  
  if ((stat(xv_get(snap_filename_item, PANEL_VALUE), &stat_buf) == 0) &&
      !(confirm("File already exists, confirm overwrite."))) 
    {
      message("Snap aborted.");
      return;	
    }
  
  xv_set(XV_SERVER_FROM_WINDOW(snapshot_frame),SERVER_SYNC,FALSE,0);
  XFlush(xv_default_display);  
  
  win_setinputcodebit(&inmask, MS_LEFT);
  win_setinputcodebit(&inmask, MS_MIDDLE);
  win_setinputcodebit(&inmask, MS_RIGHT);
  win_setinputcodebit(&inmask, LOC_DRAG);
  win_setinputcodebit(&inmask, LOC_MOVEWHILEBUTDOWN);
  
  view_fullscreen = xv_create(snapshot_frame, FULLSCREEN,
			      WIN_CONSUME_EVENTS, 
			      WIN_MOUSE_BUTTONS, LOC_DRAG, 
			      LOC_MOVEWHILEBUTDOWN, 0,
			      FULLSCREEN_GRAB_SERVER, TRUE,
			      FULLSCREEN_GRAB_POINTER, TRUE,
			      FULLSCREEN_GRAB_KEYBOARD, TRUE,
			      WIN_CURSOR, select_cur,
			      0);

  while (xv_input_readevent(snapshot_frame, event, TRUE, TRUE, &inmask) != -1)
    {
      if (event_id(event) != MS_LEFT || win_inputnegevent(event))
	{
	  if (xv_get(snap_hide_window_item, PANEL_VALUE))
	    {
	      xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	    }
	  xv_destroy(view_fullscreen);
	  message("Cancelled.");
	  return;
	}
      break;
    }

  win_translate_xy(snapshot_frame, root_frame, 0, 0, &x_offset, &y_offset);

  x = event_x(event) + x_offset;
  y = event_y(event) + y_offset;
      
  rect_construct(&box, x, y, 0, 0);
      
  drawbox(root_frame, &box);
  button_down = event_id(event);
  grasp = SE;

  while (xv_input_readevent(snapshot_frame, event, TRUE, TRUE, &inmask) != -1)
    {
      /* make the event locations relative to the root frame */
      win_translate_xy(snapshot_frame, root_frame, 0, 0, &x_offset, &y_offset);

      x = event_x(event) + x_offset;
      y = event_y(event) + y_offset;
      
      if (event_id(event) == LOC_MOVEWHILEBUTDOWN && button_down) 
	{
	  dofeedback(x, y, &box, &grasp);
	} 
      else if (event_id(event) == button_down) 
	{
	  if (win_inputnegevent(event))
	    button_down = 0;
	} 
      else if (event_id(event) == MS_LEFT)
	{ 
	  if (!button_down && event_id(event) == MS_LEFT  
	      && event_is_down(event)) 
	    {
	      button_down = event_id(event);
	      grasp = computegrasp(&box, x, y);
	      dofeedback(x, y, &box, &grasp);
	    }
	} 
      else if (event_id(event) == MS_RIGHT) 
	{
	  if (panel_get_value(snap_hide_window_item))
	    {
	      xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	    }
	  else   
	    drawbox(root_frame, &box);
	  xv_destroy(view_fullscreen);
	  if (panel_get_value(snap_hide_window_item))
	    {
	      xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	    }
	  message("Cancelled.");
	  return;
	} 
      else if (event_id(event) == MS_MIDDLE) 
	{
	  break;
	}
    }
  drawbox(root_frame, &box);
  
  dump_pr = mem_create(box.r_width, box.r_height,
		       xv_get(root_frame, WIN_DEPTH));
  if (dump_pr == NULL) 
    {
      if (panel_get_value(snap_hide_window_item))
	{
	  xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	}
      
      xv_destroy(view_fullscreen);
      if (panel_get_value(snap_hide_window_item))
	{
	  xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
	}
      message("Out of memory!");
      xv_destroy(view_fullscreen);
      return;
    }
  
  xv_destroy(view_fullscreen);
  
  if (xv_get(snap_hide_window_item, PANEL_VALUE))
    {
      message("Be back in 8 seconds...");
      xv_set(snapshot_frame, XV_SHOW, FALSE, 0);
    }

  if (snapshot_delay > 0)
    start_timer();
  else 
    copyrect();
}
