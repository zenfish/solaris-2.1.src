#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)sel_svc.c 20.28 92/02/26";
#endif
#endif

#ifdef __STDC__
#include <stdarg.h>
#define ANSI_FUNC_PROTO
#else
#include <varargs.h>
#endif

#include <netdb.h>
#include <rpc/rpc.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <xview/xview.h>
#include "seln_svc.h"

#ifdef SYSV
#ifndef bcopy
#define bcopy(a,b,c) memmove(b,a,c)
#endif
#ifndef bzero
#define bzero(a,b) memset(a,0,b)
#endif
#endif

static Seln_holder holder[SELN_RANKS];

/*
 * Basic information about how this process communicates:
 */

static Seln_access seln_my_access;	/* How requesters contact us    */
static int      seln_my_tcp_socket;
static int      seln_transient_tcp_socket;
static int      seln_my_udp_socket;
static SVCXPRT *seln_my_tcp_transport;	/* How we answer                */
static SVCXPRT *seln_my_udp_transport;

static fd_set   seln_my_open_tcps;	/* mask of fds that are open    */



static int      trace_acquire, trace_done, trace_hold_file, trace_inform, trace_inquire, trace_stop, trace_yield;

static void     seln_svc_acquire(),
                seln_svc_dispatch(),
                seln_svc_done(),
                seln_svc_functions_all(),
                seln_svc_function_one(),
                seln_svc_give_holder(),
                svc_hold_file(),
                seln_svc_inform(),
                seln_svc_init_access(),
                seln_svc_inquire(),
                seln_svc_inquire_all(),
                seln_svc_clear_functions(),
                seln_svc_do_function(),
                seln_do_reply(),
                svc_execute_fn(),
                seln_do_function(),
                init_request_buffer();
static Notify_value seln_listener();

static Seln_result seln_svc_do_reply(),
                seln_svc_do_yield(),
                seln_send_msg(),
                seln_get_tcp(),
                init_reply(),
                write_content_to_file();

#ifdef ANSI_FUNC_PROTO
static Seln_result seln_query_from_sv1_client(Seln_replier_data *context,
					      Seln_result (*reader)(), ...);
#else
static Seln_result seln_query_from_sv1_client();
#endif

static Seln_holder get_seln_holder();
static char    *seln_svc_debug();

static Notify_func old_func;
static Seln_client_node *svc_client;

Seln_client_node clients;

/* BUG ALERT: How to make it run under muiltiple servers */
Xv_server       server;

/*
 * Start the service
 */
void
seln_init_service(argc, argv, debugging)
    int             argc;
    char          **argv;
    int             debugging;
{
    int             i;

    xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0);
    server = xv_default_server;

    for (i = 0; i < SELN_RANKS; i++) {
	bzero((char *) &holder[i], sizeof(Seln_holder));
	holder[i].state = SELN_NONE;
	holder[i].rank = (Seln_rank) i;
    }
    if (debugging) {
	seln_svc_debug(SELN_TRACE_INFORM, 1);
    }
    seln_svc_init_access(&seln_my_access);
    svc_client = (Seln_client_node *) seln_create(seln_svc_do_function,
						  seln_svc_do_reply,
						  (char *)&seln_my_access);
    seln_my_access.client = (caddr_t) svc_client;
    seln_std_timeout.tv_sec = SELN_STD_TIMEOUT_SEC;
    seln_std_timeout.tv_usec = SELN_STD_TIMEOUT_USEC;
    clients.client_num = 1;
    clients.ops.do_function = seln_svc_do_function;
    clients.ops.do_request = seln_svc_do_reply;
    clients.access = seln_my_access;
    clients.access.client = (char *) &clients;
    clients.client_data = (char *) &seln_my_access;
    /* Agent is another client of svc */
    clients.next = (Seln_client_node *) selection_agent_client(server);
    clients.next->access = seln_my_access;
    return;
}

/*
 * Stop the service
 */
void
seln_svc_stop()
{
    pmap_unset(seln_svc_program, SELN_VERSION);
    (void) notify_remove_input_func((Notify_client)
				    (char *) seln_my_udp_transport,
				    seln_listener, seln_my_udp_socket);
    svc_destroy(seln_my_udp_transport);
    (void) close(seln_my_udp_socket);
    (void) notify_remove_input_func((Notify_client)
				    (char *) seln_my_tcp_transport,
				    seln_listener, seln_my_tcp_socket);
    svc_destroy(seln_my_tcp_transport);
    (void) close(seln_my_tcp_socket);
    (void) fprintf(stderr, "Selection service terminated normally\n");
}

/*
 * dispatch is called by rpc dispatcher, and in turn calls the appropriate
 * response function below;
 */
