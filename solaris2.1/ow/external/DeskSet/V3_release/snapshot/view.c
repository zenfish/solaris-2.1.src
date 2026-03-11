#ifndef lint
static char     sccsid[] = "@(#)view.c 1.6 86/08/05 Copyr 1985 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */
#include "snapshot.h"
#include "ds_popup.h"
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <pixrect/pixrect_hs.h>
#include <sys/stat.h>	/* for stat() call */
#include <xview/sun.h>
#include <xview/base.h>
#include <xview/defaults.h>
#include <xview/window_hs.h>
#include <xview/font.h>
#include <xview/fullscreen.h>
#include <xview/openmenu.h>
#include <xview/xview.h>
#include <xview/frame.h>
#include <xview/panel.h>
#include <xview/screen.h>
#include <xview/win_input.h>

#define DEPTH 256

Xv_Cursor	original_cur;
Frame	view_frame = NULL;
Canvas  canvas;
int draw_canvas();
Pixrect *show_pr;
extern Rect box;
static 	int toolfd, rootfd;
static	 Pixrect *view_pr = NULL;
int screen_depth;

FILE *open_file(), *filep;
int load_file();
extern int errno;

extern Notify_value snap_load_event_proc();

void
viewfile()
{
    int             c;
    char           *file;
    FILE           *fp;
    Pixrect *save_pr;
    Pw_pixel_cache *bitmap_under;
    Pixrect *pr_load_image(), *mono_to_color(), *color_to_mono();
    unsigned char   oldred[CMAP_SIZE], oldgreen[CMAP_SIZE];
    unsigned char   newred[CMAP_SIZE], oldblue[CMAP_SIZE];
    colormap_t      show_cmap;
    int             depth, x, y;
    struct inputevent ie;
    Frame           view_win;
    Fullscreen		view_fullscreen;
    struct rasterfile rh;
    Rect	*root_rect = (Rect *) xv_get(root_frame, WIN_RECT);
    Rect	save_rect;

    save_rect = *root_rect;
    if (change_dir() == -1)
        return;
    file = (char *)xv_get(snap_filename_item, PANEL_VALUE);
    if (!strcmp(file, ""))
	file = default_file;
    if ((fp = fopen(file, "r")) == NULL) {
	message("Cannot open snap file!");
	return;
    }

    message("Loading...");

    if (pr_load_header(fp, &rh) == PIX_ERR) {
	message("Bad rasterfile!");
	return;
    }

    show_cmap.type = rh.ras_maptype;
    show_cmap.length = rh.ras_maplength / 3;
    show_cmap.map[0] = (unsigned char *)malloc(show_cmap.length);
    show_cmap.map[1] = (unsigned char *)malloc(show_cmap.length);
    show_cmap.map[2] = (unsigned char *)malloc(show_cmap.length);

    if (pr_load_colormap(fp, &rh, &show_cmap) == PIX_ERR) {
	message("Bad colormap!");
	free(show_cmap);
	return;
    }

    if ((show_pr = pr_load_image(fp, &rh, &show_cmap)) == NULL) {
	message("Couldn't read image!");
	free(show_cmap);
	return;
    }
    message("Loading in progress.");
    fclose(fp);

    /* save a copy of the screen to restore later */

    depth = (int) xv_get(root_frame, WIN_DEPTH);
/*
    view_frame = xv_create(snapshot_frame, FRAME_CMD, 
			   WIN_CONSUME_EVENTS, WIN_MOUSE_BUTTONS, 0,
			   XV_LABEL, "Snapshot: View",
			   FRAME_CMD_PUSHPIN_IN, TRUE,
			   XV_WIDTH, show_pr->pr_size.x,
			   XV_HEIGHT, show_pr->pr_size.y,
			   WIN_CMS_NAME, "new_colors",
			   WIN_SAVE_UNDER, TRUE,
			   WIN_RETAINED, TRUE,
			   WIN_DYNAMIC_VISUAL, TRUE,
			   0);
*/
    view_win = xv_create(0, FRAME, 
			 WIN_CONSUME_EVENTS, WIN_MOUSE_BUTTONS, 0,
			 WIN_TOP_LEVEL_NO_DECOR, TRUE,
			 XV_WIDTH, save_rect.r_width,
			 XV_HEIGHT, save_rect.r_height,
			 WIN_CMS_NAME, "new_colors",
			 WIN_SAVE_UNDER, TRUE,
			 WIN_RETAINED, TRUE,
			 WIN_DYNAMIC_VISUAL, TRUE,
			 0);

    /* set colormap depending on relative depths of display and image */
    if (depth == 1 && show_pr->pr_depth != 1) {
	/* color on monochrome */
	show_pr = color_to_mono(show_pr);
    } else if (depth != 1 && show_pr->pr_depth == 1) {
	/* monochrome on color */
	show_pr = mono_to_color(show_pr, depth);
	for (c = 0; c < CMAP_SIZE; c++)
	    newred[c] = 0xff;
	newred[255] = 0;
	pw_putcolormap(view_win, 0, CMAP_SIZE, newred, newred, newred);
    } else if (depth != 1 && show_pr->pr_depth != 1) {
	/* color on color */
	pw_putcolormap(view_win, 0, show_cmap.length, show_cmap.map[0],
		       show_cmap.map[1], show_cmap.map[2]);
    }
    /* paint a black background and determine positioning */
/*
    if (show_pr->pr_size.x < save_rect.r_width || 
        show_pr->pr_size.y < save_rect.r_height)
	pw_rop(view_win, 0, 0, save_rect.r_width,
	       save_rect.r_height, PIX_SET, NULL, 0, 0);

    if ((x = (save_rect.r_width - show_pr->pr_size.x) / 2) < 0)
	x = 0;
    if ((y = (save_rect.r_height - show_pr->pr_size.y) / 2) < 0)
	y = 0;
*/
    /* display the image */

    view_snap_file(snap_pathname);
/*
    pw_rop(view_win, x, y, show_pr->pr_size.x, show_pr->pr_size.y, PIX_SRC,
	   show_pr, 0, 0);
    xv_set(view_win, XV_SHOW, TRUE, 0);

    xv_set(XV_SERVER_FROM_WINDOW(view_win), SERVER_SYNC, FALSE, 0);
*/

/*
    view_fullscreen = xv_create(0, FULLSCREEN, 
			FULLSCREEN_GRAB_SERVER, TRUE,
			FULLSCREEN_GRAB_POINTER, FALSE,
			FULLSCREEN_GRAB_KEYBOARD, FALSE,
			FULLSCREEN_INPUT_WINDOW, snapshot_frame,
			WIN_CONSUME_EVENTS, WIN_MOUSE_BUTTONS, 0,
			WIN_CURSOR, 	confirm_cur, 
			FULLSCREEN_SYNC,	FALSE,
			0);
*/

    /* wait for mouse input */
/*
    for (;;) {
	if (input_readevent(view_win, &ie) != -1)
	    if ((event_action(&ie) == ACTION_SELECT || event_action(&ie) == ACTION_MENU
		 || event_action(&ie) == MS_RIGHT)
		&& win_inputposevent(&ie))
		break;
    }
*/
/*
    xv_destroy(view_fullscreen);
*/

    xv_destroy(view_win);

    pr_destroy(show_pr);
    message("Load Succeeded");
    free(show_cmap);
}

