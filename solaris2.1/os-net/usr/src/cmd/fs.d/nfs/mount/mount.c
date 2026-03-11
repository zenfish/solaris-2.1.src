/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)mount.c	1.17	92/08/25 SMI"	/* SVr4.0 1.18	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *	PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *	Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *  (c) 1986,1987,1988.1989  Sun Microsystems, Inc
 *  (c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *	All rights reserved.
 *
 */
/*
 * nfs mount
 */

#define	NFSCLIENT
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <memory.h>
#include <varargs.h>
#include <unistd.h>
#include <sys/param.h>
#include <rpc/rpc.h>
#include <sys/errno.h>
#include <sys/stat.h>
#include <netdb.h>
#include <sys/mount.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#include <nfs/nfs.h>
#include <nfs/mount.h>
#include <rpcsvc/mount.h>
#include <sys/pathconf.h>
#include <netdir.h>
#include <netconfig.h>
#include <rpcsvc/nlm_prot.h>
#include <syslog.h>

#define	RET_OK		0
#define	RET_RETRY	32
#define	RET_ERR		33

#define	BIGRETRY	10000

/* maximum length of RPC header for NFS messages */
#define	NFS_RPC_HDR	432

extern int errno;

int mount_nfs();
int get_knconf();
void pr_err();
void addtomnttab();
void usage();
struct netbuf *get_addr();
struct mnttab *dupmnttab();
void fix_remount();

char *myname;
char typename[64];
struct t_info	tinfo;

int bg;
int posix = 0;
int retries = BIGRETRY;
u_short nfs_port = 0;

int mflg = 0;

main(argc, argv)
	int argc;
	char **argv;
{
	struct mnttab mnt, *mntp;
	extern char *optarg;
	extern int optind;
	char optbuf[256];
	int ro = 0;
	int r, c;

	(void) setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)
#define	TEXT_DOMAIN	"SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	myname = strrchr(argv[0], '/');
	myname = myname ? myname+1 : argv[0];
	(void) sprintf(typename, "%s %s", MNTTYPE_NFS, myname);
	argv[0] = typename;

	mnt.mnt_mntopts = optbuf;
	(void) strcpy(optbuf, "rw");

	/*
	 * Set options
	 */
	while ((c = getopt(argc, argv, "ro:m")) != EOF) {
		switch (c) {
		case 'r':
			ro++;
			break;
		case 'o':
			strcpy(mnt.mnt_mntopts, optarg);
#ifdef LATER					/* XXX */
			if (strstr(optarg, MNTOPT_REMOUNT)) {
				/*
				 * If remount is specified, only rw is allowed.
				 */
				if ((strcmp(optarg, MNTOPT_REMOUNT) != 0) &&
				    (strcmp(optarg, "remount,rw") != 0) &&
				    (strcmp(optarg, "rw,remount") != 0)) {
					pr_err(gettext("Invalid options\n"));
					exit (RET_ERR);
				}
			}
#endif /* LATER */				/* XXX */
			break;
		case 'm':
			mflg++;
			break;
		default:
			usage();
			exit (RET_ERR);
		}
	}
	if (argc - optind != 2) {
		usage();
		exit (RET_ERR);
	}

	mnt.mnt_special = argv[optind];
	mnt.mnt_mountp  = argv[optind+1];
	mntp = &mnt;

	if (getuid() != 0) {
		pr_err("not super user\n");
		exit (RET_ERR);
	}

	r = mount_nfs(mntp, ro);
	if (r == RET_RETRY && retries)
		r = retry(mntp, ro);

	exit (r);
}

void
pr_err(fmt, va_alist)
	char *fmt;
	va_dcl
{
	va_list ap;

	va_start(ap);
	(void) fprintf(stderr, "%s: ", typename);
	(void) vfprintf(stderr, fmt, ap);
	(void) fflush(stderr);
	va_end(ap);
}

void
usage()
{
	(void) fprintf(stderr,
	    gettext("Usage: nfs mount [-r] [-o opts] server:path dir\n"));
	exit (RET_ERR);
}

