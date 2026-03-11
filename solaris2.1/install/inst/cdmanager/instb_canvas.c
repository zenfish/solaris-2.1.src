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
 * instb_canvas.c - Create and manipulate canvas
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
#include <xview/rect.h>
#include <xview/xv_xrect.h>
#include <xview/win_input.h>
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
#include "instb_errs.h"
#include "instb_strings.h"


/*
 * Create object `app_cnvs' in the specified instance.
 */
void
instb_base_app_cnvs_create(ip, owner)
	instb_base_objects		*ip;
	Xv_opaque	owner;
{
	extern Notify_value	app_hdlr();
	extern void     app_repaint_hdlr();
	
	int i;


#ifdef DEBUG
	fprintf(Outfile, "Entering app_cnvs_create\n");
#endif DEBUG
	ip->app_cnvs = xv_create(owner, CANVAS,
		XV_X, 0,
		XV_Y, 93,
		CANVAS_AUTO_CLEAR, FALSE,
		CANVAS_X_PAINT_WINDOW, TRUE,
		CANVAS_REPAINT_PROC, app_repaint_hdlr,
		CANVAS_FIXED_IMAGE, FALSE,
		CANVAS_RETAINED, FALSE,
		CANVAS_AUTO_EXPAND, TRUE,
		CANVAS_AUTO_SHRINK, FALSE,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		0);
	ip->app_cnvs_pw = xv_get(ip->app_cnvs, CANVAS_NTH_PAINT_WINDOW, 0);
	ip->app_cnvs_xid = xv_get(ip->app_cnvs_pw, XV_XID);
	display = (Display *) xv_get(instb_base->base, XV_DISPLAY);
	xv_set(ip->app_cnvs_pw, WIN_CONSUME_EVENTS, WIN_MOUSE_BUTTONS, 0, 0);
	xv_set(ip->app_cnvs_pw, WIN_BIT_GRAVITY,
	    ForgetGravity, 0);
	instb_app_cnvs_menu_create();


	/* Set colormap, font, and graphical context for window */
	instb_init_font();
	/*
	 * Determine space allocated to icon, based on height of characters
	 */
	Column_incr = GLYPH_WIDTH + (2 * COLUMN_OFFSET);

	Row_incr = GLYPH_HEIGHT + (2 * ROW_OFFSET) + Instb_fontsize.y;

	ip->app_scroll_v = xv_create(ip->app_cnvs, SCROLLBAR,
	    SCROLLBAR_DIRECTION, SCROLLBAR_VERTICAL,
	    SCROLLBAR_PIXELS_PER_UNIT, Column_incr / 2, 0);
	ip->app_scroll_h = xv_create(ip->app_cnvs, SCROLLBAR,
	    SCROLLBAR_DIRECTION, SCROLLBAR_HORIZONTAL,
	    SCROLLBAR_PIXELS_PER_UNIT, Row_incr / 2, 0);

	instb_set_colormap(ip->app_cnvs_pw, WHITE);
	instb_init_gc();

#ifdef DEBUG
	fprintf(Outfile, "Repaint proc is %x\n", xv_get(instb_base->app_cnvs,
	    CANVAS_REPAINT_PROC));
#endif DEBUG
	notify_interpose_event_func(ip->app_cnvs_pw, app_hdlr, NOTIFY_SAFE); 
	return;
}
instb_init_gc()
{
	int rc;

	if (Instb_color) {
		Gc_val.foreground = Instb_xcolors[BLACK];
		Gc_val.background = Instb_xcolors[WHITE];
		Background = Instb_xcolors[APP_BACKGROUND];
		Foreground = Instb_xcolors[APP_FOREGROUND];
	}
	else
	{
		Gc_val.foreground = BlackPixel(display, DefaultScreen(display));
		Gc_val.background = WhitePixel(display, DefaultScreen(display));
		Foreground = BlackPixel(display, DefaultScreen(display));
		Background = WhitePixel(display, DefaultScreen(display));
	}
	Gc_val.fill_style = FillOpaqueStippled;
	Instb_gc = (GC)XCreateGC(display, instb_base->app_cnvs_xid,
	    (GCForeground | GCBackground | GCFillStyle), &Gc_val);
	Instb_tgc =  (GC)XCreateGC(display, instb_base->app_cnvs_xid,
	    (GCForeground|GCBackground), &Gc_val);
        rc = XSetFont(display, Instb_tgc, xv_get(Instb_font, XV_XID));
#ifdef DEBUG
	fprintf(Outfile, "display = %x Instb_tgc = %x Instb_font = %x rc = %d \n", display, Instb_tgc, Instb_font, rc);
#endif DEBUG
        if (Instb_gc == 0 || Instb_tgc == 0)
        {
#ifdef DEBUG
                fprintf(Outfile,"GC create failed\n");
		display_error(INSTB_INTERNAL_ERROR);
#endif DEBUG
                exit(1);
        }
}

