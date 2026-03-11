#ident "@(#)main.cc	1.71 92/08/24 Copyright 1990 Sun Microsystems, Inc."

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <ctype.h>
#include <pwd.h>
#include <locale.h>
#include <sys/param.h>
#include <doc/abclient.h>
#include <doc/rpc_clnt.h>
#include <doc/notify.h>
#include <doc/console.h>
#include "winmgr.h"


extern "C" {
	extern	void	ds_expand_pathname(char *, char *);
};

Notify_value	DestroyEvent(Notify_client, Destroy_status status);
Notify_value	SigFunc(Notify_client, int, Notify_signal_mode);
void		SigSet(Xv_opaque frame);

/*
 * Globals
 */
WINMGR		*winmgr  = NULL;	// UI manager
NOTIFY		*notify  = NULL;	// message manager
RPC_CLNT	*rpcmgr  = NULL;	// rpc interface to DocViewer
ABCLIENT	*answerbook = NULL;	// AnswerBook client-side interface
STRING		pgmname;
CONSOLE		console;		// for printing console error messages
int		debug    = 0;		// debugging level
int		profile  = 0;		// profiling
#ifdef	LOG
LOGGER		*logger  = NULL;	// event logger
#endif	LOG

main(int argc, char **argv)
{
	STRING		answerbook_id;
	STRING		language;
	extern char	*optarg;
	extern int	optind;
	int		c;
	char		*s;
	char		bind_home[MAXPATHLEN];
	void		WinInit(int *, char **, char *);
	void		Usage();


	ds_expand_pathname("$OPENWINHOME/lib/locale" , bind_home);

	WinInit(&argc, argv, bind_home);

	if ((s = strrchr(argv[0], '/'))  ==  NULL)
		pgmname = argv[0];
	else
		pgmname = ++s;

	(void) bindtextdomain(pgmname, bind_home);
	(void) textdomain(pgmname);
	console.Init(pgmname);


	while ((c = getopt (argc, argv, "a:l:x:")) != EOF) {

		switch (c) {
		case 'a':
			answerbook_id = optarg;
			break;
		case 'l':
			language = optarg;
			break;
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif	DEBUG
		default:
			Usage ();
			break;
		}
	}

	if (optind != argc  ||  answerbook_id == NULL_STRING) {
		Usage();
		exit(1);
	}

	// If preferred language was not specified on the command line,
	// check the $LANG environment variable.
	//
	if (language == NULL_STRING)
		language = getenv("LANG");


#ifdef	LOG
	/*
	 * If $DVLOGFILE is set, initialize event logging mechanism.
	 */
	STRING	logfile = getenv("DVLOGFILE");
	if (logfile != NULL) {

		if ((logger = new LOGGER(logfile))  ==  NULL  ||
		     logger->Init() != STATUS_OK) {
			logger = NULL;
			console.Message(
				gettext("can't initialize event logger"));
		}
	}
#endif	LOG


	/*
	 * Create UI manager, RPC manager, LDA book manager.
	 */
	if ((winmgr = new WINMGR())    ==  NULL  ||
	    (rpcmgr = new RPC_CLNT())  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	}


        /*
	 * Initialize RPC manager.
	 */
	if (rpcmgr->Init() != STATUS_OK) {
		console.Message(
		    gettext("Can't set up Viewer RPC connection; exiting..."));
		exit(1);
        }


	/*
	 * Initialize UI manager.
	 * 'winmgr' is responsible for initializing 'notify'.
	 */
	if (winmgr->Init(answerbook_id, language) != STATUS_OK) {
		console.Message(gettext("Initialization failed; exiting..."));
		exit(1);
	}


	/*
	 * Catch some signals.
	 * Interpose on frame destruction so we can clean up after ourselves.
	 */
	SigSet(winmgr->FrameHandle());
	notify_interpose_destroy_func(winmgr->FrameHandle(),
				(Notify_func) DestroyEvent);


	/*
	 * Hack to have our command line args remembered when
	 * user does a 'Save Workspace'.
	 */
	static STRING   cmdLineArg;	// apparently this must be static
	cmdLineArg = answerbook_id;
	(void) xv_set(winmgr->FrameHandle(),
			WIN_CMD_LINE,	(char *) cmdLineArg,
			XV_NULL);


	/*
	 * Enter event loop.
	 */
	winmgr->MainLoop();


	exit(0);
}

/*
 * Interposer for frame 'destroy' events.
 * Allows us to clean up after ourselves properly.
 */
Notify_value
DestroyEvent(Notify_client client, Destroy_status status)
{
	DbgFunc("DestroyEvent" << endl);

	switch (status) {

	// Process is dying - there's not much of anything we can do ...
	case DESTROY_PROCESS_DEATH:
		DbgMed("DestroyEvent: process death" << endl);
		break;

	// We've been asked to tidy up after ourselves ...
	case DESTROY_CLEANUP:
		DbgMed("DestroyEvent: cleaning up" << endl);
		delete(winmgr);
		delete(rpcmgr);
		delete(answerbook);
		return(notify_next_destroy_func(client, status));

	// The user selected 'Save Workspace'
	case DESTROY_SAVE_YOURSELF:
		DbgMed("DestroyEvent: save yourself" << endl);
		break;

	// Just checking - we're being given the chance to veto the destroy
	case DESTROY_CHECKING:
		DbgMed("DestroyEvent: just checking" << endl);
		break;

	default:
		assert(0);
	}

	return(NOTIFY_DONE);
}

Notify_value
SigFunc(Notify_client client, int /* sig */, Notify_signal_mode /* when */)
{
	DbgFunc("main.cc:SigFunc: entered" << endl);
	xv_destroy_safe((Frame) client);
	return(NOTIFY_DONE);
}

void
SigSet(Xv_opaque frame)
{
	(void) notify_set_signal_func(frame, (Notify_func) SigFunc,
				      SIGHUP, NOTIFY_SYNC);
	(void) notify_set_signal_func(frame, (Notify_func) SigFunc,
				      SIGINT, NOTIFY_SYNC);
	(void) notify_set_signal_func(frame, (Notify_func) SigFunc,
				      SIGTERM, NOTIFY_SYNC);
}

void
Usage()
{
	console.Message(gettext("usage: %s -a answerbook_id [-l language]"), pgmname);
}