static void
seln_svc_dispatch(request, transport)
    struct svc_req *request;
    SVCXPRT        *transport;
{
#ifndef SYSV
    /* XXX: need to remove dependency on xv_raddr on SYSV */
    if ( security_check( transport ) )   {
	Seln_result    result;
	
	result = SELN_FAILED;
	(void) fprintf( stderr,"invalid access from: %s selection refused.\n",
		       inet_ntoa ( transport->xp_raddr.sin_addr) );
	(void) svc_sendreply( transport, xdr_enum,(char *) &result );
	return;
    }
#endif

    switch (request->rq_proc) {
      case SELN_SVC_NULLPROC:
	if (!svc_sendreply(transport, xdr_void, (char *) 0)) {
	    clnt_perror((CLIENT *) transport,
			"Couldn't reply to null RPC call");
	}
	return;
      case SELN_SVC_ACQUIRE:
	seln_svc_acquire(transport);
	return;
      case SELN_SVC_DONE:
	seln_svc_done(transport);
	return;
      case SELN_SVC_HOLD_FILE:
	svc_hold_file(transport);
	return;
      case SELN_SVC_INFORM:
	seln_svc_inform(transport);
	return;
      case SELN_SVC_INQUIRE:
	seln_svc_inquire(transport);
	return;
      case SELN_SVC_INQUIRE_ALL:
	seln_svc_inquire_all(transport);
	return;
      case SELN_SVC_CLEAR_FUNCTIONS:
	seln_svc_clear_functions(transport);
	return;
      case SELN_SVC_GET_HOLDER:
	seln_svc_give_holder(transport);
	return;
      case SELN_SVC_STOP:
	(void) svc_sendreply(transport, xdr_void, (char *) 0);
	if (trace_stop) {
	    complain("Selection services halted by remote request");
	}
	seln_svc_stop();
	return;
      case SELN_SVC_FUNCTION_ONE:
	seln_svc_function_one(transport);
	return;
      case SELN_SVC_FUNCTIONS_ALL:
	seln_svc_functions_all(transport);
	return;
      case SELN_CLNT_DO_FUNCTION:
	seln_do_function(transport);
	return;
      case SELN_CLNT_REQUEST:
	seln_do_reply(transport);
	return;
      default:
	svcerr_noproc(transport);
	return;
    }
}

/*
 * Caller will become holder of a selection.
 */
static void
seln_svc_acquire(transport)
    SVCXPRT        *transport;
{
    Seln_holder     input;
    Seln_result     result;
    Seln_rank       rank;

    if (!svc_getargs(transport, xdr_seln_holder, (char *)&input)) {
	svcerr_decode(transport);
	(void) svc_sendreply(transport, xdr_enum,
			     (char *) SELN_FAILED);
	return;
    }
    if (trace_acquire) {
	(void) fprintf(stderr, "Service entered at Acquire with holder:\n");
	seln_dump_holder(stderr, &input);
    }
    if (ord(input.rank) >= ord(SELN_CARET) &&
	ord(input.rank) <= ord(SELN_SHELF)) {
	holder[ord(input.rank)] = input;
	rank = selection_acquire(server, seln_my_access.client,
				 input.rank);
	if (rank == SELN_UNKNOWN)
	    result = SELN_FAILED;
	else
	    result = SELN_SUCCESS;
    } else {
	result = SELN_FAILED;
    }
    (void) svc_sendreply(transport, xdr_enum,
			 (char *) &result);

    if (trace_acquire) {
	(void) fprintf(stderr, "Acquire returned ");
	seln_dump_result(stderr, &result);
	(void) fprintf(stderr, "\n");
    }
}

/*
 * Tell service to hold a selection stored in a file.
 */
static void
svc_hold_file(transport)
    SVCXPRT        *transport;
{
    Seln_file_info  input;
    int             fd;
    Seln_result     result;
    Seln_holder     agent_holder;

    input.pathname = NULL;
    if (!svc_getargs(transport, xdr_seln_file_info, (char *)&input)) {
	svcerr_decode(transport);
	result = SELN_FAILED;
	(void) svc_sendreply(transport, xdr_enum,
			     (char *) &result);
	return;
    }
    if (trace_hold_file) {
	(void) fprintf(stderr, "Service entered at Hold File with args:\n");
	seln_dump_file_args(stderr, &input);
    }
    result = selection_hold_file(server, input.rank, input.pathname);

    /*
     * Sunview1 Client think that selection service has SELN_SHELF IN
     * reality, it's the agent who is the holder of this rank.
     */
    if (result == SELN_SUCCESS) {
	agent_holder = selection_inquire(server, SELN_SHELF);
	holder[ord(input.rank)].state = SELN_FILE;
	holder[ord(input.rank)].access = svc_client->access;
	holder[ord(input.rank)].access.client = agent_holder.access.client;
    }
    (void) svc_sendreply(transport, xdr_enum, (char *) &result);

    if (trace_hold_file) {
	(void) fprintf(stderr, "Hold File returned ");
	seln_dump_result(stderr, &result);
	(void) fprintf(stderr, "\n");
    }
}

/*
 * Caller is yielding control of the indicated selection
 */
static void
seln_svc_done(transport)
    SVCXPRT        *transport;
{
    Seln_holder     input;
    Seln_result     result;

    if (!svc_getargs(transport, xdr_seln_holder, (char *)&input)) {
	svcerr_decode(transport);
	(void) svc_sendreply(transport, xdr_enum,
			     (char *) SELN_FAILED);
	return;
    }
    if (trace_done) {
	(void) fprintf(stderr, "Service entered at Done with args:\n");
	seln_dump_holder(stderr, &input);
    }
    if (ord(input.rank) >= ord(SELN_CARET) &&
	ord(input.rank) <= ord(SELN_SHELF) &&
	seln_equal_access(&holder[ord(input.rank)].access,
			  &input.access)) {
	/*
	 * preserve the fact that this selection was made by resetting state,
	 * but not access
	 */
	holder[ord(input.rank)].state = SELN_NONE;
	result = selection_done(server, seln_my_access.client,
				input.rank);
    } else {
	result = SELN_FAILED;
    }
    (void) svc_sendreply(transport, xdr_enum,
			 (char *) &result);

    if (trace_done) {
	(void) fprintf(stderr, "Done returned ");
	seln_dump_result(stderr, &result);
	(void) fprintf(stderr, "\n");
    }
}

