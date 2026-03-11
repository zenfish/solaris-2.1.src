/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)xv_load.c 1.1 92/06/22"

#include "ui.h"
#include "swmtool.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#ifdef __STDC__
static void	AddMedia(Media *, char *);
static void	LoadMediaFromMenu(Menu, Menu_item);
#else
static void	AddMedia();
static void	LoadMediaFromMenu();
#endif

#ifdef notdef
void
SetMountable(mountable)
	int	mountable;
{
	FileMenu_LoadWin_objects *ip = FileMenu_LoadWin;
	
	if (mountable == 0) {
		xv_set(ip->LoadDev, PANEL_INACTIVE, FALSE, 0);
		xv_set(ip->LoadMntPnt, PANEL_INACTIVE, FALSE, 0);
		xv_set(ip->LoadDir, PANEL_INACTIVE, TRUE, 0);
	} else {
		xv_set(ip->LoadDev, PANEL_INACTIVE, FALSE, 0);
		xv_set(ip->LoadMntPnt, PANEL_INACTIVE, TRUE, 0);
		xv_set(ip->LoadDir, PANEL_INACTIVE, TRUE, 0);
	}
}
#endif

Media *
LoadMedia(type, device, mountp, dir)
	MediaType type;
	char	*device;
	char	*mountp;
	char	*dir;
{
	FileMenu_LoadWin_objects *ip = FileMenu_LoadWin;
	static	char prev_dir[MAXPATHLEN];
	static	char prev_mp[MAXPATHLEN];
	Media	*media;

	media = (Media *)0;

	switch (type) {
	case CDROM:
#ifdef DEMO
		if (geteuid() != 0)
			asktoproceed(Loadscreen, gettext(
	"Sorry, for this demo version you are only allowed to load\n\
software from mounted directories when you run the program as\n\
a non super-user.\n"));
		else
#endif
		if (ok_directory(mountp, 1)) {
			/*
			 * Mount point existed or was
			 * successfully created.
			 */
			media = mount_media(CDROM,
			    thishost,
			    device,
			    mountp,
			    (char *)0,		/* volume name */
			    (char *)0);		/* contents */
			if (media != (Media *)0) {
				/*
				 * mounted ok -- save current
				 * mount point for later
				 */
				(void) strcpy(prev_mp, media->med_dir);
				xv_set(ip->LoadMntPnt, PANEL_VALUE, prev_mp, 0);
				xv_set(Base_BaseWin->BaseLoad,
					PANEL_VALUE, prev_mp, 0);
				AddMedia(media, media->med_dir);
				dir = mountp;
			}
		}
		break;

	default:
	case MOUNTED_FS:
		if (ok_directory(dir, 0)) {
			media = load_media(MOUNTED_FS,
			    thishost,
			    (char *)0,		/* device */
			    dir,		/* directory */
			    (char *)0);		/* volume */
			if (media != (Media *)0) {
				/*
				 * loaded ok -- save current
				 * directory for later
				 */
				(void) strcpy(prev_dir, media->med_dir);
				xv_set(ip->LoadDir, PANEL_VALUE, prev_dir, 0);
				xv_set(Base_BaseWin->BaseLoad,
					PANEL_VALUE, prev_dir, 0);
				AddMedia(media, media->med_dir);
			}
		}
		break;
	}

	if (media != (Media *)0) {
		SetLevel(dir, (Module *)0);
		if (get_mode() == REMOVE)
			set_mode(INSTALL);
		else {
			ResetModules();
			DisplayModules();
		}
	}
	return (media);
}

static Xv_opaque cdrom_image;
static u_short cdrom_bits[] = {
#include "icons/CD.icon"
};

#ifdef notdef
static Xv_opaque floppy_image;
static u_short floppy_bits[] = {
#include "icons/Floppy.icon"
};

static Xv_opaque tape_image;
static u_short tape_bits[] = {
#include "icons/Tape.icon"
};
#endif

static Xv_opaque dir_image;
static u_short dir_bits[] = {
#include "icons/Dir.icon"
};

/*
 * Add new media to scrolling list and load menu
 */
static void
AddMedia(media, name)
	Media	*media;
	char	*name;
{
	Xv_opaque	*imagep;
	Xv_opaque	list = FileMenu_LoadWin->LoadList;
	u_short		*bits;
	Menu_item	mi;
	Menu		menu = (Menu)
			    xv_get(Base_BaseWin->BaseFile, PANEL_ITEM_MENU);
	int		nrows = (int)xv_get(list, PANEL_LIST_NROWS);
	register int	i;

	/*
	 * Determine if the directory is already in the
	 * scrolling list.  If so, determine whether
	 * it is an exact duplicate (same media struct)
	 * or re-use of a mount point.  If re-use,
	 * destroy the existing entry and we'll create
	 * a new one below.
	 */
	for (i = 0; i < nrows; i++) {
		if (strcmp(name,
		    (char *)xv_get(list, PANEL_LIST_STRING, i)) == 0) {
			if (media ==
			    (Media *)xv_get(list, PANEL_LIST_CLIENT_DATA, i))
				return;
			xv_set(list, PANEL_LIST_DELETE, i, 0);
			break;
		}
	}

	switch (media->med_type) {
	case CDROM:
		imagep = &cdrom_image;
		bits = cdrom_bits;
		break;
#ifdef notdef
	case FLOPPY:
		imagep = &floppy_image;
		bits = floppy_bits;
		break;
	case TAPE:
		imagep = &tape_image;
		bits = tape_bits;
		break;
#endif
	case MOUNTED_FS:
	default:
		imagep = &dir_image;
		bits = dir_bits;
		break;
	}

	if (*imagep == (Xv_opaque)0) {
		*imagep = xv_create(XV_NULL, SERVER_IMAGE,
		    SERVER_IMAGE_DEPTH, 1,
		    SERVER_IMAGE_BITS, bits,
		    XV_WIDTH, 16,
		    XV_HEIGHT, 16,
		    NULL);
	}

	/*
	 * Add to scrolling list
	 */
	xv_set(list,
		PANEL_LIST_INSERT,	0,
		PANEL_LIST_STRING,	0,	name,
		PANEL_LIST_GLYPH,	0,	*imagep,
		PANEL_LIST_CLIENT_DATA,	0, 	media,
		0);

	/*
	 * Add to 'File' menu
	 */
	mi = (Menu_item)xv_create(NULL, MENUITEM,
		MENU_STRING,		xstrdup(name),
		MENU_CLIENT_DATA,	media,
		MENU_NOTIFY_PROC,	LoadMediaFromMenu,
		MENU_RELEASE,
		NULL);
	xv_set(menu,
		MENU_INSERT,	2,	mi,
		NULL);
}