/*
 * Event callback function for `app_cnvs'.
 */
Notify_value 
/* void */
app_hdlr(win, event, arg, type)
	Xv_Window	win;
	Event		*event;
	Notify_arg	arg;
	Notify_event_type type;
{
	static struct timeval last_click = {0, 0};
	struct timeval click;
	long	new_usec, old_usec;
	short	row;
	short	col;
	int 	xpos;
	int	ypos;
	APP_INDEX	newapp;
	instb_base_objects	*instb_base;
	
#ifdef  DEBUG
	fprintf(Outfile, "app_hdlr called. Event is %d\n",
	    event_action(event));
#endif DEBUG
	/*
	 * MAKE SURE TO ONLY CLEAR ERRORS WHEN GETTING  EVENTS THAT
	 * THAT WE PROCESS
	 */
	if ((event_action(event) == ACTION_SELECT) && event_is_up(event)) {
		clear_error();
		click = event_time(event);
		/*
		 * Determine the row and column of the mouse
		 */
		xpos = event_x(event) - LEFT_MARGIN;
		
		ypos = event_y(event) - TOP_MARGIN;

		/* Are we in the margins */
		if (xpos < 0 || ypos < 0) {
			unset_curapp();
			last_click = click;
			return;
		}

		col = xpos / Column_incr;
		
		row = ypos / Row_incr;

		/*
		 * Check if we have a position with a real application
		 * in it
		 */
		/* Is it beyond existing apps */
		if (row > Endrow || col > Maxcolumn) {
			unset_curapp();
			last_click = click;
			return;
		}
		/* Is it in an unused app */
		if (Disp_array[(row * (Maxcolumn + 1)) + col].app
		    == INSTB_NOTINUSE) {
			unset_curapp();
			last_click = click;
			return;
		}
		/* Is it between apps */
		if ( ((xpos % Column_incr) < (COLUMN_OFFSET - COLUMN_RANGE)) ||
		    ((ypos % Row_incr) < (ROW_OFFSET - ROW_RANGE)) ||
		    ((xpos % Column_incr) > COLUMN_OFFSET +
		    COLUMN_RANGE + GLYPH_WIDTH) ||
		    ((ypos % Row_incr) > ROW_OFFSET + ROW_RANGE +
		    GLYPH_HEIGHT)) {
			unset_curapp();
			last_click = click;
			return;
		}

		/* The mouse is pointing to a real application */
		newapp = Disp_array[(row * ( Maxcolumn + 1)) + col].app;

		/* Is this the same application as before? */
		if (newapp == Curapp.index) {

			if (Curapp.select == INSTB_NOTINUSE) {
				set_curapp(newapp, row, col);
			}
			/* Can we really call this a DOUBLE CLICK */
			/* Allow for 1 second difference between clicks */
			else if ((click.tv_sec - last_click.tv_sec == 0) ||
			   ((click.tv_sec - last_click.tv_sec == 1) &&
			    (click.tv_usec - last_click.tv_usec  <= 0))) {
			/*
			 * A DOUBLE CLICK 
			 * display the application properties - the
			 * default item on the menu
			 */
				xv_set(instb_curapp_pu->curapp_pu,
				    XV_SHOW, TRUE, 0);
			}
		}
		else {
		/*
		 * A new application has been selected. Deselect the old one
		 * and set the new one
		 */
		
			set_curapp(newapp, row, col);
		}

		last_click = click; 
	
	} else if (event_action(event) == ACTION_MENU && event_is_down(event)) {

		clear_error();
		/* Display the application options menu */
		menu_show(instb_app_menus->app_cnvs_menu, win, event, 0);
	}

	return notify_next_event_func(win, (int) event, arg, type);
}

