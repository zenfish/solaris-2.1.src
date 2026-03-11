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
#ident  "@(#)Modules.c 1.4 92/08/03"

/*
 * Modules.c - Create and manipulate module canvas
 */

#include "defs.h"
#include "xview.h"
#include "Display.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/defaults.h>
#include <xview/icon_load.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/tty.h>
#include <xview/cms.h>
#include <xview/openmenu.h>
#include <xview/rect.h>
#include <xview/xv_xrect.h>
#include <xview/win_input.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "swmtool.h"

typedef enum { INSTB_FALSE = 0, INSTB_TRUE = 1 } BOOLEAN;

#define	PRODUCT_ICON_HEIGHT	64
#define	PRODUCT_ICON_WIDTH	64

#define	TYPE_ICON_WIDTH		16
#define	TYPE_ICON_HEIGHT	16

/*
 * Here's the way icons are laid out on the paint window
 *	(single cell shown):
 *
 *                               ^
 *                          top_margin
 *                               v
 *                               ^        ^        ^
 *                          row_offset  range      |
 *                               v        v        |
 *			     ---------             |
 *                           |       |             |
 *                    <range>| 64x64 |<range>      |
 *  <left_margin><col_offset>|  icon |<col_offset> |
 *                           |       |             | row_size
 *			     ---------             | (NB: depends on font
 *                               ^        ^        |  used for "Name")
 *                          name_margin range      |
 *                               v        |        |
 *               <name_margin> "Name"     |        |
 *                               ^        v        |
 *                          row_offset             |
 *                               v                 v
 *
 *               <-----------col_size------------>
 *
 * Notes:
 *	There is a (*_offset x 2) buffer around each icon.
 *	The area in which the icon is sensitive to mouse clicks
 *		extends outwards from the icon's border col_range
 *		and row_range in the horizontal and vertical
 *		directions, respectively.
 *	The displayed length of the product name is limited to
 *		col_size - (2 * namespace), and the name itself
 *		is centered within this space.
 */

struct display_params {
	short	max_major;	/* last available slot in major dimension */
	short	max_minor;	/* last available slot in minor dimension */
	short	end_major;	/* last used slot in major dimension */
	short	end_minor;	/* last used slot in minor dimension */
	short	col_size;	/* width (in pixels) of each column */
	short	row_size;	/* height (in pixels) of each row */
	short	col_offset;	/* horizontal buffer around each glyph */
	short	row_offset;	/* vertical buffer around each glyph */
	short	col_range;	/* specifies sensitivity boundary... */
	short	row_range;	/* ...in horizontal and vertical directions */
	short	top_margin;
	short	left_margin;
	short	name_margin;
	short	glyph_width;
	short	glyph_height;
};

#define	ICONIC		0	/* also row-major */
#define	TEXTUAL		1	/* also column-major */

static struct display_params dpy_params[2] = {
    {
	0,	/* max_major */
	0,	/* max_minor */
	0,	/* end_major */
	0,	/* end_minor */
	0,	/* col_size */
	0,	/* row_size */
	32,	/* col_offset */
	16,	/* row_offset */
	8,	/* col_range */
	8,	/* row_range */
	0,	/* top_margin */
	8,	/* left_margin */
	4,	/* name_margin */
	PRODUCT_ICON_WIDTH,
	PRODUCT_ICON_HEIGHT
    },
    {
	0,	/* max_major */
	0,	/* max_minor */
	0,	/* end_major */
	0,	/* end_minor */
	0,	/* col_size */
	0,	/* row_size */
	16,	/* col_offset */
	4,	/* row_offset */
	8,	/* col_range */
	4,	/* row_range */
	4,	/* top_margin */
	0,	/* left_margin */
	8,	/* name_margin */
	TYPE_ICON_WIDTH,
	TYPE_ICON_HEIGHT
    }
};
static struct display_params *params = &dpy_params[ICONIC];

/*
 * Here's the way text is laid out within a column:
 *
 *                               ^
 *                          top_margin
 *                               v
 *                               ^        ^        ^
 *                          row_offset  range      |
 *                               v        v        |
 *			     ---------             |
 *                           |       |             |
 *                    <range>| 16x16 |<name>       |
 *  <left_margin><col_offset>|  type |<margin>Product Name
 *                           |  icon |             | row_size
 *			     ---------    ^        | (NB: depends on font
 *                               ^      range      |  used for "Name")
 *                          row_offset    v        |
 *                               v                 v
 *
 *               <-----------col_size-------------------...>
 *
 * Notes:
 *	There is a (*_offset x 2) buffer around each line.
 *	The area in which the line is sensitive to mouse clicks
 *		extends outwards from the line's border col_range
 *		and row_range in the horizontal and vertical
 *		directions, respectively.
 *	The displayed length of the product name is fixed.
 */

#define	INDEX(i, j)	(((i) * (params->max_minor + 1)) + (j))

#define	NAME_SPACE	4

#define	INSTB_GT	'>'
#define	INSTB_BLANK	' '

#define	MULTI_CLICK_TIMEOUT	2	/* tenths of sec between clicks */

Xv_opaque	ModMenu;

static	int	iconic;

static	u_long		Foreground;
static	u_long		Background;

static	struct pr_size	frame_fontsize;
static	short		frame_fontwidth[96];
static	Xv_Font		frame_font;
static	BOOLEAN		frame_fixed;

static	int		fixed_fontwidth;
static	int		fixed_sizewidth;
static	Xv_Font		fixed_font;

static	GC		Instb_gc, Instb_tgc;
static	XGCValues	Gc_val;

static	Drawable	pkg_app_image;
static	Drawable	cluster_app_image;
static	Drawable	pkg_type_image;
static	Drawable	cluster_type_image;

static	int		Width;
static	int		Height;

static	Xv_window	Mods_pw;
static	Window		Mods_xid;
static	Xv_object	Mods_sb;

static	APP_INFO	*Mod_array;
static	APP_INFO	*Curapp;

static	int		click_usecs;

#ifdef __STDC__
static void init_gc(void);
static void click_timeout(Notify_client client, int which);
static void markdisplay(short, short, short, short);
static void display_rect(short, short);
static void default_app(APP_INFO *, Xv_window, Event *);
static void clear_disp_array(short, short, short, short);
static void init_font(void);
static void menu_app(APP_INFO *, Xv_window, Event *);
static Menu gen_menu(Menu_item, char *, File **);
static void file_menu_notify(Menu menu, Menu_item menu_item);
static void RenderIcon(APP_INFO *, short, short);
static void RenderText(APP_INFO *, short, short);
#else
static void init_gc();
static void click_timeout();
static void markdisplay();
static void display_rect();
static void default_app();
static void clear_disp_array();
static void init_font();
static void menu_app();
static Menu gen_menu();
static void file_menu_notify();
static void RenderIcon();
static void RenderText();
#endif

/*
 * Complete initialization of the 'Mods' canvas
 */