/*
 * Caller has seen a function-key transition which it believes to be of
 * interest to the selection manager.
 */
static void
seln_svc_inform(transport)
    SVCXPRT        *transport;
{
    Seln_inform_args input;
    Seln_function_buffer result;

    if (!svc_getargs(transport, xdr_seln_inform_args, (char *)&input)) {
	svcerr_decode(transport);
	(void) svc_sendreply(transport, xdr_enum,
			     (char *) SELN_FAILED);
	return;
    }
    if (trace_inform) {
	(void) fprintf(stderr, "Service entered at Inform with args:\n");
	seln_dump_inform_args(stderr, &input);
    }
    /* Do the following to update the info kept by svc */
    if (input.down) {
	if (!selection_function_pending(server)) {
	    if (holder[ord(SELN_SECONDARY)].state = SELN_EXISTS) {
		holder[ord(SELN_SECONDARY)].state = SELN_NONE;
	    }
	    holder[ord(SELN_SECONDARY)].access = seln_null_holder.access;
	}
    }
    /*
     * When SV1 clients receive selection function keys, the Xserver does not
     * know any thing about it. Set the function states so that a SV2/X
     * client knows that a function key is down.
     */
    server_set_seln_function_pending(server, input.down);
    result = selection_inform(server, seln_my_access.client,
			      input.function, input.down);

    /*
     * If the informer is the recipient, update result as the informer
     * doesn't know anything about the agent and selection_inform may return
     * that the agent holds a selection. Also, if another SV1 client has any
     * of the selection, that information gets added here
     */

    if ((result.function != SELN_FN_ERROR) &&
	(result.addressee_rank != SELN_UNKNOWN)) {
	svc_execute_fn(&result, &input);
    }
    (void) svc_sendreply(transport, xdr_seln_function,
			 (char *) &result);

    if (trace_inform) {
	(void) fprintf(stderr, "Inform returned ");
	seln_dump_function_buffer(stderr, &result);
	(void) fprintf(stderr, "\n");
    }
}

/*
 * Caller wants to know how to contact the holder of the indicated selection.
 * A valid indication is SELN_UNSPECIFIED, which means "you figure out
 * whether I mean primary or secondary according to the state of the function
 * keys, and tell me."
 */
static void
seln_svc_inquire(transport)
    SVCXPRT        *transport;
{
    Seln_rank       input;
    Seln_holder     result;
    Seln_holder     svc_holder;

    if (!svc_getargs(transport, xdr_enum, (char *)&input)) {
	svcerr_decode(transport);
	(void) svc_sendreply(transport, xdr_seln_holder,
			     (char *) &seln_null_holder);
	return;
    }
    if (trace_inquire) {
	(void) fprintf(stderr, "Service entered at Inquire with rank: ");
	seln_dump_rank(stderr, &input);
	(void) fprintf(stderr, "\n");
    }
    result = get_seln_holder(input);
    (void) svc_sendreply(transport, xdr_seln_holder,
			 (char *) &result);

    if (trace_inquire) {
	(void) fprintf(stderr, "Inquire returned: ");
	seln_dump_holder(stderr, &result);
    }
}

static          Seln_holder
get_seln_holder(rank)
    Seln_rank       rank;
{
    Seln_holder     result;

    /*
     * There are three possiblities: 1) Agent owns the selection i.e. some
     * SV2/X11 client owns it Since sv1 clients don't know anything about the
     * agent, as far as they are concerned svc holds this selection. 2) svc
     * owns the selection (ie. some SV1 client owns it) Since agent doesn't
     * know anything about SV1 clients, it doesn't return that information by
     * selection_inquire. 3) Nobody owns that selection
     */
    result = selection_inquire(server, rank);
    if (selection_equal_agent(server, result))
	result.access = seln_my_access;
    else
	result = holder[result.rank];
    return (result);
}

/*
 * Caller wants to know holders of all selections
 */
static void
seln_svc_inquire_all(transport)
    SVCXPRT        *transport;
{
    Seln_holders_all result;
    Seln_holder     temp_holder;
    char           *tmp;
    int             i;

    if (trace_inquire) {
	(void) fprintf(stderr, "Service entered at Inquire_all\n");
    }
    for (i = ord(SELN_CARET); i < SELN_RANKS; i++) {
	temp_holder = get_seln_holder(i);
	tmp = (char *) &result + (i - 1) * sizeof(Seln_holder);
	bcopy((char *) &temp_holder, tmp, sizeof(Seln_holder));
    }
    (void) svc_sendreply(transport, xdr_seln_holders_all,
			 (char *) &result);

    if (trace_inquire) {
	(void) fprintf(stderr, "Inquire_all returned:\n");
	seln_dump_holder(stderr, &result.caret);
	seln_dump_holder(stderr, &result.primary);
	seln_dump_holder(stderr, &result.secondary);
	seln_dump_holder(stderr, &result.shelf);
    }
}

/*
 * Caller is telling service all function keys are up
 */
static void
seln_svc_clear_functions(transport)
    SVCXPRT        *transport;
{
    Seln_holder     secondary;

    seln_function_clear(server);
    secondary = get_seln_holder(SELN_SECONDARY);
    if (secondary.state == SELN_EXISTS) {
	(void) selection_send_yield(server, SELN_SECONDARY, &secondary);
	selection_init_holder_info(server, SELN_SECONDARY);
	holder[ord(SELN_SECONDARY)].state = SELN_NONE;
    }
    (void) svc_sendreply(transport, xdr_void, (char *) 0);
}