/*
 * app_repaint_hdlr
 * Repaint callback function for `app_cnvs'.
 *
 * Repaints a superset of the area of the window that has changed.
 * 
 * 1. If Curcat is INSTB_NOTINUSE, indicating a category change,
 * then simply clears the entire screen
 * 2. If the width of the window has changed from what it was previously
 * then redraw the entire screen, since glyphs will be moved on the screen.
 * 3. Determine the actual rectangle bounds using rl_bound, rl_x, and rl_y
 *  Clear the area that has been changed
 *
 * 4. Set appwidth = MAX(GLYPH_WIDTH, width of largest appname in category)
 *    Then, number of rectangles per line = Window_width / (appwidth + offset)
 * 5. Set appheight = GLYPH_HEIGHT + appname height + offset
 *****For now, pay no attention to the width. Simply redisplay all lines
 *****that have been damaged.
 * 6. Starting file for redisplay is j =
 *	(((top of damaged area) - TOP MARGIN) / app height) * max files per line
 * 7. At this point, simply cycle through all files in list
 * from file #j on. Use XFillRectangle to display the icon, and
 * XDrawString to display the name. If the application has its own
 * icon, then display it. Else display the default icon.
 *  Make sure to start a new line if the width
 * of the current line is beyond the max width allowed
 */
