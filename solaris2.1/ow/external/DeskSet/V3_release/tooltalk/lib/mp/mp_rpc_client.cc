/*
 *
 * mp_rpc_client.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include "tt_options.h"
#include <mp/mp_rpc.h>
#include <util/tt_host.h>
#include <signal.h>
#include <sysent.h>
#include <X11/Xlib.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <memory.h>
#if defined(OPT_TLI) && !defined(SVR4)
#include <util/tt_rpc_bandaid.h>
#endif /* OPT_TLI */

#if defined(sgi)
/* SGI's FD_ZERO macro uses bzero() without declaring it. */
#include <CC/libc.h>
#endif	
#include <sys/resource.h>
#include <util/tt_global_env.h>
#include <mp/mp_rpc_fns.h>

#ifdef SVR4
extern "C" { int select(int, fd_set *, fd_set *, fd_set *, timeval *); }
#endif

/* 
 * Constructs an rpc client. 
 */
_Tt_rpc_client::
_Tt_rpc_client(int conn_socket)
{
	_socket = conn_socket;
	_client = (CLIENT *)0;
}


/* 
 * Destroys an rpc client (breaks off connections)
 */
_Tt_rpc_client::
~_Tt_rpc_client()
{
	if (_client != (CLIENT *)0) {
		clnt_destroy(_client);
	}
	_host = (_Tt_host *)0;
}


/* 
 * Returns the socket associated with an rpc client. --> it would be
 * nice to use this socket rather than open up a new one when signalling
 * procids.   
 */
int _Tt_rpc_client::
socket()
{
	return(_socket);
}

/* 
 * create client connection to host,program,version
 */
int _Tt_rpc_client::
init(_Tt_host_ptr &host, int program, int version,
     uid_t servuid, _Tt_auth_level auth)
{
	_maxfds = _tt_global->maxfds();
	if (! _maxfds) {
		return(0);
	}

	int		optval;

	optval = (_socket == RPC_ANYSOCK);
	_auth_level = auth;
	_host = host;
	_program = program;
	_version = version;
	_server_uid = servuid;
	if (_client != (CLIENT *)0) {
		if (auth == _TT_AUTH_UNIX || auth == _TT_AUTH_XAUTH) {
			auth_destroy(_client->cl_auth);
		}
		clnt_destroy(_client);
	}
#if defined(OPT_SECURE_RPC)
	if (_auth_level == _TT_AUTH_DES) {
		if (_server_uid == 0) {
			host2netname(_servername, (char *)_host->name(), 0);
		} else {
			user2netname(_servername, _server_uid, 0);
		}
	}
#endif /* OPT_SECURE_RPC */	
#ifndef	OPT_TLI
	_server_addr.sin_family = AF_INET;
	_server_addr.sin_port = (optval) ? 0 : 4000;
	memset(_server_addr.sin_zero, '\0', sizeof(_server_addr.sin_zero));
	_server_addr.sin_addr.s_addr = inet_addr((char *)(_host->stringaddr()));
	if ((_client = clnttcp_create(&_server_addr, _program,
				     _version, &_socket, 4000, 4000))== NULL) {
		return(0);
	}
	if (auth == _TT_AUTH_UNIX || auth == _TT_AUTH_XAUTH) {
		_client->cl_auth = authunix_create_default();
	}
	if (optval) {
		if (setsockopt(_socket, SOL_SOCKET, SO_USELOOPBACK,
			       (char *)&optval, sizeof(int)) == -1) {
			perror("setsockopt1");
		}
		if (setsockopt(_socket, IPPROTO_TCP, TCP_NODELAY,
			       (char *)&optval, sizeof(int)) == -1) {
			perror("TCP_NODELAY option failed");
		}
	}
#else
	if ((_client = clnt_create((char *)_host->name(),
				   _program, _version, "circuit_v")) == NULL) {
/* 
 * 		clnt_pcreateerror("clnt_create");
 */
		return(0);
	}
	if (clnt_control(_client, CLGET_FD, (char *)&optval)) {
		(void)_tt_tli_set_nodelay(optval);
	}
	if (auth == _TT_AUTH_UNIX || auth == _TT_AUTH_XAUTH) {
		_client->cl_auth = authsys_create_default();
	}
#endif				// !OPT_TLI

	return(1);
}


/* 
 * invoke rpc procedure
 */
clnt_stat _Tt_rpc_client::
call(int procnum, xdrproc_t inproc, char *in,
     xdrproc_t outproc, char *out, int timeout)
{
	fd_set		bogus;
	timeval		tmout;
	timeval		total_timeout;
	struct sigaction curr_action;
	int		need2reset_sigpipe = 0;

	if (_client == (CLIENT *)0) {
		return(RPC_CANTSEND);
	}
	total_timeout.tv_sec = ((timeout < 0) ? 0 : timeout);
	total_timeout.tv_usec = 0;
	clnt_control(_client, CLSET_TIMEOUT, &total_timeout);

	switch (_auth_level) {
	      case _TT_AUTH_UNIX:
	      case _TT_AUTH_XAUTH:
		break;
#if defined(OPT_SECURE_RPC)
	      case _TT_AUTH_DES:
#ifdef OPT_TLI
		_client->cl_auth =
		authdes_seccreate(_servername, 60, (char *)_host->name(),
				  (des_block *)0);
#else 
		_client->cl_auth =
		authdes_create(_servername, 60, &_server_addr,
			       (des_block *)0);
#endif /* OPT_TLI */
		break;
#endif /* OPT_SECURE_RPC */		
	      default:
		return(RPC_AUTHERROR);
	}
	
	if (timeout == 0) {
		FD_ZERO(&bogus);
		FD_SET(_socket, &bogus);
		tmout.tv_sec = 0;
		tmout.tv_usec = 0;
		select(_maxfds, &bogus, (fd_set *)0, (fd_set *)0, &tmout);
		if (FD_ISSET(_socket, &bogus)) {
			return(RPC_CANTSEND);
		}
	}

	//
	// tcp write errors (when the rpc_server on the other end dies)
	// cause a SIGPIPE.  We need to make sure the SIGPIPE is caught,
	// or the process dies.
	//
	if (sigaction(SIGPIPE, 0, &curr_action) != 0) {
		perror("sigaction()");
	}
	if ((SIG_PF)curr_action.sa_handler == SIG_DFL) {
		need2reset_sigpipe = 1;
		signal(SIGPIPE, SIG_IGN);
	}

	_clnt_stat = clnt_call(_client, procnum,
			       inproc, in,
			       outproc, out,
			       total_timeout);

	if (need2reset_sigpipe) {
		signal(SIGPIPE, SIG_DFL);
	}

	if (_clnt_stat == RPC_INTR) {
		return(RPC_CANTSEND);
	}
	if (_auth_level == _TT_AUTH_DES) {
		auth_destroy(_client->cl_auth);
	}

	return(_clnt_stat);
}


