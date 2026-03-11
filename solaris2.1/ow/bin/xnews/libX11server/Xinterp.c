#ident "@(#)Xinterp.c	24.31 91/07/06 LIBX11SERVER SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <ctype.h>
#include <palloc/palloc.h>
#include <sys/errno.h>

#define NEED_EVENTS
#define NEED_REPLIES

#include <X11/X.h>
#include <X11/Xproto.h>

#include <NeWS/PostScript.h>
#include <NeWS/psio.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>

#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/grabs.h>
#include <X11server/gcstruct.h>
#include <X11server/cache.h>

int max_requests;
int time_to_yield;

extern unsigned int event_serial_number;
extern struct corpus *last_event_queued;
extern REF eventdist_wait_event;

extern void SetClientSwapped();
extern int X_handleeventq();
extern int X11_handshake();
extern int X11_exec();
extern enum error_type writeXevent();

extern int (* ProcVector[256]) ();
extern int (* SwappedProcVector[256]) ();

extern int		is_grabbed();
extern REF		grab_window();

/* the client who owns an active GrabServer */
struct execution_environment *grabbingClient;



/*
 * X11 Interpreter states - stored in estack_ob2
 *
 * this will be used to implement reentrant client start-up.  See
 * xinterp_prim and X11_handshake for more information.
 */
#define NewClientState			0
#define RecievedAuthProtoState		1
#define RecievedAuthStringState		2
#define ClientAuthorizedState		3


int
Xclosedown_prim(ee)
    register struct execution_environment *ee;
{
    register ClientPtr client;

    /* - => - */

    if (ee == grabbingClient) {
#ifdef WINDOWGRABBER
	extern char * sh_wg_wlist;

	if (sh_wg_wlist)
	    sh_wg_unlockall((RASTER) 0);
#endif
	set_server_run_priority(user_priority);
	grabbingClient = (struct execution_environment *) 0;
    }

    client = clients[ee->xcid];

    FreeClientBuffers(client);

    /*
     * don't free up the resources unless we're supposed to
     */
    if (client && client->closeDownMode != DestroyAll) {
	zero_ref(client->input_agent);
	JUMP_OLD;
    }

    if (ee->xcid > 0)
	RescueSaveSet(ee->xcid);

    if (client)
	CloseDownConnection(client);

    JUMP_OLD;
}


/*
 * Read a complete request.
 * Construct a client structure pointing to the buffer containing the request.
 * Use the opcode to index the operations vector.
 *
 * Much is copied from dispatch.c.
 */

#define MAJOROP(client) ((xReq *)((client)->requestBuffer))->reqType


