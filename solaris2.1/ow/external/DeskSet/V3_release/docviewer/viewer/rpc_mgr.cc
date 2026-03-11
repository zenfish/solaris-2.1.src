#ident "@(#)rpc_mgr.cc	1.41 91/10/28 Copyright 1989, 1990 Sun Microsystems, Inc."

#include <doc/rpc_clnt.h>
#include <doc/abclient.h>
#include <doc/dvlink.h>
#include "common.h"
#include "gen_link.h"
#include "viewmgr.h"
#include "rpc_mgr.h"
#include <xview/xview.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <osfcn.h>
#ifndef	SVR4
#include <sys/param.h>		// needed for #define MAXHOSTNAMELEN
#endif	/*SVR4*/
#ifdef	SVR4
#include <rpc/svc_soc.h>	// svctcp_create(), svc_register(), etc.
#endif	/*SVR4*/


#define	NOT_PORTMAPPER	0


extern Notify_value	SigIgnore(Notify_client, int, Notify_signal_mode);
u_long			GetMyAddress();


/*
 * XXX - Because the RPC software will not allow the application to register
 * data that can be accessed during the callback (like XV_KEY_DATA), we have
 * to squirrel away a pointer to this object.
 */

static RPC_MGR     *ptrToThis = NULL;

RPC_MGR::RPC_MGR(VIEWMGR *mgrArg)
{
	display		= (Display *) NULL;
	initDone	= BOOL_FALSE;
	viewerTypeAtom	= NULL;
	viewerPortAtom	= NULL;
	viewMgr		= mgrArg;
}

STATUS
RPC_MGR::ExecuteLink(STRING &link)
{
	STATUS		status = STATUS_FAILED;

	DbgFunc("RPC_MGR::ExecuteLink: " << link << endl);

	if (link != NULL_STRING) {
		GENERIC_LINK	genLink(viewMgr, link);

		status = genLink.ExecuteLink();
	}

	return(status);
}