int
mount_nfs(mntp, ro)
	struct mnttab *mntp;
	int ro;
{
	struct nfs_args nfs_args;
	char *p, *fsname, *fshost, *fspath;
	struct netconfig *nconf = NULL;
	int mntflags = 0;
	int r;

	memset(&nfs_args, 0, sizeof (struct nfs_args));

	mntp->mnt_fstype = MNTTYPE_NFS;

	/*
	 * split server:/dir into two strings: fshost & fspath
	 */
	fsname = (char *) strdup(mntp->mnt_special);
	if (fsname == NULL) {
		pr_err("no memory");
		return (RET_ERR);
	}
	p = (char *) strchr(fsname, ':');
	if (p == NULL) {
		pr_err("nfs file system; use host:path\n");
		return (RET_ERR);
	}
	*p++ = '\0';
	fshost = fsname;
	fspath = p;

	if (r = set_args(&mntflags, &nfs_args, fshost, fspath, mntp))
		return (r);

	if (ro) {
		mntflags |= MS_RDONLY;
		if (p = strstr(mntp->mnt_mntopts, "rw"))	/* "rw"->"ro" */
			if (*(p+2) == ',' || *(p+2) == '\0')
				*(p+1) = 'o';
	}

	if (r = get_fh(&nfs_args, fshost, fspath))
		return (r);

	if (r = getaddr_nfs(&nfs_args, fshost, &nconf))
		return (r);

	if (make_secure(&nfs_args, fshost, &nconf) < 0)
		return (RET_ERR);

	if (mount("", mntp->mnt_mountp, mntflags | MS_DATA, MNTTYPE_NFS,
		&nfs_args, sizeof (nfs_args)) < 0) {
		pr_err("mount: ");
		perror(mntp->mnt_mountp);
		return (RET_ERR);
	}
	if (!mflg) {
		if (mntflags & MS_REMOUNT)
			fix_remount(mntp->mnt_mountp);
		else
			addtomnttab(mntp);
	}
	free(fsname);

	return (RET_OK);
}

char *optlist[] = {
#define	OPT_RO		0
	MNTOPT_RO,
#define	OPT_RW		1
	MNTOPT_RW,
#define	OPT_QUOTA	2
	MNTOPT_QUOTA,
#define	OPT_NOQUOTA	3
	MNTOPT_NOQUOTA,
#define	OPT_SOFT	4
	MNTOPT_SOFT,
#define	OPT_HARD	5
	MNTOPT_HARD,
#define	OPT_SUID	6
	MNTOPT_SUID,
#define	OPT_NOSUID	7
	MNTOPT_NOSUID,
#define	OPT_GRPID	8
	MNTOPT_GRPID,
#define	OPT_REMOUNT	9
	MNTOPT_REMOUNT,
#define	OPT_NOSUB	10
	MNTOPT_NOSUB,
#define	OPT_INTR	11
	MNTOPT_INTR,
#define	OPT_NOINTR	12
	MNTOPT_NOINTR,
#define	OPT_PORT	13
	MNTOPT_PORT,
#define	OPT_SECURE	14
	MNTOPT_SECURE,
#define	OPT_RSIZE	15
	MNTOPT_RSIZE,
#define	OPT_WSIZE	16
	MNTOPT_WSIZE,
#define	OPT_TIMEO	17
	MNTOPT_TIMEO,
#define	OPT_RETRANS	18
	MNTOPT_RETRANS,
#define	OPT_ACTIMEO	19
	MNTOPT_ACTIMEO,
#define	OPT_ACREGMIN	20
	MNTOPT_ACREGMIN,
#define	OPT_ACREGMAX	21
	MNTOPT_ACREGMAX,
#define	OPT_ACDIRMIN	22
	MNTOPT_ACDIRMIN,
#define	OPT_ACDIRMAX	23
	MNTOPT_ACDIRMAX,
#define	OPT_BG		24
	MNTOPT_BG,
#define	OPT_FG		25
	MNTOPT_FG,
#define	OPT_RETRY	26
	MNTOPT_RETRY,
#define	OPT_NOAC	27
	MNTOPT_NOAC,
#define	OPT_KERB	28
	MNTOPT_KERB,
#define	OPT_NOCTO	29
	MNTOPT_NOCTO,
#define	OPT_LLOCK	30
	MNTOPT_LLOCK,
#define	OPT_POSIX	31
	MNTOPT_POSIX,
	NULL
};

