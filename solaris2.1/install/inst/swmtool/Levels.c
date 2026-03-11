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
#ident  "@(#)Levels.c 1.2 92/06/23"

/*
 * Level.c - Create and manipulate levels canvas
 */

#include "defs.h"
#include "xview.h"
#include <string.h>
#include <ctype.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/font.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/termsw.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <xview/cms.h>
#include <xview/openmenu.h>
#include <xview/rect.h>
#include <xview/win_input.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "swmtool.h"
#include "Display.h"

typedef enum { INSTB_FALSE = 0, INSTB_TRUE = 1 } BOOLEAN;

#define	GLYPH_HEIGHT	32
#define	GLYPH_WIDTH	32

#define	COL_OFFSET	20
#define	COL_SEGOFFSET	26
#define	COL_RANGE	8

#define	TOP_MARGIN	0
#define	LEFT_MARGIN	16

#define	NAME_SPACE	4

#define	INSTB_GT	'>'
#define	INSTB_HYPHEN	'-'
#define	INSTB_BLANK	' '

static	int	Column_incr;

static	u_long		Foreground;
static	u_long		Background;

static	struct pr_size	Instb_fontsize;
static	short		Instb_fontwidth[96];
static	GC		Instb_gc, Instb_tgc;
static	XGCValues	Gc_val;
static	Xv_Font		Instb_font;
static	BOOLEAN		Instb_fixed;

static	Menu_item	prev_level;

static	Drawable	open_image;
static	Drawable	closed_image;

static	int		Endcolumn;
static	int		Maxcolumn;

static	int		Width;
static	int		Height;

static	Xv_window	level_cnvs_pw;
static	Window		level_cnvs_xid;

static	APP_INFO	*Curlevel;

#ifdef __STDC__
static void init_gc(void);
static void markdisplay(short, short);
static void display_rect(short, Display *, Window);
static void level_notify(APP_INFO *, int);
static void clear_levels(int, int);
static void init_font(void);

#else
#endif

/*
 * Create object `level_cnvs' in the specified instance.
 */
/*ARGSUSED*/
void
InitLevels(ip, owner)
	caddr_t		ip;
	Xv_opaque	owner;
{
	/*LINTED [alignment ok]*/
	Base_BaseWin_objects *objects = (Base_BaseWin_objects *)ip;
	Menu	menu;

	menu = (Menu)xv_get(Base_BaseWin->BaseView, PANEL_ITEM_MENU);
	prev_level = (Menu_item)xv_find(menu, MENUITEM,
		MENU_STRING,	"Prev Level",
		NULL);

	Width = (int) xv_get(Base_BaseWin->Levels, CANVAS_WIDTH);
	Height = (int) xv_get(Base_BaseWin->Levels, CANVAS_HEIGHT);

	level_cnvs_pw = xv_get(objects->Levels, CANVAS_NTH_PAINT_WINDOW, 0);
	level_cnvs_xid = xv_get(level_cnvs_pw, XV_XID);

	/* Set colormap, font, and graphical context for window */
	init_font();
	/*
	 * Determine space allocated to icon, based on height of characters
	 */
	Column_incr = GLYPH_WIDTH + (2 * COL_OFFSET);

	InitColors(objects->Levels, WHITE);
	init_gc();

	Maxcolumn = MAXNUMCOLUMN - 1;
	Endcolumn = -1;

	clear_levels(0, Maxcolumn);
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
		Background = xcolors[APP_BG];
		Foreground = xcolors[APP_FG];
	} else {
		Gc_val.foreground = BlackPixel(display, DefaultScreen(display));
		Gc_val.background = WhitePixel(display, DefaultScreen(display));
		Foreground = BlackPixel(display, DefaultScreen(display));
		Background = WhitePixel(display, DefaultScreen(display));
	}
	Gc_val.fill_style = FillOpaqueStippled;
	Instb_gc = (GC)XCreateGC(display, level_cnvs_xid,
	    (GCForeground | GCBackground | GCFillStyle), &Gc_val);
	Instb_tgc =  (GC)XCreateGC(display, level_cnvs_xid,
	    (GCForeground|GCBackground), &Gc_val);
        (void) XSetFont(display, Instb_tgc, xv_get(Instb_font, XV_XID));
        if (Instb_gc == 0 || Instb_tgc == 0) {
                fprintf(stderr,"GC create failed\n");
		fprintf(stderr, "Internal Error");
                exit(1);
        }
}