void
InitModules(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	/*LINTED [alignment ok]*/
	Base_BaseWin_objects *objects = (Base_BaseWin_objects *)ip;

	Width = (int) xv_get(Base_BaseWin->Mods, CANVAS_WIDTH);
	Height = (int) xv_get(Base_BaseWin->Mods, CANVAS_HEIGHT);

	click_usecs = defaults_get_integer("openWindows.multiClickTimeout", 
		"OpenWindows.multiClickTimeout", MULTI_CLICK_TIMEOUT);
	click_usecs *= 100000;	/* 1/10ths to microseconds */

	Mods_pw = (Xv_window)xv_get(objects->Mods, CANVAS_NTH_PAINT_WINDOW, 0);
	Mods_xid = (Window)xv_get(Mods_pw, XV_XID);
	Mods_sb = (Xv_object)
		xv_get(objects->Mods, OPENWIN_VERTICAL_SCROLLBAR, Mods_pw);

	ModMenu = ModMenu_ModMenu_create(ip, owner);

	xv_set(objects->Mods,
		CANVAS_AUTO_SHRINK,	FALSE,
		CANVAS_AUTO_EXPAND,	FALSE,
		CANVAS_CMS_REPAINT,	FALSE,
		0);
	/*
	 * Set colormap, font, and graphical context for window
	 */
	init_font();
	InitColors(objects->Mods, WHITE);
	init_gc();

	ResetModules();
}

static void
#ifdef __STDC__
init_gc(void)
#else
init_gc()
#endif
{
	if (use_color) {
		Gc_val.foreground = xcolors[BLACK];
		Gc_val.background = xcolors[WHITE];
		Background = xcolors[WHITE];
		Foreground = xcolors[BLACK];
	} else {
		Gc_val.foreground = BlackPixel(display, DefaultScreen(display));
		Gc_val.background = WhitePixel(display, DefaultScreen(display));
		Foreground = BlackPixel(display, DefaultScreen(display));
		Background = WhitePixel(display, DefaultScreen(display));
	}

	Gc_val.fill_style = FillOpaqueStippled;
	Instb_gc = (GC)XCreateGC(display, Mods_xid,
	    (GCForeground | GCBackground | GCFillStyle), &Gc_val);
	Instb_tgc =  (GC)XCreateGC(display, Mods_xid,
	    (GCForeground|GCBackground), &Gc_val);
        (void) XSetFont(display, Instb_tgc, xv_get(frame_font, XV_XID));
        if (Instb_gc == 0 || Instb_tgc == 0) {
#ifdef DEBUG
                fprintf(stderr,"GC create failed\n");
		fprintf(stderr, "Internal Error");
#endif DEBUG
                exit(1);
        }
}

static APP_INFO	*app_pending;	/* app with selection event pending */

/*
 * This routine is called if a second mouse click is
 * not received within the allotted multi-click time-
 * out interval.  It means a previous mouse click was
 * an attempt to select a module, so we go ahead and
 * finish up the work initiated by the first click.
 */
/*ARGSUSED*/
static void
click_timeout(client, which)
	Notify_client client;
	int	which;
{
	Function mode = get_mode();

	if (app_pending == (APP_INFO *)0)
		return;

	(void) toggle_module(app_pending->info, mode);
	if ((mode == INSTALL && notinstalled) || (mode == REMOVE && notremoved))
		xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, FALSE, NULL);
	else
		xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, TRUE, NULL);
	UpdateMeter(0);

	app_pending = (APP_INFO *)0;
}

/*
 * Event callback function for `Mods'.
 */
/*ARGSUSED*/
Notify_value 
SelectModules(win, event, arg, type)
	Xv_window	win;
	Event		*event;
	Notify_arg	arg;
	Notify_event_type type;
{
	struct itimerval timer;
	short	major;
	short	minor;
	int 	xpos;
	int	ypos;
	APP_INFO *newapp;
	
	if ((event_action(event) == ACTION_SELECT && event_is_up(event)) ||
	    (event_action(event) == ACTION_MENU && event_is_down(event))) {
		/*
		 * XXX  Race condition
 		 *
		 * Turn the multi-click timer off.  There is
		 * a potential race if a previously-set timer
		 * expires before we execute this call.
		 */
		notify_set_itimer_func((Notify_client)win,
		    (Notify_func)click_timeout, ITIMER_REAL,
		    (struct itimerval *)0, (struct itimerval *)0);

		/*
		 * Determine the major and minor
		 * positions of the mouse
		 */
		xpos = event_x(event) - params->left_margin;
		ypos = event_y(event) - params->top_margin;

		/*
		 * Are we in the margins?
		 */
		if (xpos < 0 || ypos < 0)
			return (NOTIFY_DONE);

		if (iconic) {
			minor = xpos / params->col_size;
			major = ypos / params->row_size;
		} else {
			major = xpos / params->col_size;
			minor = ypos / params->row_size;
		}

		/*
		 * Is it between apps?
		 */
		if (((xpos % params->col_size) <
		    (params->col_offset - params->col_range)) ||
		  ((ypos % params->row_size) <
		    (params->row_offset - params->row_range)) ||
		  ((xpos % params->col_size) > params->col_size -
		    (params->col_offset - params->col_range) ||
		  ((ypos % params->row_size) > params->row_size -
		    (params->row_offset - params->row_range))))
			return (NOTIFY_DONE);

		/*
		 * Check if we have a position with a
		 * real application in it
		 */
		if (major > params->end_major ||
		    (major < params->end_major && minor > params->max_minor) ||
		    (major == params->end_major && minor > params->end_minor))
			return (NOTIFY_DONE);

		/*
		 * The mouse is pointing to a real application
		 */
		newapp = &Mod_array[INDEX(major, minor)];

		/*
		 * Now that we know where the mouse event
		 * occurred, figure out what to do with it.
		 */
		if (event_action(event) == ACTION_MENU) {
			/*
			 * Menu button.  Finish up previous
			 * selection processing if neccessary,
			 * then throw up menu.
			 */
			if (app_pending)
				click_timeout((Notify_client)win, ITIMER_REAL);
			Curapp = newapp;
			menu_app(newapp, win, event);
		} else if (event_action(event) == ACTION_SELECT) {
			if (app_pending && newapp == Curapp) {
				/*
				 * It's a double click -- repaint
				 * showing true selection status,
				 * then run the application's default
				 * menu item.
				 */
				app_pending = (APP_INFO *)0;
				newapp->repaint = 1;
				display_rect(major, minor);
				default_app(newapp, win, event);
			} else {
				if (app_pending)
					/*
					 * It's a click on a different
					 * application -- finish up the
					 * old one.
					 */
					click_timeout(
					    (Notify_client)win, ITIMER_REAL);
				/*
				 * Process this click; it may be the first
				 * click in a double click.  Turn on the
				 * timer and mark click pending.  To avoid
				 * the appearance of sluggishness, we go
				 * ahead and toggle the selection's color.
				 * If it turns out to be a double-click we'll
				 * toggle it back later.
				 */
				Curapp = newapp;
				timer.it_value.tv_usec = click_usecs;
				timer.it_value.tv_sec = 0;
				timer.it_interval.tv_usec = 0;
				timer.it_interval.tv_sec = 0;
				notify_set_itimer_func((Notify_client)win,
				    (Notify_func)click_timeout, ITIMER_REAL,
				    &timer, (struct itimerval *)0);
				app_pending = newapp;
				newapp->repaint = 1;
				display_rect(major, minor);
			}
		}
	}
	return (NOTIFY_DONE);
}