int
X11_exec(ee) /* obj, client, psfile */
    register struct execution_environment *ee;
{
    register ClientPtr client;
    int result, requests_handled, mop;
    int (**requestVector) ();

    assert(estack_p == X11_exec);
    assert(estack_cnt == 2);
    assert(estack_ob1.type == obptr_type);
    assert(estack_ob2.type == integer_type);
    assert(estack_ob2.value.integer == ClientAuthorizedState);

    client = (ClientPtr) estack_ob1.value.obptr;
    assert(client == clients[ee->xcid]);
    assert(client->clientXInitDone);

    if (ee->error_code != no_error_code)
	goto close_client;

    /*
     * first handle event queue
     */
    if (X_handleeventq(ee))
	goto close_client;

    /*
     * See if we are currently being ignored
     */
    if (IsIgnored(ee)) {
	ee->process_state = suspended_process;
	goto suspend_process;
    }

    /*
     * see if we are waiting for an event to be distributed
     */
    if (eventdist_wait_event.type != null_type) {

        /* Must wait until eventdist_wait_event is distributed */

	assert(eventdist_wait_event.type == event_type);
	ee->process_state = eventdist_wait;
	goto suspend_process;
    }

    /*
     * see if we are in the middle of a grab server
     */
    if (grabbingClient && ee != grabbingClient) {

        /* Must wait until grab is released (priority lowered) */

	assert(ee->eq_head.type == null_type);
        ee->process_state = priority_wait;
	goto suspend_process;
    }

    /*
     * now do X requests
     */
    requests_handled = 0;
    time_to_yield = 0;
    requestVector = (client->swapped ? SwappedProcVector : ProcVector);
    if (EnsureInputBuffer(client))
	goto close_client;
    resetEventGenerated();

    while (1) {
	result = ReadRequestFromClient(client);
	if (result > 0) {
	    client->sequence++;
	    requests_handled++;
	    mop = MAJOROP(client);

#ifdef DEBUG
	    if (client->requestLogIndex == MAX_REQUEST_LOG)
		client->requestLogIndex = 0;
	    client->requestLog[client->requestLogIndex] = mop;
	    client->requestLogIndex++;
#ifdef REF_TRACE
	    dump_X_req(client, client->requestBuffer);
#endif
#endif

	    /*
 	     * This is a cheat.  It boost FillPoly performance
 	     */
	    if (mop == X_FillPoly) {
		result = batch_fillpoly(client);
	    } else {
		result = (*requestVector[mop])(client);
	    }
	    if (result != Success) {
		if (client->noClientException != Success) {
		    goto close_client;
		} else {
		    SendErrorToClient(client, mop,
			MinorOpcodeOfRequest(client),
			client->errorValue, result);
		}
	    }
	} else {
	    if (result == 0 && client->noClientException == Success) {
		if (ee->process_state == runnable_process)
		    ee->process_state =
			file_read_wait(psio_fileno(client->infile));
		goto suspend_process;
	    } else {
		goto close_client;
	    }
        }

	/*
	 * If we aren't going to suspend ourself, make sure that there
	 * aren't any events waiting (would have to be from a redistributeevent)
	 */
	if (X_handleeventq(ee))
	    goto close_client;

	if (eventGenerated() && last_event_queued != NULL) {
	    decref(eventdist_wait_event);
	    assign_ref(eventdist_wait_event, last_event_queued);
	    incref(eventdist_wait_event);
	}

	/*
	 * Check and see if somebody "ignored" us.
	 */
	if (ee->process_state != runnable_process)
	    goto suspend_process;
	
	/*
	 * see if we are waiting for an event to be distributed
	 */
	if (eventdist_wait_event.type != null_type) {

            /* Must wait until eventdist_wait_event is distributed */

	    assert(eventdist_wait_event.type == event_type);
	    ee->process_state = eventdist_wait;
	    goto suspend_process;
	}

        /*
         * only suspend if we have too, or we have done a few requests
	 * and somebody else wants to run.
         */
	if (time_to_yield) {
            /* Must let other processes run a little bit */
	    ee->process_state = runnable_process;
	    goto suspend_process;
	} else if (requests_handled > max_requests) {
	    if (scheduler_wants_control()) {
		/* Must let other processes run a little bit */
		ee->process_state = runnable_process;
		goto suspend_process;
	    } else {
		requests_handled = 0;
	    }
	}
    }

close_client:

    assert(ee->estack_base + (ee->estack_ptr - ee->estack_base) == ee->estack_ptr);
    assert(estack_p == X11_exec);

    if (ee == grabbingClient) {
#ifdef WINDOWGRABBER
	extern char * sh_wg_wlist;

        if (sh_wg_wlist)
            sh_wg_unlockall((RASTER) 0);
#endif
        set_server_run_priority(user_priority);
        grabbingClient = (struct execution_environment *) NULL;
    }

    /* Must let those that called us kill us themselves */
    ee->process_state = runnable_process;
    /* We don't give a hoot about errors at this point */
    ee->error_code = no_error_code;
    JUMP_OLD;

suspend_process:

    assert(ee->error_code == no_error_code);
    assert(ee->estack_base + (ee->estack_ptr - ee->estack_base) == ee->estack_ptr);
    assert(estack_p == X11_exec);

    if (FlushClientOutput(client) < 0) {
	if (psio_error(client->outfile))
	    goto close_client;
	else if (ee->process_state >= 0) {
            ee->process_state = file_write_wait(psio_fileno(client->outfile));
	}
    }
    DropInputBuffer(client);

    adj_estack(1);
    STOP;
}


void
MarkClientException(client)
    ClientPtr client;
{
    client->noClientException = -1;
}


/*****************************************************************
 * ClientAuthorized
 *
 *    Sent by the client at connection setup:
 *                typedef struct _xConnClientPrefix {
 *                   CARD8	byteOrder;
 *                   BYTE	pad;
 *                   CARD16	majorVersion, minorVersion;
 *                   CARD16	nbytesAuthProto;    
 *                   CARD16	nbytesAuthString;   
 *                 } xConnClientPrefix;
 *
 *     	It is hoped that eventually one protocol will be agreed upon.  In the
 *        mean time, a server that implements a different protocol than the
 *        client expects, or a server that only implements the host-based
 *        mechanism, will simply ignore this information.
 *
 *****************************************************************/

/*
 * this routine can hang the server if there isn't the "expected" amount
 * of data waiting on the client's connection (i.e. it does blocking reads).
 * - bkm
 */

