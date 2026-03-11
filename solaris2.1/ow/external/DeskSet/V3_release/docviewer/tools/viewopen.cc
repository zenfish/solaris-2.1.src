#ident "@(#)viewopen.cc	1.4 23 Oct 1991 Copyright 1990 Sun Microsystems, Inc."

#include <doc/rpc_clnt.h>
#include <doc/console.h>
#include <xview/xview.h>
#include <locale.h>

/*
 * viewopen: display a document in the Viewer
 *
 * Sends a message to the docviewer via RPC. Syntax is "dvopen <cookie>", where
 * "<cookie>" is typically a docviewer link cookie. Here are some examples:
 * 
 * view::first
 * view:Guided_Tour.psx:3
 * view::last
 * view::next
 * view:<Object Id>:1
 * view::prev
 *
 * or
 *
 * <Object Id>
 * <filename>
 */

#define		SLEEP_PERIOD	3

RPC_CLNT	*rpcClnt;
STRING		hypertext_link;
STRING		progName;
CONSOLE		console;
int		debug = 0;
STATUS		WaitForViewer();
BOOL		ViewerExited();
void		Usage(ViewerType);


main(int argc, char **argv)
{
	STRING		answerbook_id;
	STRING		language;
	int		c;
	char	       *slash;
	STATUS		status;
	extern char    *optarg;
	extern int	optind;
	ViewerType	vtype;


	// Initialize XView. RPC_CLNT needs this.
	xv_init(XV_INIT_ARGC_PTR_ARGV,	&argc, argv,
		XV_USE_LOCALE,		TRUE,
		NULL);


	// Set up for localization.
	//
	setlocale(LC_ALL, "");
	textdomain("viewopen");


	// What's the name of this binary?
	//
	if ((slash = strrchr(argv[0], '/')) != NULL)
		progName = slash + 1;
	else
		progName = argv[0];


	// If it's helpopen, we are talking to a helpviewer
	//
	if (progName == "helpopen")
		vtype = HELPVIEWER;
	else
		vtype = DOCVIEWER;

	console.Init(progName);

	while ((c = getopt (argc, argv, "a:l:x:")) != EOF) {
		switch (c) {

		case 'a':		// AnswerBook id
			if (vtype == HELPVIEWER) {
				Usage(vtype);
				exit(1);
			} else {
				answerbook_id = optarg;
			}
			break;

		case 'l':		// Preferred language
			if (vtype == HELPVIEWER) {
				Usage(vtype);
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
			Usage(vtype);
			exit(1);
		}
	}

	// Get hypertext link cookie - last argument on command line.
	//
	if (optind != argc-1) {
		Usage(vtype);
		exit(1);
	} else {
		hypertext_link = argv[optind];
	}

	// DocViewer won't run without an AnswerBook id.
	//
	if (vtype == DOCVIEWER  &&  answerbook_id == NULL_STRING) {
		Usage(vtype);
		exit(1);
	}

	DbgLow(progName << ": " << "link=" << hypertext_link << endl);


	/*
	 * Create Viewer rpc link.
	 */
	if ((rpcClnt = new RPC_CLNT()) == NULL ||
	    rpcClnt->Init(vtype, NULL_STRING) != STATUS_OK) {
		console.Message(gettext("can't open RPC connection to Viewer"));
		exit(1);
	}


	if (!rpcClnt->ViewerPresent()) {

		// If a Viewer is not already present, start one.
		console.Message(gettext("starting new Viewer"));
		status = rpcClnt->StartViewer(	hypertext_link,
						answerbook_id,
						language);
		if (status != STATUS_OK)
			console.Message(gettext("could not start new Viewer"));

		// Wait for Viewer acknowledgement.
		status = WaitForViewer();

	}
	else {

		// Otherwise, have Viewer display document.
		status = rpcClnt->ExecuteLink(hypertext_link);
		if (status != STATUS_OK) {
			console.Message(
			    gettext("Viewer could not display document '%s'"),
			    (char *)hypertext_link);
		}
	}

	delete(rpcClnt);

	exit(status == STATUS_OK ? 0 : 1);
}

STATUS
WaitForViewer()
{
	DbgFunc("WaitForViewer\n");

	for (int i = 0; i < EXECUTE_LINK_TIMEOUT; i += SLEEP_PERIOD) {

		if (ViewerExited()) {
			console.Message(
			    gettext("Viewer could not display document '%s'"),
			    (char *)hypertext_link);
			return (STATUS_FAILED);

		}
		else if (rpcClnt->ViewerPresent()) {
			DbgMed("WaitForViewer: viewer is alive!\n");
			return (STATUS_OK);

		}
		else {
			sleep(SLEEP_PERIOD);
		}
	}

	DbgHigh("WaitForViewer: timeout waiting for Viewer\n");
	return (STATUS_FAILED);
}

BOOL
ViewerExited()
{
#ifdef SVR4
	int		status;
#else
	union wait	status;
#endif
	BOOL		exited = BOOL_FALSE;


	DbgFunc("ViewerExited\n");


#ifdef SVR4
	switch (waitpid((pid_t) -1, &status, WNOHANG)) {
#else
	switch (wait3(&status, WNOHANG, NULL)) {
#endif

	case 0:		// Viewer still alive
		DbgMed("ViewerExited: Viewer still alive\n");
		break;

	case -1:		// Problems
#ifdef SVR4
		DbgHigh("ViewerExited: waitpid error\n");
#else
		DbgHigh("ViewerExited: wait3 error\n");
#endif
		console.Perror(gettext("waiting for Viewer"));
		break;

	default:		// Viewer has exited
		if (WIFEXITED(status)) {
			DbgHigh("ViewerExited: exit status: "
				<< (int) WEXITSTATUS(status) << endl);
			exited = BOOL_TRUE;
		}
		break;
	}

	return (exited);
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
