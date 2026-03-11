/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)tty_admin.c 1.3 92/04/27"

#include "defs.h"
#include "admin.h"
#include "tty.h"
#include "ui.h"
#include <string.h>
#include <errno.h>
#ifdef SVR4
#include <netdb.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#endif

/*
 * Bits to keep track of what's changed
 */
#define	CH_RUNLEVEL	0x1
#define	CH_CONFLICT	0x2
#define	CH_SETUID	0x4
#define	CH_ACTION	0x8
#define	CH_PARTIAL	0x10
#define	CH_INSTANCE	0x20
#define	CH_IDEPEND	0x40
#define	CH_RDEPEND	0x80
#define	CH_SPACE	0x100
#define	CH_SHOWCR	0x200
#define	CH_ASKOK	0x400
#define	CH_HOSTS	0x800
#define	CH_MAIL		0x1000

static char	**aa;			/* AdminAction -> string */
static int	changed;		/* =1 if there are unsaved changes */

static char	*help_runlevel;
static char	*help_conflict;
static char	*help_setuid;
static char	*help_action;
static char	*help_partial;
static char	*help_instance;
static char	*help_idepend;
static char	*help_rdepend;
static char	*help_space;
static char	*help_showcr;
static char	*help_askok;
static char	*help_hosts;
static char	*help_mail;

#ifdef __STDC__
static void show_config_menu(Config *, int);
static int confirm_exit(void);
#else
static void show_config_menu();
static int confirm_exit();
#endif