/*
 * Event callback function for `Levels'.
 */
/*ARGSUSED*/
Notify_value 
SelectLevel(win, event, arg, type)
	Xv_Window	win;
	Event		*event;
	Notify_arg	arg;
	Notify_event_type type;
{
	int	col;
	int 	xpos;
	int	ypos;
	APP_INFO	*newapp;
	
	if (event_action(event) == ACTION_SELECT && event_is_up(event)) {
		/*
		 * Determine the row and column of the mouse
		 */
		xpos = event_x(event) - LEFT_MARGIN;
		
		ypos = event_y(event) - TOP_MARGIN;

		/* Are we in the margins */
		if (xpos < 0 || ypos < 0)
			return (NOTIFY_DONE);

		col = xpos / Column_incr;
		
		/*
		 * Check if we have a position with a real application
		 * in it
		 */
		/* Is it beyond existing apps */
		if (col > Endcolumn)
			return (NOTIFY_DONE);
		/* Is it between apps */
		if ( ((xpos % Column_incr) < (COL_OFFSET - COL_RANGE)) ||
		    ((xpos % Column_incr) > COL_OFFSET +
		    COL_RANGE + GLYPH_WIDTH))
			return (NOTIFY_DONE);

		/* The mouse is pointing to a real application */
		newapp = &Level_array[col];

		level_notify(newapp, col);
	
	}
	return (NOTIFY_DONE);
}

/*
 * LevelRepaint -- it's a small and easy canvas -- just
 * repaint the whole thing.
 */
/*ARGSUSED*/
void
RepaintLevels(canvas, paint_window, dpy, xwin, rects)
	Canvas		canvas;
	Xv_window	paint_window;
	Display		*dpy;
	Window		xwin;
	Xv_xrectlist	*rects;
{
	short 	lowcol;
	int	newwidth, newheight;

	newwidth = (int) xv_get(Base_BaseWin->Levels, XV_WIDTH);
	newheight = (int) xv_get(Base_BaseWin->Levels, XV_HEIGHT);

	if (newwidth != Width) {
#ifdef DEBUG
		fprintf(stderr,
		    "Width Resize event, old width = %d, new width = %d\n",
			Width, newwidth);
#endif DEBUG
		Width = newwidth;
		xv_set(Base_BaseWin->Levels, CANVAS_WIDTH, Width, 0);
	}
	if (newheight != Height) {
#ifdef DEBUG
		fprintf(stderr,
		    "Height Resize event, old height = %d, new height = %d\n",
			Height, newheight);
#endif DEBUG
		xv_set(Base_BaseWin->Levels, CANVAS_HEIGHT, Height, 0);
	}

	markdisplay(0, Maxcolumn);

	for (lowcol = 0; lowcol <= (int)Maxcolumn; lowcol++)
		display_rect(lowcol, dpy, xwin);
	return;
}

static void
#ifdef __STDC__
markdisplay(short lowcol, short highcol)
#else
markdisplay(lowcol, highcol)
	short	lowcol;
	short	highcol;
#endif
{
	int i;

	if (lowcol < 0)
		lowcol = 0;
	if (highcol < 0)
		highcol = 0;

	for (i = lowcol; i <= highcol; i++)
		Level_array[i].repaint = 1;
}
/*
 * Display the application in the position col
 */
