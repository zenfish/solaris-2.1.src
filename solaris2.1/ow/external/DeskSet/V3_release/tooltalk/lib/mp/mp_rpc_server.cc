/*
 *
 * mp_rpc_server.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include "tt_options.h"

#include <stdio.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sysent.h>

#include "mp/mp_rpc.h"
#include "util/tt_port.h"

#if !defined(OPT_TLI)
#include <rpc/pmap_clnt.h>
#include <netinet/tcp.h>

#endif /* OPT_TLI */

#ifdef SVR4
extern "C" { int select(int, fd_set *, fd_set *, fd_set *, timeval *); }
#endif

/* 
 * Constructs an rpc server for the given program, version and socket.
 */
_Tt_rpc_server::
_Tt_rpc_server(int program, int version, int Rsocket, _Tt_auth_level auth)
{
	_version = version;
	_socket = Rsocket;
	_program = program;
	_auth_level = auth;
}


/* 
 * Destroys an rpc server. Unsets the program,version mapping in the
 * portmapper. 
 */
_Tt_rpc_server::
~_Tt_rpc_server()
{
#ifndef OPT_TLI	
/* 
 * 	pmap_unset(_program, _version);
 */
#else
	rpcb_unset(_program, _version, (netconfig *)0);
#endif				// OPT_TLI
}


/* 
 * Initializes an rpc server with a service function. If _program is set
 * to -1 then an unused program number is obtained using the gettransient
 * function. If _socket is anything other than RPC_ANYSOCK then it will
 * be used to create the rpc transport using svfd_create and the rpc
 * numbers will not be registered with the portmapper.
 */
int _Tt_rpc_server::
init(void (*service_fn)(svc_req *, SVCXPRT *))
{
	int		gettransient(int,int,int *);
	int		optval;
	int		buffersize;
	char		*bufopt = (char *)0;

	_maxfds = _tt_getdtablesize();

#ifndef OPT_TLI
	int		gettransient(int, int, int *);


	bufopt = getenv("TT_BUFSIZE");
	buffersize = (bufopt != (char *)0) ? atoi(bufopt) : 32000;

	if (_socket != RPC_ANYSOCK) {
		_transp = svcfd_create(_socket, buffersize, buffersize);
		if (_transp == (SVCXPRT *)0) {
			return(0);
		}
		if (!svc_register(_transp, _program, _version,
				  (void (*)(struct svc_req *, SVCXPRT *))service_fn,
				  0)) {
			perror("svc_register?");
			fprintf(stderr,"Can't register rpc service\n");
			return(0);
		}

		return(1);
	}

		
	if (_program == -1) {
		if (! (_program =
		       gettransient(IPPROTO_TCP, _version, &_socket))) {
			return(0);
		}
	} else {
		_socket = socket(AF_INET, SOCK_STREAM, 0);
		if (_socket < 0) {
			perror("_Tt_rpc_server::init");
			return(0);
		}
	}
	optval = 1;
	if (setsockopt(_socket, IPPROTO_TCP, TCP_NODELAY,
		       (char *)&optval, sizeof(int)) == -1) {
		perror("TCP_NODELAY option failed");
	}
	if (setsockopt(_socket, SOL_SOCKET, SO_RCVBUF, (char *)&buffersize,
		       sizeof(int)) == -1) {
		perror("SO_RCVBUF option failed");
	}
	if (setsockopt(_socket, SOL_SOCKET, SO_SNDBUF, (char *)&buffersize,
		       sizeof(int)) == -1) {
		perror("SO_RCVBUF option failed");
	}
	_transp = svctcp_create(_socket, buffersize, buffersize);
	if (_transp == (SVCXPRT *)0) {
		return(0);
	}
	if (!svc_register(_transp, _program,
			  _version,
			  (void (*)(struct svc_req *, SVCXPRT *))service_fn,
			  IPPROTO_TCP) ||
	    !svc_register(_transp, _program, 1,
			  (void (*)(struct svc_req *, SVCXPRT *))service_fn,
			  0)) {
		perror("svc_register?");
		fprintf(stderr,"Can't register rpc service\n");
		return(0);
	}
#else
	netconfig		*nconf;
	void			*handlep;
	t_info			tinfo;
	int			gettransient(int, netconfig *, netbuf *);
	int			fd;

	if ((handlep = setnetconfig()) == (void *)0) {
		fprintf(stderr,"setnetconfig: failed\n");
		return(0);
	}

	// Find a connection-oriented transport.
	while (nconf = getnetconfig(handlep)) {
		if ((nconf->nc_semantics == NC_TPI_COTS) ||
		    (nconf->nc_semantics == NC_TPI_COTS_ORD)) {
			break;
		}
	}

	// If we failed to find a suitable transport, exit.
	if (nconf == (netconfig *)0) {
		endnetconfig(handlep);
		(void)fprintf(stderr,
			      "Couldn't find connection-oriented transport\n");
		return(0);
	}

	fd = t_open(nconf->nc_device, O_RDWR, &tinfo);
	if (fd == -1) {
		endnetconfig(handlep);
		(void)fprintf(stderr,"Couldn't open connection\n");
		return(0);
	}
	// No longer need to try to set NODELAY here as TIRPC does it for us
	// tinfo.tsdu can be negative, but that's not a valid buf size.
	u_int buf_size = 0;
	if (tinfo.tsdu > 0) {
		buf_size = (u_int)tinfo.tsdu;
	}
	_transp = svc_tli_create(fd, nconf, (struct t_bind *)0, buf_size, buf_size);
	if (_transp == (SVCXPRT *)0) {
		(void)t_close(fd);
		fprintf(stderr,"Couldn't create tli transport\n");
		return(0);
	}
	if (_program == -1 &&
	    (! (_program = gettransient(_version, nconf,
					&_transp->xp_ltaddr)))) {
		fprintf(stderr,"gettransient: failed to get a number\n");
		return(0);
	}
	if (!svc_reg(_transp, _program, _version,
		     (void (*)(...))service_fn, nconf)) {
		fprintf(stderr,"svc_reg: failed\n");
		return(0);
	}
	if (!svc_reg(_transp, _program, 1,
		     (void (*)(...))service_fn, nconf)) {
		fprintf(stderr,"svc_reg: failed\n");
		return(0);
	}
	// XXX: it seems to be important (perhaps an rpc bug?) to not
	// call endnetconfig until one is done using nconf.
	(void)endnetconfig(handlep);
#endif				/* OPT_TLI */
	// now figure out what fd the rpc package is using

	for (int i=0; i < _maxfds; i++) {
		if (FD_ISSET(i, &svc_fdset)) {
			_rpc_fd = i;
		}
	}

	return(1);
}


