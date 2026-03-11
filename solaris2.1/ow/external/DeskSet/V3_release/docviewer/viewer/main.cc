#ident "@(#)main.cc	1.59 24 Aug 1992 Copyright 1989 Sun Microsystems, Inc."

#include <locale.h>
#include <new.h>
#include <stdlib.h>
#include <doc/abclient.h>
#include <xview/xview.h>
#include "common.h"
#include "viewmgr.h"
#include "gen_link.h"


// Global variables
ABCLIENT	*answerbook = NULL;
int		debug = 0;
NOTIFY		*notify;		// created in viewmgr.cc
STRING		progName;
CONSOLE		console;		// how to print error messages

// Functions called
extern char	*BaseName(char *);
extern void	NewHandler();
static void	Usage(ViewerType);

extern "C" {
	extern	void	ds_expand_pathname(char *, char *);
};


#ifdef	LOG
LOGGER	*logger;	// event logger
#endif	/* LOG */


main(int argc, char **argv)
{
	VIEWMGR		*viewMgr;
	ViewerType	viewerType;
	char		bind_home[MAXPATHLEN];
	STRING		answerbook_id;
	STRING		language;
	STRING		hypertext_link;
	char		*slash;
	int		c;
	extern char	*optarg;
	extern int	optind;

	(void) xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv,
		       XV_USE_LOCALE, TRUE,
		       0);

	// Initialize new handler
	set_new_handler(NewHandler);


	// Decide whether we're a HelpViewer or a DocViewer
	// based on the name of our executable.
	//
	if ((slash = strrchr(argv[0], '/')) != NULL)
		progName = slash + 1;
	else
		progName = argv[0];

	if (progName == "helpviewer")
		viewerType = HELPVIEWER;
	else
		viewerType = DOCVIEWER;

	ds_expand_pathname("$OPENWINHOME/lib/locale" , bind_home);
	(void) bindtextdomain(progName, bind_home);
	(void) textdomain(progName);

	console.Init(progName);


	while ((c = getopt (argc, argv, "a:l:x:")) != EOF) {
		switch (c) {

		case 'a':		// AnswerBook id
			if (viewerType == HELPVIEWER) {
				Usage(viewerType);
				exit(1);
			} else {
				answerbook_id = optarg;
			}
			break;

		case 'l':		// Preferred language
			if (viewerType == HELPVIEWER) {
				Usage(viewerType);
				exit(1);
			} else {
				language = optarg;
			}
			break;
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif	DEBUG
		default:
			Usage(viewerType);
			exit(1);
		}
	}

	if (optind != argc-1) {
		Usage(viewerType);
		exit(1);
	} else {
		hypertext_link = argv[optind];
	}


#ifdef	LOG
	STRING		logfile		= getenv("DVLOGFILE");

	// Create event logger object.
	if (logfile != NULL) {
		if ((logger = new LOGGER(logfile))  ==  NULL  ||
		     logger->Init() != STATUS_OK) {
			logger = NULL;
			console.Message(
				gettext("can't initialize event logger"));
		}
	}
#endif	/* LOG */


	// Initialize AnswerBook client-side interface.
	//
	if (viewerType == DOCVIEWER) {

		if (answerbook_id == NULL_STRING) {
			Usage(viewerType);
			exit(1);
		}

		if (language == NULL_STRING)
			language = getenv("LANG");

		if ((answerbook = new ABCLIENT())  == NULL) {
			console.Message(gettext("out of memory"));
			exit(1);
		}

		if (answerbook->Init(answerbook_id, language) != STATUS_OK) {
			exit(1);
		}
	}


	// Create new view manager
	//
	viewMgr = new(VIEWMGR)(viewerType);


	// Execute the hypertext link argument with which we were invoked.
	//
	GENERIC_LINK	link(viewMgr, hypertext_link);

	if (link.ExecuteLink() == STATUS_OK) {
		viewMgr->Start();
	} else {
		console.Message(gettext("can't execute hypertext link '%s'"),
						(char *)hypertext_link);
		exit(1);
	}


	// All done.
	// Clean up after ourselves and go away.
	//
	delete(viewMgr);
	delete(answerbook);
#ifdef	LOG
	if (logger)
		delete(logger);
#endif	/* LOG */

	exit(0);
}

void
Usage(ViewerType vtype)
{
	if (vtype == HELPVIEWER) {
		console.Message(gettext("usage: %s hypertext_link"),
			(char *)progName);
	} else {
		console.Message(gettext("usage: %s -a answerbook_id [-l language] hypertext_link"),
			(char *)progName);
	}
}