static void
#ifdef __STDC__
display_rect(short col, Display *dpy, Window xwin)
#else
display_rect(short, Display *, Window)
	short	col;
	Display	*dpy;
	Window	xwin;
#endif
{
	APP_INFO	*level;
	unsigned long	func;
	Drawable	draw_xid;
	short		y_pos;
	short		x_pos;
	short		start_posx;
	short		i, w;
	char		name[MAXNAMELEN];
	char		name2[MAXNAMELEN];
	int		splitline;

	if (col > Endcolumn)
		return;

	level = &Level_array[col];
	level->repaint = 0;

	x_pos = col * Column_incr + LEFT_MARGIN;
	y_pos = TOP_MARGIN;

	Gc_val.foreground = Foreground;
	Gc_val.background = Background;

	if (level <= Curlevel)
		level->xid_simage = open_image;
	else
		level->xid_simage = closed_image;

	draw_xid = level->xid_simage;
	
	/* Now display icon correctly */
	Gc_val.fill_style = FillOpaqueStippled;
	Gc_val.stipple = draw_xid;
	Gc_val.ts_y_origin = y_pos;
	Gc_val.ts_x_origin = x_pos + COL_OFFSET;
	func = GCFillStyle|GCTileStipXOrigin|GCTileStipYOrigin|
	    GCStipple|GCForeground|GCBackground ;

	XChangeGC(dpy, Instb_gc, func, &Gc_val);

	XFillRectangle(dpy, xwin, Instb_gc, x_pos + COL_OFFSET,
	    y_pos, GLYPH_WIDTH, GLYPH_HEIGHT);

	/* Now display the level name */
	strcpy(name, level->name);
	/* Is the name too wide in pixels */
	splitline = 0;
	if (level->width > (Column_incr - (2 * NAME_SPACE)) ) {
		/*
		 * truncate first line and add a `-`
		 */
		w = Instb_fontwidth[INSTB_HYPHEN - INSTB_BLANK];
		for (i = 0; (name[i] != NULL) &&
		    w < (Column_incr - (2 * NAME_SPACE)); i++)
			w += Instb_fontwidth[name[i] - INSTB_BLANK];
		if(name[i]) {
			name[i] = '\0';
			splitline = i - 1;
			if (isspace((u_char)name[splitline]) == 0 &&
			    isspace((u_char)name[splitline - 1]) == 0)
				name[splitline] = INSTB_HYPHEN;
			else
				name[splitline] = INSTB_BLANK;
		}
		/*
		 * truncate second line and add a '>'
		 * (if neccessary)
		 */
		while (isspace((u_char)level->name[splitline]))
			splitline++;
		strcpy(name2, &level->name[splitline]);
		w = Instb_fontwidth[INSTB_GT - INSTB_BLANK];
		for (i = 0; (name2[i] != NULL) &&
		    w < (Column_incr - (2 * NAME_SPACE)); i++)
			w += Instb_fontwidth[name2[i] - INSTB_BLANK];
		if (name2[i]) {
			name2[i] = '\0';
			name2[i - 1] = INSTB_GT;
		}
		start_posx = 0;
	} else
		start_posx =
			(Column_incr - (2 * NAME_SPACE) - level->width) / 2;

 	XDrawString(dpy, xwin, Instb_tgc,
	    x_pos + NAME_SPACE + start_posx,
	    y_pos + GLYPH_HEIGHT + Instb_fontsize.y / 2,
	    name, strlen(name));

	if (splitline) {
 		XDrawString(dpy, xwin, Instb_tgc,
		    x_pos + NAME_SPACE + start_posx,
		    y_pos + GLYPH_HEIGHT + (Instb_fontsize.y * 1.5),
		    name2, strlen(name2));
	}
}

static u_short open[] = {
#include "icons/OpenBox.icon"
};

static u_short closed[] = {
#include "icons/ClosedBox.icon"
};

/*
 * This function clears the display array Level_array
 * from lowrow, lowcol through highrow, highcol
 *
 * It does NOT set the next valid position
 * this must be done by the calling routine.
 */
