/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)nfs_dlinet.c	1.16	92/07/14 SMI"

#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/file.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/stropts.h>
#include <sys/debug.h>
#include <sys/tiuser.h>
#include <sys/sockio.h>
#include <sys/socket.h>
#include <sys/t_kuser.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <sys/netconfig.h>
#include <sys/ethernet.h>
#include <sys/dlpi.h>
#include <sys/vfs.h>
#include <sys/sysmacros.h>
#include <sys/bootconf.h>
#include <sys/cmn_err.h>

#include <net/if_arp.h>
#include <net/if.h>
#include <net/route.h>

#include <netinet/in.h>

#include <rpc/types.h>
#include <rpc/rpc.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <rpc/pmap_clnt.h>
#include <rpc/pmap_rmt.h>
#include <rpc/pmap_prot.h>
#include <rpc/bootparam.h>
#include <rpc/rpcb_prot.h>

#include <nfs/nfs.h>
#include <rpc/mount.h>

#include <sys/kstr.h>
#include <sys/sunddi.h>

#include	<sys/errno.h>
#include	<sys/modctl.h>

/*
 * XXX
 * DLPI address format.
 */
struct	dladdr {
	u_char	dl_phys[6];
	u_short	dl_sap;
};

extern struct mod_ops mod_miscops;

static struct modlmisc modlmisc = {
	&mod_miscops, "Boot diskless on UDP/IP v1.2"
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlmisc, NULL
};

static int module_keepcnt = 0; /* ok to unload */

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	if (module_keepcnt != 0)
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}


STATIC enum clnt_stat	pmap_rmt_call(struct knetconfig *, struct netbuf *,
	u_long, u_long, u_long, xdrproc_t, caddr_t, xdrproc_t, caddr_t,
	struct timeval, struct netbuf *);
STATIC enum clnt_stat	pmap_kgetport(struct knetconfig *, struct netbuf *,
	u_long, u_long, u_long);
STATIC enum clnt_stat	callrpc(struct knetconfig *, struct netbuf *,
	u_long, u_long, u_long, xdrproc_t, char *, xdrproc_t, char *);
STATIC void		dl_ftp(TIUSER *);
STATIC void		revarp_start(vnode_t *);
STATIC void		revarpinput(vnode_t *);
STATIC void		init_netbuf(TIUSER *, struct netbuf *);
STATIC int		rtioctl(TIUSER *, int, struct rtentry *);
STATIC int		dl_info(vnode_t *, dl_info_ack_t *);
STATIC int		dl_attach(vnode_t *, int);
STATIC int		dl_bind(vnode_t *, u_long, u_long, u_long, u_long);
STATIC int		uaddr2port(char *);
STATIC int		strtoi(char *, char **);
STATIC int		mount_cmn(struct knetconfig *, char *, struct netbuf *,
	fhandle_t *, char *, char *);
STATIC int		init_config();

extern struct modctl	*mod_find_by_filename();

int	dldebug = 0;

/*
 * Should be in some common
 * ethernet source file.
 */
static struct ether_addr	etherbroadcastaddr = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff
	};

static struct netbuf		myaddr;

/*
 * Should go in "arp.h" which doesn't
 * exist yet.
 */
struct	ether_arp {
	struct	arphdr ea_hdr;		/* fixed-size header */
	struct ether_addr arp_sha;	/* sender hardware address */
	u_char	arp_spa[4];		/* sender protocol address */
	struct ether_addr arp_tha;	/* target hardware address */
	u_char	arp_tpa[4];		/* target protocol address */
};
#define	arp_hrd	ea_hdr.ar_hrd
#define	arp_pro	ea_hdr.ar_pro
#define	arp_hln	ea_hdr.ar_hln
#define	arp_pln	ea_hdr.ar_pln
#define	arp_op	ea_hdr.ar_op



/*
 * "ifname" is the interface name/unit as read from the boot
 * arguments.
 * "ndev" is the major device number of the network interface
 * used to boot from.
 *
 * Both of these are initiallized in "init_config()".
 */
static char	ifname[32];
static dev_t	ndev;

#define		CLONE		11

static struct knetconfig dl_netconf = {
	NC_TPI_CLTS,			/* semantics */
	NC_INET,			/* family */
	NC_UDP,				/* protocol */
	0,				/* device */
};

int
mount_root(knconf, name, root_addr, root_fhandle, root_hostname, root_path)
	struct knetconfig	*knconf;
	char			*name;
	struct netbuf		*root_addr;
	fhandle_t		*root_fhandle;
	char			*root_hostname;
	char			*root_path;
{
	register int		rc;

	rc = mount_cmn(knconf, name, root_addr, root_fhandle, root_hostname,
		root_path);
	return (rc);
}

int
mount_swap(knconf, name, swap_addr, swap_fhandle, swap_hostname, swap_path)
	struct knetconfig	*knconf;
	char			*name;
	struct netbuf		*swap_addr;
	fhandle_t		*swap_fhandle;
	char			*swap_hostname;
	char			*swap_path;
{
	return (mount_cmn(knconf, name, swap_addr, swap_fhandle, swap_hostname,
		swap_path));
}

mount_dump(knconf, name, dump_addr, dump_fhandle, dump_hostname, dump_path)
	struct knetconfig	*knconf;
	char			*name;
	struct netbuf		*dump_addr;
	fhandle_t		*dump_fhandle;
	char			*dump_hostname;
	char			*dump_path;
{
	return (mount_cmn(knconf, name, dump_addr, dump_fhandle, dump_hostname,
		dump_path));
}

STATIC int
mount_cmn(cf, name, addr, fhandle, host, path)
	struct knetconfig	*cf;
	char			*name;
	struct netbuf		*addr;
	fhandle_t		*fhandle;
	char			*host;
	char			*path;
{
	int			rc;
	TIUSER			*tiptr;
	int			size;
	static int		init_done = 0;

	if (dldebug)
		printf("mount_cmn: name=%s\n", name);

	if (init_done == 0) {
		init_config();
		init_done = 1;
	}

	if (rc = dl_gtp(&tiptr)) {
		printf("mount_cmn: dl_gtp error=%d\n", rc);
		return (rc);
	}

	*cf = dl_netconf;	/* structure copy */

	init_netbuf(tiptr, addr);

	do {
		rc = getfile(cf, tiptr, name, host, addr, path);
	} while (rc == ETIMEDOUT);

	if (rc) {
		dl_ftp(tiptr);
		return (rc);
	}

	rc = mountnfs(cf, addr, host, path, fhandle);

	/*
	 * Not needed anymore.
	 */
	dl_ftp(tiptr);

	if (rc) {
		if (dldebug)
			printf("mount_cmn: mount %s:%s failed, rc=%d\n",
				host, path, rc);
		return (rc);
	}

	if (dldebug)
		printf("mount_cmn: leaving\n");

	return (0);
}