view_snap_file(filename)
     char *filename;
{
	char *calloc();
	int i, j;
	struct stat is_dir;

	if (view_frame == NULL)
	  create_windows();

	if (load_file(open_file(filename, "r"), filename) < 0)
	  return;
	
	/* mouse out of the way */
	/*win_setmouseposition((int)xv_get(canvas, WIN_FD, 0), 0, 0);*/

	xv_set(view_frame, 
	       XV_WIDTH, box.r_width + 
		              (int)xv_get(view_frame, WIN_LEFT_MARGIN) +
		              (int)xv_get(view_frame, WIN_RIGHT_MARGIN),
	       XV_HEIGHT, box.r_height + 5 +
		               (int)xv_get(view_frame, WIN_TOP_MARGIN) +
		               (int)xv_get(view_frame, WIN_BOTTOM_MARGIN),
	       0);

	xv_set(view_frame, XV_SHOW, TRUE, 0);
}


frame_done()
{
  xv_set(view_frame, XV_SHOW, FALSE, 0);
  if (view_pr)
    pr_destroy(view_pr);
  view_pr = NULL;
}

draw_canvas(canv, pw, repaint_area)
     Canvas canv;
     Pixwin *pw;
     Rectlist *repaint_area;
{
  int x_size, y_size;

  x_size = (int)xv_get(pw, XV_WIDTH, 0);
  y_size = (int)xv_get(pw, XV_HEIGHT, 0);

  pw_writebackground(/*canvas_pixwin(canv)*/pw, 0, 0, x_size, y_size, PIX_SET); 
  pw_rop(pw,
	 (view_pr->pr_width < x_size) ? (x_size - view_pr->pr_width)/2 : 0,
	 (view_pr->pr_height < y_size) ? (y_size - view_pr->pr_height)/2 : 0,
	 view_pr->pr_width, view_pr->pr_height,
	 PIX_SRC, view_pr, 0, 0);
}


