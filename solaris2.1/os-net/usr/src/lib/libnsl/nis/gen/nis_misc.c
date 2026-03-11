/*
 *	nis_misc.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nis_misc.c	1.6	92/07/14 SMI"

/*
 * nis_misc.c
 *
 * This module contains miscellaneous library functions.
 */

#include <string.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>
#include "nis_clnt.h"
#include "nis_local.h"

/*
 * __nis_pingproc()
 *
 * This internal function will send a "batch" ping to a remote server.
 * It doesn't bother to see if there are any results since the ping
 * is defined to be unreliable.
 */
void
__nis_pingproc(srv, name, mtime)
	nis_server	*srv;	/* Server to talk to 		*/
	nis_name	name;	/* Directory that changed 	*/
	u_long		mtime;	/* When it changed		*/
{
	CLIENT		*clnt;
	ping_args	args;
	struct timeval	tv;

	clnt = nis_make_rpchandle(srv, 0, NIS_PROG, NIS_VERSION, ZMH_DG, 0, 0);
	if (! clnt)
		return;

	tv.tv_sec = NIS_PINGTIMEOUT;
	tv.tv_usec = 0;
	args.dir = name;
	args.stamp = mtime;
	(void) clnt_call(clnt, NIS_PING, xdr_ping_args, (char *) &args,
			xdr_void, 0, tv);
	clnt_destroy(clnt);
	return;
}

/*
 * nis_ping(name);
 *
 * This function is used to ping all of the server that serve a given directory.
 * the point of the ping is to inform them that something has changed in the
 * directory and they should go off and find what it is. Note we avoid pinging
 * server[0] because this is the master server. If it doesn't know that
 * something changed then we are in trouble! The object parameter is
 * optional for clients (REQUIRED FOR SERVERS) this is the object
 * describing the directory.
 */
void
nis_ping(name, mtime, obj)
	nis_name	name;
	u_long		mtime;
	nis_object	*obj;
{
	nis_server	**srvs;
	nis_server	*s, *list;
	int		i, ns;

	if (obj) {
		list = obj->DI_data.do_servers.do_servers_val;
		ns = obj->DI_data.do_servers.do_servers_len;
		for (i = 1, s = &(list[1]); i < ns; i++, s = &(list[i]))
			__nis_pingproc(s, name, mtime);
	} else {
		srvs = nis_getservlist(name);
		if (! srvs)
			return;
		/* NB: start at 1 'cuz srv[0] == MASTER */
		for (i = 1, s = srvs[1]; s; i++, s = srvs[i])
			__nis_pingproc(s, name, mtime);
		nis_freeservlist(srvs);
	}
	return;
}

/*
 * nis_dumplog(host, name, time)
 *
 * This function will dump log entries from the indicated host to the
 * caller. It is used by the replica servers to get the updates that have
 * occurred on a directory since the indicated time.
 */

log_result *
nis_dumplog(host, name, dtime)
	nis_server	*host;	/* Server to talk to		*/
	nis_name	name;	/* Directory name to dump.	*/
	u_long		dtime;	/* Last _valid_ timestamp.	*/
{
	CLIENT			*clnt;
	dump_args		da;
	static log_result	result;
	struct timeval		tv;
	enum clnt_stat		stat;

	memset((char *)&result, 0, sizeof (result));
	memset((char *)&da, 0, sizeof (da));
	da.da_dir = name;
	da.da_time = dtime;
	clnt = nis_make_rpchandle(host, 0, NIS_PROG, NIS_VERSION,
				ZMH_VC+ZMH_AUTH, 0, 0);
	if (! clnt) {
		result.lr_status = NIS_NAMEUNREACHABLE;
		return (&result);
	}
	tv.tv_sec = NIS_DUMPTIMEOUT;
	tv.tv_usec = 0;
	stat = clnt_call(clnt, NIS_DUMPLOG,
			xdr_dump_args, (char *) &da,
			xdr_log_result, (char *) &result, tv);
	auth_destroy(clnt->cl_auth);
	clnt_destroy(clnt);
	if (stat != RPC_SUCCESS)
		result.lr_status = NIS_RPCERROR;
	
	return (&result);
}

/*
 * nis_dump(host, name, cback)
 *
 * This function will dump an entire directory from the indicated host.
 * It uses a callback function to minimize the memory requirements on
 * the client and server.
 */

log_result *
nis_dump(host, name, cback)
	nis_server	*host;	/* Server to talk to		*/
	nis_name	name;	/* Directory name to dump.	*/
	int		(*cback)(); /* Callback function	*/
{
	CLIENT			*clnt;
	dump_args		da;
	static log_result	result;
	struct timeval		tv;
	enum clnt_stat		stat;
	int			err;

	memset((char *)&result, 0, sizeof (result));
	memset((char *)&da, 0, sizeof (da));
	clnt = nis_make_rpchandle(host, 0, NIS_PROG, NIS_VERSION,
				ZMH_VC+ZMH_AUTH, 0, 0);
	if (!clnt) {
		result.lr_status = NIS_NAMEUNREACHABLE;
		return (&result);
	}
	da.da_dir = name;
	da.da_time = 0;
	da.da_cbhost.da_cbhost_len = 1;
	da.da_cbhost.da_cbhost_val = __nis_init_callback(clnt, cback, NULL);
	if (! da.da_cbhost.da_cbhost_val) {
		result.lr_status = NIS_CBERROR;
		auth_destroy(clnt->cl_auth);
		clnt_destroy(clnt);
		return (&result);
	}

	tv.tv_sec = NIS_DUMPTIMEOUT;
	tv.tv_usec = 0;
	stat = clnt_call(clnt, NIS_DUMP, xdr_dump_args, (char *) &da,
			xdr_log_result, (char *) &result, tv);
	if (stat != RPC_SUCCESS) {
		result.lr_status = NIS_RPCERROR;
	} else if (result.lr_status == NIS_CBRESULTS) {
		err = __nis_run_callback(&(result.lr_cookie),
					NIS_CALLBACK, 0, clnt);
		if (err < 0)
			result.lr_status = NIS_CBERROR;
	}
	auth_destroy(clnt->cl_auth);
	clnt_destroy(clnt);
	return (&result);
}
