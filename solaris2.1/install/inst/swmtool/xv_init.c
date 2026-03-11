/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)xv_init.c 1.3 92/07/16"

#include "ui.h"
#include <xview/cms.h>
#include "swmtool.h"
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
int	verbose;		/* if != 0, print all error messages */

#ifdef __STDC__
extern Notify_value cleanup(Notify_client, Destroy_status);

static Notify_value onsig(Notify_client, int, Notify_signal_mode);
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
	(void) fprintf(stderr, gettext(
	    "Usage: %s [ -e ] [ -d directory ] [ -c config_file ]\n"),
		progname);
}

void
InitMain(argc, argv)
	int	argc;
	char	**argv;
{
	char	*cp;
	int	c;
#ifndef SVR4
	extern char *optarg;
#endif
	char	*helppath, buf[BUFSIZ];

#ifndef TEXT_DOMAIN
#define	TEXT_DOMAIN	"SYS_TEST"
#endif
	(void) setlocale(LC_ALL, "");
	(void) textdomain(TEXT_DOMAIN);

	(void) sprintf(buf, "HELPPATH=%s:", SWM_LOCALE_DIR);
	helppath = getenv("HELPPATH");
	if (helppath != (char *)0)
		(void) strcat(buf, helppath);
	helppath = xstrdup(buf);
	(void) putenv(helppath);

	cp = strrchr(argv[0], '/');
	if (cp == (char *)0)
		progname = argv[0];
	else
		progname = ++cp;

#ifndef DEMO
	if (geteuid() != 0) {
		(void) fprintf(stderr, gettext(
		    "Sorry, you must be root to run %s.\n"), progname);
		exit(1);
	}
#endif

#ifdef SVR4
	(void) sysinfo(SI_HOSTNAME, thishost, sizeof (thishost));
#else
	(void) gethostname(thishost, sizeof (thishost));
#endif

	show_notice = 1;	/* XXX */

	/* parse args */
	while ((c = getopt(argc, argv, "c:ed:nv")) != EOF)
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
		case 'n':	/* suppress start-up notice */
			show_notice = 0;
			break;
		case 'v':	/* verbose -- print all error messages */
			verbose = 1;
			break;
		case '?':
			usage();
			exit(1);
		}
	}

	(void) notify_set_signal_func(
		Base_BaseWin->BaseWin, onsig, SIGINT, NOTIFY_SYNC);
	(void) notify_set_signal_func(
		Base_BaseWin->BaseWin, onsig, SIGQUIT, NOTIFY_SYNC);
	(void) notify_set_signal_func(
		Base_BaseWin->BaseWin, onsig, SIGSEGV, NOTIFY_SYNC);
	(void) notify_set_signal_func(
		Base_BaseWin->BaseWin, onsig, SIGBUS, NOTIFY_SYNC);

	(void) notify_interpose_destroy_func(Base_BaseWin->BaseWin, cleanup);

	setup();
	/*
	 * Initialize administrative defaults
	 */
	config_init();
}

/*ARGSUSED*/
static Notify_value
onsig(client, sig, when)
	Notify_client	client;
	int		sig;
	Notify_signal_mode when;
{
	xv_destroy(Base_BaseWin->BaseWin);

	sig = notify_get_signal_code();

	if (sig == SIGQUIT || sig == SIGSEGV || sig == SIGBUS)
		abort();
	exit(sig);
#ifdef lint
	return (NOTIFY_DONE);
#endif
}

int	ncolors = COLORMAP_SIZE;
u_long	xcolors[COLORMAP_SIZE];

void
#ifdef __STDC__
InitColors(Xv_opaque obj, short color_index)
#else
InitColors(obj, color_index)
	Xv_opaque obj;
	short color_index;
#endif
{
	unsigned long	*xpixels;
	int		i;
	Xv_Singlecolor	colors[COLORMAP_SIZE];
	static Cms	cms;
	static short Colormap_set = 0;

	if (use_color) {
		if (!Colormap_set) {
			Colormap_set = 1;

			colors[WHITE].red = 255;
			colors[WHITE].green = 255;
			colors[WHITE].blue = 255;

			colors[BLACK].red = 0;
			colors[BLACK].green = 0;
			colors[BLACK].blue = 0;

			colors[RED].red = 255;
			colors[RED].green = 0;
			colors[RED].blue = 0;

			colors[GREEN].red = 0;
			colors[GREEN].green = 255;
			colors[GREEN].blue = 0;

			colors[BLUE].red = 0;
			colors[BLUE].green = 0;
			colors[BLUE].blue = 255;

			colors[MID_BLUE].red = 88;
			colors[MID_BLUE].green = 230;
			colors[MID_BLUE].blue = 255; 

			colors[PURPLE].red = 176;
			colors[PURPLE].green = 0;
			colors[PURPLE].blue = 255;

			colors[FG].red = 0;
			colors[FG].green = 0;
			colors[FG].blue = 0;

			cms = xv_create(0, CMS,
			    CMS_CONTROL_CMS, TRUE,
			    CMS_SIZE,	COLORMAP_SIZE + CMS_CONTROL_COLORS,
			    CMS_COLORS,	colors,
			    0);
		}
		xv_set(obj,
		    WIN_CMS,	cms,
		    WIN_BACKGROUND_COLOR, CMS_CONTROL_COLORS + color_index,
		    NULL);
	 	/*
		 * Get XView to X color translation table
		 */
		xpixels = (unsigned long  *)xv_get(obj, WIN_X_COLOR_INDICES);
		for (i = 0; i < ncolors; i++)
			xcolors[i] = xpixels[i + CMS_CONTROL_COLORS];
 	}
}