void
#ifdef __STDC__
init_config_menu(void)
#else
init_config_menu()
#endif
{
	/*
	 * For i18n -- strings used in menus
	 */

	aa = (char **)xmalloc(sizeof (char *) * ((int)(ENDAA)+1));

	aa[(int)NOCHECK] = "nocheck";
	aa[(int)NOCHANGE] = "nochange";
	aa[(int)UNIQUE] = "unique";
	aa[(int)OVERWRITE] = "overwrite";
	aa[(int)QUIT] = "quit";
	aa[(int)ASK] = "ask";
	aa[(int)YES] = "yes";
	aa[(int)NO] = "no";
	aa[(int)ENDAA] = (char *)0;

	help_runlevel = "\
        Some packages must be installed while the system is in a certain\n\
        state (run level).  The installation software can take the following\n\
        actions should you attempt to install a package while the system is\n\
        not operating at an appropriate run level:\n\n\
            nocheck:  Install packages regardless of current run level.\n\
            quit:     Install packages only if the run level is correct.\n\
            ask:      Ask what to do when the run level is incorrect.";

	help_conflict = "\
        The installation software can take the following actions should\n\
        you attempt to install a package that expects to overwrite a pre-\n\
        viously-installed file (thus creating a conflict):\n\n\
            nocheck:  Completely install conflicting packages, overwriting\n\
                         existing files if necessary.\n\
            nochange: Install conflicting packages, but do not overwrite\n\
                         existing files.\n\
            quit:     Do not install conflicting packages.\n\
            ask:      Ask what to do when a conflict is detected.";

	help_setuid = "\
        The installation software can take the following actions should\n\
        you attempt to install a package that expects to install a file\n\
        with either its setuid or setgid bits enabled:\n\n\
            nocheck:  Install executables regardless of the states of\n\
                         their setuid and setgid bits.\n\
            nochange: Install executables with their setuid and setgid\n\
                         bits turned off.\n\
            quit:     Do not install packages containing setuid or setgid\n\
                         files.\n\
            ask:      Ask what to do when setuid or setgid files are\n\
                         detected.";

	help_action = "\
        Some packages contain scripts to be executed after the package is\n\
        installed or removed.  These \"action\" scripts potentially impact\n\
        system security if their setuid and/or setgid bits are enabled.\n\
        The installation software can take the following actions should\n\
        you attempt to install a package that expects run a setuid or setgid\n\
        action script\n\n\
            nocheck:  Install packages regardless of the security impact\n\
                         of their action scripts.\n\
            quit:     Do not install packages containing setuid or setgid\n\
                         action scripts.\n\
            ask:      Ask what to do when setuid or setgid scripts are\n\
                         detected.";

	help_partial = "\
        The installation software can take the following actions should\n\
        you attempt to install a package that has already been partially\n\
        installed:\n\n\
            nocheck:  Install all packages, overwriting any previously\n\
                         attempted installations.\n\
            quit:     Do not install packages that have been partially\n\
                         installed.\n\
            ask:      Ask what to when partially installed packages are\n\
                         detected.";

	help_instance = "\
        The installation software can take the following actions should\n\
        you attempt to install a package that has already been installed:\n\n\
            nocheck:  Install the package in place of the old one.\n\
            unique:   Install the package as a uniquely-named instance.\n\
                         Note that this option may overwrite existing files.\n\
            quit:     Abort installation of the conflicting package.\n\
            ask:      Ask what to do when previously installed packages\n\
                         are detected.\n\n\
        Note:  The \"unique\" choice is useful if you are installing packages\n\
        that are architecture- or locale-specific pieces of a product.";

	help_idepend = "\
        Usually, each package is provided with a list of other packages that\n\
        must be fully installed before that package can be installed.  The\n\
        installation software can take the following actions when you attempt\n\
        to install a package whose dependency list has not been satisfied:\n\n\
            nocheck:  Install packages even if all packages on which they\n\
                         depend have not been installed.\n\
            quit:     Install packages only if all packages on which they\n\
                         depend have been installed.\n\
            ask:      Ask what to do when a prerequisite package has not\n\
                         been installed.";

	help_rdepend = "\
        In a manner similar to installation dependency checking, the removal\n\
        software can take the following actions when you attempt to remove a\n\
        package for which another package has a listed dependency:\n\n\
            nocheck:  Remove packages even if depended upon by others.\n\
            quit:     Do not remove packages if depended upon by others.\n\
            ask:      Ask what to do before removing a package on which\n\
                         others depend.";

	help_space = "\
        The installation software calculates how much space each package\n\
        should consume once installed and can check this against the amount\n\
        of space available on the system.  The installation software can\n\
        take the following actions when you attempt to install a package for\n\
        which there is not sufficient [estimated] space:\n\n\
            nocheck:  Install packages regardless of the amount of disk\n\
                         space available.\n\
            quit:     Install packages only if sufficient space is esti-\n\
                         mated to be available.\n\
            ask:      Ask what to do when there is not enough space to\n\
                         install a package.";

	help_showcr = "\
        Usually each software package is accompanied by a rather long\n\
        copyright notice which is displayed when the package is installed.\n\
        This message can take a significant amount of time and resources\n\
        to display if swm is run on a slow terminal such as a dialup or the\n\
        bare console (i.e., no window system).  The installation software\n\
        can be instructed whether to display these copyright notices:\n\n\
            yes:      Display copyright notices during installation.\n\
            no:       Do not display copyright notices.";

	help_askok = "\
        If run interactively, the package installation and removal software\n\
        will prompt you for appropriate action should any of several error\n\
        or abnormal conditions arise.  If you disable interactivity, these\n\
        conditions result in the failure of the package operation in progress\n\
        (other operations may proceed).  When run non-interactively, swm will\n\
        parallelize operations on remote systems; interactive mode results in\n\
        sequential operation.  You may enable or disable interactivity with\n\
        the following settings:\n\n\
            yes:      Allow interaction with package commands.\n\
            no:       Run package commands non-interactively.";

	help_mail = "\
        You may specify a list of addresses to which mail containing the\n\
        results of package installation or removal should be sent.  If you\n\
        are specifying more than one recipient, enclose your list in double\n\
        quotes (\") and separate the addresses with white space.  If you\n\
        leave this field blank (the program displays \"<none>\"), no mail\n\
        will be sent.";

	help_hosts = "\
        You may specify a list of hosts to be used as candidates for\n\
        package installation and removal.  Note that hosts on this list\n\
        are merely candidates for selection.  To actually select hosts\n\
        from this list, use choice [b] from the main menu.\n\n\
        Bear in mind as you add hosts to the candidate list that remote\n\
        hosts may only be selected if they trust this host's root (i.e.,\n\
        have a hosts.equiv or .rhosts entry) or if you know the remote\n\
        host's root password.\n\n\
        Other things to note:  the software requires that the local host\n\
        be listed first (you cannot remove or move it from position 0),\n\
        you cannot enter a host more than once, and the configuration menu\n\
        \"reset\" function does not apply to the host list; you must undo\n\
        changes to the host list manually.";
}

static int
#ifdef __STDC__
confirm_exit(void)
#else
confirm_exit()
#endif
{
	if (changed) {
		if (confirm(
		    "You have not saved all your changes.  \
Do you really want to return to the main menu?\n") == 0)
			return (0);
	}
	return (1);
}

