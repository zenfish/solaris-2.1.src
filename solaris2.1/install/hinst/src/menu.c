#ifndef lint
static char rcsid[] = "@(#)menu.c 1.8 92/04/03";
#endif

#include <stdio.h>
#include <curses.h>
#include <string.h>
#include "install.h"

int         num_selected = 0;	       /* total selected modules */

static int  selected_space = 0;	       /* space needed for selected modules */

#define	COLSIZE	14		       /* # items per column */
static char *letters = "abcdefghijklmnopqrstuvwxyzABCDEFG";
static char *priorities = "RDC ";      /* priority letters */
static int  narches;		       /* setup by screen1 */
static int  nmodules;		       /* setup by screen2 */

static int
count_selected(struct node *arch)
{
    int         ret = 0;
    struct node *p;

    for (p = arch -> atype.toc; p != NULL; p = p -> next) {
	if (p -> ptype -> flags & INSTALLME)
	    ret++;
    }

    return (ret);
}

#define SELECT		1
#define DESELECT	2

static void
select_modules(struct node *arch, int priority)
{
    struct node *p;
    int         select = SELECT;       /* select by default */

    /*
     * If any of the modules aren't selected, we'll select otherwise, if all
     * modules are already selected, we'll de-select
     */
    for (p = arch -> atype.toc; p != NULL; p = p -> next) {
	if ((priority == ALL || p -> ptype -> priority == priority) &&
	    !(p -> ptype -> flags & INSTALLME) && !(p -> ptype -> flags & EXISTING))
	    break;
    }
    if (p == NULL)
	select = DESELECT;

    for (p = arch -> atype.toc; p != NULL; p = p -> next) {
	if (priority == ALL || p -> ptype -> priority == priority) {
	    if (select == DESELECT) {
		if (p -> ptype -> flags & INSTALLME) {
		    num_selected--;
		    selected_space -= p -> ptype -> size;
		    p -> ptype -> flags ^= INSTALLME;
		}
	    } else {		       /* select */
		if (p -> ptype -> flags & EXISTING)
		    continue;
		if (!(p -> ptype -> flags & INSTALLME)) {
		    num_selected++;
		    selected_space += p -> ptype -> size;
		    p -> ptype -> flags ^= INSTALLME;
		}
	    }
	}
    }
}

/* disk usage box: */
static void
diskbox(int selected)
{
    (void) mvprintw(19, 59, "+-------------------+");
    (void) mvprintw(20, 59, "| Disk Usage:       |");
    (void) mvprintw(21, 59, "| %7dK Selected |", selected / 1024);
    (void) mvprintw(22, 59, "| %7dK Free     |",
		    (get_diskspace(export_dir) - selected) / 1024);
    (void) mvprintw(23, 59, "+-------------------+");
}


/*-
 * SCREEN 1 ***********************************************************
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00
01              *** 4.1* Install Main Menu ***
02
03Choose an Architecture (then select modules to load):
04
05                                        Modules
06                                   Loaded    Selected
07   [a] sun4.sun4c.sunos.4.1.1         10         0
08   [b] sun4.sun4.sunos.4.1.1           0        13
09   [c] sun4.sun4m.sunos.4.1.1          0        13
10   [d] sun3.sun3.sunos.4.1.1           0        13
11   [e] sun3.sun3x.sunos.4.1.1         10         0
12
13or begin the loading process for all selected modules:
14
15   [L] Load modules selected above
16
17or abort without loading any modules:
18
19   [Q] Quit without loading                              +-------------------+
20                                                         | Disk Usage:       |
21Type any bracketed letter to select that function.       |  104857K Selected |
22                                                         |     353K Free     |
23Type ? for help.                                         +-------------------+
***********************************************************************/

static void
screen1(struct node *archlist)
{
    int         i;
    struct node *p;

    erase();

    for (i = 0, p = archlist; p != NULL; i++, p = p -> next) {
	(void) mvprintw(7 + i, 5, "[%c] %s", i + 'a', p -> name);
	(void) mvprintw(7 + i, 38, "%3d", p -> atype.installed);
	(void) mvprintw(7 + i, 49, "%3d", count_selected(p));
    }
    narches = i;

    (void) mvprintw(1, 16, "*** 4.1* Install Main Menu ***");
    (void) mvprintw(3, 4,
		    "Choose an Architecture (then select modules to load):");
    (void) mvprintw(5, 42, "Modules");
    (void) mvprintw(6, 37, "Loaded    Selected");
    (void) mvprintw(13, 2,
		  "or begin the loading process for all selected modules:");
    (void) mvprintw(15, 5, "[L] Load selected modules");
    (void) mvprintw(17, 2, "or abort without loading any modules:");
    (void) mvprintw(19, 5, "[Q] Quit without loading");
    (void) mvprintw(21, 2,
		    "Type any bracketed letter to select that function.");
    (void) mvprintw(23, 2, "Type ? for help.");

    diskbox(selected_space);
}