void
app_repaint_hdlr(canvas, paint_window, dpy, xwin, rects)
      Canvas          canvas;
      Xv_window       paint_window;
      Display	      *dpy;
      Window	      xwin;
      Xv_xrectlist     *rects;
{

	char i;
	short j, k;
	int rectnum;
	static int savewidth = 0;
	static int saveheight = 0;

	short 	lowrow, lowcol, highrow, highcol;
	int	newwidth, newheight;


#ifdef DEBUG
	fprintf(Outfile, "Called. Init_done = %d\n", Init_done);
	fprintf(Outfile, "Canvas = %x, paint window = %x, display = %x, Xid = %x, rectlist = %x\n", canvas, paint_window, dpy, xwin, rects);
#endif DEBUG
/*
/*
 * First repaint is done automatically when we enter xv_main_loop
 */
 	if (Init_done == 0)
 		return;

/*
 * Handle window resizing
 * The basic algorithm is as follows:
 *
 * The paint window has an initial length and width based on the number of
 * icons in the window.
 * If the canvas width becomes greater than the standard paint window width,
 * then resize the paint window width to equal the canvas width.
 * If the canvas width becomes less than the standard paint window width,
 * then resize the paint window to equal the standard paint window width.
 * Do the same for length.
 */
	newwidth = (int) xv_get(instb_base->app_cnvs, XV_WIDTH);
	newheight = (int) xv_get(instb_base->app_cnvs, XV_HEIGHT);
	if (newwidth != savewidth) {

#ifdef DEBUG
		fprintf(Outfile, "Width Resize event, old width = %d, new width = %d, base width = %d\n", savewidth, newwidth, Width)
#endif DEBUG

		savewidth = newwidth;
		if (newwidth < Width - LEFT_MARGIN){
			newwidth = Width;
		}
		else
			newwidth += LEFT_MARGIN;
		xv_set(instb_base->app_cnvs, CANVAS_WIDTH,
		    newwidth, 0);
	}
	if (newheight != saveheight) {

#ifdef DEBUG
		fprintf(Outfile, "Height Resize event, old height = %d, new height = %d, base height = %d\n\n", saveheight, newheight, Height)
#endif DEBUG

		saveheight = newheight;
		if (newheight < Height - TOP_MARGIN){
			newheight = Height;
		}
		else
			newheight += TOP_MARGIN;
		xv_set(instb_base->app_cnvs, CANVAS_HEIGHT,
		    newheight, 0);
	}

	/* Clear screen entirely if Curcat = INSTB_NOTINUSE */
	if (Curcat == INSTB_NOTINUSE) {
		/* clear Paint window */
		XClearArea(dpy, xwin, 0, 0, newwidth, newheight, FALSE);
		return;
	}

	if (rects == NULL) {
	/*
	 * If we receive a NULL pointer, repaint the entire window
	 */
		lowrow = 0;
		lowcol = 0;
		highrow = Endrow;
		highcol = Maxcolumn;
		markdisplay(lowrow, lowcol, highrow, highcol);
	}
	else {
	/*
	 * Repaint the area specified by the Xv_rectlist rects
	 * The algorithm is simple. For each rectangle passed to this routine,
	 * determine the lower and upper bounds of rows and columns affected.
	 * If there are applications in those rows,
	 * mark them as needing repainting
	 */
#ifdef SVR4
		for(rectnum = 0; rectnum < rects->count; rectnum++) {
			lowrow = (( (int)(rects->rect_array[rectnum].y
			    - TOP_MARGIN) / Row_incr)
			    <= Endrow) ?
			    ((rects->rect_array[rectnum].y - TOP_MARGIN)
			    / Row_incr) : Endrow;
			lowcol = (( (int)(rects->rect_array[rectnum].x
			    - LEFT_MARGIN) / Column_incr)
			    <= Maxcolumn) ?
			    ((rects->rect_array[rectnum].x - LEFT_MARGIN)
			    / Column_incr) : Maxcolumn;
			highrow = (( (int)(rects->rect_array[rectnum].y + 
			    rects->rect_array[rectnum].height - TOP_MARGIN)
			    / Row_incr) <= Endrow) ?
			    ( (int)(rects->rect_array[rectnum].y +
			    rects->rect_array[rectnum].height - TOP_MARGIN)
			    / Row_incr) : Endrow;
			highcol = (( (int)(rects->rect_array[rectnum].x + 
			    rects->rect_array[rectnum].width - LEFT_MARGIN)
			    / Column_incr) <= Maxcolumn) ?
			    ( (int)(rects->rect_array[rectnum].x +
			    rects->rect_array[rectnum].width - TOP_MARGIN)
			    / Column_incr) : Maxcolumn;
#else
		for(rectnum = 0; rectnum < rects->count; rectnum++) {
			lowrow = (((rects->rect_array[rectnum].y
			    - TOP_MARGIN) / Row_incr)
			    <= Endrow) ?
			    ((rects->rect_array[rectnum].y - TOP_MARGIN)
			    / Row_incr) : Endrow;
			lowcol = (((rects->rect_array[rectnum].x
			    - LEFT_MARGIN) / Column_incr)
			    <= Maxcolumn) ?
			    ((rects->rect_array[rectnum].x - LEFT_MARGIN)
			    / Column_incr) : Maxcolumn;
			highrow = (((rects->rect_array[rectnum].y + 
			    rects->rect_array[rectnum].height - TOP_MARGIN)
			    / Row_incr) <= Endrow) ?
			    ((rects->rect_array[rectnum].y +
			    rects->rect_array[rectnum].height - TOP_MARGIN)
			    / Row_incr) : Endrow;
			highcol = (((rects->rect_array[rectnum].x + 
			    rects->rect_array[rectnum].width - LEFT_MARGIN)
			    / Column_incr) <= Maxcolumn) ?
			    ((rects->rect_array[rectnum].x +
			    rects->rect_array[rectnum].width - TOP_MARGIN)
			    / Column_incr) : Maxcolumn;
#endif

#ifdef DEBUG
		fprintf(Outfile, "orig = %d, %d, Width = %d, Height = %d\n",
		rects->rect_array[rectnum].x,
		rects->rect_array[rectnum].y,
		rects->rect_array[rectnum].width,
		rects->rect_array[rectnum].height);
		fprintf(Outfile, "Bound is col %d, row %d to col %d, row %d \n",
		    lowcol, lowrow, highcol, highrow);
#endif DEBUG
			markdisplay(lowrow, lowcol, highrow, highcol);
		}
	}
	/*
	 * Determine whether to set FRAME_BUSY or not
	 * Don't want to set it if it has already been set. Else, we get
	 * a slight glitch on the screen while it gets set again.
	 * Also don't want to set it if we're simply scrolling up a line.
	 * Thus, make sure we lookfor a change in more than 1 Maxcolumn
	 * icons
	 */
	for (lowrow = 0; lowrow <= Endrow; lowrow++) {
		for (lowcol = 0; lowcol <= Maxcolumn; lowcol++) {
			display_rect(lowrow, lowcol, dpy, xwin);
		}
	}
	return;
}
markdisplay(lowrow, lowcol, highrow, highcol)
short	lowrow;
short	lowcol;
short	highrow;
short	highcol;
{
	int j, k;
	if (lowrow < 0)
		lowrow = 0;
	if (lowcol < 0)
		lowcol = 0;
	if (highrow < 0)
		highrow = 0;
	if (highcol < 0)
		highcol = 0;

	for (j = lowrow; j <= highrow ; j++) {
		for(k = lowcol; k <= highcol; k++) {
			if(Disp_array[(j * (Maxcolumn + 1)) + k].app
			    != INSTB_NOTINUSE)
			{
				Disp_array[(j * (Maxcolumn + 1)) + k].repaint =
				    INSTB_REPAINT;
			}
			else
				Disp_array[(j * (Maxcolumn + 1)) + k].repaint =
				    INSTB_OK;
		}
	}
}
/*
 * Display the application in the position row, col
 */
display_rect(row, col, dpy, xwin)
short	row;
short	col;
Display	*dpy;
Window	xwin;
{
 
	APP_INDEX	aindex;
	unsigned long	func;
	Drawable	draw_xid;
	short		y_pos;
	short		x_pos;
	short		start_posx;
	short		i, w;
	char		name[MAXCHAR];
	char		need_drawable;

	need_drawable = 1;
	
	/* Do we need to redraw this one */
	if (Disp_array[(row * (Maxcolumn + 1)) + col].repaint != INSTB_REPAINT)
		return;
	x_pos = col * Column_incr + LEFT_MARGIN;
	y_pos = row * Row_incr + TOP_MARGIN;

	Disp_array[(row * (Maxcolumn + 1)) + col].repaint = INSTB_OK;

	aindex = Disp_array[(row * ( Maxcolumn + 1)) + col].app;

	/* Create server image for application, if needed */
	if (Apps[aindex].icon[0] != NULL) {
	    if (Apps[aindex].icontype == INSTB_X11) {
		if (check_read(Apps[aindex].icon) != INSTB_OK ) {
				need_drawable = 1;
		}
		else {
			if(Apps[aindex].simage == XV_NULL) {
				if((Apps[aindex].simage =
				    (Server_image) xv_create(NULL,
				    SERVER_IMAGE,
				    SERVER_IMAGE_BITMAP_FILE,
				    Apps[aindex].icon,
				    0)) != NULL) {
					Apps[aindex].xid_simage =
			    		    (Drawable)
					    xv_get(Apps[aindex].simage,
			    		    XV_XID);
					need_drawable = 0;
				}
				else {
					Apps[aindex].xid_simage
					    = XV_NULL;
					need_drawable = 1;
				}
			}
			else {
				need_drawable = 0;
			}
		}
 	    }
	    else { /* will use icon_load_svrim, so no need to create icon  */
		if (check_read(Apps[aindex].icon) != INSTB_OK ) {
				need_drawable = 1;
		}
		else {
			if (Apps[aindex].simage == XV_NULL) {
				Apps[aindex].simage = icon_load_svrim
				    (Apps[aindex].icon,
				    INSTB_BAD_ICON_FILE);
				if (Apps[aindex].simage != XV_NULL) {
					Apps[aindex].xid_simage =
			 	   	    (Drawable)
					    xv_get(Apps[aindex].simage,
			 	   	    XV_XID);
					need_drawable = 0;
				}
				else
					need_drawable = 1;
			}
			else {
				need_drawable = 0;
			}
		}

	    }
	}
	if (need_drawable == 0) {
		if ((aindex == Curapp.index) &&
		    (Curapp.select == INSTB_INUSE)){
			Gc_val.foreground = Background;
			Gc_val.background = Foreground;
			draw_xid = Apps[aindex].xid_simage;
		}
		else {
 			Gc_val.foreground = Foreground;
                	Gc_val.background = Background;
			draw_xid = Apps[aindex].xid_simage;
		}
	}
	else {
		if ((aindex == Curapp.index) &&
		    (Curapp.select == INSTB_INUSE)) {
			Gc_val.foreground = Background;
			Gc_val.background = Foreground;
			draw_xid = Instb_curapp_image;
		}
		else {
			Gc_val.foreground = Foreground;
			Gc_val.background = Background;
			draw_xid = Instb_app_image;
		}
 
	}
#ifdef OLDCLEARCURAPP
	/* Clear array for Oldcurapp to wipe out the border */
	if (Disp_array[(row * (Maxcolumn + 1)) + col].app == Oldcurapp) {
		Gc_val.fill_style = FillOpaqueStippled;
		Gc_val.stipple = draw_xid;
		Gc_val.ts_y_origin = y_pos;
		Gc_val.ts_x_origin = x_pos;
		func = GCFillStyle|GCTileStipXOrigin|GCTileStipYOrigin|
		    GCStipple|GCForeground|GCBackground ;

		XChangeGC(dpy, Instb_gc, func, &Gc_val);
		XClearArea(dpy, xwin, x_pos, y_pos,
		    Column_incr -  (COLUMN_SEGOFFSET / 2),
		    Row_incr - (ROW_SEGOFFSET / 2),
		    FALSE);
	}
#endif OLDCLEARCURAPP
	
	/* Now display icon correctly */
	Gc_val.fill_style = FillOpaqueStippled;
	Gc_val.stipple = draw_xid;
	Gc_val.ts_y_origin = y_pos + ROW_OFFSET;
	Gc_val.ts_x_origin = x_pos + COLUMN_OFFSET;
	func = GCFillStyle|GCTileStipXOrigin|GCTileStipYOrigin|
	    GCStipple|GCForeground|GCBackground ;

	XChangeGC(dpy, Instb_gc, func, &Gc_val);

	XFillRectangle(dpy, xwin, Instb_gc, x_pos + COLUMN_OFFSET,
	    y_pos + ROW_OFFSET,
	    GLYPH_WIDTH, GLYPH_HEIGHT);
	/*
	 * Draw border around current application
	 */
	if ((aindex == Curapp.index) && (Curapp.select == INSTB_INUSE)){
		if (Instb_color) {
			Gc_val.foreground = Instb_xcolors[BLACK];
			Gc_val.background = Instb_xcolors[WHITE];
		}
		else {
			Gc_val.foreground = Foreground;
			Gc_val.background = Background;
		}

		Gc_val.fill_style = FillSolid;
		Gc_val.line_style = LineSolid;
		Gc_val.stipple = draw_xid;
		Gc_val.ts_y_origin = y_pos + ROW_SEGOFFSET;
		Gc_val.ts_x_origin = x_pos + COLUMN_SEGOFFSET;
		func = GCLineStyle|GCFillStyle|GCTileStipXOrigin|
		GCTileStipYOrigin|GCStipple|GCForeground|GCBackground ;

		XChangeGC(dpy, Instb_gc, func, &Gc_val);

		XDrawRectangle(dpy, xwin, Instb_gc,
		    x_pos + COLUMN_SEGOFFSET, 
		    y_pos + ROW_SEGOFFSET,
		    GLYPH_WIDTH + 2 * (COLUMN_OFFSET - COLUMN_SEGOFFSET),
		    GLYPH_HEIGHT + 2 * (ROW_OFFSET - ROW_SEGOFFSET));
	}

#ifndef OLDCLEARCURAPP
	/* Clear array for Oldcurapp to wipe out the border */
	if (Disp_array[(row * (Maxcolumn + 1)) + col].app == Oldcurapp) {
		if (Instb_color) {
			Gc_val.foreground = Instb_xcolors[WHITE];
			Gc_val.background = Instb_xcolors[WHITE];
		}
		else {
			Gc_val.foreground = Background;
			Gc_val.background = Background;
		}

		Gc_val.fill_style = FillSolid;
		Gc_val.line_style = LineSolid;
		Gc_val.stipple = draw_xid;
		Gc_val.ts_y_origin = y_pos + ROW_SEGOFFSET;
		Gc_val.ts_x_origin = x_pos + COLUMN_SEGOFFSET;
		func = GCLineStyle|GCFillStyle|GCTileStipXOrigin|
		GCTileStipYOrigin|GCStipple|GCForeground|GCBackground ;

		XChangeGC(dpy, Instb_gc, func, &Gc_val);

		XDrawRectangle(dpy, xwin, Instb_gc,
		    x_pos + COLUMN_SEGOFFSET, 
		    y_pos + ROW_SEGOFFSET,
		    GLYPH_WIDTH + 2 * (COLUMN_OFFSET - COLUMN_SEGOFFSET),
		    GLYPH_HEIGHT + 2 * (ROW_OFFSET - ROW_SEGOFFSET));
	}
#endif OLDCLEARCURAPP

	/* Now display the application name */
	strcpy(name, Apps[Disp_array[(row * (Maxcolumn + 1)) + col].app].name);
	/* Is the name too wide in pixels */
	if ((w = Apps[Disp_array[(row * (Maxcolumn + 1)) + col].app].width)
	    > (Column_incr - (2 * INSTB_NAME_SPACE)) ) {
		/* truncate and add a `>` */
		w = Instb_fontwidth[INSTB_GT - INSTB_BLANK];
		for(i = 0; (name[i] != NULL) && (w < Column_incr); i++)
			w += Instb_fontwidth[name[i] - INSTB_BLANK];

		if(name[i] != NULL) {
			name[i] = NULL;
			name[i - 1] = INSTB_GT;
		}
	}
	start_posx = (Column_incr - (2 * INSTB_NAME_SPACE) - w) / 2;
 	XDrawString(dpy, xwin, Instb_tgc,
	    x_pos + INSTB_NAME_SPACE + start_posx,
	    y_pos + ROW_SEGOFFSET + GLYPH_HEIGHT
	    + 2 * (ROW_OFFSET - ROW_SEGOFFSET)
	    + Instb_fontsize.y, name, strlen(name));

}

/*
 * Destroys server image information for specified application index
 */
destroy_app_svr_image(index)
APP_INDEX	index;
{
	if(Apps[index].simage != XV_NULL) {
		xv_destroy(Apps[index].simage);
		Apps[index].simage = XV_NULL;
		Apps[index].xid_simage = NULL;
	}

}

