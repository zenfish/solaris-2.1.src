/*	@(#)nfs_dump.c 1.12 89/08/31 SMI	*/

/*
 * Copyright (c) 1986 by Sun Microsystems, Inc.
 */

/*
 * Dump memory to NFS swap file after a panic.
 * We have no timeouts, context switches, etc.
 */
#include <rpc/types.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/vnode.h>
#include <sys/bootconf.h>
#include <nfs/nfs.h>
#include <rpc/auth.h>
#include <rpc/xdr.h>
#include <rpc/rpc_msg.h>
#include <rpc/clnt.h>
#include <netinet/in.h>
#include <sys/tiuser.h>
#include <nfs/nfs_clnt.h>
#include <sys/t_kuser.h>
#include <sys/file.h>
#include <sys/netconfig.h>
#include <sys/utsname.h>
#include <sys/sysmacros.h>
#include <sys/thread.h>
#include <sys/cred.h>
#include <sys/strsubr.h>
#include <nfs/rnode.h>
#include <sys/cmn_err.h>
#include <sys/systm.h>

#define	TIMEOUT		(2 * HZ)
#define	RETRIES		(5)
#define	PANIC_TIMEOUT	(TIMEOUT * RETRIES * 2)
#define	HDR_SIZE	(256)

/*
 * the following are filled in by config_nfsswap at boot time.
 */
struct knetconfig	nfsdump_cf;
struct netbuf		nfsdump_addr;
fhandle_t		nfsdump_fhandle;
int			nfsdump_maxcount;

extern int	bindresvport(register TIUSER *);
extern void	delay(long);
extern void	xdrmblk_init(register XDR *, register mblk_t *, enum xdr_op);
extern void	_seterr_reply(register struct rpc_msg *,
				register struct rpc_err *);
extern bool_t	xdr_opaque_auth(register XDR *, register struct opaque_auth *);
extern size_t	strlen(const char *);
extern void	bcopy(caddr_t, caddr_t, size_t);
extern void	xdrmem_create(register XDR *, caddr_t, u_int, enum xdr_op);
extern void	panic_hook();

/*
 * nonzero dumplog enables nd_log messages
 */
int 		dumplog;

int		nfs_dump(vnode_t *, caddr_t, int, int);
static void	nd_empty_func(void);
static void	nd_log(char *);
static void	nd_whirlygig(void);
static int	nd_init(vnode_t *, TIUSER **);
static int	nd_poll(TIUSER *, int, int *);
static int	nd_send_data(TIUSER *, caddr_t, int, XDR *, u_long *);
static int	nd_get_reply(TIUSER *, XDR *, u_long, int *);
static int	nd_auth_marshall(XDR *);


int
nfs_dump(vnode_t *dumpvp, caddr_t addr, int bn, int count)
{
	extern int	panic_timeout;
	static TIUSER	*tiptr;
	XDR		xdrs;
	int		reply;
	int		badmsg;
	u_long		call_xid;
	int		retry = 0;
	int		error;

	ASSERT(count == ctod(1));

	nd_log("nfs_dump entered\n");

	nd_whirlygig();

	if (error = nd_init(dumpvp, &tiptr))
		return (error);

	panic_timeout = PANIC_TIMEOUT;

	do {

		error = nd_send_data(tiptr, addr, dbtob(bn), &xdrs, &call_xid);
		if (error)
			return (error);

		do {
			if (error = nd_poll(tiptr, retry, &reply))
				return (error);

			if (!reply) {
				retry++;
				break;
			}
			retry = 0;

			error = nd_get_reply(tiptr, &xdrs, call_xid, &badmsg);
			if (error)
				return (error);

		} while (badmsg);

	} while (retry);

	return (0);
}

static int
nd_init(vnode_t *dumpvp, TIUSER **tiptr)
{
	int 		error;

	if (*tiptr)
		return (0);

	/*
	 * If dump info hasn't yet been initialized (because dump
	 * device was chosen at user-level, rather than at boot time
	 * in nfs_swapvp) fill it in now.
	 */
	if (nfsdump_maxcount == 0) {
		nfsdump_maxcount = dbtob(dumpfile.bo_size);
		nfsdump_fhandle = VTOR(dumpvp)->r_fh;
		nfsdump_addr = VTOMI(dumpvp)->mi_addr;
		nfsdump_cf = *(VTOMI(dumpvp)->mi_knetconfig);
	}

	nd_log("nfs_dump: calling t_kopen\n");

	if (error = t_kopen(NULL, nfsdump_cf.knc_rdev,
			FREAD|FWRITE|FNDELAY, tiptr, CRED())) {
		printf("\nnfsdump: t_kopen returned error %d\n", error);
		return (EIO);
	}

	if (!strcmp(nfsdump_cf.knc_protofmly, NC_INET)) {
		nd_log("nfs_dump: calling bindresvport\n");
		if (error = bindresvport(*tiptr)) {
			printf("\nnfsdump: bindresvport failed\n");
			return (EIO);
		}
	} else {
		nd_log("nfs_dump: calling t_kbind\n");
		if ((error = t_kbind(*tiptr, NULL, NULL)) != 0) {
			printf("\nnfsdump: error %d from t_kbind\n", error);
			return (EIO);
		}
	}
	return (0);
}

