/*
 *
 * mp_socket.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <stdio.h>
#include <util/tt_global_env.h>
#include <util/tt_host.h>
#include <mp/mp_stream_socket.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <osfcn.h>
#include <memory.h>

#if defined(OPT_TLI)
#	include <mp/mp_rpc_fns.h>
	extern int t_errno;
#else
#	include <netinet/tcp.h>
#endif /* OPT_TLI */

#include <sys/time.h>

#if defined(sgi)
/* SGI's FD_ZERO macro uses bzero() without declaring it. */
#include <CC/libc.h>
#endif

#if defined(OPT_TLI)
// these don\'t appear in tiuser.h until mars alpha3.1.1 and even then
// they get them wrong.. bugs 1095467, 1102170     
extern "C" { int t_close(int fildes); }
extern "C" { int t_accept(int fildes, int resfd, t_call *call); }
extern "C" { int t_rcvdis(int fildes, t_discon *discon); }
extern "C" { void t_error(char *); }
extern "C" { int t_open(char *path, int oflag, t_info *info); }
extern "C" { char *t_alloc(int fildes, int struct_type, int fields); }
extern "C" { int t_look(int fildes); }
extern "C" { int  t_listen(int fildes, t_call *call); }
extern "C" { int  t_connect(int fildes,
			    t_call *sndcall,
			    t_call *rcvcall); }
extern "C" { int t_free(char *ptr, int struct_type); }
extern "C" { int t_snd(int  fildes,
		       char  *buf,  unsigned  nbytes,  int flags); }
extern "C" { int t_rcv(int  fildes,
		       char  *buf,  unsigned  nbytes,  int *flags); }
#endif /* OPT_TLI */

#ifdef SVR4
extern "C" { int select(int, fd_set *, fd_set *, fd_set *, timeval *); }
#endif

extern int errno;

/* 
 * Constructs a socket object. Using (char *)0 for host means use the
 * current host. Specifying a portnum of 0 indicates that the first
 * available port number should be chosen.
 */
_Tt_stream_socket::
_Tt_stream_socket()
{
}

_Tt_stream_socket::
_Tt_stream_socket(_Tt_host_ptr &host, int portnum)
{
	_msgsock = -1;
	_host = host;
	_hostaddr.sin_family = AF_INET;
	_hostaddr.sin_addr.s_addr = INADDR_ANY;
	_hostaddr.sin_port = htons(portnum);
}


/* 
 * Closes the connection on the socket.
 */
_Tt_stream_socket::
~_Tt_stream_socket()
{
#ifndef OPT_TLI
	close(_sock);
	close(_msgsock);
#else
	t_close(_sock);
	if (_msgsock != _sock) {
		t_close(_msgsock);
	}
#endif
}

int _Tt_stream_socket::
sock()
{
	return(_sock);
}

/* 
 * Returns the file descriptor associated with a socket.
 */
int _Tt_stream_socket::
fd()
{
	if (_is_source) {
		if ((_msgsock != -1) || (accept() != -1)) {
			return(_msgsock);
		} else {
			return(-1);
		}
	} else {
		return(_sock);
	}
}


/* 
 * Returns the host on which a socket is open.
 */
char * _Tt_stream_socket::
host()
{
	return(_hostname);
}


/* 
 * Returns the external port number attached to a socket.
 */
int _Tt_stream_socket::
port()
{
#ifndef OPT_TLI
	return(_hostaddr.sin_port);
#else
	return(_port);
#endif				// !OPT_TLI
}


/* 
 * Initializes a stream socket. This method must be called before using a
 * socket to receive messages. The method assumes that if hostname is
 * (char *)0 then this is the "from" end of a socket. Otherwise, it is
 * assumed that this is an object which connects to a socket (presumed
 * already open) on the host named in _host.
 */
