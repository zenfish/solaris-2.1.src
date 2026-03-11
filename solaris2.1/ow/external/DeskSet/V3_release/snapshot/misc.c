#ifndef lint
static char     sccsid[] = "@(#)misc.c 1.5 86/08/12 Copyr 1985 Sun Micro";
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

#include	<xview/window_hs.h>
#include	<xview/xview.h>
#include	<X11/Xlib.h>
#include        <errno.h>
#include	"snapshot.h"

static  short	hide_application = 0;
static  short	timer_in_progress = 0;
static  short	stay_up_flag = FALSE;

static  int	timer_bell_on = 0;	/*  keep state for graying out  */
extern  Panel_item snap_hide_window_item, 
                   snap_directory_item, 
                   snap_filename_item;
extern  Frame snapshot_frame;
extern	Rect	box; 

/*
 * Set the namestripe. 
 */
void
set_namestripe()
{
    static char     namestripe[256];

    (void) getwd(current_directory);
    sprintf(namestripe, "%s - directory: %s", tool_name, current_directory);
    xv_set(snapshot_frame, FRAME_LABEL, namestripe, 0);
}


Panel_setting
dir_proc(item, event)
    Panel_item	item;
    Event	*event;
{
    if (event_id(event) == '\r' || event_id(event) == '\t' || 
        event_id(event) == '\n')
	change_dir();
    return panel_text_notify(item, event);
}


change_dir()
{
    struct stat 	stat_buf;
    char		new_dir[MAXPATHLEN], msg_buf[256];

    expand_path((char *) panel_get_value(snap_directory_item), new_dir);
    if (!strcmp(current_directory, new_dir))
       return;
    if ((stat(new_dir, &stat_buf) == 0) && (chdir(new_dir) == 0))
            set_namestripe();	 /* reflect the directory change */
    else {
	sprintf(msg_buf, "Unable to change directory to: %s.", new_dir);
	message(msg_buf);
	return(-1);
    }
}
void
copyrect()
{
	Pixrect	*pr_open();
	unsigned char	red[CMAP_SIZE], green[CMAP_SIZE], blue[CMAP_SIZE];
	colormap_t	*colormap, cmap_tmp;
	Fullscreen	view_fullscreen;
	Display                *display;
	Colormap               cmap;
	XColor                 xcolors[256];
	register int           i;
    
/* the following method of capture should really only be used
 * in timed dumps. otherwise, do the copy under fullscreen locks
 */   

	view_fullscreen = xv_create(0, FULLSCREEN,
				FULLSCREEN_GRAB_SERVER, TRUE,
				FULLSCREEN_GRAB_POINTER, FALSE,
				FULLSCREEN_GRAB_KEYBOARD, FALSE,
				0);
	
	pw_read(dump_pr, 0, 0, box.r_width, box.r_height, PIX_SRC,
		root_frame, box.r_left, box.r_top);

	if ((int) xv_get(root_frame, WIN_DEPTH) != 1)
	{
		
		display = (Display *)xv_get(root_frame, XV_DISPLAY);
		cmap = DefaultColormap(display, DefaultScreen(display));
		
		for (i = 0; i <= CMAP_SIZE - 1; i++) 
    			xcolors[i].pixel = i;
		
		XQueryColors(display, cmap, xcolors, CMAP_SIZE);
		
		for (i = 0; i <= CMAP_SIZE - 1; i++) 
		{
    			red[i] = xcolors[i].red >> 8;
    			green[i]  = xcolors[i].green >> 8;
    			blue[i] = xcolors[i].blue >> 8;
		}
		
		cmap_tmp.type = RMT_EQUAL_RGB;
		cmap_tmp.length = CMAP_SIZE;
		cmap_tmp.map[0] = red;
		cmap_tmp.map[1] = green;
		cmap_tmp.map[2] = blue;
		colormap = &cmap_tmp;

	}
	else
		colormap = NULL;
	
	dump_to_file(colormap);

	xv_destroy(view_fullscreen);

    	if (xv_get(snap_hide_window_item, PANEL_VALUE))
		xv_set(snapshot_frame, XV_SHOW, TRUE, 0);
}