int
create_windows()
{
        /*struct screen rootscreen;*/
	int width, height, x, y;
	Rect	*root_rect = (Rect *) xv_get(root_frame, WIN_RECT);
	Rect	save_rect;
/*
	view_frame = xv_create(snapshot_frame, FRAME_CMD, 
			   WIN_CONSUME_EVENTS, WIN_MOUSE_BUTTONS, 0,
			   XV_LABEL, "Snapshot: View",
			   FRAME_CMD_PUSHPIN_IN, TRUE,
			   XV_WIDTH, view_pr->pr_size.x,
			   XV_HEIGHT, view_pr->pr_size.y,
			   WIN_CMS_NAME, "new_colors",
			   WIN_SAVE_UNDER, TRUE,
			   WIN_RETAINED, TRUE,
			   WIN_DYNAMIC_VISUAL, TRUE,
			   0);
*/
	view_frame = xv_create(snapshot_frame, FRAME_CMD,
			       FRAME_LABEL, "Snapshot: View",
			       FRAME_NO_CONFIRM, TRUE,
			       FRAME_DONE_PROC, frame_done,
			       FRAME_CMD_PUSHPIN_IN, TRUE,
			       FRAME_SHOW_RESIZE_CORNER, TRUE,
			       XV_SHOW, FALSE,
			       0);
/*
	toolfd = (int)xv_get(view_frame, WIN_FD);
	errno = 0;
*/
	/* get info on the new tool's parents */
	save_rect = *root_rect;

	x = (save_rect.r_width - show_pr->pr_size.x) / 2 + 1;
	y = (save_rect.r_height - show_pr->pr_size.y) / 2 + 1;
	width = (show_pr->pr_size.x < save_rect.r_width)?
	  show_pr->pr_size.x:save_rect.r_width;
	height = (show_pr->pr_size.y < save_rect.r_width)?
	  show_pr->pr_size.y:save_rect.r_height;
/*
	win_screenget(toolfd, &rootscreen);
	if((rootfd = open(rootscreen.scr_rootname, O_RDWR)) < 0)
	{
        	perror("Error getting root file descriptor");
        	exit(1);
	}
	close(rootfd);

	x = (rootscreen.scr_rect.r_width - show_pr->pr_size.x) / 2 + 1;
	y = (rootscreen.scr_rect.r_height - show_pr->pr_size.y) / 2 + 1;
	width = (box.r_width < rootscreen.scr_rect.r_width)?
	  box.r_width:rootscreen.scr_rect.r_width;
	height = (box.r_height < rootscreen.scr_rect.r_width)?
	  box.r_height:rootscreen.scr_rect.r_height;
*/
	/* cover the screen */
	xv_set(view_frame,
	       WIN_WIDTH, width,
	       WIN_HEIGHT, height,
	       FRAME_SHOW_FOOTER, FALSE,
		0);
	canvas = xv_create(view_frame, CANVAS,
			   XV_X, 0,
			   XV_Y, 0,
			   WIN_CMS_NAME, "new_colors",
			   CANVAS_AUTO_CLEAR, TRUE,
			   CANVAS_REPAINT_PROC, draw_canvas,
			   CANVAS_RETAINED, FALSE,
			   WIN_DYNAMIC_VISUAL, TRUE,			   
			   0);

	xv_set(canvas_paint_window(canvas), WIN_BIT_GRAVITY, ForgetGravity, 0);

	ds_position_popup(snapshot_frame, view_frame, DS_POPUP_LOR);

	notify_interpose_event_func(canvas_paint_window(canvas), snap_load_event_proc, NOTIFY_SAFE);
	return(0);
}