/*
 * Caller wants to know the state of a function key
 */
static void
seln_svc_function_one(transport)
    SVCXPRT        *transport;
{
    Seln_function   input;
    u_int           result;

    if (!svc_getargs(transport, xdr_enum, (char *)&input)) {
	svcerr_decode(transport);
	(void) svc_sendreply(transport, xdr_seln_holder,
			     (char *) &seln_null_holder);
	return;
    }
    result = selection_function_pending(server);
    (void) svc_sendreply(transport, xdr_u_int,
			 (char *) &result);
}


/*
 * Caller wants to know the state of all function keys
 */
static void
seln_svc_functions_all(transport)
    SVCXPRT        *transport;
{
    /* BUG ALERT */
    Seln_functions_state result;

    result.data[0] = selection_function_pending(server);
    (void) svc_sendreply(transport, xdr_seln_functions_state,
			 (char *) &result);
}

/*
 * Give_holder: clients ask for a holder for the service as they start up
 */
static void
seln_svc_give_holder(transport)
    SVCXPRT        *transport;
{
    Seln_holder     hold;

    hold.rank = SELN_UNKNOWN;
    hold.state = SELN_NONE;
    hold.access = svc_client->access;
    (void) svc_sendreply(transport, xdr_seln_holder,
			 (char *) &hold);
}



/*
 * seln_svc_do_function: respond to a function-key release
 */
/* ARGSUSED */
static void
seln_svc_do_function(private, buffer)
    caddr_t         private;
    Seln_function_buffer *buffer;
{
    /*
     * This gets called when a SV2 client has done a seln_inform and
     * recipient is another SV1 client
     */
    if (trace_inform) {
	fprintf(stderr, "SVC Function proc calling send msg\n");
    }
    (void) seln_send_msg(buffer->addressee_rank, buffer);
}


/*
 * seln_svc_do_reply:
 * 
 * Respond, if a SV2 client wants content of selection that is owned by a SV1
 * client.
 */
static          Seln_result
seln_svc_do_reply(item, context, len)
    Seln_attribute  item;
    Seln_replier_data *context;
    int             len;
{
    Seln_result     result;

    switch (item) {
      case SELN_REQ_BYTESIZE:
      case SELN_REQ_FIRST:
      case SELN_REQ_FIRST_UNIT:
      case SELN_REQ_LAST:
      case SELN_REQ_LAST_UNIT:
      case SELN_REQ_LEVEL:
      case SELN_REQ_FAKE_LEVEL:
      case SELN_REQ_SET_LEVEL:
      case SELN_REQ_FILE_NAME:
      case SELN_REQ_COMMIT_PENDING_DELETE:
      case SELN_REQ_DELETE:
      case SELN_REQ_RESTORE:
	seln_std_timeout.tv_sec = SELN_STD_TIMEOUT_SEC;
	seln_std_timeout.tv_usec = SELN_STD_TIMEOUT_USEC;
	return (seln_query_from_sv1_client(context, NULL, item, 0, 0));

      case SELN_REQ_CONTENTS_ASCII:
      case SELN_REQ_CONTENTS_PIECES:
	/* The result should never be SELN_CONTINUED */
	return (seln_query_from_sv1_client(context,
					   seln_convert_request_to_property,
					   SELN_REQ_BYTESIZE, 0,
					   item, 0,
					   0));

      case SELN_REQ_END_REQUEST:
      case SELN_REQ_YIELD:
	/* Don't wait for reply */
	seln_std_timeout.tv_sec = 0;
	seln_std_timeout.tv_usec = 0;
	return (seln_query_from_sv1_client(context, NULL, item, 0, 0));

      default:
	return (SELN_UNRECOGNIZED);
    }
}


/*
 * Read content of the selection from a SV1 client through a rpc call. If the
 * request is for attr other than SELN_REQ_CONTENTS_ASCII and
 * SELN_REQ_CONTENTS_PIECES, there is only one reply buffer and there is no
 * reader. For munlitple buffers, xdr_seln_reply will call a reader
 * (seln_convert_request_to_property) to convert the content of each buffer
 * in to property (which can be read by any X11 client). By the time this
 * routine returns, all the conversion has taken place. The trick is to
 * return a status so that seln_get_reply_buffer does not call
 * seln_svc_do_reply again and the Should never return, SELN_CONTINUED.
 */
/* VARARGS1 */
static          Seln_result
#ifdef ANSI_FUNC_PROTO
seln_query_from_sv1_client(Seln_replier_data *context,  Seln_result (*reader)(),
			   ...)
#else
seln_query_from_sv1_client(context, reader, va_alist)
    Seln_replier_data *context;
    Seln_result(*reader) ();