static char *scr1_help[] = {
    "",
    "This screen presents you with three potential operations:",
    "    * Choose an architecture from the CD from which to load modules",
    "    * Load the modules selected (selection takes place on the other screen)",
    "    * Quit the program",
    "",
    "Issue commands by pressing any key listed in square brackets",
    "",
    "As soon as you press a key, the program will process it:",
    "    * Choosing an architecture causes the module choice screen to be displayed",
    "    * Requesting the load causes the loading to commence",
    "    * Typing Q to quit will leave the program, though you might be asked",
    "      to confirm your command if selected modules have not been loaded",
    "",
    "",
    "Press any key now to return to the architecture choice screen",
    " ",
    NULL
};

/*-
 * SCREEN 2 **********************************************************
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00oose a bracketed letter to select/deselect a sun3.sun4c.sunos.4.1.1 module:
01+[a] M root...................240K |  +[o]    6352K User_Diag
02*[b] M usr..................26240K | **[p] C  7456K Manual
03*[c] M Kvm...................4928K |   [q] C    48K TLI
04*[d] M   936K Install              |   [r] C   912K RFS
05+[e] S  1040K Networking           |   [s] S  2928K Debugging
06 [f] S  4008K System_V             |   [t]    1840K SunView_Programmers
07 [g] C  5160K Sys                  |   [u]    1376K Shlib_Custom
08 [h] S  2664K SunView_Users        |   [v]    1748K Graphics
09 [i]     512K SunView_Demo         |   [w]     608K uucp
10 [j] C   712K Text                 |   [x]    3136K Games
11 [k]    4264K Demo                 |   [y]    5960K Versatec
12 [l] S 25936K OpenWindows_Users    |   [z]     312K Security
13 [m]    4288K OpenWindows_Demo     |   [A]   10200K OpenWindows_Programmers
14 [n] C  7840K OpenWindows_Fonts    |
15 - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
16dule    + = already loaded        R = Required     C = Common
17gend:  ** = selected for loading  D = Desirable    Others are optional
18
19 Select a Quick-Pick Option:                            +-------------------+
20 [1] All Required Modules     [4] All Optional Modules  | Disk Usage:       |
21 [2] All Desirable Modules    [5] All Modules           |  104857K Selected |
22 [3] All Common Modules                                 |     353K Free     |
23 [D] (done) to return to the main screen                +-------------------+
***********************************************************************/

static void
screen2(struct node *arch)
{
    int         row, col, i;
    struct node *p;

    erase();
    col = 2;

    for (p = arch -> atype.toc, row = 1, i = 0; p != NULL; p = p -> next, i++, row++) {
	int         modulelength, numlength;
	char        numtemp[20];       /* never more than 20 chars! */
	char       *dots = ".........................";
	if (i == COLSIZE) {
	    row = 1;
	    col = 43;
	}
	sprintf(numtemp, "%dK", p -> ptype -> size / 1024);
	numlength = strlen(numtemp);
	modulelength = strlen(p -> ptype -> pname);
#define OUTLEN 30
	(void) mvprintw(row, col, "[%c] %c %s%.*s%s", letters[i],
		    priorities[p -> ptype -> priority], p -> ptype -> pname,
			OUTLEN - numlength - modulelength, dots, numtemp);
	if (p -> ptype -> flags & EXISTING)
	    (void) mvprintw(row, col - 2, " +");
	if (p -> ptype -> flags & INSTALLME)
	    (void) mvprintw(row, col - 2, "**");
    }
    nmodules = i;

    (void) mvprintw(0, 0, "Select %s modules:",
		    arch -> name);
    (void) mvprintw(16, 0,
	 "Module    + = already loaded        R = Required     C = Common");
    (void) mvprintw(17, 0,
		    "Legend:  ** = selected for loading  D = Desirable    Others are optional");
    (void) mvprintw(19, 0, "Select [%c-%c] or a Quick-Pick Option:",
		    letters[0], letters[nmodules - 1]);
    (void) mvprintw(20, 3,
		    "[1] All Required Modules     [4] All Optional Modules");
    (void) mvprintw(21, 3, "[2] All Desirable Modules    [5] All Modules");
    (void) mvprintw(22, 3, "[3] All Common Modules");
    (void) mvprintw(23, 0, "or [D] (done) to return to the main screen");
    for (row = 1, i = 0; i < COLSIZE; i++, row++)
	(void) mvprintw(row, 39, "|");

    diskbox(selected_space);
}

