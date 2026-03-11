#include <sys/param.h>
#ifndef lint
static 	char sccsid[] = "@(#)resource.c 2.1 91/05/16 Copyr 1991 Sun Micro";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <xview/text.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/xview.h>

#include <X11/Xlib.h>
#include <X11/Xresource.h>

#include "glob.h"
#include "tool.h"

#define MT_DESKSETDEFAULTS	"%s/.desksetdefaults"

extern  Menu    mt_edit_menu, mt_file_menu, mt_view_menu, mt_compose_menu;

static void	get_int_pair();
static char	*get_win_resource();
static char	*get_menu_resource();
static void	set_win_resource();
static void	set_menu_resource();
static void	get_icon_coordinates();

static XrmDatabase merged_db;
static XrmDatabase deskset_db;

static char	*deskset_class = "Deskset";
static char	*deskset_name  = "deskset";
static char	*app_class = "Mailtool";
static char	*app_name = "mailtool";

static void
get_icon_coordinates(frame, x_p, y_p)

	Frame	frame;
	int	*x_p, *y_p;

{
	Window	child;

	/*
	 * This is the only known way of getting valid coordinates
	 * for an icon.  sigh
	 */
	XTranslateCoordinates((Display *)xv_get(frame, XV_DISPLAY),
		xv_get(xv_get(frame, FRAME_ICON), XV_XID),
		xv_get(xv_get(xv_get(frame, FRAME_ICON), XV_ROOT), XV_XID),
		0, 0, x_p, y_p, &child);
	return;
}

static void
get_int_pair(string, n1_p, n2_p)

	char	*string;
	int	*n1_p, *n2_p;

{
	char	buf[LINE_SIZE];
	char	*p;

	strcpy(buf, string);

	if ((p = (char *)strtok(buf, " ")) == NULL)
		return;

	*n1_p = atoi(p);

	if ((p = (char *)strtok(NULL, " ")) == NULL)
		return;

	*n2_p = atoi(p);

	return;
}

static char *
get_win_resource(db, win_no, name_str, class_str)

	XrmDatabase	db;
	int		win_no;
	char		*name_str;
	char		*class_str;

{
	char cstr[MT_SHORT_LINE], nstr[MT_SHORT_LINE], str[MT_SHORT_LINE] ;
	char		*type;
	XrmValue	value;

	(void)sprintf(cstr, "%s.%s.%s", deskset_class, app_class,
		class_str);

	(void)sprintf(str, name_str, win_no);
	(void)sprintf(nstr, "%s.%s.%s", deskset_name, app_name, str);

	if (XrmGetResource(db, nstr, cstr, &type, &value)) {
		return(value.addr);
	} else {
		return(NULL);
	}
	
}

static char *
get_menu_resource(db, win_no, menu_str, name_str, class_str)

	XrmDatabase	db;
	int		win_no;
	char		*menu_str;
	char		*name_str;
	char		*class_str;

{
	char cstr[MT_SHORT_LINE], nstr[MT_SHORT_LINE];
	char buf[MT_SHORT_LINE];
	XrmValue	value;
	char		*type;

	/* Get a compose menu default. We query something like:
	 * c_str = Deskset.Mailtool.Compwin.Menu.default
	 * n_str = deskset.mailtool.compwin1.delivermenu.default
	 */
	(void)sprintf(cstr, "%s.%s.%s", deskset_class, app_class, class_str);

	(void)sprintf(buf, name_str, win_no, menu_str);
	(void)sprintf(nstr, "%s.%s.%s", deskset_name, app_name, buf);

	if (XrmGetResource(db, nstr, cstr, &type, &value)) {
		return(value.addr);
	} else {
		return(NULL);
	}
}

static void
set_win_resource(db, win_no, name_str, value)

	XrmDatabase	*db;
	int		win_no;
	char		*name_str;
	char		*value;

{
	char resource_str[MT_SHORT_LINE], buf[MT_SHORT_LINE];

	(void)sprintf(buf, name_str, win_no);
	(void)sprintf(resource_str, "%s.%s.%s", deskset_name, app_name,
				buf);
	XrmPutStringResource(db, resource_str, value);
	return;
}

static void
set_menu_resource(db, win_no, menu_str, name_str, value)

	XrmDatabase	*db;
	int		win_no;
	char		*menu_str;
	char		*name_str;
	char		*value;