FILE *
open_file(name, mode)
char *name, *mode;
{
	return(fopen(name, mode));
}

/* rop the file selected onto the canvas. make sure that it's a rasterfile
 * & that the depth isn't too great for our display.
 */
int
load_file(fp, name)
FILE *fp;
char *name;
{
	colormap_t colormap;
	struct rasterfile ras;
	char	random_name[30];
	char	cmd[256];

	*random_name= NULL;

	if(fp == NULL)
	{
		perror("Error opening imagery file");
		exit(2);
	}
	if(pr_load_header(fp, &ras) < 0 || ras.ras_magic != RAS_MAGIC)
	{
		fprintf(stderr, "Not Sun Rasterfile.\n");
		return(-1);
	}

	/* Make some attempt to dither deeper images down to shallower images. 
           rasfilter8to1 from 8 bit to 1 bit */

	if(ras.ras_depth > (screen_depth = xv_get(root_frame, WIN_DEPTH)))
	{
		if ((ras.ras_depth == 8) && (screen_depth == 1))
		{
			message("Reducing to mono image...");
			strcpy(random_name, "/tmp/SNAPXXXXXX");
			mktemp(random_name);

			sprintf(cmd, "/bin/rasfilter8to1 %s %s", name, random_name);

			if (!system(cmd))
			{
				fclose(fp);
				fp = fopen(random_name, "r");
				if(pr_load_header(fp, &ras) < 0 || ras.ras_magic != RAS_MAGIC)
				{
					fprintf(stderr, "Not Sun Rasterfile.\n");
					return(-1);
				}
			}
			else
			{
				fprintf(stderr, "Could not reduce to 1 bit deep.\n");
				unlink(random_name);
				return(-1);
			}
		}
		else
		{
			fprintf(stderr, "Depth too great for display.\n");
			return(-1);
		}
	}
	if(pr_load_colormap(fp, &ras, &colormap) < 0)
	{
		fprintf(stderr, "Error loading colormap.\n");
		if (*random_name)
			unlink(random_name);
		return(-1);
	}
	if((view_pr = pr_load_image(fp, &ras, &colormap)) == NULL)
	{
		fprintf(stderr, "Error loading imagery file.\n");
		if (*random_name)
			unlink(random_name);
		return(-1);
	}
/*
	if(colormap.type != RMT_NONE)
	  set_colormap(colormap.map[0], colormap.map[1], colormap.map[2],
		       DEPTH, name);
*/
	if (*random_name)
		unlink(random_name);

	box.r_width = view_pr->pr_width;
	box.r_height = view_pr->pr_height;
	return(1);
}

void
event_handler(canvas, event)
Canvas canvas;
Event *event;
{
	int selected_value;
	if(event_id(event) == MS_LEFT && event_is_down(event))
	{
	  xv_set(view_frame, XV_SHOW, FALSE, 0);
	}
	return;
}

int
set_colormap(r, g, b, depth, name)
u_char *r, *g, *b;
int depth;
char *name;
{
	int result;
	pw_setcmsname(canvas_pixwin(canvas), name);
	result=pw_putcolormap(canvas_pixwin(canvas), (int)0, depth, r, g, b);
	if(result < 0)
		notify_perror("Error setting canvas colormap");
	return(0);
}