#define	bad(val) (val == NULL || !isdigit(*val))

/*
 * This function is added to detect compatibility problem with SunOS4.x.
 * The compatibility problem exits when fshost cannot decode the request
 * arguments for NLM_GRANTED procedure.
 * Only in this case  we use local locking.
 * In any other case we use fshost's lockd for remote file locking.
 */
remote_lock(fshost)
char *fshost;
{
	static nlm_testargs rlm_args;
	static nlm_res rlm_res;
	struct timeval timeout = { 5, 0};
	CLIENT *cl;
	enum clnt_stat rpc_stat;

	rlm_args.alock.caller_name = fshost;

	if ((cl = clnt_create(fshost, NLM_PROG, NLM_VERS,
		"datagram_v")) == NULL)
		return (1);

	rpc_stat = clnt_call(cl, NLM_GRANTED,
			xdr_nlm_testargs, (caddr_t)&rlm_args,
			xdr_nlm_res, (caddr_t)&rlm_res, timeout);
	clnt_destroy(cl);

	if (rpc_stat == RPC_CANTDECODEARGS)
		return (0);
	return (1);
}

int
set_args (mntflags, args, fshost, fspath, mnt)
	int *mntflags;
	struct nfs_args *args;
	char *fshost;
	struct mnttab *mnt;
{
	char *saveopt, *optstr, *opts, *val;

	args->flags =  NFSMNT_INT;	/* default is "intr" */
	args->flags |= NFSMNT_HOSTNAME;
	args->hostname = fshost;
	optstr = opts = strdup(mnt->mnt_mntopts);
	if (opts == NULL) {
		pr_err("no memory");
		return (RET_ERR);
	}
	while (*opts) {
		saveopt = opts;
		switch (getsubopt(&opts, optlist, &val)) {
		case OPT_RO:
			*mntflags |= MS_RDONLY;
			break;
		case OPT_RW:
			*mntflags &= ~(MS_RDONLY);
			break;
		case OPT_QUOTA:
		case OPT_NOQUOTA:
			break;
		case OPT_SOFT:
			args->flags |= NFSMNT_SOFT;
			break;
		case OPT_HARD:
			args->flags &= ~(NFSMNT_SOFT);
			break;
		case OPT_SUID:
			*mntflags &= ~(MS_NOSUID);
			break;
		case OPT_NOSUID:
			*mntflags |= MS_NOSUID;
			break;
		case OPT_GRPID:
			args->flags |= NFSMNT_GRPID;
			break;
		case OPT_REMOUNT:
			*mntflags |= MS_REMOUNT;
			break;
		case OPT_INTR:
			args->flags |= NFSMNT_INT;
			break;
		case OPT_NOINTR:
			args->flags &= ~(NFSMNT_INT);
			break;
		case OPT_NOAC:
			args->flags |= NFSMNT_NOAC;
			break;
		case OPT_PORT:
			if (bad(val))
				goto badopt;
			nfs_port = htons(atoi(val));
			break;

		case OPT_SECURE:
			args->flags |= NFSMNT_SECURE;
			break;

		case OPT_KERB:
			args->flags |= NFSMNT_KERBEROS;
			break;

		case OPT_NOCTO:
			args->flags |= NFSMNT_NOCTO;
			break;

		case OPT_RSIZE:
			args->flags |= NFSMNT_RSIZE;
			if (bad(val))
				goto badopt;
			args->rsize = atoi(val);
			break;
		case OPT_WSIZE:
			args->flags |= NFSMNT_WSIZE;
			if (bad(val))
				goto badopt;
			args->wsize = atoi(val);
			break;
		case OPT_TIMEO:
			args->flags |= NFSMNT_TIMEO;
			if (bad(val))
				goto badopt;
			args->timeo = atoi(val);
			break;
		case OPT_RETRANS:
			args->flags |= NFSMNT_RETRANS;
			if (bad(val))
				goto badopt;
			args->retrans = atoi(val);
			break;
		case OPT_ACTIMEO:
			args->flags |= NFSMNT_ACDIRMAX;
			args->flags |= NFSMNT_ACREGMAX;
			args->flags |= NFSMNT_ACDIRMIN;
			args->flags |= NFSMNT_ACREGMIN;
			if (bad(val))
				goto badopt;
			args->acdirmin = args->acregmin = args->acdirmax
				= args->acregmax = atoi(val);
			break;
		case OPT_ACREGMIN:
			args->flags |= NFSMNT_ACREGMIN;
			if (bad(val))
				goto badopt;
			args->acregmin = atoi(val);
			break;
		case OPT_ACREGMAX:
			args->flags |= NFSMNT_ACREGMAX;
			if (bad(val))
				goto badopt;
			args->acregmax = atoi(val);
			break;
		case OPT_ACDIRMIN:
			args->flags |= NFSMNT_ACDIRMIN;
			if (bad(val))
				goto badopt;
			args->acdirmin = atoi(val);
			break;
		case OPT_ACDIRMAX:
			args->flags |= NFSMNT_ACDIRMAX;
			if (bad(val))
				goto badopt;
			args->acdirmax = atoi(val);
			break;
		case OPT_BG:
			bg++;
			break;
		case OPT_FG:
			bg = 0;
			break;
		case OPT_RETRY:
			if (bad(val))
				goto badopt;
			retries = atoi(val);
			break;
		case OPT_LLOCK:
			args->flags |= NFSMNT_LLOCK;
			break;
		case OPT_POSIX:
			posix = 1;
			break;
		default:
			goto badopt;
		}
	}
	free(optstr);