/*
 * Call mount daemon on server `sa' to mount path.
 * `port' is set to nfs port and fh is the fhandle
 * returned from the server.
 */
STATIC int
mountnfs(knconf, sa, server, path, fh)
	struct knetconfig	*knconf;
	struct netbuf		*sa;
	char			*server;
	char			*path;
	fhandle_t		*fh;
{
	struct fhstatus		fhs;
	enum clnt_stat		stat;
	struct timeval		tv;
	int			rc;

	if (dldebug)
		printf("mountnfs: entered\n");

	/*
	 * Get the port number for the mount program.
	 * pmap_kgetport first tries a SunOS portmapper
	 * and, if no reply is received, will try a
	 * SVR4 rpcbind. Either way, `sa' is set to
	 * the correct address.
	 */
	do {
		stat = pmap_kgetport(knconf, sa, (u_long)MOUNTPROG,
			(u_long)MOUNTVERS, (u_long)IPPROTO_UDP);

		if (stat == RPC_TIMEDOUT) {
			printf("mountnfs: %s:%s portmap not responding\n",
			    server, path);
		} else
		if (stat != RPC_SUCCESS) {
			printf("mountnfs: pmap_kgetport rtnd rpc status %d\n",
				stat);
			return (ENXIO);	/* XXX */
		}
	} while (stat == RPC_TIMEDOUT);

	/*
	 * The correct port number has been
	 * put into `sa' by pmap_kgetport().
	 */
	do {
		stat = callrpc(knconf, sa, (u_long)MOUNTPROG,
			(u_long)MOUNTVERS, (u_long)MOUNTPROC_MNT,
			xdr_bp_path_t, (char *)&path,
			xdr_fhstatus, (char *)&fhs);
		if (stat == RPC_TIMEDOUT) {
			printf("mountnfs: %s:%s mount server not responding\n",
			    server, path);
		}
	} while (stat == RPC_TIMEDOUT);

	if (stat != RPC_SUCCESS) {
		printf("mountnfs: callrpc returned stat %d\n", stat);
		return (ENXIO);	/* XXX */
	}

	((struct sockaddr_in *)sa->buf)->sin_port = htons(NFS_PORT);
	*fh = fhs.fhs_fh;
	if (fhs.fhs_status != 0) {
		if (dldebug)
			printf("mountnfs: fhs_status %d\n", fhs.fhs_status);
		return (ENXIO);		/* XXX */
	}

	if (dldebug)
		printf("mountnfs: leaving\n");
	return (0);

}

STATIC struct netbuf bootparam_addr;

/*
 * Returns after filling in the following global variables:
 *	bootparam_addr,
 *	utsname.nodename,
 *	srpc_domain.
 */
STATIC int
whoami(knconf, tiptr)
	struct knetconfig	*knconf;
	TIUSER			*tiptr;
{
	struct netbuf 		sa;
	struct netbuf		req;
	struct bp_whoami_arg	arg;
	struct bp_whoami_res	res;
	struct timeval		tv;
	enum clnt_stat		stat;
	int			rc = 0;
	int			namelen;
	int			printed_waiting_msg;

	/*
	 * Find out our local (IP) address.
	 */
	if (rc = revarp_myaddr(tiptr)) {
		printf("whoami: revarp_myaddr error %d\n", rc);
		return (rc);
	}

	init_netbuf(tiptr, &bootparam_addr);
	init_netbuf(tiptr, &sa);
	init_netbuf(tiptr, &req);

	/*
	 * Pick up our interface broadcast (IP) address.
	 */
	if (rc = ifioctl(tiptr, SIOCGIFBRDADDR, &sa)) {
		printf("whoami: SIOCGIFBRDADDR error %d\n", rc);
		return (rc);
	}

	/*
	 * Pick up our local (IP) address.
	 */
	if (rc = ifioctl(tiptr, SIOCGIFADDR, &req)) {
		printf("whoami: SIOCGIFADDR error %d\n", rc);
		return (rc);
	}

	/*
	 * Set up the arguments expected by bootparamd.
	 */
	arg.client_address.address_type = IP_ADDR_TYPE;
	bcopy((caddr_t)&((struct sockaddr_in *)req.buf)->sin_addr,
		(caddr_t)&arg.client_address.bp_address.ip_addr,
		sizeof (struct in_addr));

	/*
	 * Initial retransmission interval
	 */
	tv.tv_sec = 3;
	tv.tv_usec = 0;
	res.client_name = (bp_machine_name_t)kmem_alloc(SYS_NMLN+1, KM_SLEEP);
	res.domain_name = (bp_machine_name_t)kmem_alloc(SYS_NMLN+1, KM_SLEEP);

	/*
	 * Do a broadcast call to find a bootparam daemon that
	 * will tell us our hostname, domainname and any
	 * router that we have to use to talk to our NFS server.
	 */
	printed_waiting_msg = 0;
	do {
		/*
		 * pmap_rmt_call will first try the SunOS portmapper
		 * and if no reply is received will then try the SVR4
		 * rpcbind.
		 * Either way, `bootparam_addr' will be set to the
		 * correct address for the bootparamd that responds.
		 */
		stat = pmap_rmt_call(knconf, &sa, (u_long)BOOTPARAMPROG,
			(u_long)BOOTPARAMVERS, (u_long)BOOTPARAMPROC_WHOAMI,
			xdr_bp_whoami_arg, (caddr_t)&arg,
			xdr_bp_whoami_res, (caddr_t)&res,
			tv, &bootparam_addr);
		if (stat == RPC_TIMEDOUT && !printed_waiting_msg) {
			printf(
			    "No bootparam server responding; still trying\n");
			printed_waiting_msg = 1;
		}
		/*
		 * Retransmission interval for second and subsequent tries.
		 * We expect first pmap_rmt_call to retransmit and backoff to
		 * at least this value.
		 */
		tv.tv_sec = 20;
		tv.tv_usec = 0;
	} while (stat == RPC_TIMEDOUT);

	if (printed_waiting_msg)
		printf("Bootparam response received\n");

	if (stat != RPC_SUCCESS) {
		/*
		 * XXX should get real error here
		 */
		rc = ENXIO;
		printf("whoami RPC call failed with rpc stat %d\n", stat);
		goto done;
	}

	namelen = strlen(res.client_name);
	if (namelen > sizeof (utsname.nodename)) {
		printf("whoami: hostname too long");
		rc = ENAMETOOLONG;
		goto done;
	}
	if (namelen > 0) {
		bcopy((caddr_t)res.client_name, (caddr_t)&utsname.nodename,
		    (u_int)namelen);
		cmn_err(CE_CONT, "?hostname: %s\n", utsname.nodename);
	} else {
		printf("whoami: no host name\n");
		rc = ENXIO;
		goto done;
	}

	namelen = strlen(res.domain_name);
	if (namelen > SYS_NMLN) {
		printf("whoami: domainname too long");
		rc = ENAMETOOLONG;
		goto done;
	}
	if (namelen > 0) {
		bcopy((caddr_t)res.domain_name, (caddr_t)&srpc_domain,
		    (u_int)namelen);
		cmn_err(CE_CONT, "?domainname: %s\n", srpc_domain);
	} else {
		printf("whoami: no domain name\n");
	}

	if (res.router_address.address_type == IP_ADDR_TYPE) {
		struct rtentry		rtentry;
		struct sockaddr_in	*sin;
		struct in_addr		ipaddr;

		bcopy((caddr_t)&res.router_address.bp_address.ip_addr,
			(caddr_t)&ipaddr,
			sizeof (struct in_addr));

		if (ipaddr.s_addr != (u_long)0) {
			sin = (struct sockaddr_in *)&rtentry.rt_dst;
			bzero((caddr_t)sin, sizeof (*sin));
			sin->sin_family = AF_INET;

			sin = (struct sockaddr_in *)&rtentry.rt_gateway;
			bzero((caddr_t)sin, sizeof (*sin));
			sin->sin_family = AF_INET;
			sin->sin_addr.s_addr = ipaddr.s_addr;

			rtentry.rt_flags = RTF_GATEWAY | RTF_UP;

			if (rc = rtioctl(tiptr, SIOCADDRT, &rtentry)) {
				printf("whoami: rtioctl failed rc %d\n", rc);
				goto done;
			}
		}
	} else	printf("whoami: unknown gateway addr family %d\n",
			    res.router_address.address_type);
done:
	kmem_free(res.client_name, SYS_NMLN+1);
	kmem_free(res.domain_name, SYS_NMLN+1);
	kmem_free(sa.buf, sa.maxlen);
	kmem_free(req.buf, req.maxlen);
	return (rc);
}