/* 
 * Runs an rpc server. If a non-negative timeout is given then this
 * function will return if the timeout expired before any rpc requests
 * came in. The values returned are: -1 for error, 0 for timeout, 1
 * for when timeout is 0 and an rpc request was serviced.
 */
_Tt_rpcsrv_err _Tt_rpc_server::
run(int timeout, int loop_once, _Tt_int_rec_list_ptr &efds)
{
	fd_set			readfds;
	timeval			tmout;
	int			fd;
	_Tt_rpcsrv_err		status = _TT_RPCSRV_OK;

	tmout.tv_sec = timeout;
	tmout.tv_usec = 0;
	while (1) {
		// Add our fd's to a copy of the rpc fdset.
		readfds = svc_fdset;
		_Tt_int_rec_list_cursor	efds_c(efds);
		while (efds_c.next()) {
			fd = efds_c->val;
			if (fd < 0) {
				continue;
			}
			FD_SET(fd, &readfds);
		}

		switch (select(_maxfds,&readfds,(fd_set *)0,(fd_set *)0,
			       (timeout >= 0) ? &tmout : (timeval *)0)) {
		      case -1:
			return(_TT_RPCSRV_ERR);
		      case 0:
			return(_TT_RPCSRV_TMOUT);
		      default:
			// check for exception fds
			efds_c.reset(efds);
			while (efds_c.next()) {
				fd = efds_c->val;
				if ((fd >= 0) && FD_ISSET(fd, &readfds)) {
					if (fd == 0) {
						efds_c.remove();
						if (status ==
						    _TT_RPCSRV_OK) {
						      status = _TT_RPCSRV_ERR;
						      loop_once = 1;
						}
					} else {
						efds_c->val = (0 - fd);
						status = _TT_RPCSRV_FDERR;
						loop_once = 1;
					}
					//
					// Clear our fd from the fdset
					// so svc_getreqset() won't get
					// confused (bug 2000972).
					FD_CLR(fd, &readfds);
				}
			}
			svc_getreqset(&readfds);
			if (loop_once) {
				return(status);
			}
		}
	}
}