va_dcl
#endif
{
    static Seln_request *buffer;
    Seln_holder     seln_holder;
    Seln_access    *access;
    int             sock = RPC_ANYSOCK;
    enum clnt_stat  result;
    CLIENT         *client;
    va_list         valist;

    if (buffer == (Seln_request *) NULL) {
	buffer = (Seln_request *)
	    malloc((unsigned) (sizeof(Seln_request)));
	if (buffer == (Seln_request *) NULL) {
	    complain("Couldn't malloc request buffer (no swap space?)\n");
	    return (SELN_FAILED);
	}
    }
    seln_holder = holder[ord(context->rank)];
    if (seln_holder.state == SELN_NONE)
	return (SELN_DIDNT_HAVE);

#ifdef __STDC__
    va_start(valist, reader);
#else
    va_start(valist);
#endif
    if ((Attr_avlist) attr_make((char **) buffer->data,
		  sizeof(buffer->data) / sizeof(char *),
		  valist) == (Attr_avlist) 0) {
	complain("Selection request too big -- not sent");
	va_end(valist);
	return (SELN_FAILED);
    }
    va_end(valist);
    init_request_buffer(buffer, &seln_holder, reader, context);

    /*
     * The holder of the selection should be another SV1 client else
     * something went wrong.
     */
    access = &seln_holder.access;
    if (seln_equal_access(access, &seln_my_access)) {
	complain("SV1 selection shouldn't be owned by this process");
	return (SELN_FAILED);
    }
    if (kill(access->pid, 0) == -1 && errno == ESRCH) {
	return (SELN_NON_EXIST);
    }
    client = (CLIENT *)clnttcp_create(&access->tcp_address, access->program,
			    SELN_VERSION, &sock, sizeof(Seln_request),
			    sizeof(Seln_request));
    if (client == NULL) {
	clnt_pcreateerror("Seln_request");
	complain("Couldn't get client handle for current holder");
	return (SELN_FAILED);
    }
    /*
     * By the time following call returns, the content of the selection is
     * fully written as a property.
     */
    result = clnt_call(client, SELN_CLNT_REQUEST, xdr_seln_request,
		       (char *)buffer, xdr_seln_reply, 
		       (char *)buffer, seln_std_timeout);

    if ((result == RPC_TIMEDOUT) && (seln_std_timeout.tv_sec == 0) &&
	(seln_std_timeout.tv_usec == 0)) {
	*((Seln_result *) (buffer->data + sizeof(Seln_attribute))) =
	    SELN_SUCCESS;
    } else if (result != RPC_SUCCESS) {
	clnt_perror(client, "Request to current holder failed");
	fprintf(stderr, "The holder client of the rank %d was %x\n",
		context->rank, seln_holder.access.client);
	clnt_destroy(client);
	(void) close(sock);
	return (SELN_FAILED);
    }
    /*
     * If there was no reader copy the data in context->response_pointer
     */
    if (!reader) {
	int             data = *((int *) (buffer->data + sizeof(Seln_attribute)));
	*context->response_pointer++ = (char *) data;
    }
    clnt_destroy(client);
    (void) close(sock);
    return (SELN_SUCCESS);
}



static void
init_request_buffer(buffer, holder, reader, replier)
    Seln_request   *buffer;
    Seln_holder    *holder;
Seln_result(*reader) ();
    Seln_replier_data *replier;
{
    buffer->buf_size = attr_count((Attr_avlist)(char **) buffer->data) *
	sizeof(char *);
    buffer->rank = holder->rank;
    buffer->addressee = holder->access.client;
    buffer->replier = replier;
    buffer->replier->request_pointer == (char **) buffer->data;
    buffer->requester.consume = reader;
    buffer->requester.context = (char *) server;
}

/*
 * seln_svc_do_yield: respond to a yield request The selection can actually
 * be owned by either another SV1 client, the service itself or the agent
 * (ie. SV2/X11 client).
 */
static          Seln_result
seln_svc_do_yield(input)
    Seln_rank       input;
{
    Seln_result     result;
    Seln_request   *request;
    Seln_holder     recipient;

    if (trace_yield) {
	(void) fprintf(stderr, "Service told to yield ");
	seln_dump_rank(stderr, &input);
	(void) fprintf(stderr, " selection.\n");
    }
    if (ord(input) < ord(SELN_PRIMARY) || ord(input) > ord(SELN_SHELF)) {
	return (SELN_DIDNT_HAVE);
    }
    if (selection_function_pending(server) &&
	ord(input) == ord(SELN_PRIMARY)) {
	return (SELN_WRONG_RANK);
    }
    if (holder[ord(input)].state == SELN_FILE) {
	holder[ord(input)].state = SELN_NONE;
    }
    /*
     * It is possible that the recipient is another SV1 client In that case
     * let the reply proc of the svc handle it
     */
    recipient = selection_inquire(server, input);
    request = selection_ask(server, &recipient, SELN_REQ_YIELD, input, 0);
    result = request->status;
    if (trace_yield) {
	(void) fprintf(stderr, "Service yield returns ");
	seln_dump_result(stderr, &result);
	(void) fprintf(stderr, "\n");
    }
    return result;
}



/*
 * Init_access:  fill in the service_access struct so we can respond to
 * requests for file-selections.
 */