/*
 * Returns:
 *	1) The ascii form of our root servers name in `server_name'.
 *	2) Actual network address of our root server in `server_address'.
 *	3) Pathname of our root on the server in `server_path'.
 */
STATIC int
getfile(knconf, tiptr, fileid, server_name, server_address, server_path)
	struct knetconfig	*knconf;
	TIUSER			*tiptr;
	char			*fileid;
	char			*server_name;
	struct netbuf 		*server_address;
	char			*server_path;
{
	struct bp_getfile_arg	arg;
	struct bp_getfile_res	res;
	enum clnt_stat		stat;
	int			tries;
	int			rc;
	struct in_addr		ipaddr;

	if (dldebug)
		printf("getfile: entered\n");

	arg.client_name = (caddr_t)&utsname.nodename;
	arg.file_id = fileid;

	bzero((caddr_t)&res, sizeof (res));
	if (bootparam_addr.len == 0) {
		if (rc = whoami(knconf, tiptr))
			return (rc);
	}
	res.server_name = (bp_machine_name_t)kmem_alloc(SYS_NMLN+1, KM_SLEEP);
	res.server_path = (bp_machine_name_t)kmem_alloc(SYS_NMLN+1, KM_SLEEP);

	/*
	 * bootparam_addr was filled in by the call to
	 * whoami(), so now send an rpc message to the
	 * bootparam daemon requesting our server information.
	 */
	stat = callrpc(knconf, &bootparam_addr, (u_long)BOOTPARAMPROG,
	    (u_long)BOOTPARAMVERS, (u_long)BOOTPARAMPROC_GETFILE,
	    xdr_bp_getfile_arg, (caddr_t)&arg,
	    xdr_bp_getfile_res, (caddr_t)&res);

	if (stat == RPC_SUCCESS) {
		(void) strcpy(server_name, res.server_name);
		(void) strcpy(server_path, res.server_path);
	}

	kmem_free(res.server_name, SYS_NMLN+1);
	kmem_free(res.server_path, SYS_NMLN+1);
	if (stat != RPC_SUCCESS) {
		printf("getfile: callrpc rtnd rpc error %d\n", stat);
		return ((stat == RPC_TIMEDOUT) ? ETIMEDOUT : ENXIO); /* XXX */
	}

	if (*server_name == '\0' || *server_path == '\0') {
		return (EINVAL);
	}

	switch (res.server_address.address_type) {
	case IP_ADDR_TYPE:
		/*
		 * server_address is where we will get our root
		 * from.
		 */
		((struct sockaddr_in *)server_address->buf)->sin_family =
					AF_INET;
		bcopy((caddr_t)&res.server_address.bp_address.ip_addr,
				(caddr_t)&ipaddr, sizeof (struct in_addr));
		if (ipaddr.s_addr == 0)
			return (EINVAL);

		((struct sockaddr_in *)server_address->buf)->sin_addr.s_addr =
					ipaddr.s_addr;
		server_address->len = sizeof (struct sockaddr_in);
		break;

	default:
		printf("getfile: unknown address type %d\n",
			res.server_address.address_type);
		return (EPROTONOSUPPORT);
	}
	if (dldebug)
		printf("getfile: leaving\n");
	return (0);
}

/*
 * Create a transport handle.
 */
STATIC int
dl_gtp(tiptr)
	TIUSER		**tiptr;
{
	int		rc;

	if ((rc = t_kopen((file_t *)NULL, dl_netconf.knc_rdev,
				FREAD|FWRITE, tiptr, CRED())) != 0) {
		printf("dl_getvp: t_kopen failed %d\n", rc);
		return (rc);
	}
	return (0);
}

/*
 * Free a transport handle.
 */
STATIC void
dl_ftp(tiptr)
	TIUSER		*tiptr;

{
	(void) t_kclose(tiptr, 1);
}

/*
 * Initialize a netbuf suitable for
 * describing an address for the
 * transport defined by `tiptr'.
 */
STATIC void
init_netbuf(tiptr, nbuf)
	TIUSER		*tiptr;
	struct netbuf	*nbuf;
{
	nbuf->buf = kmem_zalloc(tiptr->tp_info.addr, KM_SLEEP);
	nbuf->maxlen = tiptr->tp_info.addr;
	nbuf->len = 0;
}