/*
 * ModuleRepaint
 * Repaint callback function for `Mods'.
 *
 * Repaints a superset of the area of the window that has changed.
 * 
 * 1. If current category is NULL, indicating no software to be displayed,
 *	then simply clears the entire screen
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
/*ARGSUSED*/
void
RepaintModules(canvas, paint_window, dpy, xwin, rects)
	Canvas		canvas;
	Xv_window	paint_window;
	Display		*dpy;
	Window		xwin;
	Xv_xrectlist	*rects;
{
	short j, k;
	int rectnum;
	static int savewidth = 0;
	static int saveheight = 0;
	static int Init_done = 0;

	int	newwidth, newheight;

	/*
	 * First repaint is done automatically when we enter xv_main_loop
	 */
 	if (Init_done == 0) {
		Init_done = 1;
 		return;
	}

	newwidth = (int) xv_get(Base_BaseWin->Mods, XV_WIDTH);
	newheight = (int) xv_get(Base_BaseWin->Mods, XV_HEIGHT);

	if (newwidth != savewidth) {
		int	newsbsize = (int) xv_get(Mods_sb, XV_WIDTH);

		Width = newwidth - newsbsize;
		xv_set(Base_BaseWin->Mods, CANVAS_WIDTH, Width, 0);
#ifdef DEBUG
		fprintf(stderr, "Width Resize event:  old = %d, new = %d\n",
			savewidth, newwidth);
#endif DEBUG
	}

	if (newheight != saveheight) {
		Height = newheight;
#ifdef DEBUG
		fprintf(stderr, "Height Resize event:  old = %d, new = %d\n",
			saveheight, newheight);
#endif DEBUG
	}

	if (newwidth != savewidth || newheight != saveheight) {
		savewidth = newwidth;
		saveheight = newheight;

		ResetModules();
	}

	if (get_category() == (Category *)0) {
		XClearArea(dpy, xwin, 0, 0, newwidth, newheight, FALSE);
		return;
	}

	if (rects == NULL) {
		/*
		 * If we receive a NULL pointer, repaint the entire window
		 */
		XClearArea(dpy, xwin, 0, 0, newwidth, newheight, FALSE);
		markdisplay(0, 0, params->end_major, params->max_minor);
	} else {
		/*
		 * Repaint the area specified by the Xv_rectlist rects
		 * The algorithm is simple.  For each rectangle passed
		 * to this routine, determine the lower and upper bounds
		 * of rows and columns affected, then convert to major and
		 * minor indicies.  If there are applications in that area,
		 * mark them as needing repainting.
		 *
		 * NB:  rows and columns are those of the display, not
		 * storage (thus the conversion).
		 */
		short	col_size = params->col_size;
		short	row_size = params->row_size;
		short	max_col = iconic ?
				params->max_minor : params->end_major;
		short	max_row = iconic ?
				params->end_major : params->max_minor;
		short	lowrow, lowcol, highrow, highcol;

		for (rectnum = 0; rectnum < rects->count; rectnum++) {
			short x = (rects->rect_array[rectnum].x -
				params->left_margin);
			short y = (rects->rect_array[rectnum].y -
				params->top_margin);
			short width = rects->rect_array[rectnum].width;
			short height = rects->rect_array[rectnum].height;

			lowrow = (y / row_size <= max_row) ?
			    y / row_size : max_row;

			lowcol = (x / col_size <= max_col) ?
			    x / col_size : max_col;

			highrow = ((y + height) / row_size <= max_row) ?
			    (y + height) / row_size : max_row;

			highcol = ((x + width) / col_size <= max_col) ?
			    (x + width) / col_size : max_col;

			if (iconic)
				markdisplay(lowrow, lowcol, highrow, highcol);
			else
				markdisplay(lowcol, lowrow, highcol, highrow);
		}
	}
	for (j = 0; j <= params->end_major; j++) {
		for (k = 0; k <= params->max_minor; k++) {
			display_rect(j, k);
		}
	}
}

static void
#ifdef __STDC__
markdisplay(short lowmajor,
	short	lowminor,
	short	highmajor,
	short	highminor)
#else
markdisplay(lowmajor, lowminor, highmajor, highminor)
	short	lowmajor;
	short	lowminor;
	short	highmajor;
	short	highminor;
#endif
{
	int j, k;

	if (lowmajor < 0)
		lowmajor = 0;
	if (lowminor < 0)
		lowminor = 0;
	if (highmajor < 0)
		highmajor = 0;
	if (highminor < 0)
		highminor = 0;

	for (j = lowmajor; j <= highmajor ; j++) {
		for (k = lowminor; k <= highminor; k++) {
			Mod_array[INDEX(j, k)].repaint = 1;
		}
	}
}

void
#ifdef __STDC__
DisplayModules(void)
#else
DisplayModules(void)
#endif
{
	RepaintModules(Base_BaseWin->Mods, Mods_pw, display, Mods_xid, 0);
}

/*
 * Display the application in the position row, col
 */
static void
#ifdef __STDC__
display_rect(short major, short minor)
#else
display_rect(major, minor)
	short	major;
	short	minor;
#endif
{
 
	APP_INFO	*app;
	short		y_pos;
	short		x_pos;

	if (major > params->end_major || minor > params->max_minor ||
	    (major == params->end_major && minor > params->end_minor))
		return;

	app = &Mod_array[INDEX(major, minor)];

	if (app->repaint != 1)
		return;

	app->repaint = 0;

	if (iconic) {
		x_pos = minor * params->col_size + params->left_margin;
		y_pos = major * params->row_size + params->top_margin;
		RenderIcon(app, x_pos, y_pos);
	} else {
		x_pos = major * params->col_size + params->left_margin;
		y_pos = minor * params->row_size + params->top_margin;
		RenderText(app, x_pos, y_pos);
	}
}

/*
 * Sets up the display array for the current category,
 * but does not display the modules (call DisplayModules
 * for this).  This routine does fill in the number of
 * dipsplayed and available modules, since DisplayModules
 * does not maintain this information.
 */