void
#ifdef __STDC__
run_config_menu(void)
#else
run_config_menu()
#endif
{
	static Config saved;		/* parameters last saved to file */
	Config	current;		/* parameters in force now */
	Admin	*admin = &current.admin;
	int	ch;
	int	dirty = 1;
	char	mailbuf[MAXMAIL];

	if (saved.admin.mail == (char *)0)	/* one-time init */
		config_get(&saved);

	(void) memset((void *)&current, 0, sizeof (current));
	config_get(&current);
	(void) strcpy(mailbuf, admin->mail);
	admin->mail = mailbuf;			/* so we can scribble */

	for (;;) {
		show_config_menu(&current, dirty);
		dirty = 0;

		ch = zgetch();

		if (ch == 'a') {
			admin->runlevel = cycle(topline + 2, 40,
			    help_runlevel, (char *)0, admin->runlevel,
				aa[NOCHECK], aa[QUIT], aa[ASK], 0);
			if (strcmp(admin->runlevel, saved.admin.runlevel))
				changed |= CH_RUNLEVEL;
			else
				changed &= ~CH_RUNLEVEL;
		} else if (ch == 'b') {
			admin->conflict = cycle(topline + 3, 40,
			    help_conflict, (char *)0, admin->conflict,
				aa[NOCHECK], aa[QUIT], aa[NOCHANGE],
				aa[ASK], 0);
			if (strcmp(admin->conflict, saved.admin.conflict))
				changed |= CH_CONFLICT;
			else
				changed &= ~CH_CONFLICT;
		} else if (ch == 'c') {
			admin->setuid = cycle(topline + 4, 40,
			    help_setuid, (char *)0, admin->setuid,
				aa[NOCHECK], aa[QUIT], aa[NOCHANGE],
				aa[ASK], 0);
			if (strcmp(admin->setuid, saved.admin.setuid))
				changed |= CH_SETUID;
			else
				changed &= ~CH_SETUID;
		} else if (ch == 'd') {
			admin->action = cycle(topline + 5, 40,
			    help_action, (char *)0, admin->action,
				aa[NOCHECK], aa[QUIT], aa[ASK], 0);
			if (strcmp(admin->action, saved.admin.action))
				changed |= CH_ACTION;
			else
				changed &= ~CH_ACTION;
		} else if (ch == 'e') {
			admin->partial = cycle(topline + 6, 40,
			    help_partial, (char *)0, admin->partial,
				aa[NOCHECK], aa[QUIT], aa[ASK], 0);
			if (strcmp(admin->partial, saved.admin.partial))
				changed |= CH_PARTIAL;
			else
				changed &= ~CH_PARTIAL;
		} else if (ch == 'f') {
			admin->instance = cycle(topline + 7, 40,
			    help_instance, (char *)0, admin->instance,
				aa[QUIT], aa[OVERWRITE], aa[UNIQUE],
				aa[ASK], 0);
			if (strcmp(admin->instance, saved.admin.instance))
				changed |= CH_INSTANCE;
			else
				changed &= ~CH_INSTANCE;
		} else if (ch == 'g') {
			admin->idepend = cycle(topline + 8, 40,
			    help_idepend, (char *)0, admin->idepend,
				aa[NOCHECK], aa[QUIT], aa[ASK], 0);
			if (strcmp(admin->idepend, saved.admin.idepend))
				changed |= CH_IDEPEND;
			else
				changed &= ~CH_IDEPEND;
		} else if (ch == 'h') {
			admin->rdepend = cycle(topline + 9, 40,
			    help_rdepend, (char *)0, admin->rdepend,
				aa[NOCHECK], aa[QUIT], aa[ASK], 0);
			if (strcmp(admin->rdepend, saved.admin.rdepend))
				changed |= CH_RDEPEND;
			else
				changed &= ~CH_RDEPEND;
		} else if (ch == 'i') {
			admin->space = cycle(topline + 10, 40,
			    help_space, (char *)0, admin->space,
				aa[NOCHECK], aa[QUIT], aa[ASK], 0);
			if (strcmp(admin->space, saved.admin.space))
				changed |= CH_SPACE;
			else
				changed &= ~CH_SPACE;
		} else if (ch == 'j') {
			current.showcr = cycle(topline + 11, 40, help_showcr,
			    (char *)0, current.showcr,
				aa[YES], aa[NO], 0);
			if (strcmp(current.showcr, saved.showcr))
				changed |= CH_SHOWCR;
			else
				changed &= ~CH_SHOWCR;
		} else if (ch == 'k') {
			current.askok = cycle(topline + 12, 40, help_askok,
			    (char *)0, current.askok,
				aa[YES], aa[NO], 0);
			if (strcmp(current.askok, saved.askok))
				changed |= CH_ASKOK;
			else
				changed &= ~CH_ASKOK;
		} else if (ch == 'l') {
			if (edit_host_list())
				current.hosts = host_string();
			if (strcmp(current.hosts, saved.hosts))
				changed |= CH_HOSTS;
			else
				changed &= ~CH_HOSTS;
		} else if (ch == 'm') {
			mvgets(topline + 14, 40, 2, help_mail, (char *)0,
			    admin->mail, MAXMAIL);
			if (strcmp(admin->mail, saved.admin.mail))
				changed |= CH_MAIL;
			else
				changed &= ~CH_MAIL;
		} else if (esc_cmd(ch)) {
			/* restore previous values */
			config_set(&saved);	/* re-set internal defaults */
			config_get(&current);
			changed = 0;
			dirty = 1;
		} else if (ch == 's') {
			/* save current values */
			config_set(&current);	/* re-set internal defaults */
			if (config_save(&current) == 0) {
				config_get(&saved);
				changed = 0;
			}
		} else if (ch == '?') {
			/* help -- this is a total hack */
			ch = zgetch();
			switch (ch) {
			case 'a':
				print_help(help_runlevel);
				break;
			case 'b':
				print_help(help_conflict);
				break;
			case 'c':
				print_help(help_setuid);
				break;
			case 'd':
				print_help(help_action);
				break;
			case 'e':
				print_help(help_partial);
				break;
			case 'f':
				print_help(help_instance);
				break;
			case 'g':
				print_help(help_idepend);
				break;
			case 'h':
				print_help(help_rdepend);
				break;
			case 'i':
				print_help(help_space);
				break;
			case 'j':
				print_help(help_showcr);
				break;
			case 'k':
				print_help(help_askok);
				break;
			case 'l':
				print_help(help_hosts);
				break;
			case 'm':
				print_help(help_mail);
				break;
			default:
				print_help((char *)0);
				break;
			}
		} else if (sel_cmd(ch)) {
			/* use current values */
			if (changed)
				current.saved = 0;
			config_set(&current);	/* re-set internal defaults */
			return;
		} else
			beep();
	}
}

