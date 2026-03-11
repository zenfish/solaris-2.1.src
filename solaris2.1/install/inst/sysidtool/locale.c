
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		locale.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user for the desired locale.
 */

#pragma	ident	"@(#)locale.c	1.7	92/07/07 SMI"

#include <menu.h>
#include <locale.h>
#include <malloc.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <dirent.h>
#include "sysidtool.h"

static void prompt_locale();
static void print_list();
static int get_num();
static void save_locale(char *);

/* value domain buffer gets realloced in chunks of this */
#define	MENU_SIZE	100

/* where the localizations live */
#define	NLSPATH		"/usr/lib/locale"

static char		**locale_domain;	/* locales in filesystem */
static int		n_locales = 0;		/* number of locales */

void get_locale()
{
	prompt_locale();
}

/*
 * prompt_locale:
 *
 *	This routine is the client interface routine used for
 *	retrieving the desired locale from the user, and then
 *	setting it as the default locale for the system.
 *
 *	The idea is to scan the directories under /usr/lib/locale
 *	for locales and categories that are in the proper arrangement,
 *	and create a menu of available locales for user selection.
 *	Only create the menu if non-default locale is found.
 */

static void
prompt_locale()
{
	int		select;			/* index of selected item */
	DIR		*locale_dir;		/* /usr/lib/locale */
	struct dirent	*locale;		/* entries in locale_dir */
	char		path[MAXPATHLEN];
	struct stat	buf;
	int		n;
	int		menu_size = MENU_SIZE;	/* current size of menu */


	/* Allocate domain value buffer to some initial size. */
	locale_domain = (char **)malloc(menu_size * sizeof (char *));

	/* we always have at least 1 locale, the default (english) */
	locale_domain[n_locales] = (char *)strdup("C");
	n_locales++;

	/*
	 * Loop thru all entries in the locale directory,
	 * checking for directories which contain locale
	 * subdirectories.  If there is at least one, then
	 * do the locale menu.
	 */
	locale_dir = opendir(NLSPATH);
	while (locale_dir && (locale = readdir(locale_dir))) {

		/* Obviously, exclude the current/parent directories */
		if (!strcmp(locale->d_name, ".") ||
		    !strcmp(locale->d_name, ".."))
			continue;

#ifdef DEBUG
		printf("sysIDtool_netinit: locale dir: %s\n", locale->d_name);
		fflush(stdout);
#endif DEBUG

		/* exclude the default locale */
		if (!strcmp(locale->d_name, "C"))
			continue;

		/* Is this entry a directory? */
		sprintf(path, "%s/%s", NLSPATH, locale->d_name);
		if (lstat(path, &buf) || !(buf.st_mode & S_IFDIR))
			continue;

		/* Is this entry a l10n directory? */
		sprintf(path, "%s/%s/LC_MESSAGES", NLSPATH, locale->d_name);
		if (stat(path, &buf) || !((buf.st_mode & S_IFDIR)))
			continue;

		/* Does this l10n directory include l10n's for sysidtool? */
		sprintf(path, "%s/%s/LC_MESSAGES/sysid_msgs.mo", NLSPATH,
			locale->d_name);
		if (stat(path, &buf) || !((buf.st_mode & S_IFREG)))
			continue;

		/* XXX what about l10n's for install? */

		/* we have an l10n, include in menu */

		/*
		 * Check for domain buffer overflow, resize if necessary.
		 */
		if (n_locales == menu_size) {
			menu_size += MENU_SIZE;
			locale_domain = (char **)realloc(locale_domain,
			    menu_size * sizeof (char *));
		}

		locale_domain[n_locales] = (char *)strdup(locale->d_name);
		n_locales++;
	}

	/* Close locale directory */
	if (locale_dir)
		closedir(locale_dir);


	/* if no other l10n's, just use native messages */
	if (n_locales > 1) {

		/* main prompt loop */
		do {
			print_list();
			select = get_num();
		} while (select < 0 || select >= n_locales);

		/* don't set if picked default */
		if (select > 0) {
			setlocale(LC_ALL, locale_domain[select]);
			save_locale(locale_domain[select]);
		}
#ifdef DEBUG
		printf("sysIDtool_netinit: locale pick: %s\n",
			locale_domain[select]);
		fflush(stdout);
#endif DEBUG

	}

	/* Cleanup */
	for (n=0; n < n_locales; n++)
		free(locale_domain[n]);
	free(locale_domain);
}

/*
 * print_list
 *
 *	Print the list of available l10n's
 */

static  void
print_list()
{
	int	i;

	/* clear the screen (don't know term type yet) */
	for (i=0; i < 35; i++)
		putchar('\n');

	for (i=0; i<n_locales; i++) {
		setlocale(LC_MESSAGES, locale_domain[i]);
		if (i==0)
			printf("%2d) %s\n\n", i, MSG(PICK_THIS_LANG));
		else
			printf("%2d) %s\n    (%s)\n", i, MSG(PICK_THIS_LANG),
							MSG(LANG_IN_ENGLISH));
	}

	setlocale(LC_MESSAGES, locale_domain[0]);
	/* Then, print the selection prompt */
	printf("\n? ");
	(void) fflush(stdout);
}

/*
 * get_num
 *
 *	Read stdin, and return int value, return -1 if error
 *
 */

static	int
get_num()
{
	int	i;
	char	buf[BUFSIZ];

	/* Read stdin, return err if nothing entered */
	i = read(0, buf, BUFSIZ);
	buf[i] = NULL;

	if (i == 0)
		return(-1);

	/* Verify selection syntax */
	for (i=0; buf[i]; i++)
		if (!isdigit(buf[i]))
			switch (buf[i]) {
			case '\n':
			case  ' ':
				break;
			default:
				return (-1);
			}

	return (atoi(buf));
}

static void save_locale(char *locale)
{
	FILE *fp;

#ifdef DEBUG
	printf("sysIDtool_netinit: locale save: %s\n", locale);
	fflush(stdout);
#endif DEBUG

	if ((fp = fopen("/etc/default/locale", "w")) == NULL)
		return;

	if (fprintf(fp, "LOCALE=%s\n", locale) == EOF)
		return;

	fclose(fp);
}