/* 
 * Returns an unused transient program number. Definition taken out of
 * the RPC manual.
 */
#ifdef OPT_TLI
static int
gettransient(int vers, netconfig *nconf, netbuf *address)
#else
static int
gettransient(int proto, int vers, int *sockp)
#endif				/* OPT_TLI */
{
	int			prognum;

#ifndef OPT_TLI
	int			found;
	int			s;
	int			len;
	int			socktype;
	sockaddr_in		addr;
	sockaddr_in		tport;
	sockaddr_in		uport;

	switch (proto) {
	      case IPPROTO_UDP:
		socktype = SOCK_DGRAM;
		break;
	      case IPPROTO_TCP:
		socktype = SOCK_STREAM;
		break;
	      default:
		return(0);
	}
	if (*sockp == RPC_ANYSOCK) {
		if ((s = socket(AF_INET, socktype, 0)) < 0) {
			return(0);
		}
		*sockp = s;
	} else {
		s = *sockp;
	}
	addr.sin_addr.s_addr = 0;
	addr.sin_family = AF_INET;
	addr.sin_port = 0;
	len = sizeof(addr);
	bind(s, (sockaddr *)&addr, len);
	if (getsockname(s, (sockaddr *)&addr, &len) < 0) {
		return(0);
	}

	int optval = 0;
	if (setsockopt(s, SOL_SOCKET, SO_USELOOPBACK,
		       (char *)&optval, sizeof(optval)) == -1) {
	}
#endif				/* !OPT_TLI */


	// Search for a transient rpc number in the range 0x40000000 -
	// 0x5fffffff by starting in the middle of the range searching
	// up and then searching down if that fails. The reason for
	// this is to make it less likely for other programs to grab
	// this transient number (since pmap_getport doesn't complain
	// if you try to grab a number for udp and we have it grabbed
	// for tcp).

	// search up in the range 0x4fffffff - 0x5fffffff
	for (prognum = 0x4fffffff; prognum <= 0x5fffffff; prognum++) {
		/* XXX: pmap_set allows the same prognum for different	*/
		/* protocols so we hack around that by attemptint to	*/
		/* set both tcp and udp. */

#ifndef OPT_TLI
		found = (!pmap_getport(&uport, prognum, vers,
				       IPPROTO_UDP) &&
			 !pmap_getport(&tport, prognum, vers, proto));
		if (found &&
		    (found = pmap_set(prognum,
				      vers,
				      proto,
				      ntohs(addr.sin_port))) &&
		    (vers==1 || (found = pmap_set(prognum,
						  1,
						  proto,
						  ntohs(addr.sin_port))))) {
			return(prognum);
		}
#else
		if (rpcb_set(prognum, vers, nconf, address) &&
		    (vers==1 || rpcb_set(prognum, 1, nconf, address))) {
			return(prognum);
		}
#endif				/* !OPT_TLI */
	}

	// search down in the range 0x4ffffffe - 0x40000000
	for (prognum = 0x4ffffffe; prognum >= 0x40000000; prognum--) {
		/* XXX: pmap_set allows the same prognum for different	*/
		/* protocols so we hack around that by attemptint to	*/
		/* set both tcp and udp. */
#ifndef OPT_TLI
		found = (!pmap_getport(&uport, prognum, vers,
				       IPPROTO_UDP) &&
			 !pmap_getport(&tport, prognum, vers, proto));
		if (found &&
		    (found = pmap_set(prognum,
				      vers,
				      proto,
				      ntohs(addr.sin_port)))) {
			return(prognum);
		}
#else
		if (rpcb_set(prognum, vers, nconf, address)) {
			return(prognum);
		}
#endif				/* !OPT_TLI */
	}

	return(0);
}