/*
 * Called by the notifier when one of the
 * dynamically-added "file" menu items is selected.
 */
/*ARGSUSED*/
static void
LoadMediaFromMenu(menu, item)
	Menu		menu;
	Menu_item	item;
{
	Media	*media, *current;
	char	*value;
	
	value = (char *)xv_get(item, MENU_STRING);
	media = (Media *)xv_get(item, MENU_CLIENT_DATA);
	current = get_media();

	if (current == media)
		return;

	if (media == (Media *)0 || load_media(ANYTYPE, media->med_host,
	    (char *)0, media->med_dir, (char *)0) == (Media *)0) {
		asktoproceed(Loadscreen, gettext(
		    "Cannot load software from `%s'."),
			value);
	} else {
		xv_set(Base_BaseWin->BaseLoad, PANEL_VALUE, media->med_dir, 0);
		SetLevel(media->med_dir, (Module *)0);
		if (get_mode() == REMOVE)
			set_mode(INSTALL);
		else {
			ResetModules();
			DisplayModules();
		}
	}
}


/*
 * Called when a piece of media is selected from
 * the scrolling list.
 */
/*ARGSUSED*/
void
SetMediaParams(name, media)
	char	*name;
	Media	*media;
{
	FileMenu_LoadWin_objects *ip = FileMenu_LoadWin;
	int	ui_media_type;	/* matches LoadType setting */
	
	if (media->med_type == CDROM) {
		xv_set(ip->LoadMntPnt, PANEL_VALUE, media->med_dir, 0);
		ui_media_type = 0;
	} else
		ui_media_type = 1;

	xv_set(ip->LoadType, PANEL_VALUE, ui_media_type, 0);
	xv_set(ip->LoadDir, PANEL_VALUE, media->med_dir, 0);
	xv_set(ip->LoadDev, PANEL_VALUE, media->med_device, 0);

	SetMediaType(ui_media_type);
}

void
SetMediaType(ui_media_type)
	int	 ui_media_type;
{
	FileMenu_LoadWin_objects *ip = FileMenu_LoadWin;
	
	switch (ui_media_type) {
	case 0:		/* CD-ROM */
/*		xv_set(ip->LoadCtrl, PANEL_CARET_ITEM, ip->LoadDev, 0); */
		xv_set(ip->LoadDev, PANEL_INACTIVE, FALSE, 0);
		xv_set(ip->LoadMntPnt, PANEL_INACTIVE, FALSE, 0);
		xv_set(ip->LoadDir, PANEL_INACTIVE, TRUE, 0);
		xv_set(ip->LoadEject, PANEL_INACTIVE, FALSE, 0);
		break;
	default:
	case 1:		/* Directory */
/*		xv_set(ip->LoadCtrl, PANEL_CARET_ITEM, ip->LoadDir, 0); */
		xv_set(ip->LoadDev, PANEL_INACTIVE, TRUE, 0);
		xv_set(ip->LoadMntPnt, PANEL_INACTIVE, TRUE, 0);
		xv_set(ip->LoadDir, PANEL_INACTIVE, FALSE, 0);
		xv_set(ip->LoadEject, PANEL_INACTIVE, TRUE, 0);
		break;
	}
}

/*
 * Called when user presses "eject"
 */
void
#ifdef __STDC__
EjectMedia(void)
#else
EjectMedia()
#endif
{
	FileMenu_LoadWin_objects *ip = FileMenu_LoadWin;
	char	*device = (char *)xv_get(ip->LoadDev, PANEL_VALUE);
	char	*dir = (char *)xv_get(ip->LoadMntPnt, PANEL_VALUE);
	Media	*mounted;
	
	/*
	 * XXX For the time being, do CD-ROMs only
	 */
	if (xv_get(ip->LoadType, PANEL_VALUE) != 0)
		return;

	if (device && device[0] == '\0')
		device = (char *)0;
	if (dir && dir[0] == '\0')
		dir = (char *)0;

	if (device == (char *)0 && dir == (char *)0) {
		asktoproceed(Loadscreen, gettext(
		    "You must specify a device,\na directory, or both."));
		return;
	}

	mounted =
	    find_media(CDROM, thishost, device, dir, (char *)0);

	if (mounted == (Media *)0) {
		if (device)
			asktoproceed(Loadscreen, gettext(
			    "The device you specified\n(%s) is not mounted.\n"),
				device);
		else
			asktoproceed(Loadscreen, gettext(
			    "Nothing is mounted on the directory\n\
you specified (%s)."),
				dir);
		return;
	}

	unload_media(CDROM, thishost, device, dir, (char *)0, 1);
}