static void
seln_svc_init_access(access)
    Seln_access    *access;
{
    struct hostent *host;

    if ((seln_my_udp_transport = (SVCXPRT *)svcudp_bufcreate(RPC_ANYSOCK,
					SELN_RPC_BUFSIZE, SELN_RPC_BUFSIZE))
	== (SVCXPRT *) NULL) {
	perror("selection_service");
	(void) fprintf(stderr, "Couldn't start selection service.\n");
	return;
    }
    seln_my_udp_socket = seln_my_udp_transport->xp_sock;
    pmap_unset(seln_svc_program, SELN_VERSION); /* clear previous versions */
    if (!svc_register(seln_my_udp_transport, seln_svc_program, SELN_VERSION,
		      seln_svc_dispatch, IPPROTO_UDP)) {
	perror("selection_service");
	(void) fprintf(stderr, "Couldn't register selection service.\n");
	(void) close(seln_my_udp_socket);
	svc_destroy(seln_my_udp_transport);
	return;
    }
    access->pid = getpid();
    access->program = seln_svc_program;
    get_myaddress(&access->udp_address);
    access->udp_address.sin_port = htons(seln_my_udp_transport->xp_port);
    access->client = (caddr_t) svc_client;
    old_func = notify_set_input_func((Notify_client) seln_my_udp_transport,
				     seln_listener, seln_my_udp_socket);
    if (seln_get_tcp(seln_svc_program, seln_svc_dispatch) != SELN_SUCCESS) {
	(void) close(seln_my_udp_socket);
	svc_destroy(seln_my_udp_transport);
	return;
    }
    /* change the IP address to the real address because get_myaddress()
       fills it with a loopback address which is 0.0.0.0 under OS5.0, but
       SunView applications expect the real IP address so I need to use
       gethostbyname() to get the real address to pass to the SunView
       app in the access data. */
    host = gethostbyname("localhost");
    memcpy((char *)&(access->udp_address.sin_addr), host->h_addr,32);
    access->tcp_address = access->udp_address;
    access->tcp_address.sin_port = htons(seln_my_tcp_transport->xp_port);
}


static          Seln_result
seln_send_msg(rank, buffer)
    Seln_rank       rank;
    Seln_function_buffer *buffer;
{
    register Seln_holder *recipient;
    register CLIENT *client;
    struct timeval  timeout;
    enum clnt_stat  result;
    int             socket = RPC_ANYSOCK;

    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    recipient = &holder[ord(rank)];
    buffer->addressee_rank = rank;
    if ((client = (CLIENT *)clntudp_bufcreate(&recipient->access.udp_address,
				    recipient->access.program, SELN_VERSION,
				    timeout, &socket,
				    SELN_RPC_BUFSIZE, SELN_RPC_BUFSIZE))
	== (CLIENT *) NULL) {
	return SELN_FAILED;
    }
    if (trace_inform) {
	(void) fprintf(stderr, "\tfunction-key notification sent to ");
	seln_dump_rank(stderr, &rank);
	(void) fprintf(stderr, " holder.\n");
    }
    result = clnt_call(client, SELN_CLNT_DO_FUNCTION,
		       xdr_seln_function, (char *)buffer, 
		       xdr_void, 0, timeout);
    clnt_destroy(client);
    (void) close(socket);	/* no, clnt_destroy didn't close it....  */
    if (result == RPC_TIMEDOUT || result == RPC_SUCCESS) {
	if (trace_inform) {
	    (void) fprintf(stderr, "    notification returns Success\n");
	}
	return SELN_SUCCESS;
    } else {
	if (trace_inform) {
	    (void) fprintf(stderr, "    notification returns Failure\n");
	}
	return SELN_FAILED;
    }
}

/*
 * Called when a SV1 Client has done a seln_inform and svc is the recipient.
 * In reallity, the selection is owned by the agent (proxy for a SV2 client)
 */
static void
seln_do_function(transport)
    SVCXPRT        *transport;
{
    Seln_function_buffer buffer;
    register Seln_client_node *client;
    Seln_holder     recipient;

    if (!svc_getargs(transport, xdr_seln_function, (char *)&buffer)) {
	svcerr_decode(transport);
	return;
    }
    /* The recipient should be the agent */
    recipient = selection_inquire(server, buffer.addressee_rank);
    client = (Seln_client_node *) recipient.access.client;
    client->ops.do_function(client->client_data, &buffer);
}

static char    *
seln_svc_debug(attr, value)
    Seln_attribute  attr;
    u_int           value;
{
    if (attr == SELN_TRACE_DUMP) {
	return (char *) seln_dump_service(stderr, holder, (Seln_rank) value);
    }
    (void) fprintf(stderr, "Selection service trace %s for ", (value ? "on" : "off"));
    switch (attr) {
      case SELN_TRACE_ACQUIRE:
	(void) fprintf(stderr, "acquire.\n");
	if (value == TRUE) {
	    return (char *) (trace_acquire = TRUE);
	} else {
	    return (char *) (trace_acquire = FALSE);
	}
      case SELN_TRACE_DONE:
	(void) fprintf(stderr, "done.\n");
	if (value == TRUE) {
	    return (char *) (trace_done = TRUE);
	} else {
	    return (char *) (trace_done = FALSE);
	}
      case SELN_TRACE_HOLD_FILE:
	(void) fprintf(stderr, "hold file.\n");
	if (value == TRUE) {
	    return (char *) (trace_hold_file = TRUE);
	} else {
	    return (char *) (trace_hold_file = FALSE);
	}
      case SELN_TRACE_INFORM:
	(void) fprintf(stderr, "inform.\n");
	if (value == TRUE) {
	    return (char *) (trace_inform = TRUE);
	} else {
	    return (char *) (trace_inform = FALSE);
	}
      case SELN_TRACE_INQUIRE:
	(void) fprintf(stderr, "inquire.\n");
	if (value == TRUE) {
	    return (char *) (trace_inquire = TRUE);
	} else {
	    return (char *) (trace_inquire = FALSE);
	}
      case SELN_TRACE_YIELD:
	(void) fprintf(stderr, "yield.\n");
	if (value == TRUE) {
	    return (char *) (trace_yield = TRUE);
	} else {
	    return (char *) (trace_yield = FALSE);
	}
      case SELN_TRACE_STOP:
	(void) fprintf(stderr, "stop.\n");
	if (value == TRUE) {
	    return (char *) (trace_stop = TRUE);
	} else {
	    return (char *) (trace_stop = FALSE);
	}
	/* NOTREACHED */
    }
    /* NOTREACHED */
}

