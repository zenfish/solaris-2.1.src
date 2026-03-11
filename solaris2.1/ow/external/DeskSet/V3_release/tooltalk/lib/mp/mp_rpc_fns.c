/*
 *
 * mp_rpc_fns.c
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <tt_options.h>
#include <rpc/rpc.h>

#ifdef OPT_TLI

#include <sys/types.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <tiuser.h>
#include <sys/socket.h>

int
_tt_tli_set_nodelay(int fd)
{
	struct t_optmgmt *options;
	struct sochdr {
		struct opthdr opthdr;
		long value;
	} sochdr;

	options = (struct t_optmgmt *)t_alloc(fd, T_OPTMGMT, 0);
	if (options == (struct t_optmgmt *)0) {
		return (0);
	}
	sochdr.opthdr.level = IPPROTO_TCP;
	sochdr.opthdr.name = TCP_NODELAY;
	sochdr.opthdr.len = 4;
	sochdr.value = 1;
	options->opt.maxlen = sizeof(sochdr);
	options->opt.len = sizeof(sochdr);
	options->opt.buf =  (char *) &sochdr;
	options->flags = T_NEGOTIATE;
	if (t_optmgmt(fd, options, options) == -1) {
		/*
		 * maybe shouldn't quit  if some transports just let you
		 * broadcast
		 */
		t_error("t_optmgmt");
		return(0);
	}
	options->opt.buf = 0;
	(void) t_free((char *)options, T_OPTMGMT);
	return(1);
}


int
_tt_bind_endpoint(fd, s, r)
     int fd;
     char *s;
     char *r;
{
	return(t_bind(fd, (struct t_bind *)s, (struct t_bind *)r));
}
#endif				/* OPT_TLI */

void
_tt_svc_freeargs(transp, inproc, in)
     SVCXPRT	*transp;
     xdrproc_t	inproc;
     char	*in;
{
	svc_freeargs(transp, inproc, in);
}

int
_tt_svc_getargs(transp, inproc, in)
     SVCXPRT	*transp;
     xdrproc_t	inproc;
     char	*in;
{
	return(svc_getargs(transp, inproc, in));
}