static int
rtioctl(tiptr, cmd, rtentry)
	TIUSER		*tiptr;
	int		cmd;
	struct rtentry	*rtentry;
{
	struct strioctl	ioc;
	int		rc;
	vnode_t		*vp;

	ioc.ic_cmd = cmd;
	ioc.ic_timout = 0;
	ioc.ic_len = sizeof (struct rtentry);
	ioc.ic_dp = (caddr_t)rtentry;

	vp = tiptr->fp->f_vnode;
	rc = kstr_ioctl(vp, I_STR, (int)&ioc);
	if (rc) {
		printf("rtioctl: kstr_ioctl error %d\n", rc);
		return (rc);
	}
	return (0);
}

/*
 * Send an ioctl down the stream defined
 * by `tiptr'.
 *
 * We isolate the ifreq dependencies in here. The
 * ioctl really ought to take a netbuf and be of
 * type TRANSPARENT - one day.
 */
STATIC int
ifioctl(tiptr, cmd, nbuf)
	TIUSER		*tiptr;
	int		cmd;
	struct netbuf	*nbuf;
{
	struct strioctl	ioc;
	int		rc;
	vnode_t		*vp;
	struct ifreq	ifr;

	/*
	 * Now do the one requested.
	 */
	if (nbuf->len)
		ifr.ifr_addr = *(struct sockaddr *)nbuf->buf;
	strncpy((caddr_t)&ifr.ifr_name, ifname, sizeof (ifr.ifr_name));
	ioc.ic_cmd = cmd;
	ioc.ic_timout = 0;
	ioc.ic_len = sizeof (ifr);
	ioc.ic_dp = (caddr_t)&ifr;

	vp = tiptr->fp->f_vnode;
	rc = kstr_ioctl(vp, I_STR, (int)&ioc);
	if (rc) {
		printf("ifioctl: kstr_ioctl error %d\n", rc);
		return (rc);
	}

	/*
	 * Set reply length.
	 */
	if (nbuf->len == 0) {
		/*
		 * GET type.
		 */
		nbuf->len = sizeof (struct sockaddr);
		*(struct sockaddr *)nbuf->buf = ifr.ifr_addr;
	}

	return (0);
}

STATIC int
setifflags(tiptr, value)
	TIUSER		*tiptr;
	int		value;
{
	struct ifreq	ifr;
	int		rc;
	struct strioctl	ioc;

	strncpy((caddr_t)&ifr.ifr_name, ifname, sizeof (ifr.ifr_name));
	ioc.ic_cmd = SIOCGIFFLAGS;
	ioc.ic_timout = 0;
	ioc.ic_len = sizeof (ifr);
	ioc.ic_dp = (caddr_t)&ifr;
	if (rc = kstr_ioctl(tiptr->fp->f_vnode, I_STR, (int)&ioc))
		return (rc);

	ifr.ifr_flags |= value;
	ioc.ic_cmd = SIOCSIFFLAGS;
	return (kstr_ioctl(tiptr->fp->f_vnode, I_STR, (int)&ioc));
}

STATIC kmutex_t			mylock;	/* protects sleep for myaddr */
STATIC kcondvar_t		mycv;	/* wakeup address for myaddr */

/*
 * REVerse Address Resolution Protocol (revarp)
 * is used by a diskless client to find out its
 * IP address when all it knows is its Ethernet address.
 *
 * Basically, we open the ethernet driver, attach and bind
 * (DL_BIND_REQ) it, and then format a broadcast RARP
 * message for it to send. We pick up the reply and
 * let the caller set the interface address using SIOCSIFADDR.
 */
STATIC int
revarp_myaddr(tiptr)
	TIUSER			*tiptr;
{
	int			s;
	int			rc;
	vnode_t			*vp;
	dl_info_ack_t		info;
	struct sockaddr_in	sin;
	struct netbuf		sbuf;

	mutex_init(&mylock, "revarp_myaddr: protect myaddr", MUTEX_DEFAULT,
			DEFAULT_WT);

	if (dldebug)
		printf("revarp_myaddr: entered\n");

	if (rc = kstr_open(CLONE, ndev, &vp, NULL)) { /* XXX */
		printf("revarp_myaddr: kstr_open error %d\n", rc);
		return (rc);
	}

	if (rc = dl_attach(vp, 0)) {
		printf("revarp_myaddr: attach error %d\n", rc);
		return (rc);
	}

	if (rc = dl_bind(vp, ETHERTYPE_REVARP, 0, DL_CLDLS, 0)) {
		printf("revarp_myaddr: dl_bind error %d\n", rc);
		return (rc);
	}

	/*
	 * Initialize `myaddr'.
	 */
	if (rc = dl_info(vp, &info)) {
		printf("revarp_myaddr: dl_info error %d\n", rc);
		return (rc);
	}

	myaddr.maxlen = info.dl_addr_length;
	myaddr.buf = (char *)kmem_alloc(myaddr.maxlen, KM_SLEEP);

	revarp_start(vp);

	mutex_enter(&mylock);
	while (myaddr.len == 0)
		(void) cv_wait_sig(&mycv, &mylock);
	mutex_exit(&mylock);

	bcopy((caddr_t)myaddr.buf, (caddr_t)&sin.sin_addr, myaddr.len);
	sin.sin_family = AF_INET;

	sbuf.buf = (caddr_t)&sin;
	sbuf.maxlen = sbuf.len = sizeof (sin);
	if (rc = ifioctl(tiptr, SIOCSIFADDR, &sbuf)) {
		printf("revarp_myaddr: ifioctl: SIOCSIFADDR error %d\n", rc);
		return (rc);
	}

	/*
	 * Now trun on the interface.
	 */
	if (rc = setifflags(tiptr, IFF_UP)) {
		printf("revarp_myaddr: ifioctl: setifflags error %d\n", rc);
		return (rc);
	}

	(void) kstr_close(vp, -1);
	(void) kmem_free(myaddr.buf, myaddr.maxlen);

	return (0);
}

