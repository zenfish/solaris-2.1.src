#ident "@(#)rpc_clnt.cc	1.65 91/10/28 Copyright 1990 Sun Microsystems, Inc."

#include <doc/rpc_clnt.h>
#include <errno.h>
#include <sys/socket.h>
#include <xview/xview.h>
#include <xview/notify.h>
#ifdef	SVR4
#include <rpc/clnt_soc.h>
#endif	/*SVR4*/

RPC_CLNT::RPC_CLNT()
{
	DbgFunc("RPC_CLNT::RPC_CLNT\n");

	display		= NULL;
	server		= NULL;
	itimer		= NULL;
	exec_cb.proc	= NULL;
	exec_cb.arg	= NULL;
	vtype		= NULLVIEWER;
	viewer_exited	= BOOL_FALSE;
	is_inited	= BOOL_FALSE;
}

RPC_CLNT::~RPC_CLNT()
{
	DbgFunc("RPC_CLNT::~RPC_CLNT\n");

	if (itimer)
		delete(itimer);
}

STATUS
RPC_CLNT::Init(ClientType type, STRING &name)
{
	STRING		tcpPortStr;
	STRING		local_name;

	DbgFunc("RPC_CLNT::Init\n");


	if (IsInited())
		return(STATUS_OK);

	if (!(display = (Display *) xv_get(xv_default_server, XV_DISPLAY))) {
		DbgHigh("RPC_CLNT::Init: no X display?!?!\n");
		return(STATUS_FAILED);
	}

	DbgLow("RPC_CNLT::Init: creating atoms in the X server\n");

	switch ((vtype = type)) {

	case HELPVIEWER:
		local_name = HELPVIEWER_APP_NAME;
		break;

	case DOCVIEWER:
		if (name == NULL_STRING) {
			local_name = DOCVIEWER_APP_NAME;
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
		DbgHigh("RPC_CLNT::Init: error creating X atoms" << endl);
		return (STATUS_FAILED);
	}

	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

STATUS
RPC_CLNT::ExecuteLink(STRING &link)
{
	clnt_stat	status;
	STATUS		vstatus;	// status returned by viewer
	struct timeval	timeout;	// how long we're willing to wait


	assert(IsInited());
	assert(link != NULL_STRING);
	assert(server != NULL);
	DbgFunc("RPC_CLNT::ExecuteLink: " << link << endl);


	/*
	 * Issue the call to the server.  This will fail only in unusual
	 * circumstances (e.g. the docviewer exits as the call is made)
	 */
	timeout.tv_sec  = EXECUTE_LINK_TIMEOUT;
	timeout.tv_usec = 0;

	char *linkstr = link;
	status = clnt_call(server, VIEWER_RPC_EXECUTE,
			(xdrproc_t) xdr_wrapstring,	(caddr_t) &linkstr,
			(xdrproc_t) xdr_int,		(caddr_t) &vstatus,
			timeout);


	/*
	 * Make sure this server handle doesn't get reused.
	 * Otherwise, if Viewer dies in the interim, we exit mysteriously.
	 * XXX - why is that?  Seems a bit extreme to me.
	 */
	clnt_destroy(server);
	server = NULL;


	if (status != RPC_SUCCESS) {
		DbgHigh("RPC_CLNT::ExecuteLink: "
			<< "status = "	<< status		<< endl 
			<< "link = "	<< link			<< endl
			<< "timeout = "	<< timeout.tv_sec	<< endl
			<< endl) ;
		return(STATUS_FAILED);
	}

	if (vstatus != 0) {
		DbgHigh("RPC_CLNT::ExecuteLink: viewer couldn't exec link\n");
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

STRING &
RPC_CLNT::WhereAmI()
{
	static STRING	whereami;	//XXX shouldn't be static
	clnt_stat	status;		// status of rpc call
	struct timeval	timeout;	// how long we're willing to wait
	char		*wptr = NULL;


	assert(IsInited());
	assert(server != NULL);
	DbgFunc("RPC_CLNT::WhereAmI\n");

	
	/*
	 * Issue the call to the server.  This will fail only in unusual
	 * circumstances (e.g. the docviewer exits as the call is made)
	 */
	timeout.tv_sec  = WHEREAMI_TIMEOUT;
	timeout.tv_usec = 0;

	status = clnt_call(server, VIEWER_RPC_WHEREAMI,
			(xdrproc_t) xdr_void,		NULL,
			(xdrproc_t) xdr_wrapstring,	(caddr_t) &wptr,
			timeout);


	/*
	 * Make sure this server handle doesn't get reused.
	 * Otherwise, if Viewer dies in the interim, we exit mysteriously.
	 * XXX - why is that?  Seems a bit extreme to me.
	 */
	clnt_destroy(server);
	server = NULL;


	if (status != RPC_SUCCESS) {
		DbgHigh("RPC_CLNT::WhereAmI: "
			<< "status = "	<< status		<< endl 
			<< "timeout = "	<< timeout.tv_sec	<< endl
			<< endl) ;

		return(whereami = NULL);
	}

	if ((whereami = wptr)  ==  "")
		whereami = NULL;

	if (whereami == NULL_STRING) {
		DbgHigh("RPC_CLNT::WhereAmI: viewer is lost\n");
	}
	
	/*
	 * Free xdr resources we used.
	 */
//XXX	clnt_freeres(server, (xdrproc_t) xdr_wrapstring, (caddr_t) &wptr);

	return(whereami);
}

BOOL
RPC_CLNT::ViewerPresent()
{
	clnt_stat	status;		// status of rpc call
	struct timeval	timeout;


	assert(IsInited());
	DbgFunc("RPC_CLNT::ViewerPresent\n");


	if (viewer_exited) {
		DbgMed("RPC_CLNT::ViewerPresent: viewer exited\n");
		return (BOOL_FALSE);

	}
	else if ((server = GetServerHandle()) == NULL) {
		DbgMed("RPC_CLNT::ViewerPresent: no server handle\n");
		return (BOOL_FALSE);

	}
	else {

		/*
		 * Issue a NULLPROC call to the Viewer. Assume that a
		 * non-response means the Viewer is deceased.
		 */
		timeout.tv_sec = PING_TIMEOUT;
		timeout.tv_usec = 0;

		status = clnt_call(server, VIEWER_RPC_NULL,
				   (xdrproc_t) xdr_void, NULL,
				   (xdrproc_t) xdr_void, NULL,
				   timeout);

		if (status != RPC_SUCCESS) {
			DbgHigh("RPC_CLNT::ViewerPresent: "
				<< "status = " << status << endl
				<< "timeout = " << timeout.tv_sec << endl
				<< endl);

			return (BOOL_FALSE);
		}
	}


	return (BOOL_TRUE);
}

CLIENT *
RPC_CLNT::GetServerHandle()
{
	int			actual_format;
	u_long			actual_nitems;
	Atom			actual_type;
	u_long			bytes_to_go;
	u_long			prognum		= 0;
	u_long			protvers	= 0;
	u_long		       *property_data = NULL;
	struct sockaddr_in	sin;
	int			sock;
	int			status;
	

	assert(IsInited());
	DbgFunc("libdvRPC_CLNT::GetServerHandle\n");

	status = XGetWindowProperty(display, DefaultRootWindow(display),
				    viewerTypeAtom, 0,
				    display->max_request_size - 1, False,
				    viewerPortAtom, &actual_type,
				    &actual_format, &actual_nitems,
				    &bytes_to_go, (u_char **)&property_data);
	if (status != Success) {
		return(NULL);
	}

	DbgMed("RPC_CLNT::GetServerHandle: After Get Window Property"
	       << endl);
	
	if (bytes_to_go != 0 || actual_format != 32) {
		return(NULL);
	}

	// Extract the server's internet address and RPC port number from
	// the properties.
	// Note that both values were stored in network byte order
	// for interoperability.
	//
	sin.sin_family = AF_INET;
	sin.sin_addr.s_addr = property_data[0];
	sin.sin_port = (short) property_data[1];
	XFree((char *)property_data);

	switch (vtype) {
	case DOCVIEWER:
		prognum = DV_RPC_DEFAULT_PROGNUM;
		protvers = DV_RPC_PROTOCOL_VERSION;
		break;

	case HELPVIEWER:
		prognum = HV_RPC_DEFAULT_PROGNUM;
		protvers = HV_RPC_PROTOCOL_VERSION;
		break;

	default:
		assert(0);
		break;
	}
	
	sock = RPC_ANYSOCK;

	return(clnttcp_create(&sin, prognum, protvers, &sock, 0, 0));
}

STATUS
RPC_CLNT::StartViewer(	STRING &link,
			STRING &answerbook_id,
			STRING &language,
			CALLBACK status_proc,
			caddr_t status_arg)
{
	int	viewer_argc;
	char	*viewer_argv[20];
	STRING	viewer_name;
	int	pid;

	DbgFunc("RPC_CLNT::StartViewer:"
		<< " link="		<< link
		<< ", answerbook="	<< answerbook_id
		<< ", language="	<< language
		<< endl);

	assert(IsInited());
	assert(link != NULL_STRING);

	/*
	 * Reset 'viewer death' flag. This flag gets set by the viewer
	 * 'wait3' event handler upon viewer exit, and can be checked to see
	 * if viewer has died (or quit) unexpectedly.
	 */

	viewer_exited = BOOL_FALSE;

	if (server != NULL)
		clnt_destroy(server);

	server = NULL;

	switch (vtype) {

	case DOCVIEWER:
		assert(answerbook_id != NULL_STRING);
		viewer_argc = 0;
		viewer_name = DOCVIEWER_NAME;
		viewer_argv[viewer_argc++] = viewer_name;
		viewer_argv[viewer_argc++] = "-a";
		viewer_argv[viewer_argc++] = answerbook_id;
		if (language != NULL_STRING) {
			viewer_argv[viewer_argc++] = "-l";
			viewer_argv[viewer_argc++] = language;
		}
		viewer_argv[viewer_argc++] = link;
		viewer_argv[viewer_argc++] = NULL;
		break;

	case HELPVIEWER:
		viewer_argc = 0;
		viewer_name = HELPVIEWER_NAME;
		viewer_argv[viewer_argc++] = viewer_name;
		viewer_argv[viewer_argc++] = link;
		viewer_argv[viewer_argc++] = NULL;
		break;

	default:
		DbgHigh("RPC_CLNT::StartViewer: unknown vtype \""
			<< vtype << "\"" << endl);
		assert(0);
		return (STATUS_FAILED);
	}

	// Fork off the new viewer
#ifdef SVR4
	switch ((pid = (int) fork())) {
#else
	switch ((pid = fork())) {
#endif

	case -1:		// Fork failed
		DbgHigh("RPC_CLNT::StartViewer: fork failed: "
			<< errno << endl);

		return (STATUS_FAILED);


	case 0:		// the child -  exec viewer
		(void) execvp(viewer_name, viewer_argv);
		perror(viewer_name);
		_exit(1);	// don't call 'exit()' - see man pages for
		// info


	default:		// the parent - wait for viewer
		// No status proc means nobody cares whether Viewer comes up.
		if (status_proc == NULL)
			break;


		// Set status callback proc.
		exec_cb.proc = status_proc;
		exec_cb.arg = status_arg;


		// Set up wait3() handler to detect Viewer demise.
		(void) notify_set_wait3_func((Notify_client) this,
					     (Notify_func)
					     &RPC_CLNT::ViewerWait3Event,
					     pid);

		/*
		 * Set up itimer to poll occasionally to detect when the
		 * viewer is up and running.
		 */
		if (itimer == NULL && (itimer = new ITIMER()) == NULL) {
			DbgHigh("RPC_CLNT::StartViewer: out of memory\n");
			return (STATUS_FAILED);
		}

		viewer_timeout = 0;
		itimer->TimeOut(2,
				(CALLBACK) &RPC_CLNT::WaitForViewer,
				(caddr_t) this);

		break;
	}

	return (STATUS_OK);
}

int
RPC_CLNT::ViewerWait3Event(caddr_t client_data,
			   int /*pid*/,
			   WAIT_STATUS status,
			   struct rusage *)
{
	RPC_CLNT	*rpc_clnt;


	rpc_clnt = (RPC_CLNT *) client_data;
	assert(rpc_clnt->IsInited());
	DbgFunc("RPC_CNLT::ViewerWait3Event\n");

	if (WIFEXITED(*status)) {

		DbgFunc("RPC_CLNT::ViewerWait3Event: Viewer exited: "
			<< WAIT_RETCODE(status) << endl);
		rpc_clnt->viewer_exited = BOOL_TRUE;
		if (rpc_clnt->server != NULL)
			clnt_destroy(rpc_clnt->server);
		rpc_clnt->server = NULL;	// no longer valid
		return (NOTIFY_DONE);
	}

	return ((int) NOTIFY_IGNORED);
}

void
RPC_CLNT::WaitForViewer(caddr_t client_data)
{
	RPC_CLNT	*rpc_clnt;
	STATUS		status;
	BOOL		done = BOOL_FALSE;


	rpc_clnt = (RPC_CLNT *) client_data;
	assert(rpc_clnt->IsInited());
	assert(rpc_clnt->itimer != NULL);
	DbgFunc("RPC_CLNT::WaitForViewer\n");


	if (rpc_clnt->viewer_exited) {

		DbgHigh("RPC_CLNT::WaitForViewer: viewer exited\n");
		done = BOOL_TRUE;
		status = STATUS_FAILED;

	}
	else if (rpc_clnt->ViewerPresent()) {

		DbgHigh("RPC_CLNT::WaitForViewer: viewer lives!\n");
		done = BOOL_TRUE;
		status = STATUS_OK;

	}
	else if ((rpc_clnt->viewer_timeout += 2) > EXECUTE_LINK_TIMEOUT) {

		DbgHigh("RPC_CLNT::WaitForViewer: tmout waiting for viewer\n");
		done = BOOL_TRUE;
		status = STATUS_FAILED;
	}

	if (done) {
		if (rpc_clnt->exec_cb.proc != NULL)
			(*rpc_clnt->exec_cb.proc)
					(rpc_clnt->exec_cb.arg, status);
	}
	else {
		rpc_clnt->itimer->TimeOut(2,
				(CALLBACK) & RPC_CLNT::WaitForViewer,
				(caddr_t) rpc_clnt);
	}
}

STATUS
RPC_CLNT::ClearStack()
{
	clnt_stat	status;
	STATUS		vstatus;	// status returned by viewer
	struct timeval	timeout;


	assert(IsInited());
	assert(server != NULL);
	DbgFunc("RPC_CLNT::Clearstack: " << endl);


	/*
	 * Issue the call to the server.  This will fail only in unusual
	 * circumstances (e.g. the docviewer exits as the call is made)
	 */
	timeout.tv_sec = CLEAR_STACK_TIMEOUT;
	timeout.tv_usec = 0;

	status = clnt_call(server, VIEWER_RPC_CLEAR_STACK,
			   (xdrproc_t) xdr_void, NULL,
			   (xdrproc_t) xdr_int, (caddr_t) & vstatus,
			   timeout);


	/*
	 * Make sure this server handle doesn't get reused. Otherwise, if
	 * Viewer dies in the interim, we exit mysteriously. XXX - why is
	 * that?  Seems a bit extreme to me.
	 */
	clnt_destroy(server);
	server = NULL;


	if (status != RPC_SUCCESS) {
		DbgHigh("RPC_CLNT::Clearstack: "
			<< "status = " << status << endl
			<< "timeout = " << timeout.tv_sec << endl
			<< endl);
		return (STATUS_FAILED);
	}

	if (vstatus != 0) {
		DbgHigh("RPC_CLNT::Clearstack: viewer couldn't clear stack\n");
		return (STATUS_FAILED);
	}

	return (STATUS_OK);
}

STATUS
RPC_CLNT::SetPreferredLanguage(STRING &language)
{
	clnt_stat	status;
	STATUS		vstatus;	// status returned by viewer
	struct timeval	timeout;	// how long we're willing to wait


	assert(IsInited());
	assert(server != NULL);
	DbgFunc("RPC_CLNT::SetPreferredLanguage: " << language << endl);


	// Issue the call to the server.  This will fail only in unusual
	// circumstances (e.g. the docviewer exits as the call is made)
	//
	timeout.tv_sec  = SET_LANGUAGE_TIMEOUT;
	timeout.tv_usec = 0;

	char *langstr = language;
	status = clnt_call(server, VIEWER_RPC_SET_LANGUAGE,
			(xdrproc_t) xdr_wrapstring,	(caddr_t) &langstr,
			(xdrproc_t) xdr_int,		(caddr_t) &vstatus,
			timeout);


	// Make sure this server handle doesn't get reused.
	// Otherwise, if Viewer dies in the interim, we exit mysteriously.
	// XXX - why is that?  Seems a bit extreme to me.
	//
	clnt_destroy(server);
	server = NULL;


	if (status != RPC_SUCCESS) {
		DbgHigh("RPC_CLNT::SetPreferredLanguage clnt_call() failed: "
			<< "rpc status = "	<< status
			<< ", lang = "		<< language
			<< ", timeout = "	<< timeout.tv_sec
			<< endl) ;
		return(STATUS_FAILED);
	}

	if (vstatus != 0) {
		DbgHigh("RPC_CLNT::SetPreferredLanguage: viewer-side error\n");
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}