static void
clear_levels(lowcol, highcol)
	int	lowcol;
	int	highcol;
{
	int i;
	for (i = lowcol; i <= highcol; i++) {
		if (Level_array[i].name)
			free(Level_array[i].name);
		memset((void *)&Level_array[i], 0, sizeof (APP_INFO));
	}
}

static void
#ifdef __STDC__
init_font(void)
#else
init_font()
#endif
{
	register int i;		/* Index */
	XFontStruct	*x_font_info;

	/* Calculate individual font widths */

	/* Setup font */
#ifdef OW_I18N
	Instb_font = (Xv_Font )xv_find(Base_BaseWin->BaseWin, FONT,
		FONT_FAMILY,	FONT_FAMILY_SANS_SERIF,
		FONT_STYLE,	FONT_STYLE_NORMAL,
		FONT_SCALE,	WIN_SCALE_SMALL,
		0);
#else
	Instb_font = (Xv_Font ) xv_find(Base_BaseWin->BaseWin, FONT,
		FONT_FAMILY,	FONT_FAMILY_LUCIDA,
		FONT_STYLE,	FONT_STYLE_NORMAL,
		/*FONT_SIZE,	10,*/
		FONT_SCALE,	WIN_SCALE_SMALL,
		0);
#endif

	if (!Instb_font) {
		fprintf(stderr,
		    "WARNING:  Lucida font unavailable, using frame font");
		/* Use the frame's font */
		Instb_font = (Xv_Font) xv_get(Base_BaseWin->BaseWin, XV_FONT);
	}
	
	x_font_info = (XFontStruct *)xv_get(Instb_font, FONT_INFO);

	for ( i = ' '; i <= '~'; i++ ) {
		if (x_font_info->per_char == NULL)
		     Instb_fontwidth[i - ' '] = x_font_info->max_bounds.width;
                else
			Instb_fontwidth[i-' '] = x_font_info->per_char[i -
				x_font_info->min_char_or_byte2].width;
	}

	Instb_fontsize.x = Instb_fontwidth['m'-' '];	/* Widest character */
	Instb_fontsize.y = xv_get(Instb_font, FONT_DEFAULT_CHAR_HEIGHT);
	Instb_fixed = (Instb_fontwidth['m'-' '] == Instb_fontwidth['i'-' ']);

	/*
	 * Create server image and xid for default glyphs
	 */
	open_image = server_image_xid(open, GLYPH_HEIGHT, GLYPH_WIDTH);
	closed_image = server_image_xid(closed, GLYPH_HEIGHT, GLYPH_WIDTH);
}

static void
level_notify(newlevel, col)
	APP_INFO *newlevel;
	int	col;
{
	register int i;

#ifdef DEBUG
	fprintf(stderr, "Clicked on %s, column %d\n", newlevel->name, col); 
#endif

	if (Curlevel == newlevel)
		return;

	Curlevel = newlevel;

	if (col == 0)
		xv_set(prev_level, MENU_INACTIVE, TRUE, NULL);
	else
		xv_set(prev_level, MENU_INACTIVE, FALSE, NULL);

	for (i = 0; i <= Endcolumn; i++)
		display_rect(i, display, level_cnvs_xid);

	ResetModules();
	DisplayModules();
}

void
ClearLevels(void)
{
	Endcolumn = -1;
	clear_levels(0, Maxcolumn);
	XClearArea(display, level_cnvs_xid, 0, 0, Width, Height, FALSE);
}

/*
 * Sets current level.  If <>, set new root.
 * If not a new root, look for level in level
 * path.  Caller should get parent with a call
 * to PrevLevel.
 *
 * Sets Endcolumn.
 */