void
#ifdef __STDC__
ResetModules(void)
#else
ResetModules()
#endif
{
	int	namefmt, namelen, cols;
	int	icons;
	APP_INFO *app;
	int	newsize;
	int	win_height = xv_get(Base_BaseWin->Mods, XV_HEIGHT);
	int	nmods;
	char	buf[256];
	Category *category = get_category();
	Module	*mod, *parent;
	Modlist	*mlp;
	static	Category *last_category;
	static	int arraysize;

	if (category == (Category *)0) {
		xv_set(Base_BaseWin->BaseNdisp, PANEL_VALUE, "0", NULL);
		xv_set(Base_BaseWin->BaseNmods, PANEL_VALUE, "0", NULL);
		return;
	}

	parent = GetCurrentLevel();

	namefmt = (int)xv_get(BaseMenu_DispWin->DispIconic, PANEL_VALUE);
	namelen = (int)xv_get(BaseMenu_DispWin->DispName, PANEL_VALUE);
	cols = (int)xv_get(BaseMenu_DispWin->DispCols, PANEL_VALUE) + 1;

	/*
	 * Free previously-used resources
	 */
	if (category != last_category && Mod_array != (APP_INFO *)0)
		clear_disp_array(0, 0, params->max_major, params->max_minor);

	icons = 0;
	/*
	 * Determine how many modules to display
	 */
	for (mlp = category->cat_contents, nmods = 0; mlp; mlp = mlp->ml_next) {
		mod = mlp->ml_data;
		if (incluster(mod, parent))
			++nmods;
		if (mod->icon != (File *)0)
			icons++;
        }

	(void) sprintf(buf, "%d", nmods);
	xv_set(Base_BaseWin->BaseNdisp, PANEL_VALUE, buf, NULL);

	(void) sprintf(buf, "%d", category->cat_media->med_nmods);
	xv_set(Base_BaseWin->BaseNmods, PANEL_VALUE, buf, NULL);

	/*
	 * Determine our display mode.  If automatic,
	 * switch to iconic if there are any icons to
	 * display, otherwise go textual.
	 */
	switch (namefmt) {
	case 0:	/* automatic */
		if (icons)
			iconic = 1;
		else
			iconic = 0;
		break;
	case 1:
		iconic = 1;
		break;
	case 2:
	default:
		iconic = 0;
		break;
	}

	if (iconic)
		params = &dpy_params[0];
	else
		params = &dpy_params[1];

	/*
	 * Determine space allocated to icon or textual name.  In
	 * iconic mode, display is laid out in row-major order, with
	 * the number of columns determined by the size of the canvas
	 * and the size required for each icon.  In textual mode, the
	 * diplay is column-major (and paginated) and the number of columns
	 * is determined by the user and the text adjusted accordingly.
	 * We re-size the paint window so we can render all the objects
	 * and let the scrollbar do most of the work.
	 */
	if (iconic) {
		params->col_size = params->glyph_width +
					(2 * params->col_offset);
		params->row_size = params->glyph_height +
				(2 * params->row_offset) + frame_fontsize.y;
		params->max_minor =
		    ((Width - params->left_margin) / params->col_size) - 1;
		if (params->max_minor > nmods)
			params->max_minor = nmods;
		params->max_major =
		    ((nmods + params->max_minor) / (params->max_minor + 1)) - 1;
		Height = params->top_margin +
			(params->row_size * (params->max_major + 1)),
		xv_set(Base_BaseWin->Mods, CANVAS_HEIGHT, Height, 0);
		xv_set(Mods_sb, 
		    SCROLLBAR_PIXELS_PER_UNIT,	params->row_size,
		    SCROLLBAR_OBJECT_LENGTH,	params->max_major + 1,
		    SCROLLBAR_PAGE_LENGTH, win_height / params->row_size,
		    SCROLLBAR_VIEW_LENGTH, win_height / params->row_size,
		    SCROLLBAR_VIEW_START, 0,
		    0);
	} else {
		params->col_size = (Width - params->left_margin) / cols;
		params->row_size = params->glyph_height > frame_fontsize.y ?
			params->glyph_height + (2 * params->row_offset) :
			frame_fontsize.y + (2 * params->row_offset);
		if (nmods == 0)
			params->max_minor = params->max_major = 0;
		else {
			params->max_minor = ((nmods + (cols - 1)) / cols) - 1;
			params->max_major = ((nmods + params->max_minor) /
				(params->max_minor + 1)) - 1;
		}
		Height = params->top_margin +
			(params->row_size * (params->max_minor + 1)),
		xv_set(Base_BaseWin->Mods, CANVAS_HEIGHT, Height, 0);
		xv_set(Mods_sb, 
		    SCROLLBAR_PIXELS_PER_UNIT,	params->row_size,
		    SCROLLBAR_OBJECT_LENGTH,	params->max_minor + 1,
		    SCROLLBAR_PAGE_LENGTH, win_height / params->row_size,
		    SCROLLBAR_VIEW_LENGTH, win_height / params->row_size,
		    SCROLLBAR_VIEW_START, 0,
		    0);
	}
	XClearArea(display, Mods_xid, 0, 0, Width, Height, FALSE);

	newsize = (params->max_major + 1) * (params->max_minor + 1);
	if (newsize > arraysize) {
		if (Mod_array == (APP_INFO *)0)
			Mod_array = (APP_INFO *)
				xmalloc(newsize * sizeof(APP_INFO));
		else
			Mod_array = (APP_INFO *)
				xrealloc(Mod_array, newsize * sizeof(APP_INFO));
		(void) memset((void *)&Mod_array[arraysize], 0,
			(newsize - arraysize) * sizeof (APP_INFO));
		arraysize = newsize;
	}

	params->end_major =
		((nmods + params->max_minor) / (params->max_minor + 1)) - 1;
	params->end_minor = nmods % (params->max_minor + 1);
	if (params->end_minor == 0)
		params->end_minor = params->max_minor;
	else
		params->end_minor -= 1;

	app = Mod_array;
	for (mlp = category->cat_contents; mlp; mlp = mlp->ml_next) {
		if (!incluster(mlp->ml_data, parent))
			continue;

		app->info = mod = mlp->ml_data;
		app->repaint = 1;
		app->name = (char *)0;

		if (!iconic) {	/* textual format */
			char	*impl =
			    mod->arch ? strchr(mod->arch, '.') : (char *)0;
			if (mod->type == PACKAGE && impl != (char *)0) {
				char	namebuf[BUFSIZ];
				/*
				 * Differentiate between multiple architectures
				 */
				(void) sprintf(namebuf, "%s, [%s]",
				    namelen == 0 ?
					mod->full_name : mod->short_name,
				    &impl[1]);	/* skip '.' */
				app->name = xstrdup(namebuf);
			}
		}
		if (app->name == (char *)0) {
			if (namelen == 0)	/* full name */
				app->name = xstrdup(mod->full_name);
			else			/* short names */
				app->name = xstrdup(mod->short_name);
		}

		if (category != last_category) {
			app->simage = (Server_image)0;
			app->xid_simage = (Drawable)0;
		}

		/* Determine width of name in pixels */
		if (frame_fixed)
			app->width = frame_fontsize.x * strlen(app->name);
		else {
			int j;
			app->width = 0;
			for (j = 0; app->name[j] != 0; j++) {
				app->width +=
				    frame_fontwidth[app->name[j] - INSTB_BLANK];
			}
		}
		++app;
	}
	last_category = category;
}

