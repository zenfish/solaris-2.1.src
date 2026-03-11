
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		locale.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user for the desired locale.
 */

#pragma	ident	"@(#)locale.c	1.5	92/02/26 SMI"

#include <menu.h>
#include <locale.h>
#include <malloc.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <dirent.h>
#include "sysidtool.h"

/* value domain buffer gets realloced in chunks of this */
#define	MENU_SIZE	100

/* where the default LOCALE directory lives */
#define	NLSPATH		"/usr/lib/locale"




/*
 * prompt_locale:
 *
 *	This routine is the client interface routine used for
 *	retrieving the desired locale from the user, and then
 *	setting it as the default locale for the system.
 *
 *	The idea is to scan the directories under /usr/lib/locale
 *	for locales and categories that are in the proper arrangement,
 *	and create a menu of available locales for use selection.
 *	Only really need to create the menu if more than one locale
 *	if found.
 */

void
prompt_locale()
{
	ITEM		**i, **items;		/* locale menu items */
	int		select;			/* index of selected item */
	MENU		*m;			/* locale menu */
	DIR		*locale_dir;		/* /usr/lib/locale */
	DIR		*category_dir;		/* /usr/lib/locale/LANG */
	struct dirent	*locale;		/* entries in locale_dir */
	struct dirent	*category;		/* entries in category_dir */
	char		path[MAXPATHLEN];
	struct stat	buf;
	char		**locale_domain;	/* locales in filesystem */
	int		n_locales = 0;		/* number of locales */
	int		n;
	int		menu_size = MENU_SIZE;	/* current size of menu */
	int		numlines;



	/* Allocate domain value buffer to some initial size. */
	locale_domain = (char **)malloc(menu_size * sizeof (char *));

	/*
	 * Loop thru all entries in the locale directory,
	 * checking for directories which have contain `locale
	 * category' subdirectories.  If there is at least one
	 * `category', then include is in the locale menu.
	 */
	locale_dir = opendir(NLSPATH);
	while (locale_dir && (locale = readdir(locale_dir))) {

		/* Obviously, exclude the current/parent directories */
		if (!strcmp(locale->d_name, ".") ||
		    !strcmp(locale->d_name, ".."))
			continue;

		/* Is this entry a directory? */
		sprintf(path, "%s/%s", NLSPATH, locale->d_name);
		if (stat(path, &buf) || !((buf.st_mode & S_IFDIR)))
			continue;

		/*
		 * Yes, so search for a `locale category' subdirectory.
		 * A category is recognized if it begins with "LC_".
		 */
		category_dir = opendir(path);
		while (category_dir && (category = readdir(category_dir))) {

			/*
			 * Compose full path of entry, and check if it's
			 * a directory.
			 */
			sprintf(path, "%s/%s/%s", NLSPATH, locale->d_name,
			    category->d_name);

			/* If not a directory, continue to next */
			if (stat(path, &buf) || !((buf.st_mode & S_IFDIR)))
				continue;

			/*
			 * If a real category, stop and include in menu,
			 * below.
			 */
			if (!strncmp(category->d_name, "LC_", 3))
				break;
		}

		/* If a real category, include in menu */
		if (category) {

			/*
			 * Check for domain buffer overflow, resize if
			 * necessary.
			 */
			if (n_locales == menu_size) {
				menu_size += MENU_SIZE;
				locale_domain = (char **)realloc(locale_domain,
				    menu_size * sizeof (char *));
			}

			locale_domain[n_locales] =
				(char *)strdup(locale->d_name);
			n_locales++;
		}

		/* Close category directory */
		if (category_dir)
			closedir(category_dir);
	}

	/* Close locale directory */
	if (locale_dir)
		closedir(locale_dir);

	if (n_locales == 0) {
		locale_domain[n_locales] = (char *)strdup("C");
		n_locales++;
	}

	switch (n_locales) {
	case 0:
		setlocale(LC_ALL, "");
		break;

	case 1:
		setlocale(LC_ALL, locale_domain[n_locales]);
		break;

	default:

		/* Make sure libcurses has been initialized */
		(void) start_curses();

		/* Standard sysIDtool introduction */
		(void) welcome();

		(void) print_message(MSG(PLEASE_SELECT_LOCALE), 0, 0, &n);
		numlines = n + 1;
		(void) print_message(MSG(MENU_INTERACTION), numlines, 0, &n);
		numlines += n;

		/* Create menu items */
		i = items = (ITEM **)malloc((n_locales+1) * sizeof (ITEM *));
		for (n=0; n < n_locales; n++)
			*i++ = new_item(locale_domain[n], "");
		*i = NULL;

		/* Create menu */
		m = new_menu(i=items);

		/* Display menu, selected item is returned. */
		select = menu_show(m, numlines+2);
		setlocale(LC_ALL, locale_domain[select]);

		/* Get rid of the menu and its items */
		free_menu(m);
		while (*i)
			free_item(*i++);

		clear();
		refresh();


		break;
	}

	/* Cleanup */
	for (n=0; n < n_locales; n++)
		free(locale_domain[n]);
	free(locale_domain);
}