/*
 * If a SV1 client wants the content of the selection, the selection could be
 * owned by the agent on behalf of some non SV1 client. If the selection is
 * owned by another SV1 client this function should not be called.
 */
static void
seln_do_reply(transport)
    SVCXPRT        *transport;
{
    Seln_request    request;
    Seln_request    reply;
    Seln_replier_data replier;
    Seln_result     result;

    if (!svc_getargs(transport, xdr_seln_request, (char *)&request)) {
	svcerr_decode(transport);
	return;
    }
    result = init_reply(&request, &reply, &replier);

    /*
     * BUG ALERT: If the owner of the selection is dead or is stopped, svc
     * will hang waiting for reply from the owner. There must be a way to
     * determine the exact state of the owner process at this time.
     */
    if ((result != SELN_SUCCESS) ||
	(seln_verify_clnt_alive(request.addressee) == 0)) {
	/* the client is destroyed already, so just regiester error */
	svcerr_auth(transport, AUTH_REJECTEDCRED);
	return;
    }
    /*
     * xdr_seln_reply calls the reply proc of the agent for each buffer
     * request (see xdr_seln_reply()). By the time, svc_sendreply returns SV1
     * client should have received all the replies.
     */
    if (!svc_sendreply(transport, xdr_seln_reply,
		       (char *) (&reply))) {
	/* failure usually is refusal of requester to accept continuation  */
	*replier.response_pointer = (char *) SELN_REQ_END_REQUEST;
	((Seln_client_node *) ((request.addressee)))->ops.do_request(
					 SELN_REQ_END_REQUEST, &replier, 0);
    }
}

static          Seln_result
init_reply(request, reply, replier)
    Seln_request   *request;
    Seln_request   *reply;
    Seln_replier_data *replier;
{
    Seln_holder     client_holder;

    *reply = *request;
    /*
     * Change the addressee field so that it reflects the reality The
     * selection should be owned by the agent but SV1 clients don't know
     * anything about it (They think it is owned by the svc. This way agent's
     * reply proc will be called by xdr_seln_reply instead of
     * seln_svc_do_reply. Hopefully, SV1 client wouldn't use the modified
     * addressee field.
     */
    client_holder = selection_inquire(server, request->rank);
    if (client_holder.state == SELN_NONE) {
	return (SELN_FAILED);
    }
    if (!selection_equal_agent(server, client_holder)) {
	fprintf(stderr, "Selection rank %d not owned by the agent\n",
		request->rank);
    }
    reply->addressee = request->addressee = client_holder.access.client;
    reply->status = SELN_SUCCESS;
    reply->requester = request->requester;
    reply->replier = replier;
    replier->client_data =
	((Seln_client_node *) ((request->addressee)))->client_data;
    replier->rank = request->rank;
    replier->context = 0;
    replier->request_pointer = (char **) (request->data);
    return (SELN_SUCCESS);
}





/*
 * Initialize the TCP connection (used fro requests by any holder (includes
 * service, for file-selections).
 */
static          Seln_result
seln_get_tcp(prognum, dispatcher)
    int             prognum;
    void            (*dispatcher) ();
{
    if ((seln_my_tcp_transport = (SVCXPRT *)svctcp_create(RPC_ANYSOCK,
					       sizeof(Seln_request),
					       sizeof(Seln_request)))
	== (SVCXPRT *) NULL) {
	complain("Couldn't get a TCP transport for requesters to talk to us");
	return SELN_FAILED;
    }
    seln_my_tcp_socket = seln_my_tcp_transport->xp_sock;
    get_myaddress(&seln_my_access.tcp_address);
    seln_my_access.tcp_address.sin_port = 
	htons(seln_my_tcp_transport->xp_port);
    if (!svc_register(seln_my_tcp_transport, prognum,
		      SELN_VERSION, dispatcher, NO_PMAP)) {
	complain("Couldn't register transport for requesters to talk to us");
	svc_destroy(seln_my_tcp_transport);
	(void) close(seln_my_tcp_socket);
	return SELN_FAILED;
    }
    (void) notify_set_input_func((Notify_client) seln_my_tcp_transport,
				 seln_listener, seln_my_tcp_socket);
    return SELN_SUCCESS;
}


/* For SV1 to SV1 seln_inform */
static void
svc_execute_fn(result, input)
    Seln_function_buffer *result;
    Seln_inform_args *input;
{
    int             full_notifications = 0;

    result->caret = get_seln_holder(SELN_CARET);
    result->primary = get_seln_holder(SELN_PRIMARY);
    result->secondary = get_seln_holder(SELN_SECONDARY);
    result->shelf = get_seln_holder(SELN_SHELF);

    if (!full_notifications) {	/* New style: 1 notification  */
	register Seln_rank recipient;

	switch (result->function) {
	  case SELN_FN_GET:
	  case SELN_FN_FIND:
	    recipient = SELN_CARET;
	    break;
	  case SELN_FN_PUT:
	  case SELN_FN_DELETE:
	    if (result->secondary.state == SELN_EXISTS) {
		recipient = SELN_SECONDARY;
	    } else {
		recipient = SELN_PRIMARY;
	    }
	    break;
	  default:
	    *result = seln_null_function;
	    return;
	}
	if (holder[ord(recipient)].state != SELN_EXISTS) {
	    *result = seln_null_function;
	    return;
	}
	/*
	 * If the recipient of the information is not the caller send a msg
	 * to the recipient
	 */
	result->addressee_rank = recipient;
	if (!seln_equal_access(&holder[ord(recipient)].access,
			       &input->holder.access)) {
	    (void) seln_send_msg(result->addressee_rank, result);
	    *result = seln_null_function;
	}
    }
}