/*
 * This function clears the display array Mod_array
 * from lowmajor, lowminor through highmajor, highminor
 *
 * It does NOT set the next valid position
 * this must be done by the calling routine.
 */
static void
#ifdef __STDC__
clear_disp_array(short lowmajor,
	short	lowminor,
	short	highmajor,
	short	highminor)
#else
clear_disp_array(lowmajor, lowminor, highmajor, highminor)
	short	lowmajor;
	short	lowminor;
	short	highmajor;
	short	highminor;
#endif
{
	APP_INFO	*app;
	int		i, j;

	for (i = lowmajor; i <= highmajor; i++) {
		for (j = lowminor; j <= highminor; j++) {
			app = &Mod_array[INDEX(i, j)];
			xfree(app->name);
			(void) memset((void *)app, 0, sizeof (APP_INFO));
		}
	}
}

static u_short tool_bits[] =  {
#include "icons/swmtool.icon"
};

static u_short large_package_image[] = {
#include "icons/LargePackage.icon"
};

static u_short small_package_image[] = {
#include "icons/TinyPackage.icon"
};

static u_short large_cluster_image[] = {
#include "icons/LargeCluster.icon"
};

static u_short small_cluster_image[] = {
#include "icons/TinyCluster.icon"
};

static void
#ifdef __STDC__
init_font(void)
#else
init_font()
#endif
{
	register int	i;
	XFontStruct	*x_font_info;
	Server_image	Tool_image;
	Icon		Tool_icon;
	Font_string_dims dims;

	/* Calculate individual font widths */

	/* Use the frame's font */
	frame_font = (Xv_Font) xv_get(Base_BaseWin->BaseWin, XV_FONT);

	fixed_font = (Xv_Font) xv_find(Base_BaseWin->BaseWin, FONT,
		FONT_FAMILY,    FONT_FAMILY_DEFAULT_FIXEDWIDTH,
		FONT_STYLE,     xv_get(frame_font, FONT_STYLE),
		FONT_SCALE,     xv_get(frame_font, FONT_SCALE),
		0);

	if (fixed_font == (Xv_Font)0)
		fixed_font = frame_font;

	fixed_fontwidth = xv_get(fixed_font, FONT_DEFAULT_CHAR_WIDTH);
	xv_get(fixed_font, FONT_STRING_DIMS, "000.00 Mb", &dims);
	fixed_sizewidth = dims.width;

	x_font_info = (XFontStruct *)xv_get(frame_font, FONT_INFO);

	for (i = ' '; i <= '~'; i++) {
		if (x_font_info->per_char == NULL)
			frame_fontwidth[i - ' '] =
			    x_font_info->max_bounds.width;
                else
			frame_fontwidth[i-' '] =
			    x_font_info->per_char[i -
			    x_font_info->min_char_or_byte2].width;
	}

	frame_fontsize.x = frame_fontwidth['m'-' '];	/* Widest character */
	frame_fontsize.y = xv_get(frame_font, FONT_DEFAULT_CHAR_HEIGHT);
	frame_fixed = (frame_fontwidth['m'-' '] == frame_fontwidth['i'-' ']);
	/*
	 * Create server image and xid for default glyphs
	 */
	pkg_app_image = server_image_xid(large_package_image,
		PRODUCT_ICON_HEIGHT, PRODUCT_ICON_WIDTH);
	cluster_app_image = server_image_xid(large_cluster_image,
		PRODUCT_ICON_HEIGHT, PRODUCT_ICON_WIDTH);
	pkg_type_image = server_image_xid(small_package_image,
		TYPE_ICON_HEIGHT, TYPE_ICON_WIDTH);
	cluster_type_image = server_image_xid(small_cluster_image,
		TYPE_ICON_HEIGHT, TYPE_ICON_WIDTH);
	/*
	 * Create the icon for the closed tool
	 */
	Tool_image = xv_create(0, SERVER_IMAGE,
		XV_WIDTH, 64,
		XV_HEIGHT, 64,
		SERVER_IMAGE_BITS, tool_bits,
	0);
	Tool_icon = (Icon)xv_create(Base_BaseWin->BaseWin, ICON,
		ICON_IMAGE, Tool_image,
		0);
	xv_set(Base_BaseWin->BaseWin, FRAME_ICON, Tool_icon, 0);
}

static Menu
gen_menu(Menu_item menu_item, char *name, File **client_data)
{
	Menu_item mi;
	Menu	menu;
	register int i;

	/*
	 * Sanity check to make sure we have
	 * something on which to base sub-menu
	 */
	if (client_data == (File **)0 || Curapp == (APP_INFO *)0)
		return ((Menu)0);
	menu = (Menu)xv_get(menu_item, MENU_PULLRIGHT);
	if (menu != (Menu)0) {
		if ((APP_INFO *)xv_get(menu, MENU_CLIENT_DATA) ==
		    Curapp) {
			/*
			 * If the app pointer attached to the menu
			 * matches the current application, we're
			 * already done.
			 */
#ifdef DEBUG
			fprintf(stderr,
				"using existing menu '%s'\n", name);
#endif
			return (menu);
		}
		xv_set(menu, MENU_CLIENT_DATA, Curapp, NULL);
		/*
		 * Don't delete the first item; it's
		 * the title item and doesn't change
		 * from app to app.
		 */
		for (i = (int)xv_get(menu, MENU_NITEMS); i > 1; i--) {
#ifdef DEBUG
			fprintf(stderr, "Destroying item '%s'\n",
			    xv_get(xv_get(menu, MENU_NTH_ITEM, i),
			    MENU_STRING));
#endif
			mi = (Menu_item)xv_get(menu, MENU_NTH_ITEM, i);
			xv_set(menu, MENU_REMOVE, i, NULL);
			xv_destroy(mi);
		}
#ifdef DEBUG
		fprintf(stderr,
		    "re-initializing existing menu '%s'\n", name);
#endif
	} else {
		menu = (Menu)xv_create(NULL, MENU,
		    MENU_TITLE_ITEM,	name,
		    MENU_CLIENT_DATA,	Curapp,
		    MENU_GEN_PIN_WINDOW, Base_BaseWin->BaseWin, name,
		    NULL);
#ifdef DEBUG
		if (menu)
			fprintf(stderr, "created menu '%s'\n", name);
#endif
	}
	while (*client_data) {
		mi = (Menu_item)xv_create(NULL, MENUITEM,
		    MENU_STRING,	(*client_data)->name,
		    MENU_CLIENT_DATA,	*client_data,
		    MENU_NOTIFY_PROC,	file_menu_notify,
		    NULL);
		xv_set(menu, MENU_APPEND_ITEM, mi, NULL);
		client_data++;
	}
	xv_set(menu_item, MENU_PULLRIGHT, menu, NULL);
	return (menu);
}

