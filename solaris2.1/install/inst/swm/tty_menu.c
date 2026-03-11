/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)tty_menu.c 1.13 92/04/16"

#include "software.h"
#include "host.h"
#include "tty.h"
#include "ui.h"
#include <string.h>
#include <errno.h>
#ifdef SVR4
#include <netdb.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#endif

#ifdef SVR4
#define	CDROM_DEVICE	"/dev/dsk/c0t6d0s0"
#else
#define	CDROM_DEVICE	"/dev/sr0"
#endif

static char	**media_types;		/* MediaType -> string */

int	topline;			/* for screens > 24 lines */

#ifndef lint
static char *version	= "0.20";
#endif

#ifdef __STDC__
static void show_main_menu(void);
static int confirm_exit(void);
static void edit_media_props(void);
static void show_media_props(
		MediaType, char *, char *, char *, char *, char *, char *, int);
#else
static void show_main_menu();
static int  confirm_exit();
static void edit_media_props();
static void show_media_props();
#endif

void
menu_init()
{
	/*
	 * For i18n -- strings used in menus
	 * (mostly cycles)
	 */

	media_types = (char **)xmalloc(sizeof (char *) * ((int)(ENDMTYPE)+1));

	media_types[(int)ANYTYPE] = "any type";		/* wild-card */
	media_types[(int)CDROM] = "CD-ROM";
	media_types[(int)MOUNTED_FS] = "mounted f/s";
	media_types[(int)TAPE] = "tape";
	media_types[(int)FLOPPY] = "floppy disk";
	media_types[(int)REMOVABLE] = "other removable";
	media_types[(int)INSTALLED] = "installed";
	media_types[(int)ENDMTYPE] = (char *)0;

	init_config_menu();

	setup();

	if (LINES > 24)
		topline = (LINES - 24) / 2;
	else
		topline = 1;
}

static void
#ifdef __STDC__
show_main_menu(void)
#else
show_main_menu()
#endif
{
	int	y = topline;
	char	*banner = "*** Software Manager Main Menu ***";
	int	blen = strlen(banner);

	erase();
	(void) mvprintw(y++, (COLS - 8 - blen) / 2, banner);
	y++;
	(void) mvprintw(y++, 8, "Choose a function:");
	y++;
	(void) mvprintw(y++, 12,
		"[a] Edit configuration properties");
	(void) mvprintw(y++, 12,
		"[b] Select target hosts for software installation/removal");
	y++;
	(void) mvprintw(y++, 12,
		"[c] Load software distribution media");
	(void) mvprintw(y++, 12,
		"[d] Select software products for installation");
	(void) mvprintw(y++, 12,
		"[e] Install selected software products");
	y++;
	(void) mvprintw(y++, 12,
		"[f] Select software products for removal");
	(void) mvprintw(y++, 12,
		"[g] Remove selected software products");
	y++;
	(void) mvprintw(y, 12,
		"[q] Exit %s", progname);

	(void) mvprintw(cmdy + 3, 8,
		"Type any bracketed letter to select that function: ");
}

void
#ifdef __STDC__
menu_run(void)
#else
menu_run()
#endif
{
	int	ch;

	clear();
	if (device_name != (char *)0)
		show_install_menu();
	show_main_menu();
	for (;;)
	{
		ch = zgetch();

		if (ch == 'a')
			/* view/edit configuration properties */
			run_config_menu();
		else if (ch == 'b')
			/* select hosts for install/remove */
			show_host_menu();
		else if (ch == 'c')
			/* select media for install */
			edit_media_props();
		else if (ch == 'd')
			/* select software for install */
			show_install_menu();
		else if (ch == 'e') {
			if (notinstalled == 0)
				asktoproceed(
	"No software products are currently selected for installation.\n");
			else if (hosts_selected == 0)
				asktoproceed(
	"No hosts are currently selected for installation.\n");
			else {
				clear();
				scrollok(stdscr, TRUE);
				(void) refresh();

				install_software();

				scrollok(stdscr, FALSE);
				clear();
			}
		} else if (ch == 'f')
			/* select software for de-install */
			show_remove_menu();
		else if (ch == 'g') {
			if (notremoved == 0)
				asktoproceed(
		"No software products are currently selected for removal.\n");
			else if (hosts_selected == 0)
				asktoproceed(
		"No hosts are currently selected for removal.\n");
			else {
				clear();
				scrollok(stdscr, TRUE);
				(void) refresh();

				remove_software();

				scrollok(stdscr, FALSE);
				clear();
			}
		} else if (ch == 'q') {
			if ((notinstalled == 0 && notremoved == 0) ||
			    confirm_exit())
				break;
		} else if (ch == DONE) {
			if (confirm_exit())
				break;
		} else {
			beep();
			continue;
		}
		show_main_menu();
	}
}