{
	char resource[MT_SHORT_LINE], buf[MT_SHORT_LINE];

	(void)sprintf(buf, name_str, win_no, menu_str);
	(void)sprintf(resource, "%s.%s.%s", deskset_name, app_name, buf);
	XrmPutStringResource(db, resource, value);

	return;
}

static
set_menu_default(menu, default_item)

	Menu	menu;
	int	default_item;

{
	int	nitems;

	/* Set the default on a menu.  Check for out of bounds value */

	nitems = (int)xv_get(menu, MENU_NITEMS);

	if (default_item < 1 || default_item > nitems)
		return(-1);

	xv_set(menu, MENU_DEFAULT, default_item, 0);

	return(default_item);
}


/*  Get the resource databases. These are looked for in the following ways:
 *
 *  Classname file in the app-defaults directory. In this case, Classname
 *  is Deskset.
 *
 *  Classname file in the directory specified by the XUSERFILESEARCHPATH
 *  or XAPPLRESDIR environment variable.
 *
 *  Property set using xrdb, accessible through the XResourceManagerString
 *  macro or, if that is empty, the ~/.Xdefaults file.
 *
 *  XENVIRONMENT environment variable or, if not set, .Xdefaults-hostname
 *  file.
 *
 *  DESKSETDEFAULTS environment variable or, if not set, the
 *  ~/.desksetdefaults file
 *
 * This code was stolen from clock and modified slightly
 */
 
void
mt_load_resource_dbs(dpy)

	Display	*dpy;
{
	XrmDatabase db;
	char name[MAXPATHLEN];
	char *ptr;
	char	*home_path;
	int len;

	/* Set to name specified by -name
	app_name = name;
	*/

	XrmInitialize();
	(void)sprintf(name, "/usr/lib/X11/app-defaults/%s", deskset_class);

	home_path = getenv("HOME");

	/* Get applications defaults file, if any. */

	db = XrmGetFileDatabase(name);
	XrmMergeDatabases(db, &merged_db);

	/* Merge server defaults, created by xrdb.
	 * If not defined, use ~/.Xdefaults.
	 */
  	if (XResourceManagerString(dpy) != NULL)
		db = XrmGetStringDatabase((char *)XResourceManagerString(dpy));
	else {
		(void)sprintf(name, "%s/.Xdefaults", home_path);
		db = XrmGetFileDatabase(name);
	}
	XrmMergeDatabases(db, &merged_db);

	/*  Open XENVIRONMENT file or, if not defined, the .Xdefaults, and merge
	 *  into existing database.
	 */
	if ((ptr = getenv("XENVIRONMENT")) == NULL) {
		(void)sprintf(name, "%s/.Xdefaults-", home_path);
		len = strlen(name);
		(void)gethostname(name+len, 1024-len);
		db = XrmGetFileDatabase(name);
	} else {
		db = XrmGetFileDatabase(ptr);
	}

	XrmMergeDatabases(db, &merged_db);

	/*  Finally merge in Deskset defaults via DESKSETDEFAULTS or, if not
	 *  defined, the ~/.desksetdefaults file.
	 */
	if ((ptr = getenv("DESKSETDEFAULTS")) == NULL) {
		(void)sprintf(name, MT_DESKSETDEFAULTS, getenv("HOME"));
		db = XrmGetFileDatabase(name);
	} else
		db = XrmGetFileDatabase(ptr);
	XrmMergeDatabases(db, &merged_db) ;      
	return;
}

void
mt_start_resource_save()
{
	char	*p;
	char	path[MAXPATHLEN];

	if (deskset_db != NULL)
		XrmDestroyDatabase(deskset_db);

	if ((p = getenv("DESKSETDEFAULTS")) == NULL) {
		sprintf(path, MT_DESKSETDEFAULTS, getenv("HOME"));
		p = path;
	}
		
	deskset_db = XrmGetFileDatabase(p);

	return;
}

void
mt_complete_resource_save()

{
	char	*p;
	char	path[MAXPATHLEN];

	if (deskset_db == NULL)
		return;

	if ((p = getenv("DESKSETDEFAULTS")) == NULL) {
		sprintf(path, MT_DESKSETDEFAULTS, getenv("HOME"));
		p = path;
	}
		
	XrmPutFileDatabase(deskset_db, p);

	return;
}

void
mt_save_compose_defaults(rpd, win_no)

	struct reply_panel_data	*rpd;
	int			win_no;