static void
show_config_menu(conf, doclear)
	Config	*conf;
	int	doclear;
{
	int	y = topline;
	int	cmdline = cmdy + 3;
	Admin	*admin = &conf->admin;
	char	*banner = "*** Configuration Properties Menu ***";
	int	blen = strlen(banner);

	if (doclear)
		clear();
	else
		erase();

	(void) mvprintw(y, (COLS - 8 - blen) / 2, banner);
	y += 2;
	(void) mvprintw(y, 8, "[a] Incorrect Run Level:");
	(void) mvprintw(y, 40, "%s", admin->runlevel);
	y++;
	(void) mvprintw(y, 8, "[b] Existing Targets:");
	(void) mvprintw(y, 40, "%s", admin->conflict);
	y++;
	(void) mvprintw(y, 8, "[c] Setuid/setgid Targets:");
	(void) mvprintw(y, 40, "%s", admin->setuid);
	y++;
	(void) mvprintw(y, 8, "[d] Setuid/setgid Scripts:");
	(void) mvprintw(y, 40, "%s", admin->action);
	y++;
	(void) mvprintw(y, 8, "[e] Partial Installations:");
	(void) mvprintw(y, 40, "%s", admin->partial);
	y++;
	(void) mvprintw(y, 8, "[f] Existing Packages:");
	(void) mvprintw(y, 40, "%s", admin->instance);
	y++;
	(void) mvprintw(y, 8, "[g] Installation Dependencies:");
	(void) mvprintw(y, 40, "%s", admin->idepend);
	y++;
	(void) mvprintw(y, 8, "[h] Removal Dependencies:");
	(void) mvprintw(y, 40, "%s", admin->rdepend);
	y++;
	(void) mvprintw(y, 8, "[i] Insufficient Space:");
	(void) mvprintw(y, 40, "%s", admin->space);
	y++;
	(void) mvprintw(y, 8, "[j] Show Copyrights: ");
	(void) mvprintw(y, 40, "%s", conf->showcr);
	y++;
	(void) mvprintw(y, 8, "[k] Allow user interaction: ");
	(void) mvprintw(y, 40, "%s", conf->askok);
	y++;
	(void) mvprintw(y, 8, "[l] Host List:");
	(void) mvfmtw(y, 40, 1, COLS, "%s", conf->hosts);
	y++;
	(void) mvprintw(y, 8, "[m] Mail Recipients:");
	(void) mvfmtw(y, 40, 2, COLS, "%s",
		admin->mail[0] ? admin->mail : "<none>");

	if (changed || conf->saved == 0) {
		(void) mvprintw(y+2, 8,
		    "(configuration not saved)");
	} else {
		(void) mvprintw(y+2, 8,
		    "(configuration saved to file: %s)",
			config_file((char *)0));
	}
	(void) mvprintw(cmdline++, 8,
	    "Type  [a-m] to modify the associated value");
	(void) mvprintw(cmdline++, 8,
	    "  or ?[a-m] for information about a particular property");
	(void) mvprintw(cmdline++, 8,
	    "  or  [Esc] to restore previously-saved values");
	(void) mvprintw(cmdline++, 8,
	    "  or  [s] to save properties to a file");
	(void) mvprintw(cmdline++, 8,
	    "  or  [Return] to use these values and return to main menu.");
	(void) mvprintw(cmdline, 8, "Select an option: ");
	(void) move(cmdline, 26);
}