static int
#ifdef __STDC__
confirm_exit(void)
#else
confirm_exit()
#endif
{
	int	y = cmdy + 2;

	(void) move(y, 0);
	(void) clrtobot();

	if (notinstalled)
		(void) mvprintw(y++, 8,
		    "You have not yet installed all selected sofware.");
	if (notremoved)
		(void) mvprintw(y++, 8,
		    "You have not yet removed all selected sofware.");
	if (notinstalled || notremoved) {
		(void) mvprintw(y++, 8,
	    "If you exit now, you will have to re-select this software.");
		y++;
	}
	(void) mvprintw(y, 8, "Do you really want to exit %s?", progname);
	return (confirm((char *)0));
}

static void
#ifdef __STDC__
edit_media_props(void)
#else
edit_media_props()
#endif
{
	int	ch;
	int	dirty = 1;
	Media	*new;
	static char	device[MAXPATHLEN] = CDROM_DEVICE;
	static char	mountp[MAXPATHLEN] = "/cdrom";
	static char	cwdir[MAXPATHLEN];
	static char	basedir[MAXPATHLEN];
	static char	previous[MAXPATHLEN] = "/cdrom";
	static char	host[MAXHOSTNAMELEN];	/* not used yet */
	static MediaType type;
	Media	*mounted = current_media();
	char	*volume;

	if (host[0] == '\0') {
		/*
		 * one-time initialization
		 */
		(void) strcpy(host, thishost);
		if (device_name != (char *)0)
			(void) strcpy(cwdir, device_name);
	}

	for (;;) {
		/*
		 * Find out if either current directory or specified
		 * CD-ROM are loaded, so we know what to tell the
		 * user about software availability.
		 */
		if (mounted == (Media *)0)
			mounted = find_media(ANYTYPE, (char *)0,
				(char *)0, cwdir, (char *)0, (char *)0);
		if (mounted == (Media *)0 || !ISLOADED(mounted->med_status)) {
			/*
			 * Look for mounted CD
			 */
			mounted = find_media(CDROM, (char *)0,
				device, mountp, (char *)0, (char *)0);
		}
		if (mounted && ISLOADED(mounted->med_status)) {
			type = mounted->med_type;	/* record loaded type */
			volume = mounted->med_volume;
		} else {
			type = CDROM;
			volume = (char *)0;		/* nothing loaded */
		}
		show_media_props(type,
			host, device, mountp, cwdir, basedir, volume, dirty);
		dirty = 0;
		ch = zgetch();

		if (ch == 'a') {	/* CD-ROM spec */
			(void) strcpy(previous, device);
			mvgets(topline + 4, 45, 2,
			    (char *)0, (char *)0, device, sizeof (device));
			/*
			 * If a valid device check for previous mount,
			 * otherwise restore previous value
			 */
			if (ok_device(device))
				mounted = (Media *)0;
			else
				(void) strcpy(device, previous);
		} else if (ch == 'b') {	/* Mount point spec */
			mvgets(topline + 6, 45, 2,
			    (char *)0, (char *)0, mountp, sizeof (mountp));
		} else if (ch == 'c') {	/* Dir spec */
			(void) strcpy(previous, cwdir);
			mvgets(topline + 8, 45, 2,
			    (char *)0, (char *)0, cwdir, sizeof (cwdir));
			/*
			 * If a valid device check for previous mount,
			 * otherwise restore previous value.  Allow
			 * specification of no directory -- we'll catch
			 * that later if user tries a load.
			 */
			if (cwdir[0] != '\0') {
				if (ok_directory(cwdir, 0)) {
					mounted = (Media *)0;
					new = load_media(MOUNTED_FS, host,
					    (char *)0, cwdir,
					    (char *)0, basedir);
					if (new != (Media *)0)
						mounted = new;
					else
						(void) strcpy(cwdir, previous);
				} else
					(void) strcpy(cwdir, previous);
			}
		} else if (ch == 'd') {	/* Base Directory spec */
			(void) strcpy(previous, basedir);
			mvgets(topline + 10, 45, 2,
			    (char *)0, (char *)0, basedir, sizeof (basedir));
			/*
			 * If we changed media base directories for a
			 * mounted piece of media, we may have to
			 * propagate this change on down to the software
			 * on the media.
			 */
			if (mounted && ISLOADED(mounted->med_status) &&
			    strcmp(basedir, previous)) {
				(void) strcpy(mounted->med_basedir, basedir);
				set_media_dir(mounted);
			}
		} else if (ch == 'l') {	/* Mount and load from a CD-ROM */
			/*
			 * Check for valid mount point.  User gets
			 * option of creating new directory.
			 */
			if (ok_directory(mountp, 1)) {
				/*
				 * Mount point existed or was
				 * successfully created.
				 */
				new = mount_media(CDROM,
					host, device,
					mountp, (char *)0,
					basedir, (char *)0);
				if (new != (Media *)0) {
					/*
					 * mounted ok
					 */
					mounted = new;
					(void) strcpy(cwdir, mountp);
					(void) strcpy(previous, mountp);
				} else
					(void) strcpy(mountp, previous);
			} else
				(void) strcpy(mountp, previous);
			dirty = 1;
		} else if (ch == 'u') {	/* Unload CD */
			int	save_eject = eject_on_exit;

			eject_on_exit = 1;	/* gross -- fix this XXX */
			unload_media(
			    CDROM, host, device, mountp, (char *)0, basedir);
			eject_on_exit = save_eject;
		} else if (sel_cmd(ch)) {
			return;
		} else
			beep();
	}
}

