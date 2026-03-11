/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)main.c 1.5 92/06/19"
#endif

#include <stdio.h>
#include <signal.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/errno.h>
#include <sys/param.h>
#include <sys/strredir.h>
#include <locale.h>
#include <libintl.h>
#include <fcntl.h>
#include "disk.h"
#include "environ.h"
#include "install.h"
#include "software.h"
#include "tty_ui.h"

main(argc, argv, environ)
    int             argc;
    char          **argv;
    char          **environ;
{
    int             c;
    extern char    *optarg;
    char           *topdir;

    sigignore(SIGHUP);
    sigignore(SIGPIPE);
    sigignore(SIGALRM);
    sigignore(SIGTERM);
    sigignore(SIGURG);
    sigignore(SIGCONT);
    /* sigignore(SIGCHLD); */
    sigignore(SIGTTIN);
    sigignore(SIGTTOU);
    sigignore(SIGIO);
    sigignore(SIGXCPU);
    sigignore(SIGXFSZ);
    sigignore(SIGVTALRM);
    sigignore(SIGPROF);
    sigignore(SIGWINCH);
    sigignore(SIGUSR1);
    sigignore(SIGUSR2);

#ifndef DEBUG
    /*
     * catch these only if we're really ttinstall...
     */
    signal(SIGTSTP, exec_sh);
    signal(SIGINT, exec_sh);
    signal(SIGQUIT, exec_sh);
    signal(SIGILL, exec_sh);
    signal(SIGTRAP, exec_sh);
    signal(SIGEMT, exec_sh);
    signal(SIGFPE, exec_sh);
    signal(SIGBUS, exec_sh);
    signal(SIGSEGV, exec_sh);
    signal(SIGSYS, exec_sh);
    signal(SIGQUIT, exec_sh);
#endif

    /*
     * Set all of the program's locale categories from the environment,
     * and set the domain for gettext() calls.  Use the returned locale
     * from setlocale() to save off the current locale
     */   

    set_current_locale(setlocale(LC_ALL, ""));
    textdomain("install");

    set_progname(argv[0]);

    while ((c = getopt(argc, argv, "d:")) != EOF)
    {
	switch (c)
	{
	case 'd':
	    topdir = optarg;
	    break;
	default:
	    break;
	}
    }

    /*
     * load software modules
     */
    load_products(topdir);
    load_modules();

    setup();			/* set up curses */

    /* make sure we have a big enough window */
    if (LINES < 24 || COLS < 80)
    {
	cleanup();
	printf("The screen must have at least 24 rows and 80 columns.\n\r");
	printf("Your current screen only has %d rows and %d columns.\n\r",
	       LINES, COLS);
	fflush(stdout);
	exec_sh(0);
    }
    /*
     * crank up UI.
     */
    install_menu();

    cleanup();
    exec_sh(0);
}