static int
ClientAuthorized(client, reason)
    ClientPtr client;
    char **reason;   /* if authorization fails, put reason in here */
{
    xConnClientPrefix xccp;
    char *auth_proto=(char *)0;
    char *auth_string=(char *)0;
    CARD16 auth_proto_len;
    CARD16 auth_string_len;
    struct object proc;
    int authorized = 0;

    if ((ReadClientInput(client, &xccp, sizeof(xConnClientPrefix), TRUE) < 0)
	|| (xccp.byteOrder != 'l' && xccp.byteOrder != 'B')) {
	/* If they can't even give us this much, just blow them off
	 * without an error message.
	 */
	*reason = 0;
        return 0;
    }
    SetClientSwapped(client, &xccp);

    if ((xccp.majorVersion != X_PROTOCOL) ||
	(xccp.minorVersion != X_PROTOCOL_REVISION)) {
        *reason = "Protocol version mismatch";
        return 0;
    }
    if (client->input_agent.type == null_type) {
        *reason = "Client is not authorized to connect to server";
        return 0;
    }

    auth_proto_len = (xccp.nbytesAuthProto + 3) & ~3;  
    if (auth_proto_len) {
	auth_proto = (char *)ALLOCATE_LOCAL(auth_proto_len);
	if (!auth_proto) {
	    *reason = "Out of memory ";
	    return 0;
	}
	if (ReadClientInput(client,
		(unsigned char *)auth_proto, auth_proto_len, TRUE) < 0) {
            *reason = 
	      "Length error in xConnClientPrefix for protocol authorization ";
	    DEALLOCATE_LOCAL(auth_proto);
            return 0;
	}
    }

    auth_string_len = (xccp.nbytesAuthString + 3) & ~3;   
    if (auth_string_len) {
	auth_string = (char *)ALLOCATE_LOCAL(auth_string_len);
	if (!auth_string) {
	    *reason = "Out of memory ";
	    DEALLOCATE_LOCAL(auth_proto);
	    return 0;
	}
	if (ReadClientInput(client,
		(unsigned char *)auth_string, auth_string_len, TRUE) < 0) {
            *reason = "Length error in xConnClientPrefix for protocol string";
	    DEALLOCATE_LOCAL(auth_proto);
	    DEALLOCATE_LOCAL(auth_string);
            return 0;
	}
    }

    /*
     * REMINDJDN
     * We allow any client to change the authorization lists because
     * we cannot currently restrict access from NeWS to particular clients.
     *
     * At this point, if the client is authorized to change the access control
     * list, we should getpeername() information, and add the client to
     * the selfhosts list.  It's not really the host machine, but the
     * true purpose of the selfhosts list is to see who may change the
     * access control list.
     */

    /*
     * Ok, make sure this connection is authorized.
     */

    overflow_check(current_process, 2);

    if (new_composite(current_pool, current_process->ostack_ptr,
            string_type, xccp.nbytesAuthProto, auth_proto) == NULL) {
	DEALLOCATE_LOCAL(auth_proto);
	DEALLOCATE_LOCAL(auth_string);
        return 0;
    }

    if (new_composite(current_pool, current_process->ostack_ptr+1,
	string_type, xccp.nbytesAuthString, auth_string) == NULL) {
        object_decref(current_process->ostack_ptr);
	DEALLOCATE_LOCAL(auth_proto);
	DEALLOCATE_LOCAL(auth_string);
        return 0;
    }

    if (auth_proto)
        DEALLOCATE_LOCAL(auth_proto);
    if (auth_string)
        DEALLOCATE_LOCAL(auth_string);

    current_process->ostack_ptr += 2;

    proc = new_name_from_str("XClientAuthorized");
    proc.executable = TRUE;

    if (!ExecuteDoIt(current_process, &proc)) {
        *reason = "Internal error during connection authorization check";
        return 0;
    }

    if (underflow_check(current_process, 1)) {
        *reason = "Internal error during connection authorization check";
        return 0;
    }

    if (current_process->ostack_ptr[-1].type != boolean_type) {
        *reason = "Internal error during connection authorization check";
        return 0;
    }

    if (current_process->ostack_ptr[-1].value.boolean == 0) {
        authorized = 0;
        *reason = "Client is not authorized to connect to server";
    } else {
        authorized = 1;
    }

    current_process->ostack_ptr--;
    return authorized;
}


/*
 * Read the connection prefix and perform handshake.
 */

