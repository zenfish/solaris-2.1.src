/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)tty_host.c 1.2 92/04/03"

#include "defs.h"
#include "host.h"
#include "admin.h"
#include "tty.h"
#include "ui.h"
#include <string.h>

/*
 * local definitions
 */
#ifdef __STDC__
static void run_host_menu(Hostlist *);
static int show_hosts(Hostlist *, int, int);
static int getaddhost(char *, int, int *, int);
static int getpos(int *, int, int, int);
static int getrange(int *, int *, int, int);
#else
static void run_host_menu();
static int show_hosts();
static int getaddhost();
static int getpos();
static int getrange();
#endif

/*
 * Host menu functions (for show_hosts)
 */
#define	SELECT		0
#define	EDIT		1

#define	DEFAULT_NCOLS	3

static char	host_ids[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
static int	n_host_tags =
	(sizeof (host_ids) - sizeof (host_ids[0])) / sizeof (host_ids[0]);

static int	ncols = DEFAULT_NCOLS;
static int	hosts_per_page;

void
#ifdef __STDC__
show_host_menu(void)
#else
show_host_menu()
#endif
{
	run_host_menu(hostlist.h_next);
}

static void
run_host_menu(first)
	Hostlist *first;
{
	Hostlist *pages[20];	/* pointer to first host on each page */
	Hostlist *hlp;		/* host list traversal */
	int	page;		/* current page being displayed */
	int	npages;		/* number of pages */
	int	ndisp;		/* number of hosts on this page */
	int	ch, n;
	char	*cp;
	char	*banner = "*** Target Host Selection Menu ***";
	int	blen = strlen(banner);
	char	buf[BUFSIZ];
	char	tag2, tagstr[10];
	int	dirty;
	int	nhosts;
	int	curx, cury, y;

redraw:
	page = 0;
	npages = 1;
	hosts_per_page = ncols * modlines;
	if (hosts_per_page > n_host_tags)
		hosts_per_page = n_host_tags;

	for (hlp = first, nhosts = 0; hlp != &hostlist; hlp = hlp->h_next)
		if (!(++nhosts % (hosts_per_page+1)))
			++npages;

	if (hosts_per_page < nhosts)
		tag2 = host_ids[hosts_per_page-1];
	else
		tag2 = host_ids[nhosts-1];

	pages[page] = first;
	dirty = 1;

	for (;;) {
		if (dirty) {
			erase();
			(void) mvprintw(0, (COLS - 8 - blen) / 2,
			    banner);
			(void) mvprintw(1, 1,
				"Current Target Hosts:");
			(void) sprintf(buf, "Page %d of %d", page+1, npages);
			(void) mvprintw(1, (COLS-2)-strlen(buf), "%s", buf);

			/*
			 * show input prompt for product menu
			 * This is done a little strangely -- since
			 * we don't know how many "help" lines there
			 * will be, we build it bottom up in order to
			 * maximize readability.
			 */
			if (tag2 == host_ids[0])
				(void) sprintf(tagstr, "[%c]", tag2);
			else
				(void) sprintf(tagstr, "[%c-%c]",
					host_ids[0], tag2);
			y = cmdy + 7;
			(void) mvprintw(y--, 8, "Select an option: ");
			getyx(stdscr, cury, curx);
			if (nhosts)
				(void) mvprintw(y--, 8,
		"  or [Return] to end selection and return to main menu.");
#ifdef notdef
			(void) mvprintw(y--, 8,
		"  or [Esc] to make changes to the contents of the host list");
			(void) mvprintw(y--, 8,
		"  or [Ctrl-A/Ctrl-R] to select/de-select all hosts on page");
#endif
			(void) mvprintw(y--, 8,
		"  or [Ctrl-R] to de-select all hosts on this page");
			(void) mvprintw(y--, 8,
		"  or [Ctrl-A] to select all hosts on this page");
			if (page+1 < npages || page > 0)
				(void) mvprintw(y--, 8,
			    "  or [Ctrl-N/Ctrl-P] to show next/prev page");
			(void) mvprintw(y, 8,
			    "Type %s to select/de-select target host",
				tagstr);
			/*
			 * show legend
			 */
			(void) mvprintw(cmdy, 1,
			    "Legend: * = selected as install/remove target");
			(void) mvprintw(cmdy + 1, 1,
	"  S = standalone/server, D = dataless, N = diskless, X = unknown");
			ndisp = show_hosts(pages[page], 0, SELECT);
			dirty = 0;
		}

		/* put the cursor somewhere reasonable */
		(void) move(cury, curx);
		ch = zgetch();

		cp = strchr(host_ids, ch);
		if (cp != (char *)0) {		/* simple selection */
			n = cp - host_ids;
			if (n >= 0 && n < ndisp) {
				for (hlp = pages[page]; hlp != &hostlist;
				    hlp = hlp->h_next)
					if (n-- == 0)
						break;
				if ((hlp->h_status & HOST_SELECTED) == 0)
					dirty = 1;
				(void) host_select(hlp);
				ndisp = show_hosts(pages[page], 0, SELECT);
			} else
				beep();		/* no host there */
		} else if (fwd_cmd(ch)) {
			/*
			 * find first host on next page:
			 * go forward hosts_per_page hosts...
			 */
			for (n = hosts_per_page, hlp = pages[page];
			    n && hlp != &hostlist; hlp = hlp->h_next)
					--n;
			/* another page of hosts? show it */
			if (hlp != &hostlist) {
				pages[++page] = hlp;
				ndisp = show_hosts(pages[page], 0, SELECT);
				tag2 = host_ids[ndisp-1];
				(void) sprintf(buf, "Page %d of %d",
					page+1, npages);
				(void) mvprintw(1, (COLS-2)-strlen(buf),
					"%s", buf);
				dirty = 1;
			} else
				beep();	/* at the end */

		} else if (bkw_cmd(ch)) {
			if (page) {
				ndisp = show_hosts(pages[--page], 0, SELECT);
				tag2 = host_ids[ndisp-1];
				(void) sprintf(buf, "Page %d of %d",
					page+1, npages);
				(void) mvprintw(1, (COLS-2)-strlen(buf),
					"%s", buf);
				dirty = 1;
			} else
				beep();	/* at the beginning */
		} else if (ch == CTRL_A) {	/* add all to list */
			for (hlp = pages[page], n = 0;
			    hlp != &hostlist && n < hosts_per_page;
			    hlp = hlp->h_next) {
				if ((hlp->h_status & HOST_SELECTED) == 0) {
					if (host_select(hlp) > 0)
						(void) show_hosts(
							pages[page], 0, SELECT);
					dirty = 1;
				}
				n++;
			}
			ndisp = show_hosts(pages[page], 0, SELECT);
		} else if (ch == CTRL_R) {	/* remove all from list */
			for (hlp = pages[page], n = 0;
			    hlp != &hostlist && n < hosts_per_page;
			    hlp = hlp->h_next) {
				if (hlp->h_status & HOST_SELECTED)
					hlp->h_status ^= HOST_SELECTED;
			}
			ndisp = show_hosts(pages[page], 0, SELECT);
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
		} else if (ch == '3') {
			if (ncols != 3) {
				ncols = 3;
				goto redraw;		/* ick */
			}
		} else
			beep();
	}
}

/*ARGSUSED*/
static int
show_hosts(first, number, func)
	Hostlist *first;	/* first host to display */
	int	number;		/* starting host number, used only for EDIT */
	int	func;		/* SELECT or EDIT */
{
	register int	i, row, col;
	float	len;
	Hostlist *hlp;
	int	fieldlen, namelen;
	int	hostnum = (func == EDIT) ? number : 0;

	len = ((float)COLS / ncols);
	fieldlen = (int)len - 8;

	/* clear software host portion of screen */
	for (row = 0; row < modlines; row++) {
		(void) wmove(modwin, row, 1);
		(void) wclrtoeol(modwin);
		for (i = 1, col = 0; i < ncols; i++) {
			col += len;
			(void) mvwprintw(modwin, row, col, "|");
		}
	}

	col = 2;
	row = 0;

	for (hlp = first, i = 0;
	    hlp != &hostlist && i < hosts_per_page; hlp = hlp->h_next) {
		if (row == modlines) {
			row = 0;
			col += len;
		}
		namelen = strlen(hlp->h_name);

		if (func == SELECT)
			(void) mvwprintw(modwin, row, col,
			    "%c[%c] %c %.*s",
				hlp->h_status & HOST_SELECTED ? '*' : ' ',
				host_ids[i],
				hlp->h_type == standalone ? 'S' :
				    hlp->h_type == dataless ? 'D' :
					hlp->h_type == diskless ? 'N' : 'X',
				namelen > fieldlen ? fieldlen : namelen,
				hlp->h_name);
		else /* func == EDIT */
			(void) mvwprintw(modwin, row, col,
			    "%3d. %.*s",
				hostnum++,
				namelen > (int)len + 4 ? (int)len + 4 : namelen,
				hlp->h_name);
		row++;
		i++;
	}
	(void) wrefresh(modwin);
	clearok(stdscr, FALSE);

	/* return number of hosts displayed */
	return (i);
}

int
#ifdef __STDC__
edit_host_list(void)
#else
edit_host_list()
#endif
{
	static Hostlist **harray;	/* host list array */
	Hostlist *hlp;			/* host list traversal */
	int	page;			/* current page being displayed */
	int	npages;			/* number of pages */
	int	first;			/* first host (number) on page */
	int	start;			/* starting position (host ranges) */
	int	end;			/* ending position (host ranges) */
	int	pos;			/* position for add, move, delete */
	int	changed = 0;		/* made any changes? */
	int	status;
	char	buf[BUFSIZ];
	char	hostname[MAXHOSTNAMELEN];
	char	*banner = "*** Target Host Specification Menu ***";
	int	blen = strlen(banner);
	int	dirty;
	int	nhosts;			/* number of hosts in list */
	int	nslots;			/* number of possible harray slots */
	int	curx, cury, y;
	int	ch;

redraw:
	page = 0;
	first = 0;
	npages = 1;
	hosts_per_page = ncols * modlines;
	if (hosts_per_page > n_host_tags)
		hosts_per_page = n_host_tags;

	for (hlp = hostlist.h_next, nhosts = 0;
	    hlp != &hostlist; hlp = hlp->h_next)
		nhosts++;

	npages = (nhosts + hosts_per_page - 1) / hosts_per_page;

	if (harray == (Hostlist **)0)	/* one time init */
		host_array(nhosts, &nslots, &harray);

	dirty = 1;

	for (;;) {
		if (dirty) {
			erase();
			(void) mvprintw(0, (COLS - blen) / 2, "%s", banner);
			(void) mvprintw(1, 1, "Potential Target Hosts:");
			(void) sprintf(buf, "Page %d of %d", page+1, npages);
			(void) mvprintw(1, (COLS-2)-strlen(buf), "%s", buf);

			y = cmdy + 7;
			(void) mvprintw(y--, 8, "Select an option: ");
			getyx(stdscr, cury, curx);
			if (nhosts)
				(void) mvprintw(y--, 8,
		"  or [Return] to return to configuration menu.");
			if (page+1 < npages || page > 0)
				(void) mvprintw(y--, 8,
			    "  or [Ctrl-N/Ctrl-P] to show next/prev page");
#ifdef notdef
			(void) mvprintw(y--, 8,
			    "  or [s] to save this configuration to a file");
#endif
			(void) mvprintw(y--, 8,
			    "  or [m] to move hosts to a new position");
			(void) mvprintw(y--, 8,
			    "  or [d] to delete hosts from the list");
			(void) mvprintw(y--, 8,
			    "Type [a] to add hosts to the list");
			(void) show_hosts(harray[first], first, EDIT);
			dirty = 0;
		}

		/* put the cursor somewhere reasonable */
		(void) move(cury, curx);
		ch = zgetch();

		if (fwd_cmd(ch)) {
			/*
			 * find first host on next page:
			 * go forward hosts_per_page hosts...
			 */
			first += hosts_per_page;
			if (first < nhosts) {
				/*
				 * another page of hosts?
				 * show it
				 */
				(void) show_hosts(harray[first], first, EDIT);
				(void) sprintf(buf, "Page %d of %d",
					++page, npages);
				(void) mvprintw(1, (COLS-2)-strlen(buf),
					"%s", buf);
				dirty = 1;
			} else {
				first -= hosts_per_page;
				beep();	/* at the end */
			}

		} else if (bkw_cmd(ch)) {
			if (page) {
				first -= hosts_per_page;
				(void) show_hosts(harray[first], first, EDIT);
				(void) sprintf(buf, "Page %d of %d",
					--page, npages);
				(void) mvprintw(1, (COLS-2)-strlen(buf),
					"%s", buf);
				dirty = 1;
			} else
				beep();	/* at the beginning */
		} else if (ch == 'a') {			/* add host */
			while ((status = getaddhost(
			    hostname, sizeof (hostname), &pos, nhosts))) {
				if (status < 0)
					continue;	/* user error */
				hlp = harray[pos];
				if (host_add(hlp, hostname) == 0) {
					host_array(++nhosts, &nslots, &harray);
					(void) show_hosts(
						harray[first], first, EDIT);
					changed = 1;
				}
			}
			dirty = 1;
		} else if (ch == 'd') {			/* delete host */
			if (nhosts == 1) {
				asktoproceed(
				    "This host (%s) is the only host in\n\
the list and cannot be deleted.\n",
					thishost);
				dirty = 1;
				continue;
			}
			while ((status = getrange(&start, &end, nhosts, 1))) {
				if (status < 0)
					continue;	/* user error */
				while (start <= end) {
					host_remove(harray[start++]);
					--nhosts;
				}
				host_array(nhosts, &nslots, &harray);
				if (first >= nhosts) {
					npages = (nhosts + hosts_per_page-1) /
					    hosts_per_page;
					page = npages - 1;
					first = page * hosts_per_page;
					(void) sprintf(buf,
					    "Page %d of %d",
						page+1, npages);
					(void) mvprintw(1, (COLS-2)-strlen(buf),
						"%s", buf);
				}
				(void) show_hosts(harray[first], first, EDIT);
				changed = 1;
			}
			dirty = 1;
		} else if (ch == 'm') {			/* move host */
			if (nhosts == 1) {
				asktoproceed(
				    "This host (%s) is the only host in\n\
the list and cannot be moved.\n",
					thishost);
				dirty = 1;
				continue;
			}
			status = getrange(&start, &end, nhosts, 0);
			if (status > 0 &&
			    getpos(&pos, nhosts, start, end) > 0 &&
			    start != pos + 1) {
				host_move(
				    harray[start], harray[end], harray[pos]);
				host_array(nhosts, &nslots, &harray);
				(void) show_hosts(harray[first], first, EDIT);
				changed = 1;
			}
			dirty = 1;
#ifdef notdef
		} else if (ch == 's') {			/* save configuration */
			Config	current;

			config_get(&current);
			current.hosts = host_string();
                        if (config_save(&current) == 0) {
                                config_set(&current);
                        }
			dirty = 1;
#endif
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
		} else if (ch == '3') {
			if (ncols != 3) {
				ncols = 3;
				goto redraw;		/* ick */
			}
		} else
			beep();
	}
	return (changed);
}

/*
 * Get the name and position of a host to be added to
 * the display list.
 *
 * Fills in buf with the name of the host to add and
 * pos with its position.
 *
 * Returns:
 *	-1 on error
 *	0 if user doesn't want to enter a name
 *	1 if we got a name
 */
static int
getaddhost(namebuf, buflen, pos, nhosts)
	char	*namebuf;	/* RETURN:  buffer for name */
	int	buflen;		/* length of name buffer */
	int	*pos;		/* RETURN:  position of host to add */
	int	nhosts;		/* number of hosts in list */
{
	int	y;

	y = cmdy + 1;
	(void) move(y, 0);
	(void) clrtobot();

	namebuf[0] = '\0';
	(void) mvgets(y, 8, 1, (char *)0,
	    "Enter name of host to add (or Return): ",
		namebuf, buflen);

	(void) move(y, 0);
	(void) clrtobot();

	/*
	 * See if user wants to quit
	 */
	if (namebuf[0] == '\0')
		return (0);

	/*
	 * Check for duplicate name
	 */
	if (host_unique(namebuf) == 0) {
		asktoproceed(
		    "Host `%s' is already in the list.\n\
You are only allowed to move or delete it.\n",
			namebuf);
		return (-1);
	}

	return (getpos(pos, nhosts, -1, -1));
}

/*
 * Get the position after which hosts should be
 * added to or moved within the display list.
 * The start and end arguments are optional.  If
 * -1, they are ignored, otherwise they are taken
 * to be a range of hosts to be moved.  The routine
 * will check to ensure the position entered by
 * the user falls outside this range.
 *
 * Fills in pos with this position.
 *
 * Returns:
 *	-1 on error
 *	0 if user wants to quit
 *	1 if we got a position
 */
static int
getpos(pos, nhosts, start, end)
	int	*pos;		/* RETURN:  position to append host */
	int	nhosts;		/* number of hosts currently on list */
	int	start;		/* start of range (for movement) */
	int	end;		/* end of range (for movement) */
{
	char	buf[256];
	int	y;

	y = cmdy + 1;
	(void) move(y, 0);
	(void) clrtobot();

	if (start >= 0 && end >= 0) {
		if (end == (nhosts - 1))
			(void) strcpy(buf, "0");
		else
			(void) sprintf(buf, "%d", nhosts - 1);
		(void) mvgets(y, 8, 1, (char *)0,
		    "Move after host numbered: ", buf, sizeof (buf));
	} else {
		(void) sprintf(buf, "%d", nhosts - 1);
		(void) mvgets(y, 8, 1, (char *)0,
		    "Add after host numbered: ", buf, sizeof (buf));
	}

	(void) move(y, 0);
	(void) clrtobot();

	/*
	 * See if user wants to quit
	 */
	if (buf[0] == '\0')
		return (0);

	/*
	 * Check input format
	 */
	if (sscanf(buf, "%u", (u_int *)pos) != 1) {
		asktoproceed(
	    "Invalid numerical input:  `%s' is not a positive number.\n",
			buf);
		return (-1);
	}

	/*
	 * We'll map a "too big" position
	 * to the last host on the list.
	 */
	if (*pos >= nhosts)
		*pos = nhosts - 1;

	/*
	 * For movement, check that the input
	 * value is outside the range of hosts
	 * to be moved.
	 */
	if (start >= 0 && end >= 0) {
		if (*pos >= start && *pos <= end) {
			asktoproceed(
		    "Invalid numerical input:  The target position (%d) falls\n\
within the range of hosts you specified (%d - %d).\n",
				*pos, start, end);
			return (-1);
		}
	}

	return (1);
}

/*
 * Get a range of hosts (for deletion from or movement
 * within the display list).
 *
 * Fills in start and end with the positions of the first
 * and last hosts on which to operate.
 *
 * Returns:
 *	-1 on error
 *	0 if user doesn't want to enter any more values
 *	1 if we got valid positions
 */
static int
getrange(start, end, nhosts, delete)
	int	*start;		/* RETURN:  first host to delete */
	int	*end;		/* RETURN:  last host to delete */
	int	nhosts;		/* number of hosts in list */
	int	delete;		/* =1 if delete, 0 if move */
{
	char	buf[256];
	int	y;
	int	n;

	y = cmdy + 1;
	(void) move(y, 0);
	(void) clrtobot();

	buf[0] = '\0';
	if (delete)
		(void) mvgets(y, 8, 1, (char *)0,
		    "Enter a number or range of hosts to delete (or Return): ",
			buf, sizeof (buf));
	else
		(void) mvgets(y, 8, 1, (char *)0,
		    "Enter a number or range of hosts to move (or Return): ",
			buf, sizeof (buf));

	/*
	 * See if user wants to quit
	 */
	if (buf[0] == '\0')
		return (0);

	(void) move(y, 0);
	(void) clrtoeol();

	/*
	 * Check input format
	 */
	n = sscanf(buf, "%u - %u", (u_int *)start, (u_int *)end);
	if (n < 1) {
		asktoproceed(
	"Invalid numerical input:  `%s' is not a valid number or range.\n",
			buf);
		return (-1);
	}

	if (n == 1)
		*end = *start;

	/*
	 * Check input values for
	 * consistency
	 */
	if (*start <= 0) {
		if (delete)
			asktoproceed(
	    "Invalid numerical input:  You must enter a beginning host\n\
number greater than zero.  The local host (%s) cannot be deleted.\n",
				thishost);
		else
			asktoproceed(
	    "Invalid numerical input:  You must enter a beginning host\n\
number greater than zero.  The local host (%s) cannot be moved.\n",
				thishost);
		return (-1);
	}

	if (*start >= nhosts) {
		asktoproceed(
	    "Invalid numerical input:  Your beginning host number exceeds\n\
the number of hosts.  You must enter a number less than %d.\n",
			nhosts);
		return (-1);
	}

	if (*end < *start) {
		asktoproceed(
	    "Invalid range specification:  Your beginning host number must\n\
be less than or equal to your ending host number.\n");
		return (-1);
	}

	/*
	 * We'll map a "too big" end
	 * value to the last host on
	 * the list.
	 */
	if (*end >= nhosts)
		*end = nhosts - 1;

	return (1);
}