{
	Rect	win_rect;
	int	x, y;
	int	n;
	char	value[MT_SHORT_LINE];

	(void)frame_get_rect(rpd->frame, &win_rect);
	(void)sprintf(value, "%d %d", win_rect.r_left, win_rect.r_top);
	set_win_resource(&deskset_db, win_no, "compwin%d.position", value);

	(void)sprintf(value, "%d %d", win_rect.r_width, win_rect.r_height);
	set_win_resource(&deskset_db, win_no, "compwin%d.size", value);

	get_icon_coordinates(rpd->frame, &x, &y);
	(void)sprintf(value, "%d %d", x, y);
	set_win_resource(&deskset_db, win_no, "compwin%d.icon_position", value);

	n = (int)xv_get((Menu)xv_get(rpd->deliver_item, PANEL_ITEM_MENU),
			MENU_DEFAULT);
	(void)sprintf(value, "%d", n);
	set_menu_resource(&deskset_db, win_no, "deliver",
			  "compwin%d.%smenu.default", value);
	return;
}

void
mt_compose_defaults(rpd, n)

	struct reply_panel_data	*rpd;
	int			n;

{
	char	*value;
	int	n1, n2;
	Rect	*rectp, win_rect;

	/* Set compose windows location and width and height */
	(void)frame_get_rect(rpd->frame, &win_rect);
	if (value = get_win_resource(merged_db, n, "compwin%d.position",
						   "Compwin.Position")) {
		get_int_pair(value, &n1, &n2);
		win_rect.r_left = n1;
		win_rect.r_top = n2;
	}

	if (value = get_win_resource(merged_db, n, "compwin%d.size",
						   "Compwin.Size")) {
		get_int_pair(value, &n1, &n2);
		win_rect.r_width = n1;
		win_rect.r_height = n2;
	}

	(void)frame_set_rect(rpd->frame, &win_rect);

	/* Set icon location */
	if (value = get_win_resource(merged_db, n, "compwin%d.icon_position",
						   "Compwin.Icon_position")) {
		rectp = (Rect *)xv_get(rpd->frame, FRAME_CLOSED_RECT);
		get_int_pair(value, &n1, &n2);
		rectp->r_left = n1;
		rectp->r_top = n2;
		(void)xv_set(rpd->frame, FRAME_CLOSED_RECT, rectp, 0);
	}

	/* Set Deliver menu */
	if (value = get_menu_resource(merged_db, n, "deliver",
			"compwin%d.%smenu.default", "Compwin.Menu.Default")) {
		set_menu_default((Menu)xv_get(rpd->deliver_item,
					      PANEL_ITEM_MENU), atoi(value));
	}

	return;
}

void
mt_save_view_defaults(vwl, win_no)

	struct view_window_list	*vwl;
	int			win_no;

{
	Rect	win_rect;
	int	n;
	char	value[MT_SHORT_LINE];

	(void)frame_get_rect(vwl->vwl_frame, &win_rect);
	(void)sprintf(value, "%d %d", win_rect.r_left, win_rect.r_top);
	set_win_resource(&deskset_db, win_no, "viewwin%d.position", value);

	(void)sprintf(value, "%d %d", win_rect.r_width, win_rect.r_height);
	set_win_resource(&deskset_db, win_no, "viewwin%d.size", value);

	return;
}

void
mt_view_defaults(vwl, n)

	struct view_window_list	*vwl;
	int			n;

{
	char	*value;
	int	n1, n2;
	Rect	*rectp, win_rect;

	/* Set view windows location and width and height */
	(void)frame_get_rect(vwl->vwl_frame, &win_rect);
	if (value = get_win_resource(merged_db, n, "viewwin%d.position",
						   "Viewwin.Position")) {
		get_int_pair(value, &n1, &n2);
		win_rect.r_left = n1;
		win_rect.r_top = n2;
	}

	if (value = get_win_resource(merged_db, n, "viewwin%d.size",
						   "Viewwin.Size")) {
		get_int_pair(value, &n1, &n2);
		win_rect.r_width = n1;
		win_rect.r_height = n2;
	}
	(void)frame_set_rect(vwl->vwl_frame, &win_rect);

	return;
}

void
mt_save_base_defaults(frame, win_no)

	Frame	frame;
	int	win_no;