	/* decide whether to use remote host's lockd or do local locking */
	if ((args->flags & NFSMNT_LLOCK) == 0) {
		if (!remote_lock(fshost)) {
			printf("WARNING: No network locking on %s:%s: contact admin to install server change\n", fshost, fspath);
			args->flags |= NFSMNT_LLOCK;
		}
	}

	/* ensure that only one secure mode is requested */
	if ((args->flags & NFSMNT_SECURE) && (args->flags & NFSMNT_KERBEROS)) {
		pr_err("\"%s\" and \"%s\" options conflict\n",
			MNTOPT_SECURE, MNTOPT_KERB);
		return (RET_ERR);
	}
	return (RET_OK);

badopt:
	free(optstr);
	pr_err("invalid option: \"%s\"\n", saveopt);
	return (RET_ERR);
}

#include <netinet/in.h>

int
make_secure(args, hostname, nconfp)
	struct nfs_args *args;
	char *hostname;
	struct netconfig **nconfp;
{
	static char netname[MAXNETNAMELEN+1];

	/* check to see if any secure mode is requested */
	if ((args->flags & (NFSMNT_SECURE | NFSMNT_KERBEROS)) == 0)
		return (0);

	if (args->flags & NFSMNT_KERBEROS) {
		(void) sprintf(netname, "nfs.%s", hostname);
	} else {
		/* NFSMNT_SECURE */
		/*
		 * XXX: need to support other netnames
		 * outside domain and not always just use
		 * the default conversion.
		 */
		if (!host2netname(netname, hostname, NULL)) {
			pr_err("host2netname: %s: unknown",
				hostname);
			return (-1);
		}
	}
	args->netname = netname;

	/*
	 * Get the network address for the time service on
	 * the server.  If an RPC based time service is
	 * not available then try the old UDP time service
	 * if it's a UDP transport.
	 */
	args->syncaddr = get_addr(hostname, RPCBPROG, RPCBVERS, 0, nconfp);
	if (args->syncaddr != NULL) {
		args->flags |= NFSMNT_RPCTIMESYNC;
	} else {
		struct nd_hostserv hs;
		struct nd_addrlist *retaddrs;

		hs.h_host = hostname;
		hs.h_serv = "rpcbind";
		if (netdir_getbyname(*nconfp, &hs, &retaddrs) != ND_OK) {
			goto err;
		}
		args->syncaddr = retaddrs->n_addrs;
		((struct sockaddr_in *) args->syncaddr->buf)->sin_port
			= IPPORT_TIMESERVER;
	}
	return (0);

err:
	pr_err("%s: secure: no time service\n", hostname);
	return (-1);
}

