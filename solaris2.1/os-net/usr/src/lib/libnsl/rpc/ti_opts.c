/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */

#include <stdio.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <tiuser.h>
#include <rpc/rpc.h>
#include <sys/ticlts.h>
#include <sys/ticots.h>
#include <sys/ticotsord.h>
#include <sys/syslog.h>

static const char __rpc_neg_uid_str[] =
	"rpc_negotiate_uid (%s): t_error %d err %d";
static const char __t_get_str[] = "t_getinfo";

/*
 * This routine is typically called on the server side if the server
 * wants to know the caller uid.  Called typically by rpcbind.  It
 * depends upon the t_optmgmt to return the uid value.
 */
int
__rpc_negotiate_uid(fd)
	int fd;
{
	struct t_optmgmt options;
	struct t_info	tinfo;

	trace2(TR___rpc_negotiate_uid, 0, fd);
	if (t_getinfo(fd, &tinfo) == -1) {
		extern int t_errno, errno;

		syslog(LOG_ERR, __rpc_neg_uid_str, __t_get_str, t_errno, errno);
		trace2(TR___rpc_negotiate_uid, 1, fd);
		return (-1);
	}
	switch ((int) tinfo.servtype) {
	case T_COTS: {
		struct {
			struct tco_opt_hdr	uid_hdr;
			struct tco_opt_setid	uid_opt;
		} send_in;

		send_in.uid_hdr.hdr_thisopt_off = sizeof (struct tco_opt_hdr);
		send_in.uid_hdr.hdr_nexthdr_off = TCO_OPT_NOHDR;
		send_in.uid_opt.setid_type = TCO_OPT_SETID;
		send_in.uid_opt.setid_flg = TCO_IDFLG_UID;
		options.opt.maxlen = sizeof (send_in);
		options.opt.len = sizeof (send_in);
		options.opt.buf = (char *) &send_in;
		send_in.uid_hdr.hdr_thisopt_off = sizeof (struct tco_opt_hdr);
		send_in.uid_hdr.hdr_nexthdr_off = TCO_OPT_NOHDR;
		send_in.uid_opt.setid_type = TCO_OPT_SETID;
		send_in.uid_opt.setid_flg = TCO_IDFLG_UID;
		options.opt.maxlen = sizeof (send_in);
		options.opt.len = sizeof (send_in);
		options.opt.buf = (char *) &send_in;
	}
		break;

	case T_COTS_ORD: {
		struct {
			struct tcoo_opt_hdr	uid_hdr;
			struct tcoo_opt_setid	uid_opt;
		} send_in;

		send_in.uid_hdr.hdr_thisopt_off = sizeof (struct tcoo_opt_hdr);
		send_in.uid_hdr.hdr_nexthdr_off = TCOO_OPT_NOHDR;
		send_in.uid_opt.setid_type = TCOO_OPT_SETID;
		send_in.uid_opt.setid_flg = TCOO_IDFLG_UID;
		options.opt.maxlen = sizeof (send_in);
		options.opt.len = sizeof (send_in);
		options.opt.buf = (char *) &send_in;
		send_in.uid_hdr.hdr_thisopt_off = sizeof (struct tcoo_opt_hdr);
		send_in.uid_hdr.hdr_nexthdr_off = TCOO_OPT_NOHDR;
		send_in.uid_opt.setid_type = TCOO_OPT_SETID;
		send_in.uid_opt.setid_flg = TCOO_IDFLG_UID;
		options.opt.maxlen = sizeof (send_in);
		options.opt.len = sizeof (send_in);
		options.opt.buf = (char *) &send_in;
	}
		break;

	case T_CLTS: {
		struct {
			struct tcl_opt_hdr	uid_hdr;
			struct tcl_opt_setid	uid_opt;
		} send_in;

		send_in.uid_hdr.hdr_thisopt_off = sizeof (struct tcl_opt_hdr);
		send_in.uid_hdr.hdr_nexthdr_off = TCL_OPT_NOHDR;
		send_in.uid_opt.setid_type = TCL_OPT_SETID;
		send_in.uid_opt.setid_flg = TCL_IDFLG_UID;
		options.opt.maxlen = sizeof (send_in);
		options.opt.len = sizeof (send_in);
		options.opt.buf = (char *) &send_in;
		send_in.uid_hdr.hdr_thisopt_off = sizeof (struct tcl_opt_hdr);
		send_in.uid_hdr.hdr_nexthdr_off = TCL_OPT_NOHDR;
		send_in.uid_opt.setid_type = TCL_OPT_SETID;
		send_in.uid_opt.setid_flg = TCL_IDFLG_UID;
		options.opt.maxlen = sizeof (send_in);
		options.opt.len = sizeof (send_in);
		options.opt.buf = (char *) &send_in;
	}
		break;
	}

	options.flags = T_NEGOTIATE;
	if (t_optmgmt(fd, &options, &options) == -1) {
		extern int t_errno, errno;
			syslog(LOG_ERR, __rpc_neg_uid_str,
				"t_optmgmt", t_errno, errno);
		trace2(TR___rpc_negotiate_uid, 1, fd);
		return (-1);
	}

	trace2(TR___rpc_negotiate_uid, 1, fd);
	return (0);
}