STATIC void
revarp_start(vp)
	vnode_t				*vp;
{
	register struct ether_arp	*ea;
	register struct ether_header	*eh;
	static int			retries = 0;
	struct ether_addr		myether;
	int				rc;
	dl_unitdata_req_t		*dl_udata;
	mblk_t				*bp;
	mblk_t				*mp;
	struct dladdr			*dlsap;
	static int			done = 0;

getreply:
	if (myaddr.len != 0) {
		cmn_err(CE_CONT, "?Found my IP address: %x (%d.%d.%d.%d)\n",
				*(int *)myaddr.buf,
				(u_char)myaddr.buf[0],
				(u_char)myaddr.buf[1],
				(u_char)myaddr.buf[2],
				(u_char)myaddr.buf[3]);
		return;
	}

	(void) localetheraddr((struct ether_addr *)NULL, &myether);
	if (done++ == 0)
		cmn_err(CE_CONT, "?Requesting Internet address for %s\n",
		    ether_sprintf(&myether));

	/*
	 * Send another RARP request.
	 */
	if ((mp = allocb(sizeof (dl_unitdata_req_t) + sizeof (*dlsap),
				BPRI_HI)) == (mblk_t *)NULL) {
		printf("revarp_myaddr: allocb no memory\n");
		return;
	}
	if ((bp = allocb(sizeof (struct ether_arp), BPRI_HI)) ==
					(mblk_t *)NULL) {
		printf("revarp_myaddr: allocb no memory\n");
		return;
	}

	/*
	 * Format the transmit request part.
	 */
	mp->b_datap->db_type = M_PROTO;
	dl_udata = (dl_unitdata_req_t *)mp->b_wptr;
	mp->b_wptr += sizeof (dl_unitdata_req_t) + sizeof (*dlsap);
	dl_udata->dl_primitive = DL_UNITDATA_REQ;
	dl_udata->dl_dest_addr_length = sizeof (*dlsap);
	dl_udata->dl_dest_addr_offset = sizeof (*dl_udata);
	dl_udata->dl_priority.dl_min = 0;
	dl_udata->dl_priority.dl_max = 0;

	dlsap = (struct dladdr *)(mp->b_rptr + sizeof (*dl_udata));
	bcopy((char *)&etherbroadcastaddr, (char *)&dlsap->dl_phys,
				sizeof (struct ether_addr));
	dlsap->dl_sap = htons(ETHERTYPE_REVARP);

	/*
	 * Format the actual REVARP request.
	 */
	ea = (struct ether_arp *)bp->b_wptr;
	bp->b_wptr += sizeof (struct ether_arp);
	ea->arp_hrd = htons(ARPHRD_ETHER);
	ea->arp_pro = htons(ETHERTYPE_IP);
	ea->arp_hln = sizeof (ea->arp_sha);	/* hardware address length */
	ea->arp_pln = sizeof (ea->arp_spa);	/* protocol address length */
	ea->arp_op = htons(REVARP_REQUEST);
	ether_copy(&myether, &ea->arp_sha);
	ether_copy(&myether, &ea->arp_tha);

	mp->b_cont = bp;

	if ((rc = kstr_msg(vp, mp, (mblk_t **)NULL, (timestruc_t *)NULL))
			!= 0) {
		printf("revarp_start: kstr_msg %d\n", rc);
		return;
	}
	revarpinput(vp);

	goto getreply;
}

/*
 * Client side Reverse-ARP input
 * Server side is handled by user level server
 */
STATIC void
revarpinput(vp)
	vnode_t				*vp;
{
	register struct ether_arp	*ea;
	struct ether_addr		myether;
	mblk_t				*bp;
	mblk_t				*mp;
	int				len;
	int				rc;
	timestruc_t			tv;

	tv.tv_sec = 5;
	tv.tv_nsec = 0;
	if ((rc = kstr_msg(vp, (mblk_t *)NULL, &mp, &tv)) != 0) {
		printf("revarpinput: kstr_msg: %d\n", rc);
		return;
	}

	if (mp == NULL)
		goto out;

	if (mp->b_cont == NULL) {
		printf("revarpinput: b_cont == NULL\n");
		goto out;
	}

	if (mp->b_datap->db_type != M_PROTO) {
		printf("revarpinput: bad header type %d\n",
			mp->b_datap->db_type);
		goto out;
	}

	bp = mp->b_cont;

	if ((len = bp->b_wptr-bp->b_rptr) < sizeof (*ea)) {
		printf("revarpinput: bad data len %d, expect %d\n",
					len,  sizeof (*ea));
		goto out;
	}

	ea = (struct ether_arp *)bp->b_rptr;

	if (ntohs(ea->arp_pro) != ETHERTYPE_IP) {
		printf("revarpinput: bad type %x\n", ea->arp_pro);
		goto out;
	}
	if (ntohs(ea->arp_op) != REVARP_REPLY) {
		printf("revarpinput: bad op %x\n", ea->arp_op);
		goto out;
	}

	(void) localetheraddr((struct ether_addr *)NULL, &myether);
	if (!ether_cmp(&ea->arp_tha, &myether)) {
		bcopy((char *)&ea->arp_tpa, (caddr_t)myaddr.buf,
				sizeof (ea->arp_tpa));
		myaddr.len = sizeof (ea->arp_tpa);

		mutex_enter(&mylock);
		cv_broadcast(&mycv);
		mutex_exit(&mylock);
	} else	printf("revarpinput: got reply, but not my address\n");
out:
	freemsg(mp);
	return;
}

/*
 * From rpcsvc/mountxdr.c in SunOS. We can't
 * put this into the rpc directory because
 * it calls xdr_fhandle() which is in a
 * loadable module.
 */
bool_t
xdr_fhstatus(xdrs, fhsp)
	XDR *xdrs;
	struct fhstatus *fhsp;
{
	if (!xdr_int(xdrs, &fhsp->fhs_status))
		return (FALSE);
	if (fhsp->fhs_status == 0) {
		if (!xdr_fhandle(xdrs, &fhsp->fhs_fh))
			return (FALSE);
	}
	return (TRUE);
}

/*
 * From nfs_xdr.c.
 *
 * File access handle
 * The fhandle struct is treated a opaque data on the wire
 */
bool_t
xdr_fhandle(xdrs, fh)
	XDR *xdrs;
	fhandle_t *fh;
{

	if (xdr_opaque(xdrs, (caddr_t)fh, NFS_FHSIZE)) {
#ifdef NFSDEBUG
		nfs_dprint((1<<6), "xdr_fhandle: %s %x\n",
		    xdropnames[(int)xdrs->x_op], fh);
#endif
		return (TRUE);
	}
#ifdef NFSDEBUG
	nfs_dprint((1<<2), "xdr_fhandle %s FAILED\n",
	    xdropnames[(int)xdrs->x_op]);
#endif
	return (FALSE);
}
/*
 * From SunOS pmap_clnt.c
 *
 * Port mapper routines:
 *	pmap_kgetport() - get port number.
 *	pmap_rmt_call()  - indirect call via port mapper.
 *
 */