/*ARGSUSED*/
static void
file_menu_notify(Menu menu, Menu_item menu_item)
{
	/*
	 * Generic file run routine
	 */
#ifdef DEBUG
	fprintf(stderr,
	    "file_menu_notify:  %s\n", xv_get(menu_item, MENU_STRING));
#endif
	runfile((File *)xv_get(menu_item, MENU_CLIENT_DATA));
}

/*
 * Customize the menu for the selected module
 * then display it.
 */
static void
menu_app(APP_INFO *newapp, Xv_window win, Event *event)
{
	register int i;
	Menu_item mi;
	char	*name;
	Function mode = get_mode();

	for (i = (int)xv_get(ModMenu, MENU_NITEMS); i > 0; i--) {
		mi = (Menu_item)xv_get(ModMenu, MENU_NTH_ITEM, i);
		name = (char *)xv_get(mi, MENU_STRING);
		if (name == (char *)0)
			continue;

		if (strcmp(name, "Read About") == 0) {
			if (newapp->info->text) {
				(void) gen_menu(mi, name, newapp->info->text);
				xv_set(mi, MENU_INACTIVE, FALSE, NULL);
			} else
				xv_set(mi, MENU_INACTIVE, TRUE, NULL);
		} else if (strcmp(name, "Run") == 0) {
			if (newapp->info->demo) {
				(void) gen_menu(mi, name, newapp->info->demo);
				xv_set(mi, MENU_INACTIVE, FALSE, NULL);
			} else
				xv_set(mi, MENU_INACTIVE, TRUE, NULL);
		} else if (strcmp(name, "Expand") == 0) {
			if (newapp->info->type == CLUSTER)
				xv_set(mi, MENU_INACTIVE, FALSE, NULL);
			else
				xv_set(mi, MENU_INACTIVE, TRUE, NULL);
		} else if (strcmp(name, "Set Install Directory...") == 0) {
			if (newapp->info->type == UNBUNDLED_4X ||
			    mode == REMOVE)
				xv_set(mi, MENU_INACTIVE, TRUE, NULL);
			else
				xv_set(mi, MENU_INACTIVE, FALSE, NULL);
		}
	}
	menu_show(ModMenu, win, event, 0);
}

/*ARGSUSED*/
static void
default_app(APP_INFO *newapp, Xv_window win, Event *event)
{
	Menu_item mi;
	Menu (*gen_proc)(); 
	Menu pullright;

	mi = (Menu_item)xv_get(ModMenu, MENU_DEFAULT_ITEM);
	if (mi == (Menu_item)0)
		/*
		 * If no default, show properties
		 */
		xv_set(Pkg_PkgWin->PkgWin, XV_SHOW, TRUE, 0);
	else {
		gen_proc = (Menu(*)())xv_get(mi, MENU_GEN_PROC);
		if (gen_proc) {
			/*
			 * If the default item has a
			 * gen proc, run it.
			 */
			gen_proc(mi, MENU_NOTIFY);
		} else {
			/*
			 * If the default item has a
			 * pullright menu, show it.
			 */
#ifdef DEBUG
			fprintf(stderr, "menu item %s has no GEN_PROC\n",
				(char *)xv_get(mi, MENU_STRING));
#endif
			pullright = (Menu)xv_get(mi, MENU_PULLRIGHT);
			if (pullright)
				menu_show(pullright, win, event, 0);
		}
	}
}

static void
#ifdef __STDC__
RenderIcon(APP_INFO *app, short x_pos, short y_pos)
#else
RenderIcon(app, x_pos, y_pos)
	APP_INFO *app;
	short	x_pos;
	short	y_pos;
#endif
{
	Drawable	draw_xid;
	int		need_drawable = 1;
	u_long		func;
	short		start_posx;
	short		i, w;
	char		name[MAXNAMELEN];
	Module		*mod = app->info;
	extern Server_image icon_load_x11bm(char *, char *);

	/*
	 * Create server image for application, if needed
	 */
	if (mod->icon != NULL) {
		if (mod->icon->data == (void *)0) {
			if (mod->icon->type == X11BITMAP)
				mod->icon->data = (void *)icon_load_x11bm(
					mod->icon->path, "Bad icon file");
			else
				mod->icon->data = (void *)icon_load_svrim(
					mod->icon->path, "Bad icon file");
		}
		app->simage = (Server_image)mod->icon->data;

		if (app->simage != XV_NULL) {
			app->xid_simage = (Drawable)xv_get(app->simage, XV_XID);
			need_drawable = 0;
		} else {
			app->xid_simage = XV_NULL;
			need_drawable = 1;
		}
	}

	if (need_drawable) {
		if (mod->type == CLUSTER)
			draw_xid = cluster_app_image;
		else
			draw_xid = pkg_app_image;
	} else
		draw_xid = app->xid_simage;

	/*
	 * Set drawing colors -- draw in reverse
	 * video if the application is selected
	 * but not clicked on, or if not selected
	 * but clicked on (potentially selected).
	 */
	if ((ISSELECTED(mod->status) && app != app_pending) ||
	    (!ISSELECTED(mod->status) && app == app_pending)) {
		Gc_val.foreground = Background;
		Gc_val.background = Foreground;
	} else {
		Gc_val.foreground = Foreground;
		Gc_val.background = Background;
	}

	x_pos += params->col_offset;
	y_pos += params->row_offset;

	/* Now display icon correctly */
	Gc_val.fill_style = FillOpaqueStippled;
	Gc_val.stipple = draw_xid;
	Gc_val.ts_y_origin = y_pos;
	Gc_val.ts_x_origin = x_pos;
	func = GCFillStyle|GCTileStipXOrigin|GCTileStipYOrigin|
	    GCStipple|GCForeground|GCBackground;

	XChangeGC(display, Instb_gc, func, &Gc_val);

	XFillRectangle(display, Mods_xid, Instb_gc,
	    x_pos, y_pos,
	    params->glyph_width, params->glyph_height);

	/*
	 * Draw border around application if already
	 * installed on system:  solid border if same
	 * version fully installed, dashed border if
	 * same version partially installed or different
	 * version partially or fully installed.
	 */
	if (ISLOADED(mod->status)) {
		if (mod->status & (PLOADED|VLOADED))
			Gc_val.line_style = LineOnOffDash;
		else
			Gc_val.line_style = LineSolid;
		Gc_val.line_width = 2;
		if (use_color) {
			Gc_val.foreground = xcolors[BLACK];
			Gc_val.background = xcolors[WHITE];
		} else {
			Gc_val.foreground = Foreground;
			Gc_val.background = Background;
		}
		Gc_val.fill_style = FillSolid;
		Gc_val.stipple = draw_xid;
		Gc_val.ts_y_origin = y_pos - 3;
		Gc_val.ts_x_origin = x_pos - 3;
		func = GCLineStyle|GCLineWidth|GCFillStyle|GCTileStipXOrigin|
			GCTileStipYOrigin|GCStipple|GCForeground|GCBackground ;

		XChangeGC(display, Instb_gc, func, &Gc_val);

		XDrawRectangle(display, Mods_xid, Instb_gc,
		    x_pos - 3, y_pos - 3,
		    params->glyph_width + 6,
		    params->glyph_height + 6);
	}

	/*
	 * Now display the application name
	 */
	(void) strcpy(name, app->name);
	w = app->width;
	/*
	 * Is the name too wide in pixels?
	 */
	if (w > (params->col_size - (2 * NAME_SPACE)) || w > params->col_size) {
		/* truncate and add a `>` */
		w = frame_fontwidth[INSTB_GT - INSTB_BLANK];
		for (i = 0; (name[i] != NULL) &&
		    (w < (params->col_size - (2 * NAME_SPACE))); i++)
			w += frame_fontwidth[name[i] - INSTB_BLANK];

		if(name[i] != NULL) {
			name[i] = NULL;
			name[i - 1] = INSTB_GT;
		}
	}
	start_posx = ((params->col_size - (2 * params->name_margin) - w) / 2) -
		params->col_offset;

	Gc_val.foreground = Foreground;
	Gc_val.background = Background;
	func = GCForeground|GCBackground;
	XChangeGC(display, Instb_tgc, func, &Gc_val);

	XSetFont(display, Instb_tgc, xv_get(frame_font, XV_XID));

 	XDrawString(display, Mods_xid, Instb_tgc,
	    x_pos + params->name_margin + start_posx,
	    y_pos + params->name_margin + params->glyph_height +
		frame_fontsize.y,
	    name, strlen(name));
}

