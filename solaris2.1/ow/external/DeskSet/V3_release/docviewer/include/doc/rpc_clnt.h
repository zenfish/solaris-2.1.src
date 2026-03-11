#ifndef	_AB_RPC_CLNT_H
#define	_AB_RPC_CLNT_H


#ident "@(#)rpc_clnt.h	1.45 91/10/23 Copyright 1990, 1991 Sun Microsystems, Inc."


#include <doc/common.h>
#include <doc/itimer.h>
#include <rpc/rpc.h>
#include <sys/time.h>
#include <X11/Xlib.h>

// Default RPC interface for docviewer
#define	DV_RPC_PROTOCOL_VERSION		(u_long) 2
#define DV_RPC_DEFAULT_PROGNUM		(u_long) 100091
#define VIEWER_MAX_DATA			1024

// Default RPC interface for helpviewer
#define	HV_RPC_PROTOCOL_VERSION		(u_long) 2
#define HV_RPC_DEFAULT_PROGNUM		(u_long) 100040
#define HV_MAX_DATA			VIEWER_MAX_DATA

/*
 * The Viewer registers itself with the X server.
 * These are the names it uses by convention.
 */
#define	DOCVIEWER_APP_NAME	"_SUN_docviewer"
#define	DOCVIEWER_TCP_PORT	"_SUN_docviewer_TCP_Port"

#define	HELPVIEWER_APP_NAME	"_SUN_helpviewer"
#define	HELPVIEWER_TCP_PORT	"_SUN_helpviewer_TCP_Port"

// Name of viewer binaries
#define	DOCVIEWER_NAME		"docviewer"
#define	HELPVIEWER_NAME		"helpviewer"

// request enum's
typedef enum {
	VIEWER_RPC_NULL		= 0,
	VIEWER_RPC_EXECUTE	= 1,
	VIEWER_RPC_WHEREAMI	= 2,
	VIEWER_RPC_EXIT		= 3,
	VIEWER_RPC_CLEAR_STACK	= 4,
	VIEWER_RPC_SET_LANGUAGE	= 5,
} RpcRequestProc;

// Time-out values for various requests.
#define	EXECUTE_LINK_TIMEOUT	30	// # seconds for link execution
#define	WHEREAMI_TIMEOUT	10	// # seconds for "where am i"?
#define CLEAR_STACK_TIMEOUT	10	// # seconds for clearing the stack
#define	PING_TIMEOUT		10	// # seconds for viewer ping
#define	SET_LANGUAGE_TIMEOUT	10	// # seconds for setting language


// Get around differences between SunOS and SVR4 wait3() interfaces.
//
#ifdef	SVR4
typedef	int *WAIT_STATUS;
#define	WAIT_RETCODE(status)	(status)
#else	SVR4
typedef	union wait *WAIT_STATUS;
#define	WAIT_RETCODE(status)	((int) (status)->w_retcode)
#endif	SVR4

class RPC_CLNT
{
private:

	Display	       *display;
	ViewerType	vtype;
	Atom		viewerTypeAtom;
	Atom		viewerPortAtom;

	CLIENT	       *server; // Server handle

	BOOL		viewer_exited;

	CLIENT	       *GetServerHandle();

	/*
	 * Handler for docviewer 'wait3()' events. Lets us know when
	 * docviewer exits, etc.
	 */
	static	int	ViewerWait3Event(caddr_t client_data,
					 int pid,
					 WAIT_STATUS status,
					 struct rusage *);

	/*
	 * See if docviewer is alive. Whenever we exec a new docviewer, we
	 * set up an itimer that calls this routine periodically. This
	 * routine pings the docviewer to determine when it's up and running.
	 */
	static	void	WaitForViewer(caddr_t client_data);
	ITIMER	       *itimer; // itimer for 'WaitForViewer'
	int		viewer_timeout; // how long since we exec'ed?

	/*
	 * Callback for 'StartViewer'. Invoked once Viewer is up and running,
	 * or after a suitably long timeout if Viewer won't come up.
	 */
	CBDATA		exec_cb;

	BOOL		is_inited;	// has 'Init()' been called?


public:

	RPC_CLNT();
	~RPC_CLNT();

	STATUS		Init(ClientType type = DOCVIEWER,
			     STRING &name = NULL_STRING);

	BOOL		IsInited() {
		return (is_inited);
	}

	/*
	 * Execute Viewer link (i.e., send link to the Viewer via RPC).
	 */
	STATUS		ExecuteLink(STRING & link);

	/*
	 * Query Viewer for currently displayed document. Returns document id
	 * of current doc, or NULL if no current doc.
	 */
	STRING		&WhereAmI();

	/*
	 * Determine whether Viewer is currently up and running. This test
	 * should always be made just prior to calling 'ExecuteLink()' or
	 * 'WhereAmI()' to avoid lengthy delays in the event the Viewer is
	 * not present.
	 */
	BOOL		ViewerPresent();

	// Start Viewer if not currently up and running.
	// 'link' is the hypertext link for the Viewer to execute initially.
	// 'answerbook_id' is the id of the answerbook to view.
	// 'language' is the preferred language for the answerbook.
	// (answerbook_id and language arguments apply to DocViewer only,
	// not to HelpViewer.
	// If 'exec()' is successful, returns STATUS_OK immediately,
	// then asynchronously calls (*cb)(arg, STATUS) once Viewer
	// is up and running or has failed to come up after a reasonable
	// amount of time.
	// Otherwise returns STATUS_FAILED.
	//
	STATUS		StartViewer(	STRING &link,
					STRING &answerbook_id,
					STRING &language,
					CALLBACK cb = NULL,
					caddr_t arg = NULL);

	/*
	 * Clear the viewers history stack - used when collections are being
	 * switched
	 */
	STATUS		ClearStack();


	// Set Viewer's preferred language.  If a document is available
	// in this language, the Viewer will display it.  Otherwise,
	// Viewer will display English version of document.
	// 
	STATUS		SetPreferredLanguage(STRING &language);
};

#endif	/* _AB_RPC_CLNT_H */