static int
nd_send_data(TIUSER *tiptr, caddr_t addr, int offset, XDR *xdrp, u_long *xidp)
{
	static frtn_t			frtn;
	static struct rpc_msg		call_msg;
	static uchar_t			header[HDR_SIZE];
	static struct t_kunitdata	sudata;
	static int			procnum = RFS_WRITE;
	static uchar_t			*dumpbuf;
	mblk_t				*mblk_p;
	int				error;
	int				tsize = ctob(1);

	if (!dumpbuf) {

		call_msg.rm_direction = CALL;
		call_msg.rm_call.cb_rpcvers = RPC_MSG_VERSION;
		call_msg.rm_call.cb_prog = NFS_PROGRAM;
		call_msg.rm_call.cb_vers = NFS_VERSION;

		frtn.free_func = nd_empty_func;
		frtn.free_arg = (char *)NULL;

		if (!(dumpbuf = kmem_alloc(ctob(1), KM_NOSLEEP))) {
			printf("\nnfsdump: cannot allocate dump buffer\n");
			return (ENOMEM);
		}
	}

	nd_log("nfs_dump: calling esballoc for header\n");

	if (!(mblk_p = esballoc(header, HDR_SIZE, BPRI_HI, &frtn))) {
		printf("\nnfs_dump: out of mblks\n");
		return (ENOBUFS);
	}

	xdrmem_create(xdrp, (caddr_t)header, HDR_SIZE, XDR_ENCODE);

	call_msg.rm_xid = alloc_xid();
	*xidp = call_msg.rm_xid;

	if (!xdr_callhdr(xdrp, &call_msg)) {
		printf("\nnfsdump: cannot serialize header\n");
		return (EIO);
	}

	if (nfsdump_maxcount) {
		/*
		 * Do not extend the dump file if it is also
		 * the swap file.
		 */
		if (offset >= nfsdump_maxcount) {
			printf("\nnfsdump: end of file\n");
			return (EIO);
		}
		if (offset + tsize > nfsdump_maxcount)
			tsize = nfsdump_maxcount - offset;
	}
	if (!XDR_PUTLONG(xdrp, (long *)&procnum) ||
	    !nd_auth_marshall(xdrp) ||
	    !xdr_fhandle(xdrp, &nfsdump_fhandle) ||
		/*
		 *  Following four values are:
		 *	beginoffset
		 *	offset
		 *	length
		 *	bytes array length
		 */
	    !XDR_PUTLONG(xdrp, (long *)&offset) ||
	    !XDR_PUTLONG(xdrp, (long *)&offset) ||
	    !XDR_PUTLONG(xdrp, (long *)&tsize) ||
	    !XDR_PUTLONG(xdrp, (long *)&tsize)) {
		printf("\nnfsdump: serialization failed\n");
		return (EIO);
	}

	bcopy(addr, (caddr_t)dumpbuf, tsize);

	mblk_p->b_wptr += (int)XDR_GETPOS(xdrp);

	mblk_p->b_cont = esballoc((uchar_t *)dumpbuf, ctob(1), BPRI_HI, &frtn);

	if (!mblk_p->b_cont) {
		printf("\nnfsdump: out of mblks\n");
		return (ENOBUFS);
	}
	mblk_p->b_cont->b_wptr += ctob(1);

	sudata.addr = nfsdump_addr;		/* structure copy */
	sudata.udata.buf = (char *)NULL;
	sudata.udata.maxlen = 0;
	sudata.udata.len = 1;			/* needed for t_ksndudata */
	sudata.udata.udata_mp = mblk_p;

	nd_log("nfs_dump: calling t_ksndudata\n");

	if (error = t_ksndudata(tiptr, &sudata, (frtn_t *)NULL)) {
		printf("\nnfsdump: t_ksndudata returned %d\n", error);
		return (error);
	}
	return (0);
}