/*
 * Get the network address on "hostname" for program "prog"
 * with version "vers".  If the port number is specified (non zero)
 * then try for a UDP transport and set the port number of the
 * resulting IP address.
 * Finally, ping the null procedure of that service.
 *
 * If the address of a netconfig pointer was passed then
 * if it's not null use it as the netconfig otherwise
 * assign the address of the netconfig that was used to
 * establish contact with the service.
 */
struct netbuf *
get_addr(hostname, prog, vers, port, nconfp)
	char *hostname;
	int prog, vers, port;
	struct netconfig **nconfp;
{
	struct netbuf *nb = NULL;
	struct t_bind *tbind = NULL;
	struct netconfig *nconf;
	struct netconfig *getnetconfig();
	struct netconfig *getnetconfigent();
	static NCONF_HANDLE *nc = NULL;
	enum clnt_stat cs;
	CLIENT *cl = NULL;
	struct timeval tv;
	int fd = -1;

	if (nconfp && *nconfp) {
		nconf = *nconfp;
	} else {
		nc = setnetconfig();
		if (nc == NULL)
			goto done;

retry:
		/*
		 * If the port number is specified then UDP is needed.
		 * Otherwise any connectionless transport will do.
		 */
		while (nconf = getnetconfig(nc)) {
			if ((nconf->nc_flag & NC_VISIBLE) &&
				nconf->nc_semantics == NC_TPI_CLTS) {
				if (port == 0)
					break;
				if ((strcmp(nconf->nc_protofmly,
				    NC_INET) == 0) &&
				    (strcmp(nconf->nc_proto, NC_UDP) == 0))
					break;
			}
		}
		if (nconf == NULL)
			goto done;
	}

	if ((fd = t_open(nconf->nc_device, O_RDWR, &tinfo)) == -1) {
		if (nc)
			goto retry;
		else
			goto done;
	}

	tbind = (struct t_bind *) t_alloc(fd, T_BIND, T_ADDR);
	if (tbind == NULL)
		if (nc) {
			(void) t_close(fd);
			goto retry;
		} else
			goto done;

	if (rpcb_getaddr(prog, vers, nconf, &tbind->addr, hostname) == 0) {
		if (nc) {
			(void) t_free(tbind, T_BIND);
			tbind = NULL;
			(void) t_close(fd);
			goto retry;
		} else
			goto done;
	}

	if (port)
		((struct sockaddr_in *) tbind->addr.buf)->sin_port = port;

	cl = clnt_tli_create(fd, nconf, &tbind->addr, prog, vers, 0, 0);
	if (cl == NULL) {
		if (nc) {
			(void) t_free(tbind, T_BIND);
			tbind = NULL;
			(void) t_close(fd);
			goto retry;
		} else
			goto done;
	}
	tv.tv_sec = 5;
	tv.tv_usec = 0;
	cs = clnt_call(cl, NULLPROC, xdr_void, 0, xdr_void, 0, tv);
	if (cs != RPC_SUCCESS) {
		if (nc) {
			clnt_destroy(cl);
			cl = NULL;
			(void) t_free(tbind, T_BIND);
			tbind = NULL;
			(void) t_close(fd);
			goto retry;
		} else
			goto done;
	}

	/*
	 * Make a copy of the netbuf to return
	 */
	nb = (struct netbuf *) malloc(sizeof (struct netbuf));
	if (nb == NULL) {
		pr_err("no memory\n");
		goto done;
	}
	*nb = tbind->addr;
	nb->buf = (char *)malloc(nb->maxlen);
	if (nb->buf == NULL) {
		pr_err("no memory\n");
		free(nb);
		nb = NULL;
		goto done;
	}
	(void) memcpy(nb->buf, tbind->addr.buf, nb->len);
	if (nconfp && *nconfp == NULL) {
		*nconfp = getnetconfigent(nconf->nc_netid);
		if (*nconfp == NULL) {
			pr_err("no memory\n");
			free(nb);
			nb = NULL;
			goto done;
		}
	}

done:
	if (cl)
		clnt_destroy(cl);
	if (tbind)
		t_free((char *) tbind, T_BIND);
	if (fd >= 0)
		(void) t_close(fd);
	if (nc)
		endnetconfig(nc);
	return (nb);
}