void
SetLevel(name, info)
	char	*name;
	Module	*info;
{
	register int i;
	register char *cp;
	APP_INFO *lp;
	int	width;
	int	col;

	/*
	 * Determine width of name in pixels
	 */
	if (name != (char *)0) {
		if (Instb_fixed)
			width = Instb_fontsize.x * strlen(name);
		else {
			width = 0;
			for (cp = name; *cp != 0; cp++)
				width += Instb_fontwidth[*cp - INSTB_BLANK];
		}
	}
	if (info == (Module *)0) {
		/*
		 * Either new or current root.
		 */
		lp = Level_array;
		if (name != (char *)0) {
			/*
			 * If info and name are both NULL, it's
			 * a request to return to the root level.
			 * If name is not NULL, it's a new root
			 * level.  Reset the path.
			 */
			ClearLevels();
			lp->name = xstrdup(name);
			lp->width = width;
			Endcolumn = 0;
#ifdef DEBUG
			fprintf(stderr, "New root is %s\n", lp->name);
		} else
			fprintf(stderr, "Return to root %s\n", lp->name);
#else
		}
#endif
		xv_set(prev_level, MENU_INACTIVE, TRUE, NULL);
	} else {
		/*
		 * See if this level is in the path.
		 */
		for (lp = Level_array, col = 0; lp->name; lp++, col++) {
			if (lp->info == info)
				break;
		}
		if (lp->name == (char *)0) {
			/*
			 * If not in path, it's either the
			 * next level or a new branch.
			 */
			if (Endcolumn == col) {
				/*
				 * next level
				 */
				Endcolumn += 1;
#ifdef DEBUG
				fprintf(stderr, "Add level %s\n", name);
#endif
			} else {
				/*
				 * new branch
				 */
				col = (Curlevel - Level_array) + 1;
				clear_levels(col, Maxcolumn);
				Endcolumn = col;
				lp = &Level_array[col];
				XClearArea(display, level_cnvs_xid,
					0, 0, Width, Height, FALSE);
#ifdef DEBUG
				fprintf(stderr, "New branch %s\n", name);
#endif
			}
			lp->name = xstrdup(name);
			lp->width = width;
			lp->info = info;
		}
		xv_set(prev_level, MENU_INACTIVE, FALSE, NULL);
	}
	lp->repaint = 1;
	lp->simage = (Server_image)0;
	lp->xid_simage = (Drawable)0;

	Curlevel = lp;

	for (i = 0; i <= Endcolumn; i++)
		display_rect(i, display, level_cnvs_xid);
}

/*
 * Returns current level, or NULL if no levels set or at root.
 */
Module *
#ifdef __STDC__
GetCurrentLevel(void)
#else
GetCurrentLevel()
#endif
{
	if (Curlevel && Curlevel->info) {
#ifdef DEBUG
		fprintf(stderr, "This level is %s\n",
			Curlevel->info->full_name);
#endif
		return (Curlevel->info);
	}
#ifdef DEBUG
	fprintf(stderr, "Current level is %s\n",
		Curlevel ? Curlevel->name : "not set");
#endif
	return ((Module *)0);
}

/*
 * Display previous level or do nothing
 * if no levels set or we are at root.
 */
void
#ifdef __STDC__
GetPreviousLevel(void)
#else
GetPreviousLevel()
#endif
{
	APP_INFO	*prev;

	/*
	 * The current level must be set (Curlevel)
	 * and must not be the root (Curlevel->info)
	 */
	if (Curlevel != (APP_INFO *)0 && Curlevel->info != (Module *)0) {
		prev = Curlevel - 1;
		if (prev->info != (Module *)0)
			/*
			 * Previous level is not root
			 */
			SetLevel(prev->info->full_name, prev->info);
		else
			/*
			 * now at root level
			 */
			SetLevel((char *)0, (Module *)0);
		ResetModules();
		DisplayModules();
	}
}

void
GetNextLevel()
{
	Module	*info = GetCurrentModule();

	if (info->type != CLUSTER)
		return;
 
	SetLevel(info->full_name, info);
	ResetModules();
	DisplayModules();
}