{
	Rect	win_rect;
	int	x, y;
	int	n;
	char	value[MT_SHORT_LINE];

	(void)frame_get_rect(frame, &win_rect);
	(void)sprintf(value, "%d %d", win_rect.r_left, win_rect.r_top);
	set_win_resource(&deskset_db, win_no, "basewin%d.position", value);

	(void)sprintf(value, "%d %d", win_rect.r_width, win_rect.r_height);
	set_win_resource(&deskset_db, win_no, "basewin%d.size", value);

	get_icon_coordinates(frame, &x, &y);
	(void)sprintf(value, "%d %d", x, y);
	set_win_resource(&deskset_db, win_no, "basewin%d.icon_position", value);

	n = (int)xv_get(mt_file_menu, MENU_DEFAULT);
	(void)sprintf(value, "%d", n);
	set_menu_resource(&deskset_db, win_no, "file",
			  "basewin%d.%smenu.default", value);

	n = (int)xv_get(mt_view_menu, MENU_DEFAULT);
	(void)sprintf(value, "%d", n);
	set_menu_resource(&deskset_db, win_no, "view",
			  "basewin%d.%smenu.default", value);

	n = (int)xv_get(mt_edit_menu, MENU_DEFAULT);
	(void)sprintf(value, "%d", n);
	set_menu_resource(&deskset_db, win_no, "edit",
			  "basewin%d.%smenu.default", value);

	n = (int)xv_get(mt_compose_menu, MENU_DEFAULT);
	(void)sprintf(value, "%d", n);
	set_menu_resource(&deskset_db, win_no, "compose",
			  "basewin%d.%smenu.default", value);

	n = (int)xv_get(xv_get(xv_get(mt_compose_menu, MENU_NTH_ITEM, 3),
		MENU_PULLRIGHT), MENU_DEFAULT);
	(void)sprintf(value, "%d", n);
	set_menu_resource(&deskset_db, win_no, "reply",
			  "basewin%d.%smenu.default", value);
	return;
}

void
mt_base_defaults(frame, n)

	Frame	frame;
	int	n;

{
	char	*value;
	int	n1, n2;
	Rect	*rectp, win_rect;

#ifdef NEVER
	/* Set base window's location and width and height */
	(void)frame_get_rect(frame, &win_rect);
	if (value = get_win_resource(merged_db, n, "basewin%d.position",
						   "Basewin.Position")) {
		get_int_pair(value, &n1, &n2);
		win_rect.r_left = n1;
		win_rect.r_top = n2;
	}

	if (value = get_win_resource(merged_db, n, "basewin%d.size",
						   "Basewin.Size")) {
		get_int_pair(value, &n1, &n2);
		win_rect.r_width = n1;
		win_rect.r_height = n2;
	}

	(void)frame_set_rect(frame, &win_rect);

	/* Set icon location */
	if (value = get_win_resource(merged_db, n, "basewin%d.icon_position",
						   "Basewin.Icon_position")) {
		rectp = (Rect *)xv_get(frame, FRAME_CLOSED_RECT);
		get_int_pair(value, &n1, &n2);
		rectp->r_left = n1;
		rectp->r_top = n2;
		(void)xv_set(frame, FRAME_CLOSED_RECT, rectp, 0);
	}
#endif

	/* Set menus */
	if (value = get_menu_resource(merged_db, n, "file",
			"basewin%d.%smenu.default", "Basewin.Menu.Default")) {
		set_menu_default(mt_file_menu, atoi(value));
	}

	if (value = get_menu_resource(merged_db, n, "view",
			"basewin%d.%smenu.default", "Basewin.Menu.Default")) {
		set_menu_default(mt_view_menu, atoi(value));
	}

	if (value = get_menu_resource(merged_db, n, "edit",
			"basewin%d.%smenu.default", "Basewin.Menu.Default")) {
		set_menu_default(mt_edit_menu, atoi(value));
	}

	if (value = get_menu_resource(merged_db, n, "compose",
			"basewin%d.%smenu.default", "Basewin.Menu.Default")) {
		set_menu_default(mt_compose_menu, atoi(value));
	}

	if (value = get_menu_resource(merged_db, n, "reply",
			"basewin%d.%smenu.default", "Basewin.Menu.Default")) {
		set_menu_default(xv_get(xv_get(mt_compose_menu,
				                     MENU_NTH_ITEM, 3),
					      MENU_PULLRIGHT),
				  atoi(value));
	}

	return;
}