/*
 * get fhandle of remote path from server's mountd
 */
get_fh(args, fshost, fspath)
	struct nfs_args *args;
	char *fshost, *fspath;
{
	static struct fhstatus fhs;
	static struct pathcnf p;
	struct timeval timeout = { 25, 0};
	CLIENT *cl;
	enum clnt_stat rpc_stat;
	u_long outvers = 0;
	int vers_to_try = (int)MOUNTVERS_POSIX;
	static int printed = 0;

	while ((cl = clnt_create_vers(fshost, (u_long)MOUNTPROG, &outvers,
		(u_long)MOUNTVERS, (u_long)vers_to_try,
		"datagram_v")) == NULL) {
		if (rpc_createerr.cf_stat == RPC_UNKNOWNHOST){
			pr_err("%s:%s\n", fshost, clnt_spcreateerror(""));
			return (RET_ERR);
		}

		/*
		 * back off and try the previous version - patch to the
		 * problem of version numbers not being contigous and
		 * clnt_create_vers failing (SunOS4.1 clients & SGI servers)
		 * The problem happens with most non-Sun servers who
		 * don't support mountd protocol #2. So, in case the
		 * call fails, we re-try the call anyway.
		 */
		vers_to_try--;
		if (vers_to_try >= (int)MOUNTVERS)
			continue;
		if (!printed) {
			pr_err("%s:%s\n", fshost, clnt_spcreateerror(""));
			printed = 1;
		}
		return (RET_RETRY);
	}
	if (posix && outvers != MOUNTVERS_POSIX) {
		pr_err("%s:%s: no pathconf info\n",
			fshost, clnt_sperror(cl, ""));
		return (RET_ERR);
	}

	if (bindresvport(cl) < 0) {
		pr_err("Couldn't bind to reserved port\n");
		clnt_destroy(cl);
		return (RET_RETRY);
	}

	cl->cl_auth = authsys_create_default();
	rpc_stat = clnt_call(cl, MOUNTPROC_MNT, xdr_path, (caddr_t)&fspath,
	    xdr_fhstatus, (caddr_t)&fhs, timeout);
	if (rpc_stat != RPC_SUCCESS) {
		pr_err("%s:%s server not responding%s\n",
			fshost, fspath, clnt_sperror(cl, ""));
		clnt_destroy(cl);
		return (RET_RETRY);
	}

	if (errno = fhs.fhs_status) {
		if (errno == EACCES) {
			pr_err("%s:%s: access denied\n", fshost, fspath);
		} else {
			pr_err("%s:%s: ", fshost, fspath);
			perror("");
		}
		return (RET_ERR);
	}
	args->fh = (caddr_t) &fhs.fhs_fh;
	if (!errno && posix) {
		rpc_stat = clnt_call(cl, MOUNTPROC_PATHCONF, xdr_path,
			(caddr_t)&fspath, xdr_pathcnf, (caddr_t)&p, timeout);
		if (rpc_stat != RPC_SUCCESS) {
			pr_err("%s%s: server not responding %s\n",
				fshost, fspath, clnt_sperror(cl, ""));
			clnt_destroy(cl);
			return (RET_RETRY);
		} else {
			if (_PC_ISSET(_PC_ERROR, p.pc_mask)) {
				pr_err("%s:%s: mount: no pathconf info.\n",
					fshost, fspath);
				clnt_destroy(cl);
				return (RET_ERR);
			}
			args->pathconf = &p;
			args->flags |= NFSMNT_POSIX;
		}
	}
	clnt_destroy(cl);
	return (RET_OK);
}