STATIC enum clnt_stat
pmap_kgetport(knconf, call_addr, prog, vers, prot)
	struct knetconfig	*knconf;
	struct netbuf		*call_addr;
	u_long			prog;
	u_long			vers;
	u_long			prot;

{
	u_short			port;
	int			tries;
	enum clnt_stat		stat;

	port = 0;

	((struct sockaddr_in *)call_addr->buf)->sin_port = htons(PMAPPORT);

	{
		struct pmap	parms;

		parms.pm_prog = prog;
		parms.pm_vers = vers;
		parms.pm_prot = prot;
		parms.pm_port = 0;
		for (tries = 0; tries < 5; tries++) {
			stat = callrpc(knconf, call_addr,
					PMAPPROG, PMAPVERS, PMAPPROC_GETPORT,
					xdr_pmap, (char *)&parms,
					xdr_u_short, (char *)&port);

			if (stat != RPC_TIMEDOUT)
				break;
	printf("pmap_kgetport: Portmapper not responding; still trying\n");
		}
	}

	if (stat != RPC_PROGUNAVAIL) {
		goto kgport_out;
	}

	{
		RPCB		parms;
		char		*ua;
		extern bool_t	xdr_wrapstring();

		ua = (char *)NULL;

		printf("pmap_kgetport: Portmapper failed - trying rpcbind\n");

		parms.r_prog = prog;
		parms.r_vers = vers;
		parms.r_netid = (caddr_t)NULL;
		parms.r_addr = (caddr_t)NULL;
		parms.r_owner = (caddr_t)NULL;

		for (tries = 0; tries < 5; tries++) {
			stat = callrpc(knconf, call_addr,
					RPCBPROG, RPCBVERS, RPCBPROC_GETADDR,
					xdr_rpcb, (char *)&parms,
					xdr_wrapstring, (char *)&ua);

			if (stat != RPC_TIMEDOUT)
				break;
		printf("pmap_kgetport: rpcbind not responding; still trying\n");
		}

		if (stat == RPC_SUCCESS) {
			struct netbuf *na;

			if ((ua == NULL) || (ua[0] == NULL)) {
				/* Address unknown */
				stat = RPC_PROGUNAVAIL;
				goto kgport_out;
			}
			port = uaddr2port(ua);
		}
	}


kgport_out:
	if (stat == RPC_SUCCESS) {
		((struct sockaddr_in *)call_addr->buf)->sin_port = port;
	}
	return (stat);
}

/*
 * pmapper remote-call-service interface.
 * This routine is used to call the pmapper remote call service
 * which will look up a service program in the port maps, and then
 * remotely call that routine with the given parameters.  This allows
 * programs to do a lookup and call in one step.
 *
 * On return, `call addr' contains the port number for the
 * service requested, and `resp_addr' contains its IP address.
 */
STATIC enum clnt_stat
pmap_rmt_call(knconf, call_addr, progn, versn, procn, xdrargs, argsp,
		xdrres, resp, tout, resp_addr)
	struct knetconfig	*knconf;
	struct netbuf		*call_addr;
	u_long			progn;
	u_long			versn;
	u_long			procn;
	xdrproc_t		xdrargs;
	caddr_t			argsp;
	xdrproc_t		xdrres;
	caddr_t			resp;
	struct timeval		tout;
	struct netbuf		*resp_addr;
{
	CLIENT			*cl;
	enum clnt_stat		stat;
	enum clnt_stat		clnt_clts_kcallit_addr();
	u_long			port;
	int			rc;

	((struct sockaddr_in *)call_addr->buf)->sin_port = htons(PMAPPORT);

#define	PMAP_RETRIES 5

	{
		struct rmtcallargs	a;
		struct rmtcallres	r;

		rc = clnt_tli_kcreate(knconf, call_addr, PMAPPROG, PMAPVERS,
					0, PMAP_RETRIES, CRED(), &cl);
		if (rc != 0) {
			printf("pmap_rmt_call: clnt_tli_kcreate error %d\n",
			    rc);
			return (RPC_SYSTEMERROR);	/* XXX */
		}
		if (cl != (CLIENT *)NULL) {
			a.prog = progn;
			a.vers = versn;
			a.proc = procn;
			a.args_ptr = argsp;
			a.xdr_args = xdrargs;
			r.port_ptr = &port;
			r.results_ptr = resp;
			r.xdr_results = xdrres;
			stat = clnt_clts_kcallit_addr(cl, PMAPPROC_CALLIT,
						xdr_rmtcall_args, (caddr_t)&a,
						xdr_rmtcallres, (caddr_t) &r,
						tout, resp_addr);

			if (stat == RPC_SUCCESS)
			((struct sockaddr_in *)resp_addr->buf)->sin_port =
						htons((u_short)port);
			CLNT_DESTROY(cl);
		} else	panic("pmap_rmt_call: clnt_tli_kcreate failed");
	}

	if (stat != RPC_PROGUNAVAIL)
		return (stat);

	{
		struct rpcb_rmtcallargs	a;
		struct rpcb_rmtcallres	r;
		char			ua[100];	/* XXX */

		printf("pmap_rmt_call: Portmapper failed - trying rpcbind\n");

		rc = clnt_tli_kcreate(knconf, call_addr, RPCBPROG, RPCBVERS,
					0, PMAP_RETRIES, CRED(), &cl);
		if (rc != 0) {
			printf("pmap_rmt_call: clnt_tli_kcreate error %d\n",
			    rc);
			return (RPC_SYSTEMERROR);	/* XXX */
		}
		if (cl != (CLIENT *)NULL) {
			a.prog = progn;
			a.vers = versn;
			a.proc = procn;
			a.args_ptr = argsp;
			a.xdr_args = xdrargs;
			r.addr_ptr = ua;
			r.results_ptr = resp;
			r.xdr_results = xdrres;
			stat = clnt_clts_kcallit_addr(cl, PMAPPROC_CALLIT,
					xdr_rpcb_rmtcallargs, (caddr_t)&a,
					xdr_rpcb_rmtcallres, (caddr_t) &r,
					tout, resp_addr);

			if (stat == RPC_SUCCESS)
			((struct sockaddr_in *)resp_addr->buf)->sin_port =
						uaddr2port(ua);
			CLNT_DESTROY(cl);
		} else	panic("pmap_rmt_call: clnt_tli_kcreate failed");
	}

	return (stat);
}

/*
 * XDR remote call arguments
 * written for XDR_ENCODE direction only
 */