/*ARGSUSED*/
static void
show_media_props(type, host, device, mountp, cwdir, basedir, volume, doclear)
	MediaType type;
	char	*host, *device, *mountp, *cwdir, *basedir, *volume;
	int	doclear;
{
	char	*banner = "*** Installation Media Selection Menu ***";
	int	blen = strlen(banner);
	int	cmdline = cmdy + 3;
	int	y = topline;
	u_long	size, time;

	if (doclear)
		clear();
	else
		erase();

	(void) mvprintw(y, (COLS - 8 - blen) / 2, banner);
	y += 2;
	(void) mvprintw(y, 8, "Current Media Parameters:");

	y += 2;
	(void) mvprintw(y, 12, "[a] CD-ROM Device:");
	(void) mvfmtw(y, 45, 2, COLS, "%s", device);

	y += 2;
	(void) mvprintw(y, 12, "[b] CD-ROM Mount Point:");
	(void) mvfmtw(y, 45, 2, COLS, "%s", mountp);

	y += 2;
	(void) mvprintw(y, 12, "[c] Software Source Directory:");
	(void) mvfmtw(y, 45, 2, COLS, "%s",
		cwdir[0] == '\0' ? "<none>" : cwdir);

	y += 2;
	(void) mvprintw(y, 12, "[d] Default Base Directory:");
	(void) mvfmtw(y, 45, 2, COLS, "%s",
		basedir[0] == '\0' ? "<none>" : basedir);

	y += 4;
	if (type == CDROM && volume != (char *)0) {
		(void) mvfmtw(y++, 8, 2, COLS,
		    "Selecting software from CD-ROM volume: %s",
			sscanf(volume, "%lu:%lu", &size, &time) == 2 ?
			    "<unlabeled>" : volume);
		(void) clrtoeol();
		(void) move(y, 0);
	} else if (type == MOUNTED_FS) {
		(void) mvfmtw(y++, 8, 2, COLS,
		    "Selecting software from directory: %s", cwdir);
		(void) clrtoeol();
		(void) move(y, 0);
	} else
			(void) mvprintw(y, 8,
		"Please mount a CD-ROM or specify loading from a directory\n\
        to make software available for selection and installation.");
	(void) clrtoeol();

	(void) mvprintw(cmdline++, 8,
	    "Type [a-d] to modify the associated value");
	(void) mvprintw(cmdline++, 8,
	    "  or [l] to mount and load software from the specified CD-ROM");
	(void) mvprintw(cmdline++, 8,
	    "  or [u] to unload and eject the specified CD-ROM");
	(void) mvprintw(cmdline++, 8,
	    "  or [Return] to use these values and return to main menu.");
	(void) mvprintw(cmdline, 8,
	    "Select an option: ");
	(void) move(cmdline, 26);
}