void
RPC_MGR::HandleRequest(struct svc_req *request, SVCXPRT *xprt)
{
	STRING		link;
	char		*linkptr = NULL;
	STATUS		status;
	DVLINK		whereami;
	char		*wptr;
	int		curr_page;
	STRING		wheredoc;	// document where I am
	int		docpage;	// page where I am
	char		*language = NULL;
	VIEWER		*viewer;
	


	DbgFunc("RPC_MGR::HandleRequest: entered" << endl);
	
 	switch ((RpcRequestProc) request->rq_proc) {
		

	case VIEWER_RPC_NULL:
		if (!svc_sendreply(xprt, (xdrproc_t) xdr_void, 0)) {
			DbgHigh("RPC_MGR::HandleRequest: can't reply "
				<< "to VIEWER_RPC_NULL request" << endl);
		}
		break;

		
	case VIEWER_RPC_EXECUTE:
		
		// Get the link.
		if (!svc_getargs(xprt,
				 (xdrproc_t) xdr_wrapstring,
				 (caddr_t) &linkptr)) {
			DbgHigh("RPC_MGR::HandleRequest: can't get args\n");
			svcerr_decode(xprt);
			break;
		}

 		DbgMed("RPC_MGR::HandleRequest: link = \"" << link <<
 		       "\"" << endl);

		if (ptrToThis) {
 			link = linkptr;
 
 			// Execute it
 			status = ptrToThis->ExecuteLink(link);
 		}
 		else {
 			status = STATUS_FAILED;
 		}
		// Reply to sender (return execution status).
		if (!svc_sendreply(xprt,
				   (xdrproc_t) xdr_int,
				   (caddr_t) &status)) {
			DbgHigh("RPC_MGR::HandleRequest: cannot reply: "
				<< link << endl);
		}
			
		// Free xdr resources for this request.
		svc_freeargs(xprt,
			     (xdrproc_t) xdr_wrapstring,
			     (caddr_t) &linkptr);
		break;

		
	case VIEWER_RPC_SET_LANGUAGE:
		
		// Get the language.
		if (!svc_getargs(xprt,
				 (xdrproc_t) xdr_wrapstring,
				 (caddr_t) &language)) {
			DbgHigh("RPC_MGR::HandleRequest: can't get args\n");
			svcerr_decode(xprt);
			break;
		}

 		DbgMed("RPC_MGR::HandleRequest: "
			<< "language = " << language << endl);

		// Set language in the AnswerBook server.
		if (answerbook != NULL) {
			status = answerbook->SetPrimaryLanguage(language);
 		} else {
 			status = STATUS_FAILED;
 		}

		// Return status to sender.
		if (!svc_sendreply(xprt,
				   (xdrproc_t) xdr_int,
				   (caddr_t) &status)) {
			DbgHigh("RPC_MGR::HandleRequest: cannot reply: "
				<< link << endl);
		}
			
		// Free xdr resources for this request.
		svc_freeargs(xprt,
			     (xdrproc_t) xdr_wrapstring,
			     (caddr_t) &language);
		break;


	case VIEWER_RPC_CLEAR_STACK:
		
		if (ptrToThis) {
 			viewer = ptrToThis->viewMgr->GetViewer();		
			// go ahead, clear the stack
			status = viewer->ClearStack();
		
			// Reply to sender (return execution status)
			if (!svc_sendreply(xprt,
					   (xdrproc_t) xdr_int,
					   (caddr_t) &status)) {
				DbgHigh("RPC_MGR::Handle Clear Stack: "
					<< "cannot reply" << endl);
			}
		}
		
		break;
			
	case VIEWER_RPC_WHEREAMI:
		// Get "where am I" info.		
		if (ptrToThis) {
			viewer = ptrToThis->viewMgr->GetViewer();

			curr_page = viewer->GetCurrPage();
			wheredoc  = viewer->GetDocOnPage(curr_page, &docpage);
			whereami.SetCookie(MakeViewObjectLink(wheredoc, docpage));

			if (!whereami.IsValid()) {
				DbgHigh("RPC_MGR::HandleRequest: " <<
					"where am I?" << endl);
				wptr = "";
			}
			else {
				wptr = whereami.GetCookie();
			}
		}
		else	{
			wptr = "";
		}
			
		// Reply to sender (return whereami info).
		if (!svc_sendreply(xprt,
				   (xdrproc_t) xdr_wrapstring,
				   (caddr_t) &wptr)) {
 			DbgHigh("RPC_MGR::HandleRequest: can't reply "
 				<< "to VIEWER_RPC_WHEREAMI ... whereami = \""
 				<< whereami << "\"" << endl);
		}
		break;

	case VIEWER_RPC_EXIT:

		if (!svc_sendreply(xprt, (xdrproc_t) xdr_void, 0)) {
			DbgHigh("RPC_MGR::HandleRequest: can't reply "
				<< "to VIEWER_RPC_EXIT ... "
				<< "exiting anyway" << endl);
		}
		if (ptrToThis)
			ptrToThis->viewMgr->Exit();
		break;

	default:

		svcerr_noproc(xprt);
		break;

	}

	/*
	 * We need the call to XFlush because the XView notifier doesn't know
	 * about the Xlib queued output
	 */

	XFlush(ptrToThis->display);
}