static char *scr2_help[] = {
    "",
    "This is the module selection screen.",
    "",
    "Pressing the key associated with a module will toggle its \"selection",
    "status\" (i.e., will select or deselect the module, depending on its",
    "previous status).",
    "",
    "The \"quick-pick\" options (denoted by numbers in square brackets) enable",
    "the quick selection of a group of modules.",
    "",
    "Select the modules you wish to load (or deselect the ones you wish not to",
    "load) and press D (done) to return to the main screen to load the",
    "modules.",
    "",
    "Press any key now to return to the module selection screen.",
    "",
    NULL
};

static void
do_help(char *help[])
{
    int         i;

    erase();
    move(0, 0);
    for (i = 0; help[i] != NULL; i++) {
	(void) printw(help[i]);
	(void) printw("\n");
    }
    (void) zgetch();
}

static void
do_modules(struct node *arch)
{
    int         c, n;
    char        t;
    char       *cp;
    struct node *p;

    for (;;) {
	screen2(arch);
	c = zgetch();
	switch (c) {
	  case '?':		       /* help */
	    do_help(scr2_help);
	    break;
	  case 'D':		       /* done with this screen */
	    return;
	  case '1':		       /* select all required modules */
	    select_modules(arch, REQUIRED);
	    break;
	  case '2':		       /* select all recommended modules */
	    select_modules(arch, DESIRABLE);
	    break;
	  case '3':		       /* select all common modules */
	    select_modules(arch, COMMON);
	    break;
	  case '4':		       /* select all optional modules */
	    select_modules(arch, OPTIONAL);
	    break;
	  case '5':		       /* select all modules */
	    select_modules(arch, ALL);
	    break;
	  default:		       /* select individual modules */
	    if ((cp = strchr(letters, c)) != 0 && cp < &letters[nmodules]) {
		n = cp - letters;
		p = arch -> atype.toc;
		while (n--)
		    p = p -> next;
		if (p -> ptype -> flags & INSTALLME) {
		    num_selected--;
		    selected_space -= p -> ptype -> size;
		    p -> ptype -> flags ^= INSTALLME;
		} else {
		    if (!(p -> ptype -> flags & EXISTING) || ((t = confirm(
									   "Requested module already loaded -- load anyway (y/n)")) == 'y' || t == 'Y')) {
			num_selected++;
			selected_space += p -> ptype -> size;
			p -> ptype -> flags ^= INSTALLME;
		    }
		}
	    } else
		(void) printf("\007");
	    break;
	}
    }
}

void
do_menu(struct node *archlist)
{
    int         c, n;
    char        t;
    char        buf[BUFSIZE];
    struct node *p;

    for (;;) {
	screen1(archlist);
	c = zgetch();
	switch (c) {
	  case 'L':		       /* Load requested modules */
	    if (num_selected == 0) {
		(void) confirm("No modules selected to load -- press any key to continue");
		break;
	    }
	    if ((get_diskspace(export_dir) - selected_space) > 0 ||
		(t = confirm("Selected modules exceed available free space -- load anyway (y/n)")) == 'y' || t == 'Y') {
		erase();
		cleanup(0);
		(void) setvbuf(stdout, NULL, _IOLBF, 0);
		load_modules(archlist);
		(void) printf("\nPress return to contine:  ");
		(void) gets(buf);
		setup();
		selected_space = 0;
		num_selected = 0;
	    }
	    break;
	  case 'Q':		       /* Quit */
	    if (num_selected == 0 || ((t = confirm(
	    "Do you really wish to exit and discard your changes (y/n)")) ==
				      'y' || t == 'Y'))
		cleanup(1);
	    break;
	  case '?':		       /* Help */
	    do_help(scr1_help);
	    break;
	  default:		       /* Select an arch */
	    n = c - 'a';
	    if (n >= 0 && n < narches) {
		p = archlist;
		while (n--)
		    p = p -> next;
		do_modules(p);
	    } else
		(void) printf("\007");
	    break;
	}
    }
    /* NOTREACHED */
}