STATIC bool_t
xdr_rmtcall_args(xdrs, cap)
	register XDR			*xdrs;
	register struct rmtcallargs	*cap;
{
	u_int				lenposition;
	u_int				argposition;
	u_int				position;

	if (xdr_u_long(xdrs, &(cap->prog)) &&
	    xdr_u_long(xdrs, &(cap->vers)) &&
	    xdr_u_long(xdrs, &(cap->proc))) {
		lenposition = XDR_GETPOS(xdrs);
		if (!xdr_u_long(xdrs, &(cap->arglen)))
			return (FALSE);
		argposition = XDR_GETPOS(xdrs);
		if (!(*(cap->xdr_args))(xdrs, cap->args_ptr))
			return (FALSE);
		position = XDR_GETPOS(xdrs);
		cap->arglen = (u_long)position - (u_long)argposition;
		XDR_SETPOS(xdrs, lenposition);
		if (!xdr_u_long(xdrs, &(cap->arglen)))
			return (FALSE);
		XDR_SETPOS(xdrs, position);
		return (TRUE);
	}
	return (FALSE);
}

/*
 * XDR remote call results
 * written for XDR_DECODE direction only
 */
STATIC bool_t
xdr_rmtcallres(xdrs, crp)
	register XDR			*xdrs;
	register struct rmtcallres	*crp;
{
	caddr_t				port_ptr;

	port_ptr = (caddr_t)crp->port_ptr;
	if (xdr_reference(xdrs, &port_ptr, sizeof (u_long),
	    xdr_u_long) && xdr_u_long(xdrs, &crp->resultslen)) {
		crp->port_ptr = (u_long *)port_ptr;
		return ((*(crp->xdr_results))(xdrs, crp->results_ptr));
	}
	return (FALSE);
}

STATIC bool_t
xdr_pmap(xdrs, regs)
	XDR		*xdrs;
	struct pmap	*regs;
{
	if (xdr_u_long(xdrs, &regs->pm_prog) &&
		xdr_u_long(xdrs, &regs->pm_vers) &&
		xdr_u_long(xdrs, &regs->pm_prot))
		return (xdr_u_long(xdrs, &regs->pm_port));
	return (FALSE);
}


/*
 * From SunOS callrpc.c
 */
STATIC enum clnt_stat
callrpc(knconf, call_addr, prognum, versnum, procnum, inproc, in, outproc, out)
	struct knetconfig	*knconf;
	struct netbuf 		*call_addr;
	u_long			prognum;
	u_long			versnum;
	u_long			procnum;
	xdrproc_t		inproc;
	char			*in;
	xdrproc_t		outproc;
	char			*out;
{
	CLIENT			*cl;
	struct timeval		tv;
	enum clnt_stat		cl_stat;
	int			rc;

	rc = clnt_tli_kcreate(knconf, call_addr, prognum, versnum,
				0, 3, CRED(), &cl);
	if (rc) {
		printf("callrpc: clnt_tli_kcreate error %d\n", rc);
		return (RPC_SYSTEMERROR);	/* XXX */
	}
	tv.tv_sec = 3;
	tv.tv_usec = 0;
	cl_stat = CLNT_CALL(cl, procnum, inproc, in, outproc, out, tv);
	AUTH_DESTROY(cl->cl_auth);
	CLNT_DESTROY(cl);
	return (cl_stat);
}

static int
dl_info(vp, info)
	vnode_t		*vp;
	dl_info_ack_t	*info;
{
	dl_info_req_t		*info_req;
	dl_error_ack_t		*error_ack;
	union DL_primitives	*dl_prim;
	mblk_t			*mp;
	int			s;
	int			error;
	int			retval;

	if ((mp = allocb(sizeof (dl_info_req_t), BPRI_MED)) ==
			(mblk_t *)NULL) {
		printf("dl_info: allocb failed\n");
		return (-1);
	}
	mp->b_datap->db_type = M_PROTO;

	info_req = (dl_info_req_t *)mp->b_wptr;
	mp->b_wptr += sizeof (dl_info_req_t);
	info_req->dl_primitive = DL_INFO_REQ;

	if ((error = kstr_msg(vp, mp, &mp, (timestruc_t *)NULL)) != 0) {
		printf("dl_info: kstr_msg error %d\n", error);
		return (error);
	}

	dl_prim = (union DL_primitives *)mp->b_rptr;
	switch (dl_prim->dl_primitive) {
	case DL_INFO_ACK:
		if ((mp->b_wptr-mp->b_rptr) < sizeof (dl_info_ack_t)) {
			printf("dl_info: DL_INFO_ACK protocol error\n");
			break;
		}
		*info = *(dl_info_ack_t *)mp->b_rptr;
		freemsg(mp);
		return (0);

	case DL_ERROR_ACK:
		if ((mp->b_wptr-mp->b_rptr) < sizeof (dl_error_ack_t)) {
			printf("dl_info: DL_ERROR_ACK protocol error\n");
			break;
		}

		error_ack = (dl_error_ack_t *)dl_prim;
		printf("dl_bind: DL_ERROR_ACK error %d\n",
					error_ack->dl_errno);
		break;

	default:
		printf("dl_bind: bad ACK header %d\n", dl_prim->dl_primitive);
		break;
	}

	/*
	 * Error return only.
	 */
	freemsg(mp);
	return (-1);
}

static int
dl_attach(vp, unit)
	vnode_t			*vp;
	int			unit;
{
	dl_attach_req_t		*attach_req;
	dl_error_ack_t		*error_ack;
	union DL_primitives	*dl_prim;
	mblk_t			*mp;
	int			s;
	int			error;
	int			retval;

	if ((mp = allocb(sizeof (dl_attach_req_t), BPRI_MED)) ==
			(mblk_t *)NULL) {
		printf("dl_attach: allocb failed\n");
		return (-1);
	}
	mp->b_datap->db_type = M_PROTO;
	mp->b_wptr += sizeof (dl_attach_req_t);

	attach_req = (dl_attach_req_t *)mp->b_rptr;
	attach_req->dl_primitive = DL_ATTACH_REQ;
	attach_req->dl_ppa = unit;

	if ((error = kstr_msg(vp, mp, &mp, (timestruc_t *)NULL)) != 0) {
		printf("dl_attach: kstr_msg error %d\n", error);
		return (error);
	}

	dl_prim = (union DL_primitives *)mp->b_rptr;
	switch (dl_prim->dl_primitive) {
	case DL_OK_ACK:
		if ((mp->b_wptr-mp->b_rptr) < sizeof (dl_ok_ack_t)) {
			printf("dl_attach: DL_OK_ACK protocol error\n");
			break;
		}
		if (((dl_ok_ack_t *)dl_prim)->dl_correct_primitive !=
				DL_ATTACH_REQ) {
			printf("dl_attach: DL_OK_ACK rtnd prim %d\n",
				((dl_ok_ack_t *)dl_prim)->dl_correct_primitive);
			break;
		}
		freemsg(mp);
		return (0);

	case DL_ERROR_ACK:
		if ((mp->b_wptr-mp->b_rptr) < sizeof (dl_error_ack_t)) {
			printf("dl_attach: DL_ERROR_ACK protocol error\n");
			break;
		}

		error_ack = (dl_error_ack_t *)dl_prim;
		switch (error_ack->dl_errno) {
		case DL_BADPPA:
			printf("dl_attach: DL_ERROR_ACK bad PPA\n");
			break;

		case DL_ACCESS:
			printf("dl_attach: DL_ERROR_ACK access error\n");
			break;

		default:
			printf("dl_attach: DL_ERROR_ACK error %d\n",
					error_ack->dl_errno);
			break;
		}

	default:
		printf("dl_attach: bad ACK header %d\n", dl_prim->dl_primitive);
		break;
	}

	/*
	 * Error return only.
	 */
	freemsg(mp);
	return (-1);
}