static void
#ifdef __STDC__
RenderText(APP_INFO *app, short x_pos, short y_pos)
#else
RenderText(app, x_pos, y_pos)
	APP_INFO *app;
	short	x_pos;
	short	y_pos;
#endif
{
	Drawable	draw_xid;
	u_long		func, space;
	char		name[MAXNAMELEN];
	char		dots[256];
	char		spacestr[20];
	Module		*mod = app->info;
	register	int i, w;
	short		start_x, end_x, dot_x;

	if (mod->type == CLUSTER)
		draw_xid = cluster_type_image;
	else
		draw_xid = pkg_type_image;
	/*
	 * Set drawing colors -- draw in reverse
	 * video if the application is selected
	 * but not clicked on, or if not selected
	 * but clicked on (potentially selected).
	 */
	if ((ISSELECTED(mod->status) && app != app_pending) ||
	    (!ISSELECTED(mod->status) && app == app_pending)) {
		Gc_val.foreground = Background;
		Gc_val.background = Foreground;
	} else {
		Gc_val.foreground = Foreground;
		Gc_val.background = Background;
	}

	y_pos += params->row_offset;

	/* Now display icon correctly */
	Gc_val.fill_style = FillOpaqueStippled;
	Gc_val.stipple = draw_xid;
	Gc_val.ts_y_origin = y_pos;
	Gc_val.ts_x_origin = x_pos + params->col_offset;
	func = GCFillStyle|GCTileStipXOrigin|GCTileStipYOrigin|
	    GCStipple|GCForeground|GCBackground;

	XChangeGC(display, Instb_gc, func, &Gc_val);

	XFillRectangle(display, Mods_xid, Instb_gc,
	    x_pos + params->col_offset, y_pos,
	    params->glyph_width, params->glyph_height);

	if (use_color) {
		Gc_val.foreground = xcolors[BLACK];
		Gc_val.background = xcolors[WHITE];
	} else {
		Gc_val.foreground = Foreground;
		Gc_val.background = Background;
	}
	/*
	 * Draw border around application if already
	 * installed on system:  solid border if same
	 * version fully installed, dashed border if
	 * same version partially installed or different
	 * version partially or fully installed.
	 */
	if (ISLOADED(mod->status)) {
		if (mod->status & (PLOADED|VLOADED))
			Gc_val.line_style = LineOnOffDash;
		else
			Gc_val.line_style = LineSolid;
		Gc_val.line_width = 1;
		Gc_val.fill_style = FillSolid;
		Gc_val.stipple = draw_xid;
		Gc_val.ts_y_origin = y_pos - 2;
		Gc_val.ts_x_origin = x_pos + params->col_offset - 2;
		func = GCLineStyle|GCLineWidth|GCFillStyle|GCTileStipXOrigin|
			GCTileStipYOrigin|GCStipple|GCForeground|GCBackground ;

		XChangeGC(display, Instb_gc, func, &Gc_val);

		XDrawRectangle(display, Mods_xid, Instb_gc,
		    x_pos + params->col_offset - 2, y_pos - 2,
		    params->glyph_width + 4,
		    params->glyph_height + 4);
	}

	func = GCForeground|GCBackground;
	XChangeGC(display, Instb_tgc, func, &Gc_val);

	start_x = x_pos + params->col_offset +
		params->glyph_width + params->name_margin;
	end_x = x_pos + params->col_size -
		(fixed_sizewidth + (2 * params->name_margin));

	XSetFont(display, Instb_tgc, xv_get(frame_font, XV_XID));

	/*
	 * Now display the application name
	 */
	(void) strcpy(name, app->name);
	w = app->width;
	/*
	 * Is the name too wide in pixels?
	 */
	if (w > (int)(end_x - start_x)) {
		/* truncate and add a `>` */
		w = frame_fontwidth[INSTB_GT - INSTB_BLANK];
		for (i = 0;
		    (name[i] != NULL) && (w < (int)(end_x - start_x)); i++)
			w += frame_fontwidth[name[i] - INSTB_BLANK];

		if(name[i] != NULL) {
			name[i] = NULL;
			name[i - 1] = INSTB_GT;
		}
		dot_x = -1;
	} else {
		char	*str = dots;
		/*
		 * Align the dots
		 */
		dot_x = start_x + app->width;
		dot_x += (fixed_fontwidth - (dot_x % fixed_fontwidth));
		for (i = dot_x; i < (int)end_x; i += fixed_fontwidth)
			*str++ = '.';
		*str = 0;
	}
 	XDrawString(display, Mods_xid, Instb_tgc,
	    start_x, y_pos + frame_fontsize.y, name, strlen(name));

	XSetFont(display, Instb_tgc, xv_get(fixed_font, XV_XID));

	if (dot_x != -1) {
 		XDrawString(display, Mods_xid, Instb_tgc,
		    dot_x, y_pos + frame_fontsize.y,
		    dots, strlen(dots));
	}

	start_x = end_x + params->name_margin;

	space = 0L;
	for (i = 0; i < FS_MAX; i++)
		space += (mod->reqd[ABS][i] + mod->reqd[REL][i]);
	(void) sprintf(spacestr, "%6.2f Mb", ((float)space) / 1024);

 	XDrawString(display, Mods_xid, Instb_tgc,
	    start_x, y_pos + frame_fontsize.y,
	    spacestr, strlen(spacestr));
}