int _Tt_stream_socket::
init(int init_as_source)
{
	_maxfds = _tt_global->maxfds();
	if (! _maxfds) {
		fprintf(stderr,"Couldn't getrlimit fd resource\n");
		return(0);
	}
	

#ifndef OPT_TLI
	int		len;
	int		optval;
#endif
	_Tt_host	host;

	_is_source = init_as_source;
	if (init_as_source) { /* 'from' end of socket */
#ifndef OPT_TLI
		optval = 1;
		if((_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
			return(0);
		}
		if (setsockopt(_sock, SOL_SOCKET, SO_USELOOPBACK,
			       (char *)&optval, sizeof(int)) == -1) {
			close(_sock);
			return(0);
		}
		if (setsockopt(_sock, IPPROTO_TCP, TCP_NODELAY,
			       (char *)&optval, sizeof(int)) == -1) {
			printf("TCP_NODELAY option failed\n");
		}
		
		if (bind(_sock, (struct sockaddr *)&_hostaddr,
			 sizeof(_hostaddr)) < 0) {
			close(_sock);
			return(0);
		}
		len = sizeof(sockaddr_in);
		if (getsockname(_sock, (sockaddr *)&_hostaddr, &len) < 0) {
			return(0);
		}
		return(listen(_sock,5) == 0);
#else
		struct t_bind			*bind;

		_sock = t_open("/dev/tcp", O_RDWR, (struct t_info *)0);
		if (_sock < 0) {
			t_error("t_open");
			return(0);
		}
		if ((bind = (struct t_bind *)t_alloc(_sock, T_BIND, T_ADDR)) ==
		    (struct t_bind *)0) {
			t_error("t_alloc");
			return(0);
		}
		// XXX: for now we only support random port selection.
		// This means that we always let t_bind choose a
		// suitable port number for us and we ignore the
		// portnum argument given in the constructor for this
		// class. 
		bind->addr.len = 0;
		bind->qlen = 8;
		if (_tt_bind_endpoint(_sock, (char *)bind, (char *)bind) < 0) {
			t_error("t_bind");
			return(0);
		}
		_port = ntohs(((sockaddr_in *)(bind->addr.buf))->sin_port);
		_srequest = (struct t_call *)t_alloc(_sock, T_CALL, T_ADDR);
		if (_srequest == (t_call *)0) {
			t_error("t_alloc");
			return(0);
		}
		(void)_tt_tli_set_nodelay(_sock);
#endif				// !OPT_TLI
	} else { /* 'to' end of socket */
		memcpy((char *)&_hostaddr.sin_addr,
		       (char *)_host->addr(),
		       _host->addr_length());
#ifndef OPT_TLI		
		if ((_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
			return(0);
		}
		// set up socket options to insure that a close will
		// immediately send the message to a socket. This is
		// essential for the use of sockets as signalling 
		// mechanisms.

		if (setsockopt(_sock, IPPROTO_TCP, TCP_NODELAY,
			       (char *)&optval, sizeof(int)) == -1) {
			printf("TCP_NODELAY option failed\n");
		}


		if (setsockopt(_sock, SOL_SOCKET, SO_USELOOPBACK,
			       (char *)&optval, sizeof(int)) == -1) {
			close(_sock);
			return(0);
		}
		if (setsockopt(_sock, SOL_SOCKET, SO_REUSEADDR,
			       (char *)&optval, sizeof(int)) == -1) {
			close(_sock);
			return(0);
		}

#if !defined(sgi)
		// XXX: It's not at all clear that we need to do this
		// anywhere.. default seems to be don't linger anyway.
		if (setsockopt(_sock, SOL_SOCKET, ~SO_LINGER,
			       (char *)&optval, sizeof(int)) == -1) {
			printf("~SO_LINGER option failed\n");
		}
		
#endif /* !sgi */		
		if (connect(_sock,
			    (struct sockaddr *)&_hostaddr,
			    sizeof(_hostaddr)) < 0) {
			close(_sock);
			return(0);
		}
#else
		t_call		*sndcall, *rcvcall;

		if ((_sock = t_open("/dev/tcp", O_RDWR, 0)) < 0) {
			t_error("t_open");
			return(0);
		}
		if (_tt_bind_endpoint(_sock, NULL, NULL) < 0) {
			t_error("t_bind");
			return(0);
		}
		if (! (sndcall = (t_call *)t_alloc(_sock, T_CALL, T_ADDR))) {
			t_error("t_alloc");
			return(0);
		}
		(void)_tt_tli_set_nodelay(_sock);
		sndcall->addr.maxlen = sizeof(_hostaddr);
		sndcall->addr.len = sizeof(_hostaddr);
		sndcall->addr.buf = (char *)&_hostaddr;
		sndcall->opt.len = 0;
		sndcall->udata.len = 0;
		rcvcall = (t_call *)t_alloc(_sock, T_CALL, T_OPT|T_ADDR);
		rcvcall->udata.maxlen = 0;
		if (t_connect(_sock, sndcall, rcvcall) < 0) {
			t_error("t_connect");
			t_free((char *)sndcall, T_CALL);
			t_free((char *)rcvcall, T_CALL);
			t_close(_sock);
			return(0);
		}
		t_free((char *)sndcall, T_CALL);
		t_free((char *)rcvcall, T_CALL);
#endif				// !OPT_TLI

	}

	return(1);
}


/* 
 * Sends a message to a socket. Since the socket object is used by the mp
 * primarily to signal clients, a close is done after the write to insure
 * the message gets flushed out to the receiving socket.
 * 
 * --> It would be extremely helpful if all the really "fatal" cases of
 * failing to write to a socket can be identified since this information
 * could be fed back to the mp server to determine when a process has
 * died or is no longer listening on a socket.
 */
int _Tt_stream_socket::
send(char *msg, int len)
{
	int	rval;

#ifndef OPT_TLI
	if ((rval = ::send(_sock, msg, len, 0)) == len) {
		return(rval);
	} else {
		close(_sock);
		return(0);
	}
#else
	if ((rval = t_snd(_sock, msg, len, 0)) == len) {
		return(rval);
	} else {
		t_close(_sock);
		return(0);
	}
#endif				// !OPT_TLI
}


int _Tt_stream_socket::
accept()
{
	if (_msgsock == -1) {
#ifndef OPT_TLI
		int			addrlen = sizeof(sockaddr_in);
		sockaddr_in		saddr;

		_msgsock = ::accept(_sock, (struct sockaddr *)&saddr, &addrlen);
		if (_msgsock == -1) {
			return(-1);
		}
#else
		struct t_bind			*bind;
		int			rval;

		if (t_listen(_sock, _srequest) < 0) {
			t_error("t_listen");
			return(-1);
		}
		_msgsock = t_open("/dev/tcp", O_RDWR, (struct t_info *)0);
		if (_msgsock < 0) {
			t_error("t_open");
			return(-1);
		}
		(void)_tt_tli_set_nodelay(_msgsock);
		if ((bind = (struct t_bind *)t_alloc(_msgsock, T_BIND, T_ADDR)) ==
		    (struct t_bind *)0) {
			t_error("t_alloc");
			return(0);
		}
		bind->addr.len = 0;
		if (_tt_bind_endpoint(_msgsock, (char *)0, (char *)bind) < 0) {
			t_error("t_bind");
			return(0);
		}
		_srequest->opt.len = 0;
		_srequest->opt.maxlen = 0;
		_srequest->opt.buf = NULL;
		rval = t_accept(_sock, _msgsock, _srequest);
		if (rval == -1) {
			if  (t_errno == TLOOK) {
				if (t_look(_sock) == T_DISCONNECT &&
				    t_rcvdis(_sock,(struct t_discon *)0) < 0) {
					t_error("t_rcvdis");
					return(-1);
				} else {
					return(0);
				}
			} else {
				t_error("t_accept");
				return(-1);
			}
		}
#endif				// !OPT_TLI
	}

	return(_msgsock);
}


/* 
* Receives a message from a socket. This method will block if there is
* no input so if nonblocking is required it should be called only after
* the socket fd has been checked for activity.
* 
* --> sockets can be set to be nonblocking. Should this be the default
* for the sockets the mp opens?
*/
int _Tt_stream_socket::
recv(char *msg, int msglen)
{
	int rval;
	
	if (_msgsock == -1 && accept() == -1) {
		return(-1);
	}
	
#ifndef OPT_TLI
	if ((rval = ::recv(_msgsock, msg, msglen, 0)) < 0) {
		close(_msgsock); 
		return(-1);
	}
#else
	int			flags;
	
	rval = t_rcv(_msgsock, msg, msglen, &flags);
	if (rval == -1) {
		if  (t_errno == TLOOK) {
			if (t_look(_msgsock) == T_DISCONNECT &&
			    t_rcvdis(_msgsock,(struct t_discon *)0) < 0) {
				t_error("t_rcvdis");
				return(-1);
			} else {
				return(0);
			}
		} else {
			t_error("t_rcv");
			return(-1);
		}
	}
#endif				// !OPT_TLI
	msg[rval] = 0;
	return(rval);
}



int _Tt_stream_socket::
read_would_block()
{
	static	fd_set		rfds;
	static	fd_set		wfds;
	static	fd_set		efds;
	static	timeval		tmout;

	FD_ZERO(&rfds);
	FD_ZERO(&wfds);
	FD_ZERO(&efds);
	FD_SET(_msgsock, &rfds);
	FD_SET(_sock, &wfds);
	FD_SET(_sock, &efds);
	tmout.tv_sec = 0;
	tmout.tv_usec = 0;
	select(_maxfds, &rfds, &wfds, &efds, &tmout);
	if (FD_ISSET(_msgsock, &efds)) {
		return(-1);
	} if (FD_ISSET(_msgsock, &rfds)) {
		return(1);
	} else {
		return(0);
	}
}


int _Tt_stream_socket::
write_would_block()
{
	static	fd_set		rfds;
	static	fd_set		wfds;
	static	fd_set		efds;
	static	timeval		tmout;
	static	int		dt = -1;

	FD_ZERO(&rfds);
	FD_ZERO(&wfds);
	FD_ZERO(&efds);
	FD_SET(_sock, &wfds);
	FD_SET(_sock, &efds);
	FD_SET(_sock, &rfds);
	tmout.tv_sec = 0;
	tmout.tv_usec = 0;
	select(_maxfds, &rfds, &wfds, &efds, &tmout);
	if (FD_ISSET(_sock, &efds) || FD_ISSET(_sock, &rfds)) {
		return(-1);
	} else if (FD_ISSET(_sock, &wfds)) {
		return(1);
	} else {
		return(0);
	}
}