/*
 * Fill in the address for the server's NFS service and
 * fill in a knetconfig structure for the transport that
 * the service is available on.
 */
int
getaddr_nfs(args, fshost, nconfp)
	struct nfs_args *args;
	struct netconfig **nconfp;
{
	struct stat sb;
	struct netconfig *nconf;
	static struct knetconfig knconf;

	args->addr = get_addr(fshost, NFS_PROGRAM, NFS_VERSION,
		nfs_port, nconfp);
	if (args->addr == NULL) {
		pr_err("%s: NFS service not responding\n", fshost);
		return (RET_RETRY);
	}
	nconf = *nconfp;

	if (stat(nconf->nc_device, &sb) < 0) {
		pr_err("get_knconf: couldn't stat:");
		perror(nconf->nc_device);
		return (RET_ERR);
	}

	knconf.knc_semantics = nconf->nc_semantics;
	knconf.knc_protofmly = nconf->nc_protofmly;
	knconf.knc_proto = nconf->nc_proto;
	knconf.knc_rdev = sb.st_rdev;

	/* make sure we don't overload the transport */
	if (tinfo.tsdu > 0 && tinfo.tsdu < NFS_MAXDATA + NFS_RPC_HDR) {
		args->flags |= (NFSMNT_RSIZE | NFSMNT_WSIZE);
		if (args->rsize == 0 || args->rsize > tinfo.tsdu - NFS_RPC_HDR)
			args->rsize = tinfo.tsdu - NFS_RPC_HDR;
		if (args->wsize == 0 || args->wsize > tinfo.tsdu - NFS_RPC_HDR)
			args->wsize = tinfo.tsdu - NFS_RPC_HDR;
	}

	args->flags |= NFSMNT_KNCONF;
	args->knconf = &knconf;
	return (RET_OK);
}

#define	TIME_MAX 16

/*
 * Add a new entry to the /etc/mnttab file.
 * Include the device id with the mount options.
 */
void
addtomnttab(mntp)
	struct mnttab *mntp;
{
	FILE *fd;
	char tbuf[TIME_MAX];
	char *opts;
	struct stat st;
	char obuff[256], *pb = obuff;

	if (stat(mntp->mnt_mountp, &st) < 0) {
		perror(mntp->mnt_mountp);
		exit (RET_ERR);
	}
	fd = fopen(MNTTAB, "a");
	if (fd == NULL) {
		perror(MNTTAB);
		exit (RET_ERR);
	}

	if (lockf(fileno(fd), F_LOCK, 0L) < 0) {
		perror(MNTTAB);
		(void) fclose(fd);
		exit (RET_ERR);
	}
	(void) fseek(fd, 0L, 2); /* guarantee at EOF */

	opts = mntp->mnt_mntopts;
	(void) strcpy(pb, opts);
	pb += strlen(pb);
	(void) sprintf(pb, ",%s=%x", MNTOPT_DEV, st.st_dev);
	mntp->mnt_mntopts = obuff;

	(void) sprintf(tbuf, "%ld", time(0L));
	mntp->mnt_time = tbuf;

	putmntent(fd, mntp);

	mntp->mnt_mntopts = opts;
	(void) fclose(fd);
}

int
retry(mntp, ro)
	struct mnttab *mntp;
	int ro;
{
	int delay = 5;
	int count = retries;
	int r;

	if (bg) {
		if (fork() > 0)
			return (RET_OK);
		pr_err("backgrounding: %s\n", mntp->mnt_mountp);
	}
	pr_err("retrying: %s\n", mntp->mnt_mountp);

	while (count--) {
		if ((r = mount_nfs(mntp, ro)) == RET_OK) {
			pr_err("%s: mounted OK\n", mntp->mnt_mountp);
			return (RET_OK);
		}
		if (r != RET_RETRY)
			break;

		sleep(delay);
		delay *= 2;
		if (delay > 120)
			delay = 120;
	}
	pr_err("giving up on: %s\n", mntp->mnt_mountp);
	return (RET_ERR);
}

/*
 * This structure is used to build a list of
 * mnttab structures from /etc/mnttab.
 */