#define	SET_VALUE(f, v)	xv_set((f), PANEL_VALUE, (v) ? (v) : "", NULL)

void
#ifdef __STDC__
FillProperties(void)
#else
FillProperties()
#endif
{
	Pkg_PkgWin_objects *ip = Pkg_PkgWin;
	Module	*mod;
	int	i;
	long	sizes[FS_MAX];
	char	strings[FS_MAX][20];
	char	instbuf[256];
	char	*date;
	Function mode = get_mode();
	static	char *date_unknown;

	if (date_unknown == (char *)0)
		date_unknown = xstrdup(gettext("date unknown"));

	if (Curapp == 0)
		return;

	mod = Curapp->info;

	SET_VALUE(ip->PkgName, mod->full_name);
	SET_VALUE(ip->PkgProd, mod->prod_name ? mod->prod_name :
		mod->product ? mod->product->short_name : gettext("Unknown"));
	SET_VALUE(ip->PkgAbbrev, mod->short_name);
	SET_VALUE(ip->PkgVend, mod->vendor);
	SET_VALUE(ip->PkgVers, mod->version);
	SET_VALUE(ip->PkgDesc, mod->desc);
	SET_VALUE(ip->PkgArch, mod->arch);

	if (mode == INSTALL) {
		if (ISSELECTED(mod->status))
			(void) sprintf(instbuf, "%.*s",
			    sizeof (instbuf),
			    gettext("Selected for installation"));
		else
			(void) sprintf(instbuf, "%.*s",
			    sizeof (instbuf),
			    gettext("Available for installation"));
	} else {
		date = mod->instdate && mod->instdate[0] ?
			mod->instdate : date_unknown;

		if (ISSELECTED(mod->status))
			(void) sprintf(instbuf, "%.*s",
			    sizeof (instbuf),
			    gettext("Selected for removal"));
		else if (mod->status & PLOADED)
			(void) sprintf(instbuf, "%.*s (%s)",
			    sizeof (instbuf) - strlen(date) - 4,
			    gettext("Partially Installed"), date);
		else
			(void) sprintf(instbuf, "%.*s (%s)",
			    sizeof (instbuf) - strlen(date) - 4,
			    gettext("Installed"), date);
	}
	xv_set(ip->PkgStatus, PANEL_VALUE, instbuf, NULL);

	if (strcmp(mod->instdir, "/") == 0) {
		for (i = 0; i < FS_MAX; i++) {
			sizes[i] = mod->reqd[ABS][i] + mod->reqd[REL][i];
		}
	} else {
		(void) memset((char *)sizes, 0, sizeof (sizes));
		for (i = 0; i < FS_MAX; i++) {
			sizes[i] += mod->reqd[ABS][i];
			sizes[mod->basei] += mod->reqd[REL][i];
		}
	}
	for (i = 0; i < FS_MAX; i++)
		(void) sprintf(strings[i], "%6.2f", (float)sizes[i] / 1024);

	xv_set(ip->PkgRoot, PANEL_VALUE, strings[FS_ROOT], NULL);
	xv_set(ip->PkgUsr, PANEL_VALUE, strings[FS_USR], NULL);
	xv_set(ip->PkgOpt, PANEL_VALUE, strings[FS_OPT], NULL);
	xv_set(ip->PkgVar, PANEL_VALUE, strings[FS_VAR], NULL);
	xv_set(ip->PkgExport, PANEL_VALUE, strings[FS_EXPORT], NULL);
	xv_set(ip->PkgOpenwin, PANEL_VALUE, strings[FS_USROWN], NULL);
}

/*
 * Called when user chooses select/deselect-all
 * from edit menu.  Selection only applies to
 * modules matching current category and cluster;
 * de-selection applies to ALL selected modules
 * (on current media).
 */
void
SelectAllModules(select)
	int	select;	/* =1 if selecting, 0 if de-selecting */
{
	Function mode = get_mode();
	Category *category = get_category();
	Media	*media = get_media();
	Module	*mod, *parent;
	Modlist	*mlp, *first;
	register int i, j;

	parent = GetCurrentLevel();

	if (mode == INSTALL) {
		if (category == (Category *)0 ||
		    category->cat_contents == (Modlist *)0)
			return;
		first = category->cat_contents;
	} else if (mode == REMOVE) {
		if (media == (Media *)0 || media->med_contents == (Modlist *)0)
			return;
		first = media->med_contents;
	}

	for (mlp = first; mlp; mlp = mlp->ml_next) {
		mod = mlp->ml_data;
		/*
		 * Semantics of select and de-select are
		 * slightly different.  Select operates
		 * on modules that match category and
		 * cluster criteria, de-select operates
		 * on ALL selected modules.
		 */
		if (!select && ISSELECTED(mod->status))
			toggle_module(mod, mode);
		else if (incluster(mod, parent) &&
		    select && !ISSELECTED(mod->status))
			toggle_module(mod, mode);
        }
	if ((mode == INSTALL && notinstalled) ||
	    (mode == REMOVE && notremoved))
		xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, FALSE, NULL);
	else
		xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, TRUE, NULL);

	UpdateMeter(0);

	markdisplay(0, 0, params->end_major, params->max_minor);

	for (i = 0; i <= params->end_major; i++)
		for (j = 0; j <= params->max_minor; j++)
			display_rect(i, j);
}

Module *
#ifdef __STDC__
GetCurrentModule(void)
#else
GetCurrentModule(void)
#endif
{
	Module	*info = (Module *)0;

	if (Curapp)
		info = Curapp->info;
	return (info);
}

void
#ifdef __STDC__
GetBasedir(void)
#else
GetBasedir()
#endif
{
	Panel_item pi = Dir_DirWin->DirName;

	if (Curapp == (APP_INFO *)0) {
		xv_set(pi, PANEL_VALUE, "", NULL);
		return;
	}
	xv_set(pi,
		PANEL_CLIENT_DATA,	Curapp->info,
		PANEL_VALUE,		Curapp->info->instdir,
		NULL);
}

void
#ifdef __STDC__
SetBasedir(void)
#else
SetBasedir()
#endif
{
	Panel_item pi = Dir_DirWin->DirName;
	Module	*mod;
	char	*name;

	name = (char *)xv_get(pi, PANEL_VALUE);
	mod = (Module *)xv_get(pi, PANEL_CLIENT_DATA);

	(void) strcpy(mod->basedir, name);
	set_pkg_dir(mod);
}