/*
 * This returns the uid of the caller.  It assumes that the optbuf information
 * is stored at xprt->xp_p2.
 */
int
__rpc_get_local_uid(trans, uid_out)
	SVCXPRT *trans;
	uid_t *uid_out;
{
	struct netbuf *abuf;
	struct t_info tinfo;

	trace1(TR___rpc_get_local_uid, 0);
	abuf = (struct netbuf *) trans->xp_p2;
	if (abuf == (struct netbuf *) 0) {
#ifdef RPC_DEBUG
		syslog(LOG_ERR, "rpc_get_local_uid:  null xp_p2");
#endif
		trace1(TR___rpc_get_local_uid, 1);
		return (-1);
	}

	if (t_getinfo(trans->xp_fd, &tinfo) == -1) {
		extern int t_errno, errno;

		syslog(LOG_ERR, __rpc_neg_uid_str, __t_get_str, t_errno, errno);
		trace1(TR___rpc_get_local_uid, 1);
		return (-1);
	}

	switch ((int) tinfo.servtype) {
	case T_COTS: {
		struct myopts {
			struct tco_opt_hdr uid_hdr;
			struct tco_opt_uid uid_opt;
		}  *opt_out;

		if (abuf->len != sizeof (*opt_out)) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
			"rpc_get_local_uid (T_COTS): len %d is wrong, want %d",
				abuf->len, sizeof (*opt_out));
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		if (abuf->buf == 0) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
			"rpc_get_local_uid (T_COTS): null data");
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		opt_out = (struct myopts *) abuf->buf;
		if (opt_out->uid_opt.uid_type != TCO_OPT_UID) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
			"rpc_get_local_uid (T_COTS): type %d is wrong, want %d",
				opt_out->uid_opt.uid_type, TCO_OPT_UID);
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		*uid_out = opt_out->uid_opt.uid_val;
	}
		break;

	case T_COTS_ORD: {
		struct myopts {
			struct tcoo_opt_hdr uid_hdr;
			struct tcoo_opt_uid uid_opt;
		}  *opt_out;

		if (abuf->len != sizeof (*opt_out)) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
		"rpc_get_local_uid (T_COTS_ORD): len %d is wrong, want %d",
				abuf->len, sizeof (*opt_out));
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		if (abuf->buf == 0) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
			"rpc_get_local_uid (T_COTS_ORD): null data");
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		opt_out = (struct myopts *) abuf->buf;
		if (opt_out->uid_opt.uid_type != TCOO_OPT_UID) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
		"rpc_get_local_uid (T_COTS_ORD):  type %d is wrong, want %d",
				opt_out->uid_opt.uid_type, TCOO_OPT_UID);
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		*uid_out = opt_out->uid_opt.uid_val;
	}
		break;

	case T_CLTS: {
		struct myopts {
			struct tcl_opt_hdr uid_hdr;
			struct tcl_opt_uid uid_opt;
		}  *opt_out;

		if (abuf->len != sizeof (*opt_out)) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
			"rpc_get_local_uid (T_CLTS): len %d is wrong, want %d",
				abuf->len, sizeof (*opt_out));
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		if (abuf->buf == 0) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
				"rpc_get_local_uid (T_CLTS): null data");
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		opt_out = (struct myopts *) abuf->buf;
		if (opt_out->uid_opt.uid_type != TCL_OPT_UID) {
#ifdef RPC_DEBUG
			syslog(LOG_ERR,
			"rpc_get_local_uid (T_CLTS): type %d is wrong, want %d",
				opt_out->uid_opt.uid_type, TCL_OPT_UID);
#endif
			trace1(TR___rpc_get_local_uid, 1);
			return (-1);
		}
		*uid_out = opt_out->uid_opt.uid_val;
	}
		break;
	}

	trace1(TR___rpc_get_local_uid, 1);
	return (0);
}