STATUS
RPC_MGR::Init(ViewerType	vType,
	      STRING	       &name)
{
	SVCXPRT	       *xprt		= NULL;
	u_long		prognum		= NULL;
	u_long		property[2];
	u_long		protvers	= NULL;
	STATUS		status		= STATUS_OK;
	STRING		tcpPortStr;
	STRING		local_name;

	DbgFunc("RPC_MGR::Init\n");

	if (initDone)
		return (status);

	display = (Display *) xv_get(xv_default_server, XV_DISPLAY);

	assert(display != NULL);

	// Tell the Notifier that we are using RPCs
	notify_enable_rpc_svc(TRUE);

	// Since we are using TCP we should ignore SIGPIPEs
	notify_set_signal_func(SIGPIPE, (Notify_func) SigIgnore,
			       SIGPIPE, NOTIFY_ASYNC);

	DbgMed("RPC_MGR::Init: creating atoms in the X server\n");


	switch (vType) {

	case HELPVIEWER:
		local_name = HELPVIEWER_APP_NAME;
		prognum = HV_RPC_DEFAULT_PROGNUM;
		protvers = HV_RPC_PROTOCOL_VERSION;
		break;

	case DOCVIEWER:
		if (name == NULL_STRING) {
			local_name = DOCVIEWER_APP_NAME;
			prognum = DV_RPC_DEFAULT_PROGNUM;
			protvers = DV_RPC_PROTOCOL_VERSION;
		}
		else {
			DbgHigh("RPC_MGR::Init: Arbitrary port-numbers not "
				<< "supported (yet)" << endl);
			assert(0);
			return (STATUS_FAILED);
		}
		break;

	default:
		DbgHigh("RPC_MGR::Init: unknown viewer type!" << endl);
		assert(0);
		return (STATUS_FAILED);
	}

	tcpPortStr = local_name + "_TCP_Port";

	viewerTypeAtom = XInternAtom(display, local_name, False);
	viewerPortAtom = XInternAtom(display, tcpPortStr, False);

	if (viewerTypeAtom == BadValue || viewerTypeAtom == BadAlloc ||
	    viewerPortAtom == BadValue || viewerPortAtom == BadAlloc) {
		DbgHigh("RPC_MGR::Init: error creating X atoms" << endl);
		return (STATUS_FAILED);
	}

	DbgLow("RPC_MGR::Init: creating SVCXPRT via svctcp_create()" << endl);

	if (!(xprt = svctcp_create(RPC_ANYSOCK, 0, 0))) {
		DbgHigh("RPC_MGR::Init: svctcp_create() failed" << endl);
		return (STATUS_FAILED);
	}

	DbgLow("RPC_MGR::Init: registering viewer via svc_register" << endl);

	// XXX - Kludge: save a pointer so that HandleRequest() can find us
	ptrToThis = this;

	/*
	 * Register the viewer with this process's RPC dispatcher but, *NOT*
	 * with the portmapper!
	 */

	if (!svc_register(xprt, prognum, protvers, RPC_MGR::HandleRequest,
			  NOT_PORTMAPPER)) {
		ptrToThis = NULL;
		DbgHigh("RPC_MGR::Init: can't register RPC service\n");
		return (STATUS_FAILED);
	}

	/*
	 * We register via a property on the X root window, so that we can
	 * run multiple RPC servers and clients from the same machine
	 * Note that both values are represented in network byte order
	 * for interoperability.
	 */
	property[0] = GetMyAddress();		// internet addr. of local host
	property[1] = htonl(xprt->xp_port);	// RPC port of our service

	DbgLow("RPC_MGR::Init: setting X property via XChangeProperty()"
	       << "\n\tproperty[0] = " << property[0]
	       << "\n\tproperty[1] = " << property[1]
	       << endl);

	XChangeProperty(display, DefaultRootWindow(display), viewerTypeAtom,
			viewerPortAtom, 32, PropModeReplace,
			(const unsigned char *) &property[0], 2);
	XFlush(display);

	initDone = BOOL_TRUE;
	return (status);
}

RPC_MGR::~RPC_MGR()
{
	DbgFunc("RPC_MGR::~RPC_MGR: entered" << endl);

	// Unset pointer to us
	ptrToThis = NULL;

	// unregister ourselves on the root window
	XDeleteProperty(display, DefaultRootWindow(display), viewerTypeAtom);
	XDeleteProperty(display, DefaultRootWindow(display), viewerPortAtom);
	XFlush(display);
}

//XXX - get rid of this whenever the SC2.0 include files get fixed
#ifdef	SVR4
extern "C" { int	gethostname(char *namebuf, int namebuflen); }
#endif	SVR4

// Get the internet address of the local host.
// Returns internet address in network byte order.
//
u_long
GetMyAddress()
{
	struct hostent	*hostentry;
	struct in_addr	addr;
	char		hostname[MAXHOSTNAMELEN];

	if (gethostname(hostname, MAXHOSTNAMELEN) < 0) {
		DbgHigh("GetMyAddress: gethostname failed" << endl);
		return(0);
	}

	if ((hostentry = gethostbyname(hostname))  ==  NULL) {
		DbgHigh("GetMyAddress: gethostbyname failed" << endl);
		return(0);
	}

	addr = *(struct in_addr *) hostentry->h_addr;

	DbgFunc("GetMyAddress:"
			<< "host: "	<< hostentry->h_name
			<< "addr: "	<< inet_ntoa(addr)
			<< endl);

	return(addr.s_addr);
}
