/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)tty_select.c 1.12 92/04/18"

#include "software.h"
#include "tty.h"
#include "ui.h"
#include <string.h>
#ifndef SVR4
#include <memory.h>
#endif

/*
 * local definitions
 */
#ifdef __STDC__
static void show_selection_menu(Modlist *, Module *, Function);
static int show_modules(Modlist *, Module *, Function);
static void show_pkg_props(Module *, Function);
static void show_4x_props(Module *);
static void run_pkg_props(Module *, Module *, Function);
static void show_space_meter(FSlist *);
#else
static void show_selection_menu();
static int show_modules();
static void show_pkg_props();
static void show_4x_props();
static void run_pkg_props();
static void show_space_meter();
#endif

#define	DEFAULT_NCOLS	1

static Media	*current;

static char	module_ids[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
static int	n_mod_tags =
	(sizeof (module_ids) - sizeof (module_ids[0])) / sizeof (module_ids[0]);

static int	ncols = DEFAULT_NCOLS;
static int	mods_per_page;

void
#ifdef __STDC__
show_install_menu(void)
#else
show_install_menu()
#endif
{
	clear();
	current = current_media();
	if (current)
		show_selection_menu(current->med_contents,
			(Module *)0, INSTALL);
	else
		show_selection_menu((Modlist *)0, (Module *)0, INSTALL);
}

void
#ifdef __STDC__
show_remove_menu(void)
#else
show_remove_menu()
#endif
{
	Media	*host_installed;

	clear();
	host_installed = find_media(INSTALLED, thishost,
		(char *)0, (char *)0, (char *)0, (char *)0);
	if (host_installed)
		show_selection_menu(host_installed->med_contents,
		    (Module *)0, REMOVE);
	else
		show_selection_menu((Modlist *)0, (Module *)0, REMOVE);
}

void
#ifdef __STDC__
show_create_menu(void)
#else
show_create_menu()
#endif
{
	Media	*host_installed;

	clear();
	host_installed = find_media(INSTALLED, thishost,
		(char *)0, (char *)0, (char *)0, (char *)0);
	if (host_installed)
		show_selection_menu(host_installed->med_contents,
		    (Module *)0, DEFINE);
	else
		show_selection_menu((Modlist *)0, (Module *)0, DEFINE);
}

static void
show_selection_menu(first, parent, func)
	Modlist	 *first;
	Module	 *parent;
	Function func;
{
	FSlist	*space_meter;
	Modlist	*pages[20];	/* pointer to first module on each page */
	Modlist	*mlp;		/* module list traversal */
	Module	*mod;		/* module [data] of interest */
	int	page;		/* current page being displayed */
	int	npages;		/* number of pages */
	int	ndisp;		/* number of modules on this page */
	int	nmods;		/* number of submodules in this one */
	int	ch, n;
	char	*cp;
	char	buf[BUFSIZ];
	char	tag2, tagstr[10];
	int	dirty;
	int	hasclusters = 0;
	int	y;

redraw:
	page = 0;
	npages = 1;
	mods_per_page = ncols * modlines;
	if (mods_per_page > n_mod_tags)
		mods_per_page = n_mod_tags;

	for (mlp = first, nmods = 0; mlp; mlp = mlp->ml_next) {
		mod = mlp->ml_data;
		if (mod->type == CLUSTER)
			hasclusters++;
		if (incluster(mod, parent)) {
			if (!(++nmods % (mods_per_page+1)))
				++npages;
		}
	}

	if (mods_per_page < nmods)
		tag2 = module_ids[mods_per_page-1];
	else
		tag2 = module_ids[nmods-1];

	pages[page] = first;
	dirty = 1;

	for (;;) {
		if (dirty) {
			erase();
			if (parent) {
				(void) mvprintw(0, 1, "Product Name: %s",
				    parent->full_name ?
					parent->full_name : "none");
			}
			if (func == INSTALL)
				(void) mvprintw(1, 1,
				    "Software Available for Installation:");
			else if (func == REMOVE)
				(void) mvprintw(1, 1,
				    "Software Available for Removal:");
			else if (func == DEFINE)
				(void) mvprintw(1, 1,
				    "Software Available for Inclusion:");
			(void) sprintf(buf, "Page %d of %d", page+1, npages);
			(void) mvprintw(1, (COLS-2)-strlen(buf), "%s", buf);

			/*
			 * show input prompt for product menu
			 * This is done a little strangely -- since
			 * we don't know how many "help" lines there
			 * will be, we build it bottom up in order to
			 * maximize readability.
			 */
			if (tag2 == module_ids[0])
				(void) sprintf(tagstr, "[%c]", tag2);
			else
				(void) sprintf(tagstr, "[%c-%c]",
					module_ids[0], tag2);
			y = LINES - 1;
			(void) mvprintw(y--, 1, "Select an option: ");
			if (parent)
				(void) mvprintw(y--, 1,
			    "  or  [Return] to show all products.");
			else if (nmods)
				(void) mvprintw(y--, 1,
			    "  or  [Return] to complete selecting software.");
			if (page+1 < npages || page > 0)
				(void) mvprintw(y--, 1,
			    "  or  [Ctrl-N/Ctrl-P] to show next/prev page");
			if (hasclusters)
				(void) mvprintw(y--, 1,
			    "  or !%s to break product into components",
					tagstr);
			if (func == INSTALL && nmods)
				(void) mvprintw(y--, 1,
				    "  or ?%s to view/edit software properties",
					tagstr);
			else if (func == REMOVE && nmods)
				(void) mvprintw(y--, 1,
				    "  or ?%s to view software properties",
					tagstr);
			if (nmods == 0) {
				(void) mvprintw(y, 1,
				    "Type  [Return] to return to main menu");
			} else
				(void) mvprintw(y, 1,
				    "Type  %s to select/de-select software",
					tagstr);
			/*
			 * show legend
			 */
			if (func == INSTALL) {
				(void) mvprintw(cmdy, 1,
			    "Legend: * = selected for installation");
				(void) mvprintw(cmdy + 1, 1,
			    "  + or ^ = installed (same or other version)");
				(void) mvprintw(cmdy + 2, 1,
			    "  P = package, C = cluster, 4 = 4.x product");
			} else if (func == REMOVE) {
				(void) mvprintw(cmdy, 1,
				    "Legend: * = selected for removal");
				(void) mvprintw(cmdy + 1, 1,
				    "  P = package, C = product cluster");
			} else if (func == DEFINE) {
				(void) mvprintw(cmdy, 1,
				    "Legend: * = selected for inclusion");
				(void) mvprintw(cmdy + 1, 1,
				    "  P = package, C = cluster");
			}
			ndisp = show_modules(pages[page], parent, func);
			space_meter = update_space_usage(thishost, func);
			show_space_meter(space_meter);
			dirty = 0;
		}

		/* put the cursor somewhere reasonable */
		(void) move(LINES - 1, 19);
		ch = zgetch();

		cp = strchr(module_ids, ch);
		if (cp != (char *)0) {		/* simple selection */
			n = cp - module_ids;
			if (n >= 0 && n < ndisp) {
				for (mlp = pages[page]; mlp;
				    mlp = mlp->ml_next)
					if (incluster(mlp->ml_data, parent) &&
					    n-- == 0)
						break;
				mlp->ml_data->status =
				    toggle_module(mlp->ml_data, func);
				ndisp =
				    show_modules(pages[page], parent, func);
				space_meter =
					update_space_usage(thishost, func);
				show_space_meter(space_meter);
			} else
				beep();		/* no module there */
		} else if (ch == '?') {		/* show properties */
			ch = zgetch();
			cp = strchr(module_ids, ch);
			if (cp != (char *)0) {
				n = cp - module_ids;
				if (n >= 0 && n < ndisp) {
					for (mlp = pages[page]; mlp;
					    mlp = mlp->ml_next)
						if (incluster(
						    mlp->ml_data, parent) &&
						    n-- == 0)
							break;
					run_pkg_props(
						mlp->ml_data, parent, func);
					dirty = 1;
				} else
					beep();	/* not displayed on page */
			} else
				beep();		/* not a module id */
		} else if (ch == '!') {		/* expand something */
			ch = zgetch();
			cp = strchr(module_ids, ch);
			if (cp != (char *)0) {
				n = cp - module_ids;
				if (n >= 0 && n < ndisp) {
					for (mlp = pages[page]; mlp;
					    mlp = mlp->ml_next)
						if (incluster(
						    mlp->ml_data, parent) &&
						    n-- == 0)
							break;
					if (mlp->ml_data->type == CLUSTER) {
						/* expand cluster */
						show_selection_menu(
						    mlp->ml_data->component,
						    mlp->ml_data, func);
						ndisp = show_modules(
						    pages[page],
						    parent,
						    func);
						tag2 = module_ids[ndisp-1];
						dirty = 1;
					} else
						beep(); /* not a cluster */
				} else
					beep();	/* not displayed on page */
			} else
				beep();	/* not a module id */
		} else if (fwd_cmd(ch)) {
			/*
			 * find first module on next page:
			 * go forward mods_per_page modules...
			 */
			for (n = mods_per_page, mlp = pages[page];
			    n && mlp; mlp = mlp->ml_next) {
				if (incluster(mlp->ml_data, parent))
					--n;
			}
			/* another page of modules? show it */
			if (mlp) {
				pages[++page] = mlp;
				ndisp =
				    show_modules(pages[page], parent, func);
				tag2 = module_ids[ndisp-1];
				(void) sprintf(buf, "Page %d of %d",
					page+1, npages);
				(void) mvprintw(1, (COLS-2)-strlen(buf),
					"%s", buf);
				dirty = 1;
			} else
				beep();	/* at the end */

		} else if (bkw_cmd(ch)) {
			if (page) {
				ndisp = show_modules(
				    pages[--page], parent, func);
				tag2 = module_ids[ndisp-1];
				(void) sprintf(buf, "Page %d of %d",
					page+1, npages);
				(void) mvprintw(1, (COLS-2)-strlen(buf),
					"%s", buf);
				dirty = 1;
			} else
				beep();	/* at the beginning */
		} else if (ch == CTRL_A) {	/* add all to list */
			for (mlp = pages[page], n = 0;
			    mlp && n < mods_per_page; mlp = mlp->ml_next) {
				if (incluster(mlp->ml_data, parent) == 0)
					continue;
				mod = mlp->ml_data;
				if (!ISSELECTED(mod->status))
					mod->status = toggle_module(mod, func);
				n++;
			}
			ndisp = show_modules(pages[page], parent, func);
			space_meter = update_space_usage(thishost, func);
			show_space_meter(space_meter);
		} else if (ch == CTRL_R) {	/* remove all from list */
			for (mlp = pages[page], n = 0;
			    mlp && n < mods_per_page; mlp = mlp->ml_next) {
				if (incluster(mlp->ml_data, parent) == 0)
					continue;
				mod = mlp->ml_data;
				if (ISSELECTED(mod->status))
					mod->status = toggle_module(mod, func);
				n++;
			}
			ndisp = show_modules(pages[page], parent, func);
			space_meter = update_space_usage(thishost, func);
			show_space_meter(space_meter);
		} else if (ch == DONE) {
			break;
		} else if (ch == '1') {
			if (ncols != 1) {
				ncols = 1;
				goto redraw;		/* ick */
			}
		} else if (ch == '2') {
			if (ncols != 2) {
				ncols = 2;
				goto redraw;		/* ick */
			}
		} else
			beep();
	}
}

/*ARGSUSED*/
static int
show_modules(first, parent, func)
	Modlist	*first;
	Module	*parent;
	Function func;		/* either INSTALL, REMOVE, DEFINE */
{
	register int	i, j, row, col, len;
	Modlist	*mlp;
	Module	*mod;
	int	fieldlen, namelen, spacelen, dotlen;
	int	mindots = 3;
	u_long	space;
	char	*dots =		/* 60 dots */
	    "..............................................................";
	char	spacestr[20];
	char	*namep;

	len = (COLS / ncols) - ncols;
	fieldlen = len - 8;

	/* clear software module portion of screen */
	for (row = 0; row < modlines; row++) {
		(void) wmove(modwin, row, 1);
		(void) wclrtoeol(modwin);
		for (i = 1, col = 1; i < ncols; i++) {
			col += len;
			(void) mvwprintw(modwin, row, col, "|");
		}
	}

	col = 1;
	row = 0;

	for (mlp = first, i = 0;
	    mlp && i < mods_per_page; mlp = mlp->ml_next) {
		mod = mlp->ml_data;
		if (incluster(mod, parent) == 0)
			continue;

		space = 0L;
		if (mod->type == CLUSTER)
			calc_cluster_space(mod);
		for (j = 0; j < FS_MAX; j++)
			space += (mod->reqd[ABS][j] + mod->reqd[REL][j]);
		(void) sprintf(spacestr, "%.2f Mb", ((float)space) / 1024);
		spacelen = strlen(spacestr);

		if (row == modlines) {
			row = 0;
			col = col + (COLS / ncols);
		}

		if (ncols == 1)
			namep = mod->full_name;
		else
			namep = mod->dir_name;
		namelen = strlen(namep);

		dotlen = fieldlen - namelen - spacelen;
		if (dotlen < mindots)
			namelen = fieldlen - spacelen - mindots - 1;
		(void) mvwprintw(modwin, row, col,
		    "%c[%c] %c %.*s%c%.*s%s",
			ISSELECTED(mod->status) ? '*' :
			  (ISLOADED(mod->status) && func == INSTALL) ? '+' :
			    ((mod->status & VLOADED) && func == INSTALL) ? '^' :
				' ',
			module_ids[i],
			mod->type == CLUSTER ? 'C' :
			    mod->type == PACKAGE ? 'P' :
				mod->type == UNBUNDLED_4X ? '4' : 'X',
			namelen, namep,
			dotlen < mindots ? '>' : dots[0],
			    dotlen < mindots ? mindots : dotlen - 1, dots,
			spacestr);
		row++;
		i++;
	}
	(void) wrefresh(modwin);
	clearok(stdscr, FALSE);

	/* return number of modules displayed */
	return (i);
}

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

struct rc {
	char	*name;
	int	x;
	int	y;
};

static struct rc fs_size[] = {
	{ "/",		10,	28 },
	{ "/usr",	10,	48 },
	{ "/opt",	11,	28 },
	{ "/var",	11,	48 },
	{ "/export",	12,	28 },
	{ "/openwin",	12,	48 },
	{ "/etc",	-1,	-1 }	/* XXX */
};

static void
show_pkg_props(mod, func)
	Module	*mod;
	Function func;
{
	int	i;
	long	sizes[FS_MAX];

	erase();
	(void) mvprintw(0, 12, "Product Name:   %s",
		mod->prod_name ? mod->prod_name : "<none>");

	(void) mvprintw(1, 10, "Component Name:   ");
	(void) mvfmtw(1, 28, 2, COLS, "%s",
		mod->full_name ? mod->full_name : "<none>");

	(void) mvprintw(3, 2, "Component Abbreviation:   %s",
		mod->short_name ? mod->short_name : "<none>");
	(void) mvprintw(4, 10, "Component Type:   %s",
	mod->type == PACKAGE ? "Package" :
	    mod->type == CLUSTER ? "Product cluster" : "4.x Unbundled Product");

	(void) mvprintw(5, 18, "Vendor:   %s",
		mod->vendor ? mod->vendor : "<unspecified>");
	(void) mvprintw(6, 17, "Version:   %s",
		mod->version ? mod->version : "<none>");

	(void) mvprintw(7, 13, "Description:   ");
	(void) mvfmtw(7, 28, 2, COLS, "%s", mod->desc ? mod->desc : "<none>");

	if (func == INSTALL)
		(void) mvprintw(9, 3, "Target Base Directory:   ");
	else
		(void) mvprintw(9, 10, "Base Directory:   ");
	(void) mvfmtw(9, 28, 1, COLS, "%s", mod->instdir);

	(void) mvprintw(10, 1, "Estimated Size (Mbytes):   ");
	if (mod->type == CLUSTER) {
		calc_cluster_space(mod);
		for (i = 0; i < FS_MAX; i++)
			sizes[i] = mod->reqd[ABS][i];
	} else if (strcmp(mod->instdir, "/") == 0)
		for (i = 0; i < FS_MAX; i++)
			sizes[i] = mod->reqd[ABS][i] + mod->reqd[REL][i];
	else {
		(void) memset((char *)sizes, 0, sizeof (sizes));
		for (i = 0; i < FS_MAX; i++) {
			sizes[i] += mod->reqd[ABS][i];
			sizes[mod->basei] += mod->reqd[REL][i];
		}
	}
	for (i = 0; i < FS_MAX; i++)
		(void) mvprintw(fs_size[i].x, fs_size[i].y,
	    	    "%-8.8s %6.2f", fs_size[i].name, ((float)sizes[i]) / 1024);

	(void) mvprintw(13, 1, "Architectures Supported:   %s",
		mod->arch ? mod->arch : "<unspecified>");

	(void) mvprintw(14, 3,
	    "Descriptive Text File:   %s",
		mod->text ? "<available>" : "<unavailable>");

	(void) mvprintw(15, 3,
	    "Demonstration Program:   %s",
		mod->demo ? "<available>" : "<unavailable>");

	if (ISSELECTED(mod->status) && func == INSTALL)
		(void) mvprintw(16, 18, "Status:   Selected for installation");
	else if (ISSELECTED(mod->status))
		(void) mvprintw(16, 18, "Status:   Selected for removal");
	else if (ISLOADED(mod->status)) {
		(void) mvprintw(16, 18, "Status:   Installed (%s)",
		    mod->instdate && mod->instdate[0] ?
		    mod->instdate : "date unknown");
	} else if (func == INSTALL)
		(void) mvprintw(16, 18,
			"Status:   Available for installation");
}

static void
show_4x_props(mod)
	Module	*mod;
{
	erase();
	(void) mvprintw(2, 12, "Product Name:   %s",
		mod->prod_name ? mod->prod_name : "<none>");

	(void) mvprintw(3, 17, "Version:   %s",
		mod->version ? mod->version : "<none>");

	(void) mvprintw(4, 18, "Vendor:   %s",
		mod->vendor ? mod->vendor : "<unspecified>");

	(void) mvprintw(6, 12, "Product Type:   4.x Unbundled Product");

	(void) mvprintw(7, 7, "Product Directory:   %s/%s",
		mod->media->med_dir, mod->dir_name);

	(void) mvprintw(8, 14, "Categories:   ");
	(void) mvfmtw(8, 28, 2, COLS, "%s", mod->desc ? mod->desc : "<none>");

	(void) mvprintw(10, 1, "Architectures Supported:   ");
	(void) mvfmtw(10, 28, 2, COLS, "%s",
		mod->arch ? mod->arch : "<unspecified>");

	(void) mvprintw(12, 3,
	    "Descriptive Text File:   %s",
		mod->text ? "<available>" : "<unavailable>");

	(void) mvprintw(13, 3,
	    "Demonstration Program:   %s",
		mod->demo ? "<available>" : "<unavailable>");

	if (ISSELECTED(mod->status))
		(void) mvprintw(14, 18, "Status:   Selected for installation");
	else
		(void) mvprintw(14, 18,
			"Status:   Available for installation");
}

static void
run_pkg_props(mod, parent, func)
	Module	*mod;
	Module	*parent;
	Function func;
{
	char	newbase[MAXPATHLEN];
	char	*cp;
	int	dirty = 1;
	int	ch;
	static char commands[] = "abc";

	clear();
	if (func == INSTALL) {
		for (;;) {
			int y;
			char text_command = '\0';
			char demo_command = '\0';
			char change_command = '\0';

			if (dirty) {
				if (mod->type == UNBUNDLED_4X)
					show_4x_props(mod);
				else
					show_pkg_props(mod, func);
				dirty = 0;
			}

			y = cmdy + 3;
			(void) move(y, 0);
			(void) clrtobot();

			cp = commands;
			if (mod->type != UNBUNDLED_4X)
				change_command = *cp++;
			if (mod->text)
				text_command = *cp++;
			if (mod->demo)
				demo_command = *cp++;

			if (change_command)
				(void) mvprintw(y++, 8,
	"Type [%c] to change the location where this product will be installed",
					change_command);

			if (text_command && change_command)
				(void) mvprintw(y++, 8,
			    "  or [%c] to read more about this software",
					text_command);
			else if (text_command)
				(void) mvprintw(y++, 8,
			    "Type [%c] to read more about this software",
					text_command);

			if (demo_command && (change_command || text_command))
				(void) mvprintw(y++, 8,
			"  or [%c] to run demos supplied with this software",
					demo_command);
			else if (demo_command)
				(void) mvprintw(y++, 8,
			"Type [%c] to run demos supplied with this software",
					demo_command);

			if (cp == commands)
				(void) mvprintw(y++, 8,
		    "Type [Return] to return to software selection menu.");
			else
				(void) mvprintw(y++, 8,
		    "  or [Return] to return to software selection menu.");
			(void) mvprintw(cmdy + 7, 8, "Select an option: ");

			(void) move(cmdy + 7, 26);

			ch = zgetch();
			if (change_command && change_command == ch) {
				(void) strcpy(newbase, mod->instdir);
				mvgets(9, 3, 1, (char *)0,
				    "Target Base Directory:   ",
					newbase, sizeof (newbase));
				/*
				 * NB:  We check against old setting
				 * but must copy back into package-
				 * specific default, since old setting
				 * may be coming from media or parent.
				 */
				if (strcmp(newbase, mod->instdir)) {
					(void) strcpy(mod->basedir, newbase);
					set_pkg_dir(mod);
				}
				dirty = 1;
			} else if (text_command && text_command == ch) {
				char	*prod_dir;
				if (parent)
					prod_dir = parent->dir_name;
				else
					prod_dir = (char *)0;
				if (mod->text[1] == (File *)0)
					(void) runfile(mod->text[0],
						mod->media->med_dir,
						prod_dir,
						mod->dir_name);
				else
					show_file_menu(mod->text,
						mod->prod_name,
						mod->media->med_dir,
						prod_dir,
						mod->dir_name);
				dirty = 1;
			} else if (demo_command && demo_command == ch) {
				char	*prod_dir;
				if (parent)
					prod_dir = parent->dir_name;
				else
					prod_dir = (char *)0;
				if (mod->demo[1] == (File *)0)
					(void) runfile(mod->demo[0],
						mod->media->med_dir,
						prod_dir,
						mod->dir_name);
				else
					show_file_menu(mod->demo,
						mod->prod_name,
						mod->media->med_dir,
						prod_dir,
						mod->dir_name);
				dirty = 1;
			} else if (sel_cmd(ch))
				break;
			else
				beep();
		}
	} else {
		show_pkg_props(mod, func);
		(void) mvprintw(cmdy + 7, 8,
		    "Type any key to return to software selection menu: ");
		(void) move(cmdy + 7, 60);
		(void) zgetch();
	}
}

static void
show_space_meter(fslist)
	FSlist	*fslist;
{
	register FSlist	*sp;
	register int i;
	char	*edge = "+------------------------------+";
	int	x = COLS - strlen(edge);
	int	y = cmdy + NCMDLINES;

	(void) mvprintw(--y, x, edge);

	i = FS_MAX;
	while (--i >= 0) {
		sp = &fslist[i];
		if (sp->fs_index == FS_MNTP) {
			if (sp->fs_free < 0) {
				(void) mvprintw(--y, x, "| ");
				(void) standout();
				(void) printw("%-8.8s %6.2f Mb %6.2f Mb",
					sp->fs_name,
					((float)sp->fs_used) / 1024,
					((float)sp->fs_free) / 1024);
				(void) standend();
				(void) printw(" |");
			} else
				(void) mvprintw(--y, x,
				    "| %-8.8s %6.2f Mb %6.2f Mb |",
					sp->fs_name,
					((float)sp->fs_used) / 1024,
					((float)sp->fs_free) / 1024);
		}
	}

	(void) mvprintw(--y, x, "|        (required)    (free)  |");
	(void) mvprintw(--y, x, edge);
#ifdef MULTIHOST
	(void) mvprintw(y, x + ((int)(strlen(edge) - (strlen(thishost)+2)) / 2),
		"(%s)", thishost);
#endif
}