static int
dl_bind(vp, sap, max_conn, service, conn_mgmt)
	vnode_t	*vp;
	ulong	sap;
	ulong	max_conn;
	ulong	service;
	ulong	conn_mgmt;
{
	dl_bind_req_t		*bind_req;
	dl_error_ack_t		*error_ack;
	union DL_primitives	*dl_prim;
	mblk_t			*mp;
	int			s;
	int			error;
	int			retval;

	if ((mp = allocb(sizeof (dl_bind_req_t), BPRI_MED)) ==
			(mblk_t *)NULL) {
		printf("dl_bind: allocb failed\n");
		return (-1);
	}
	mp->b_datap->db_type = M_PROTO;

	bind_req = (dl_bind_req_t *)mp->b_wptr;
	mp->b_wptr += sizeof (dl_bind_req_t);
	bind_req->dl_primitive = DL_BIND_REQ;
	bind_req->dl_sap = sap;
	bind_req->dl_max_conind = max_conn;
	bind_req->dl_service_mode = service;
	bind_req->dl_conn_mgmt = conn_mgmt;
	bind_req->dl_xidtest_flg = 0;

	if ((error = kstr_msg(vp, mp, &mp, (timestruc_t *)NULL)) != 0) {
		printf("dl_bind: kstr_msg error %d\n", error);
		return (error);
	}

	dl_prim = (union DL_primitives *)mp->b_rptr;
	switch (dl_prim->dl_primitive) {
	case DL_BIND_ACK:
		if ((mp->b_wptr-mp->b_rptr) < sizeof (dl_bind_ack_t)) {
			printf("dl_bind: DL_BIND_ACK protocol error\n");
			break;
		}
		if (((dl_bind_ack_t *)dl_prim)->dl_sap != sap) {
			printf("dl_bind: DL_BIND_ACK bad sap %d\n",
				((dl_bind_ack_t *)dl_prim)->dl_sap);
			break;
		}
		freemsg(mp);
		return (0);

	case DL_ERROR_ACK:
		if ((mp->b_wptr-mp->b_rptr) < sizeof (dl_error_ack_t)) {
			printf("dl_bind: DL_ERROR_ACK protocol error\n");
			break;
		}

		error_ack = (dl_error_ack_t *)dl_prim;
		printf("dl_bind: DL_ERROR_ACK error %d\n",
					error_ack->dl_errno);
		break;

	default:
		printf("dl_bind: bad ACK header %d\n", dl_prim->dl_primitive);
		break;
	}

	/*
	 * Error return only.
	 */
	freemsg(mp);
	return (-1);
}

/*
 * Convert a port number from a sockaddr_in expressed
 * in universal address format.
 */
static int
uaddr2port(addr)
	char	*addr;
{
	int	h1;
	int	h2;
	int	h3;
	int	h4;
	int	p1;
	int	p2;
	char	*next;

	/*
	 * A struct sockaddr_in expressed in universal address
	 * format looks like:
	 *
	 *	"IP.IP.IP.IP.PORT[top byte].PORT[bot. byte]"
	 *
	 * Where each component expresses as a charactor,
	 * the corresponding part of the IP address
	 * and port number.
	 * Thus 127.0.0.1, port 2345 looks like:
	 *
	 *	49 50 55 46 48 46 48 46 49 46 57 46 52 49
	 *	1  2  7  .  0  .  0  .  1  .  9  .  4  1
	 *
	 * 2345 = 929base16 = 9.32+9 = 9.41
	 */
	h1 = strtoi(addr, &next);
	h2 = strtoi(next, &next);
	h3 = strtoi(next, &next);
	h4 = strtoi(next, &next);
	p1 = strtoi(next, &next);
	p2 = strtoi(next, &next);

	printf("uaddr2port: port %d\n", (p1 << 8) + p2);

	return ((p1 << 8) + p2);
}

/*
 * Modified strtol(3).
 */
static int
strtoi(str, ptr)
	char	*str;
	char	**ptr;
{
	int	c;
	int	val;

	for (val = 0, c = *str++; c >= '0' && c <= '9'; c = *str++) {
		val *= 10;
		val += c - '0';
	}
	*ptr = str;
	return (val);
}

/*
 * The network device we will use to boot from is
 * already loaded so all we have to do is determine
 * its name and major device.
 */

int
init_config()
{
	minor_t			unit;
	struct modctl		*modp;
	char			fname[25];
	struct modldrv		**modldrvpp;
	dev_t			dev;
	extern int		prom_devname_from_pathname(char *, char *);

	bzero(ifname, sizeof (ifname));

	prom_devname_from_pathname(rootfs.bo_name, ifname);

	dev = ddi_pathname_to_dev_t(rootfs.bo_name);
	ndev = (dev_t)getmajor(dev);
	unit = getminor(dev);

	if (dldebug)
		printf("init_config: ifname %s, unit %d\n", ifname, unit);

	if ((modp = mod_find_by_filename("drv", ifname)) == NULL) {
		printf("nfs_dlinet: No modctl for %s\n", ifname);
		return (EIO);	/* XXX */
	}

	/*
	 * Assumes only one linkage array element.
	 */
	dl_netconf.knc_rdev = makedevice(CLONE, ddi_name_to_major("udp"));

	if (dldebug)
		printf("init_config: network device major %d\n", ndev);

	ifname[strlen(ifname)] = '0' + (int)unit;

	return (0);
}