/*
 * first, shoulda-been-provided routines for dealing with fd masks.
 * 
 * WARNING: this stuff is byte- and bit-order sensitive! (as is the stuff that
 * *was* provided...).
 * 
 * fd_set	svc_fdset;	declared in <rpc/svc.h>
 */

#ifdef SunOS3
#define N_FD_MASKS 1
#else
#define N_FD_MASKS (sizeof(svc_fdset.fds_bits)/sizeof(svc_fdset.fds_bits[0]))
#endif

static void
fd_diff(base, removed)		/* turns off removed bits in base */
    register fd_set *base;
    register fd_set *removed;
{
    register int    i;

    for (i = N_FD_MASKS; i-- > 0;) {
	base->fds_bits[i] &= ~(removed->fds_bits[i]);
    }
}

static int
fd_last(mask)			/* returns the fd for the highest 1-bit in
				 * mask */
    register fd_set *mask;
{
    register int    i, j;
    register fd_mask m;

    for (i = N_FD_MASKS; i-- > 0;)
	if (m = mask->fds_bits[i])
	    for (j = NFDBITS; j-- > 0;)
		if (m & 1 << j)
		    return j + i * NFDBITS;
    return -1;			/* none set */
}

/*
 * Now use them.  This routine keeps the notifier up-to-date as TCP
 * connections get opened & closed behind our back in svc_getreqset.
 */

static void
seln_adjust_fds(saved)
    fd_set         *saved;
{
    fd_set          opened;
    fd_set          closed;
    register int    fd;

#ifdef SunOS3
    opened.fds_bits[0] = svc_fds;
#else
    opened = svc_fdset;		/* opened files have bits on now */
#endif
    fd_diff(&opened, saved);	/* that used to be off		  */
    for (fd = fd_last(&opened); fd >= 0; fd--) {
	if (FD_ISSET(fd, &opened)) {
	    (void)
		notify_set_input_func((Notify_client) seln_my_tcp_transport,
				      seln_listener, fd);
	    FD_SET(fd, &seln_my_open_tcps);
	}
    }
    closed = *saved;		/* closed fds used to be on */
#ifdef SunOS3
    fd_diff(&closed, &svc_fds);
#else
    fd_diff(&closed, &svc_fdset);	/* and now are off	     */
#endif
    for (fd = fd_last(&closed); fd >= 0; fd--) {
	if (FD_ISSET(fd, &closed)) {
	    (void)
		notify_set_input_func((Notify_client) seln_my_tcp_transport,
				      NOTIFY_FUNC_NULL, fd);
	    FD_CLR(fd, &seln_my_open_tcps);
	}
    }
}





/*
 * seln_listener is called by (window system) notifier
 */
/* ARGSUSED */
static          Notify_value
seln_listener(handle, fd)
    caddr_t         handle;
    int             fd;
{
    fd_set          saved_fdset;
    fd_set          getreq_mask;

#ifdef SunOS3
    saved_fdset.fds_bits[0] = svc_fds;
    svc_getreq(1 << fd);
#else
    saved_fdset = svc_fdset;
    FD_ZERO(&getreq_mask);
    FD_SET(fd, &getreq_mask);
    svc_getreqset(&getreq_mask);/* it calls the rpc dispatcher	 */
#endif
    if (fd == seln_my_tcp_socket || FD_ISSET(fd, &seln_my_open_tcps))
	seln_adjust_fds(&saved_fdset);
    return NOTIFY_DONE;
}





/*
 * Given client, seln_verify_clnt_alive returns 1 if the client is alive 0 if
 * dead.
 */
int
seln_verify_clnt_alive(client)
    Seln_client_node *client;
{

    Seln_client_node *temp;

    for (temp = &clients; temp != NULL; temp = temp->next) {
	/* first check if the client address is the same */
	if (temp == client) {
	    /*
	     * now check if the serial id number is the same. if so, then
	     * it's the same client; otherwise, the original client is
	     * probably dead, and a new client owns the same vm address
	     */
	    if (temp->client_num == client->client_num) {
		return (1);
	    } else {
		return (0);
	    }
	}
    }
    return (0);
}


#ifndef SYSV
security_check(t)
SVCXPRT            *t;
{
    static struct sockaddr_in  my_addr;
    static struct in_addr in_a;
 
    if( in_a.s_addr == 0){
        struct hostent *hp, *gethostbyname();
  
        get_myaddress(&my_addr);
        hp = gethostbyname("localhost");
        (void) bcopy((char *)hp->h_addr, (char *) &in_a, hp->h_length);
    }
       
    if( my_addr.sin_addr.s_addr == t->xp_raddr.sin_addr.s_addr ||
        t->xp_raddr.sin_addr.s_addr == in_a.s_addr) {
        return(0);
    } else {
        return(1);
    }
}
#endif