struct mntlist {
	struct mnttab  *mntl_mnt;
	struct mntlist *mntl_next;
};

/*
 * This routine is borrowed from umount.
 */

struct mnttab *
dupmnttab(mnt)
	struct mnttab *mnt;
{
	struct mnttab *new;

	new = (struct mnttab *) malloc(sizeof (*new));
	if (new == NULL)
		goto alloc_failed;
	memset((char *) new, 0, sizeof (*new));
	new->mnt_special = strdup(mnt->mnt_special);
	if (new->mnt_special == NULL)
		goto alloc_failed;
	new->mnt_mountp = strdup(mnt->mnt_mountp);
	if (new->mnt_mountp == NULL)
		goto alloc_failed;
	new->mnt_fstype = strdup(mnt->mnt_fstype);
	if (new->mnt_fstype == NULL)
		goto alloc_failed;
	new->mnt_mntopts = strdup(mnt->mnt_mntopts);
	if (new->mnt_mntopts == NULL)
		goto alloc_failed;
	new->mnt_time = strdup(mnt->mnt_time);
	if (new->mnt_time == NULL)
		goto alloc_failed;

	return (new);

alloc_failed:
	pr_err(gettext("dupmnttab: no mem\n"));
	return (NULL);
}

#include <sys/signal.h>

/*
 * Fix remount entry in /etc/mnttab.
 * This routine is modified from delete_mnttab in umount.
 */
void
fix_remount(mntpnt)
	char *mntpnt;
{
	FILE *fp;
	struct mnttab mnt;
	struct mntlist *mntl_head = NULL;
	struct mntlist *mntl_prev, *mntl;
	struct mntlist *modify = NULL;

	fp = fopen(MNTTAB, "r+");
	if (fp == NULL) {
		perror(MNTTAB);
		exit (RET_ERR);
	}

	if (lockf(fileno(fp), F_LOCK, 0L) < 0) {
		pr_err(gettext("cannot lock %s: "), MNTTAB);
		perror("");
		(void) fclose(fp);
		exit (RET_ERR);
	}

	/*
	 * Read the entire mnttab into memory.
	 * Remember the *last* instance of the mounted
	 * mount point (have to take stacked mounts into
	 * account) and make sure that it's updated.
	 */
	while (getmntent(fp, &mnt) == 0) {
		mntl = (struct mntlist *) malloc(sizeof (*mntl));
		if (mntl == NULL) {
			pr_err(gettext("no mem\n"));
			(void) fclose(fp);
			exit (RET_ERR);
		}
		if (mntl_head == NULL)
			mntl_head = mntl;
		else
			mntl_prev->mntl_next = mntl;
		mntl_prev = mntl;
		mntl->mntl_next = NULL;
		mntl->mntl_mnt = dupmnttab(&mnt);
		if (mntl->mntl_mnt == NULL) {
			(void) fclose(fp);
			exit (RET_ERR);
		}
		if (strcmp(mnt.mnt_mountp, mntpnt) == 0)
			modify = mntl;
	}

	/* Now truncate the mnttab and write it back with the modified entry. */

	signal(SIGHUP,  SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	signal(SIGINT,  SIG_IGN);

	rewind(fp);
	if (ftruncate(fileno(fp), 0) < 0) {
		pr_err(gettext("truncate %s: "), MNTTAB);
		perror("");
		(void) fclose(fp);
		exit (RET_ERR);
	}

	for (mntl = mntl_head; mntl; mntl = mntl->mntl_next) {
		if (mntl == modify) {
			char	*p;

			/* 'ro' -> 'rw' */
			if (p = strstr((modify->mntl_mnt)->mnt_mntopts, "ro"))
				if (*(p+2) == ',' || *(p+2) == '\0')
					*(p+1) = 'w';
			(void) sprintf((modify->mntl_mnt)->mnt_time, "%ld",
				time(0L));
		}

		if (putmntent(fp, mntl->mntl_mnt) <= 0) {
			perror("putmntent");
			(void) fclose(fp);
			exit (RET_ERR);
		}
	}

	(void) fclose(fp);
	return;
}
