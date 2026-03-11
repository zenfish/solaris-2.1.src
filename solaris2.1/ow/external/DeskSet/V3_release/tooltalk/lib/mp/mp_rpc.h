/*
 *
 * mp_rpc.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Implementation of _Tt_rpc_server which represents a provider of an
 * RPC service and _Tt_rpc_client which represents the corresponding
 * RPC client.
 */
#ifndef _TT_MP_RPC
#define _TT_MP_RPC
#include <tt_options.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>

#if defined(OPT_TLI)
#	include <netconfig.h>
#else
#	include <sys/socket.h>
#	include <netinet/in.h>
#endif /* OPT_TLI */

#include <sys/types.h>
#include <util/tt_object.h>
#include <util/tt_ptr.h>
#include <util/tt_int_rec.h>
#include <mp/mp_rpc_fns.h>
#include <util/tt_host_utils.h>

enum _Tt_rpcsrv_err {
	_TT_RPCSRV_OK,
	_TT_RPCSRV_ERR,
	_TT_RPCSRV_TMOUT,
	_TT_RPCSRV_FDERR
};

enum _Tt_auth_level {
	_TT_AUTH_UNIX	= 0,	/* Unix "authentication" (default) */
	_TT_AUTH_XAUTH	= 1,	/* MIT_MAGIC_COOKIE_1 (X11 only)   */
	_TT_AUTH_DES	= 2	/* Secure RPC (DES encryption)	   */
};

#if defined(OPT_TLI)
	extern "C" { int t_open(char *, int, t_info *); }
	extern "C" { int t_close(int); }
#endif /* OPT_TLI */

class _Tt_rpc_server : public _Tt_object {
      public:
	_Tt_rpc_server() {};
	_Tt_rpc_server(int program,
		       int version,
		       int Rsocket = RPC_ANYSOCK,
		       _Tt_auth_level auth = _TT_AUTH_UNIX);
	virtual ~_Tt_rpc_server();
	int			init(void (*service_fn)(svc_req *, SVCXPRT *));
	_Tt_rpcsrv_err		run(int timeout, int loop_once,
				    _Tt_int_rec_list_ptr &efds);
	int			program() { return _program; };
	int			version() { return _version; };
      private:
	_Tt_auth_level		_auth_level;
	int			_maxfds;
	int			_program;
	int			_version;
	int			_socket;
	int			_rpc_fd;
	SVCXPRT			*_transp;
};

class _Tt_rpc_client : public _Tt_object {
      public:
	_Tt_rpc_client(int conn_socket = RPC_ANYSOCK);
	virtual ~_Tt_rpc_client();
	// create client connection to host,program,version
	int			init(_Tt_host_ptr &host,
				     int program, int version,
				     uid_t servuid,
				     _Tt_auth_level auth = _TT_AUTH_UNIX);
	int			socket();
	// invoke rpc procedure
	clnt_stat		call(int procnum,
				     xdrproc_t inproc,
				     char *in,
				     xdrproc_t outproc,
				     char *out,
				     int timeout);
	CLIENT			*rpc_handle() { return _client; };
      private:
	_Tt_host_ptr		_host;
	int			_program;
	int			_version;
	int			_socket;
	uid_t			_server_uid;
	_Tt_auth_level		_auth_level;
	char			_servername[MAXNETNAMELEN];
	CLIENT			*_client;
	clnt_stat		_clnt_stat;
	int			_maxfds;
#if defined(OPT_TLI)
	int			_server_addr;
#else
	sockaddr_in		_server_addr;
#endif /* OPT_TLI */
};

#endif				/* _TT_MP_RPC */