/*
 * write the dumped pixrect to file
 * redisplay the tool if hidden 
 */
void
dump_to_file(colormap)
colormap_t	*colormap;
{
char           *file = (char *)xv_get(snap_filename_item, PANEL_VALUE);
FILE           *fp;

    if (!strcmp(file, ""))	
	file = default_file;
	
    if ((fp = fopen(file, "w")) == NULL) {
	message("Cannot open snap file!");
	return;
    }
    
    if (!xv_get(snap_hide_window_item, PANEL_VALUE))
	message("Taking snapshot...");

    if (pr_dump(dump_pr, fp, colormap, RT_STANDARD, 0) < 0)
	message("Snap failed.");
    else
	message("Snap succeeded.");
	
    pr_destroy(dump_pr);
    fclose(fp);
}

message(text)

char	*text;

{
	xv_set(snapshot_frame, FRAME_LEFT_FOOTER, text, 0);
}

void
sundesk_position_items(ss_panel, items)
    Panel	ss_panel;
    Panel_item	items[];
{

    short	total_width = 0;
    short	item_gap = 0;
    short	item_index;
    short	number_of_items = 0;
    Rect	*item_rects[256];

			    /*  Get the item rects and count the items  */
    for (item_index = 0;  items[item_index] != NULL; item_index++) {
	item_rects[item_index] =
	    (Rect *)xv_get(items[item_index], PANEL_ITEM_RECT);
	number_of_items++;
    }

    if (number_of_items <= 0)
	return;

					/*  Compute the total width  */
    for (item_index = 0;  item_index < number_of_items; item_index++) {
	total_width += item_rects[item_index]->r_width;
    }

				    /*  Compute the gap between items  */
    item_gap = ((short)window_get(ss_panel, WIN_WIDTH) - total_width) /
						    (number_of_items + 1);

				    /*  Position the items  */
    total_width = 0;
    for (item_index = 0;  item_index < number_of_items; item_index++) {
	xv_set(items[item_index], PANEL_ITEM_X,
				item_gap * (item_index + 1) + total_width, 0);
	total_width += item_rects[item_index]->r_width;
    }
}

set_hide_choice(item, value, event)
     Panel_item	item;
     int	value;
     Event	*event;
{
  hide_application = value;

  if (hide_application)
    {
      delay_choice(0, 0, 0);
      message("Timer delay adjusted to guarantee correct operation.");
    }
}

short
check_directory(old_directory, new_directory)
    char	*old_directory;
    char	*new_directory;
{
    struct stat 	stat_buf;

    expand_path(old_directory, new_directory);
    if (stat(new_directory, &stat_buf) == 0)
	return (0);
    else
	return(-1);
}

short
check_pathname(pathname)
    char	*pathname;
{
    struct stat 	stat_buf;

    if (stat(pathname, &stat_buf) == 0)
	return (0);
    else if (errno == ENOENT)
	return(0);
    else
	return(-1);
}

delay_choice(item, value, event)
    Panel_item	item;
    int		value;
    Event	*event;
{
    if ((int)xv_get(snap_bell_item, PANEL_INACTIVE, 0) != TRUE)
    	timer_bell_on = (int)xv_get(snap_bell_item, PANEL_VALUE, 0);

    if (hide_application)
      {
	/* force the delay to be 8 sec. if application is to be hidden */
	value = 3;
	xv_set(snap_delay_item, PANEL_VALUE, value, 0);
      }
    else
      value = (int)xv_get(snap_delay_item, PANEL_VALUE);

    if (value == 0) {
	snapshot_delay = 0;
	xv_set(snap_bell_item, PANEL_VALUE, 0, PANEL_INACTIVE, TRUE, 0);
    } else {
	snapshot_delay = (1 << value);
	xv_set(snap_bell_item, PANEL_VALUE, timer_bell_on,
						PANEL_INACTIVE, FALSE, 0);
    }        
}

void
view_snap_proc(item, event)
    Panel_item	item;
    Event	*event;
{
    if (!verify_paths(TRUE))
	return;
    viewfile(snapshot_frame);
}
