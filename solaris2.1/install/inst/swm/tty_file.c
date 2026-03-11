/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)tty_file.c 1.2 92/04/27"

#include "defs.h"
#include "software.h"
#include "tty.h"
#include "ui.h"
#include <string.h>

static char	file_ids[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
static int	n_file_tags =
	(sizeof (file_ids) - sizeof (file_ids[0])) / sizeof (file_ids[0]);

static int	ncols;		/* number of tabular columns */
static int	nrows;		/* number of text file rows */
static int	firstrow;	/* first row of text files */
static int	lastrow;	/* last row of text files */

/*
 * local definitions
 */
#ifdef __STDC__
static void show_files(File **, int);
#else
static void show_files();
#endif

void
show_file_menu(filelist, prod_name, mount_dir, prod_dir, comp_dir)
	File	**filelist;	/* list of files for disply/execution */
	char	*prod_name;	/* name of product */
	char	*mount_dir;	/* mount point */
	char	*prod_dir;	/* top-level product directory */
	char	*comp_dir;	/* component directory */
{
	File	**fpp;		/* file list traversal */
	int	ch, n;
	char	*cp;
	char	*banner;
	int	blen;
	char	tag2, tagstr[10];
	int	dirty;
	int	nfiles;
	int	doingtext = 0;
	int	curx, cury, y;

	if ((*filelist)->type == POSTSCRIPT || (*filelist)->type == ASCII) {
		doingtext = 1;
		banner = "*** Product Information Menu ***";
	} else
		banner = "*** Product Demonstration Menu ***";
	blen = strlen(banner);

	nfiles = 0;
	for (fpp = filelist; *fpp != (File *)0; fpp++)
		++nfiles;

	firstrow = 5;
	lastrow = (LINES-1) - 6; /* 1 row on either side of 4-line prompt */
	nrows = (lastrow - firstrow) + 1;

	/*
	 * This is never going to happen...
	 */
	if (nfiles > n_file_tags)
		nfiles = n_file_tags;

	ncols = (nfiles + (nrows - 1)) / nrows;
	tag2 = file_ids[nfiles-1];

	dirty = 1;
	for (;;) {
		if (dirty) {
			erase();
			(void) mvprintw(1, (COLS - 8 - blen) / 2, banner);
			if (doingtext)
				(void) mvprintw(3, 1,
			"Information available about %s includes:",
					prod_name);
			else
				(void) mvprintw(3, 1,
			"Demonstration programs available for %s include:",
					prod_name);

			/*
			 * show input prompt for file menu
			 */
			if (tag2 == file_ids[0])
				(void) sprintf(tagstr, "[%c]", tag2);
			else
				(void) sprintf(tagstr, "[%c-%c]",
					file_ids[0], tag2);
			y = lastrow + 2;
			(void) mvprintw(y+1, 8,
			    "  or [Return] to return to product properties.");
			if (doingtext) {
				(void) mvprintw(y, 8,
			    "Type %s to read about a particular subject",
					tagstr);
				(void) mvprintw(y+3, 8,
				    "What would you like to read about? ");
			} else {
				(void) mvprintw(y, 8,
				    "Type %s to run a particular program",
					tagstr);
				(void) mvprintw(y+3, 8,
			    "Which demonstration would you like to run? ");
			}
			getyx(stdscr, cury, curx);
			show_files(filelist, nfiles);
			dirty = 0;
		}

		/* put the cursor somewhere reasonable */
		(void) move(cury, curx);
		ch = zgetch();

		cp = strchr(file_ids, ch);
		if (cp != (char *)0) {		/* simple selection */
			n = cp - file_ids;
			if (n >= 0 && n < nfiles)
				(void) runfile(filelist[n],
					mount_dir, prod_dir, comp_dir);
			else
				beep();		/* no file there */
		} else if (ch == DONE) {
			break;
		} else
			beep();
	}
}

/*ARGSUSED*/
static void
show_files(filelist, nfiles)
	File	**filelist;	/* list of files */
	int	nfiles;
{
	register int	i, row, col;
	float	len;
	File	**fpp;
	int	fieldlen, namelen;
	char	*name;

	len = ((float)COLS / ncols);
	fieldlen = (int)len - 8;

	/* clear software file portion of screen */
	for (row = firstrow; row <= lastrow; row++) {
		(void) move(row, 0);
		(void) clrtoeol();
	}

	if (ncols == 1)
		col = 8;
	else
		col = 2;
	row = firstrow;

	for (fpp = filelist, i = 0; *fpp != (File *)0 && i < nfiles; fpp++) {
		if (row > lastrow) {
			row = firstrow;
			col += len;
		}
		name = (*fpp)->name;
		if (name == (char *)0) {
			name = (*fpp)->path;
			if (name == (char *)0)
				name = "<No name or path>";
		}
		namelen = strlen(name);

		(void) mvprintw(row, col,
		    "[%c] %.*s",
			file_ids[i],
			namelen > fieldlen ? fieldlen : namelen, name);
		row++;
		i++;
	}
	(void) refresh();
}