static int
nd_get_reply(TIUSER *tiptr, XDR *xdrp, u_long call_xid, int *badmsg)
{
	static struct rpc_msg		reply_msg;
	static struct rpc_err		rpc_err;
	static struct nfsattrstat	na;
	static struct t_kunitdata	rudata;
	int				uderr;
	int				type;
	int				error;

	*badmsg = 0;

	rudata.addr.maxlen = 0;
	rudata.opt.maxlen = 0;
	rudata.udata.udata_mp = (mblk_t *)NULL;

	nd_log("nfs_dump: calling t_krcvudata\n");

	if (error = t_krcvudata(tiptr, &rudata, &type, &uderr)) {
		printf("\nnfsdump: t_krcvudata error %d\n", error);
		return (EIO);
	}
	if (!rudata.udata.udata_mp) {
		printf("\nnfsdump: null receive\n");
		*badmsg = 1;
		return (0);
	}

	/*
	 * Decode results.
	 */
	xdrmblk_init(xdrp, rudata.udata.udata_mp, XDR_DECODE);

	reply_msg.acpted_rply.ar_verf = _null_auth;
	reply_msg.acpted_rply.ar_results.where = (caddr_t)&na;
	reply_msg.acpted_rply.ar_results.proc = xdr_attrstat;

	if (!xdr_replymsg(xdrp, &reply_msg)) {
		printf("\nnfsdump: xdr_replymsg failed\n");
		return (EIO);
	}

	if (reply_msg.rm_xid != call_xid) {
		*badmsg = 1;
		return (0);
	}

	_seterr_reply(&reply_msg, &rpc_err);

	if (rpc_err.re_status != RPC_SUCCESS) {
		printf("\nnfsdump: rpc_err %d\n", rpc_err.re_status);
		return (EIO);
	}
	if (na.ns_status) {
		printf("\nnfs_dump. status %d\n", na.ns_status);
		return (EIO);
	}
	if (reply_msg.acpted_rply.ar_verf.oa_base != NULL) {
		/* free auth handle */
		xdrp->x_op = XDR_FREE;
		(void) xdr_opaque_auth(xdrp, &(reply_msg.acpted_rply.ar_verf));
	}

	freemsg(rudata.udata.udata_mp);

	return (0);
}


static int
nd_poll(TIUSER *tiptr, int retry, int *eventp)
{
	extern clock_t	lbolt;
	clock_t		start_bolt = lbolt;
	ulong		timeout = TIMEOUT * (retry + 1);
	int		error;

	nd_log("nfs_dump: calling t_kspoll\n");

	*eventp = 0;

	while (!*eventp && (ulong)(lbolt - start_bolt) < timeout) {

		if (error = t_kspoll(tiptr, 0, READWAIT, eventp)) {
			printf("\nnfsdump: t_kspoll error %d\n", error);
			return (EIO);
		}
		panic_hook();
		runqueues();
	}

	if (retry == RETRIES && !*eventp) {
		printf("\nnfsdump: server not responding\n");
		return (EIO);
	}

	return (0);
}


static int
nd_auth_marshall(XDR *xdrp)
{
	register int	credsize;
	register long	*ptr;
	int		hostnamelen;

	hostnamelen = strlen(utsname.nodename);
	credsize = 4 + 4 + roundup(hostnamelen, 4) + 4 + 4 + 4;

	ptr = XDR_INLINE(xdrp, 4 + 4 + credsize + 4 + 4);
	if (!ptr) {
		printf("\nnfsdump: auth_marshall failed");
		return (0);
	}
	/*
	 * We can do the fast path.
	 */
	IXDR_PUT_LONG(ptr, AUTH_UNIX);	/* cred flavor */
	IXDR_PUT_LONG(ptr, credsize);	/* cred len */
	IXDR_PUT_LONG(ptr, hrestime.tv_sec);
	IXDR_PUT_LONG(ptr, hostnamelen);

	bcopy(utsname.nodename, (caddr_t)ptr, (u_int)hostnamelen);
	ptr += roundup(hostnamelen, 4) / 4;

	IXDR_PUT_LONG(ptr, 0);		/* uid */
	IXDR_PUT_LONG(ptr, 0);		/* gid */
	IXDR_PUT_LONG(ptr, 0);		/* gid list length (empty) */
	IXDR_PUT_LONG(ptr, AUTH_NULL);	/* verf flavor */
	IXDR_PUT_LONG(ptr, 0);		/* verf len */

	return (1);
}

static void
nd_empty_func(void)
{
}

static void
nd_log(char *str)
{
	if (dumplog)
		printf(str);
}

/*
 * we don't want the little whirling line to fill up the message buffer, so
 * we turn msgbufinit off while we print it.
 */
static void
nd_whirlygig(void)
{
	static char 	*whirly = "-\\|/";
	static int	blade;
	extern int	msgbufinit;
	int 		msgbufinit_save = msgbufinit;

	msgbufinit = 0;

	printf("%c \b\b", whirly[blade++]);
	blade %= 4;

	msgbufinit = msgbufinit_save;
}