int
X11_handshake(ee) /* obj, client, psfile */
    register struct execution_environment *ee;
{
    register ClientPtr client;
    char *reason = 0;

    assert(estack_p == X11_handshake);
    assert(estack_cnt == 2);
    assert(estack_ob1.type == obptr_type);
    assert(estack_ob2.type == integer_type);
    assert(estack_ob2.value.integer != ClientAuthorizedState);

    client = (ClientPtr) estack_ob1.value.obptr;

    if (ClientAuthorized(client, &reason)) {
	InitNewClient(client);

        estack_p = X11_exec;
	ee->process_state = runnable_process;
	ee->timeout = FALSE;

	if (client->outfile && (FlushClientOutput(client) < 0)) {
	    if (psio_error(client->outfile) && ee->error_code == no_error_code)
		declare_error(ioerror);
	}

	set_integer_object(&estack_ob2, ClientAuthorizedState);
        JUMP_NEW;
    } else {
	RejectClient(client, reason, ClientSwapped(client));
	if (client->outfile)
	    FlushClientOutput(client);

	FreeClientBuffers(client);

	if (client->input_agent.type == null_type) {
	    /* no input agent to do it for us */
	    CloseDownConnection(client);
	}

        JUMP_OLD;
    }
}



static int
xinterp_prim(ee)
    register struct execution_environment *ee;
{
    struct object *obj;
    ClientPtr client;
    struct corpus *file;
    extern ClientPtr NewClient();

    /* file => - */

    check_ostackunderflow(1);

    obj = &ee->ostack_ptr[-1];

    if ((ee->xcid == 0) || (!is_file_type(obj->type))) {
	declare_error(typecheck);
    }

    /*
     * Clients resources should have been initialized 
     * via xinitclientresources by this point. Test this with an assert.
     * Do the remaining client related initializations.
     * Separating full client initialization from X resource setup
     * will allow x resource database facilities to be accessible from
     * arbitrary PS code.
     */

    assert(ee->xcid > 0 && ee->xcid < MAXCLIENTS);
    client = clients[ee->xcid];
    client->clientXInitDone = TRUE;
    if (entity_addr(client->input_agent) != (ENTITY *) ee) {
	declare_error(invalidaccess);
    }

    file = corpus_of(getref(obj));
    if (file->corpus.file.inbuf == NULL
            || psio_error(file->corpus.file.inbuf)) {
	declare_error(ioerror);
    }

    decref(ee->psstdout);
    assign_ref(ee->psstdout, stdout_file);
    incref(ee->psstdout);

    decref(ee->psstderr);
    assign_ref(ee->psstderr, stderr_file);
    incref(ee->psstderr);

    client->infile = file->corpus.file.inbuf;
    client->outfile = file->corpus.file.outbuf;
    client->connection = getref(obj);

    estack_p = X11_handshake;
    estack_cnt = 2;
    set_typed_object(&estack_ob1, obptr_type);
    estack_ob1.value.obptr = (void *) client;
    set_integer_object(&estack_ob2, NewClientState);

    ee->events_awaken_me = TRUE;

    adj_ostack(-1);
    JUMP_NEW;
}


static int
xnoop_prim(ee)
    register struct execution_environment *ee;
{
    JUMP_OLD;
}


static int
writeXevent_prim(ee)
    register struct execution_environment *ee;
{
    register enum error_type err;
    struct corpus *event;

    check_ostackunderflow(1);
    if (ee->ostack_ptr[-1].type != event_type) {
	declare_error(typecheck);
    }
    if (!ee->xcid) {
	declare_error(invalidaccess);
    }

    event = corpus_of(ee->ostack_ptr[-1]);

    err = writeXevent(ee, event);
    if (err != no_error_code) {
        handle_error(ee, err);
        JUMP_NEW;
    }
    FlushClientOutput(clients[ee->xcid]);

    object_decref(&ee->ostack_ptr[-1]);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
xkillclient_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *xid;

    /* xid => - */

    check_ostackunderflow(1);

    xid = &ee->ostack_ptr[-1];

    if (xid->type != integer_type) {
	declare_error(typecheck);
    }

    adj_ostack(-1);

    /* NOTE: might move stacks */

    (void) do_ProcKillClient((XID) xid->value.integer);
    JUMP_OLD;
}


void
init_Xinterp ()
{
    extern void init_keypairs();
    char *reqs;

    if (reqs = (char *)getenv("XGRANULARITY"))
	max_requests = atoi(reqs);
    if (max_requests <= 0)
	max_requests = 100;

    define_X_operator("xinterp",        xinterp_prim);     /* done */
    define_X_operator("xnoop",          xnoop_prim);       /* done */
    define_X_operator("Xclosedown",     Xclosedown_prim);  /* done */
    define_X_operator("xkillclient",    xkillclient_prim); /* done */
    define_X_operator("writeXevent",    writeXevent_prim); /* done */

    define_X_operator(".X11_exec",      X11_exec);         /* done */
    define_X_operator(".X11_handshake", X11_handshake);    /* done */

    init_keypairs();
}
