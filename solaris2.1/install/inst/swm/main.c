/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)main.c 1.13 92/04/03"

#include "software.h"
#include "admin.h"
#include "host.h"
#include "ui.h"
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#ifdef SVR4
#include <netdb.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#endif

char	*progname;
char	thishost[MAXHOSTNAMELEN];

char	*device_name;		/* initial load device */

int	eject_on_exit;		/* if != 0, eject mounted CD before exit */

#ifdef __STDC__
static void onsig(int);
static void usage(void);
#else
static void onsig();
static void usage();
#endif

static void
#ifdef __STDC__
usage(void)
#else
usage()
#endif
{
	(void) fprintf(stderr,
	    "Usage: %s [ -e ] [ -d directory ] [ -c config_file ]\n",
		progname);
}

/*ARGSUSED*/
main(argc, argv)
	int	argc;
	char	**argv;
{
	char	*cp;
	int	c;
#ifndef SVR4
	extern char *optarg;
#endif

	cp = strrchr(argv[0], '/');
	if (cp == (char *)0)
		progname = argv[0];
	else
		progname = ++cp;

	if (geteuid() != 0) {
		(void) fprintf(stderr,
		    "Sorry, you must be root to run %s.\n", progname);
		exit(1);
	}

#ifdef SVR4
	(void) sysinfo(SI_HOSTNAME, thishost, sizeof (thishost));
#else
	(void) gethostname(thishost, sizeof (thishost));
#endif
	/* parse args */
	while ((c = getopt(argc, argv, "c:ed:")) != EOF)
	{
		switch (c) {
		case 'c':	/* configuration file */
			(void) config_file(optarg);
			break;
		case 'e':	/* eject mounted CD on exit */
			eject_on_exit = 1;
			break;
		case 'd':	/* initial load device/directory */
			device_name = optarg;
			break;
		case '?':
			usage();
			exit(1);
		}
	}

	(void) signal(SIGINT, onsig);
	(void) signal(SIGTERM, onsig);
	(void) signal(SIGQUIT, onsig);
	(void) signal(SIGSEGV, onsig);
	(void) signal(SIGBUS, onsig);

	/*
	 * Initialize administrative defaults
	 */
	config_init();

	/*
	 * set up menu/screen systems
	 */
	menu_init();

	/*
	 * set up software module internals and load
	 * info about all installed software modules
	 */
	software_init();

	menu_run();	/* main loop */

	cleanup(1);
#ifdef lint
	return (0);
#endif
}

static void
onsig(sig)
	int	sig;
{
	cleanup(0);
	if (sig == SIGQUIT || sig == SIGSEGV || sig == SIGBUS)
		abort();
	exit(sig);
}
