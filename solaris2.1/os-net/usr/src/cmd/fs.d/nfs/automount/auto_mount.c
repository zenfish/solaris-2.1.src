/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#ident	"@(#)auto_mount.c	1.16	92/10/06 SMI"	/* SVr4.0 1.9	*/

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
 *     Copyright Notice 
 * 
 * Notice of copyright on this source code product does not indicate 
 * publication.
 *
 *  (c) 1986,1987,1988.1989  Sun Microsystems, Inc
 *  (c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *            All rights reserved.
 *
 */
#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <syslog.h>
#include <string.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/signal.h>
#include <rpc/rpc.h>
#include <rpc/pmap_clnt.h>
#include <sys/mount.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#include <netdb.h>
#include <errno.h>
#include <rpcsvc/nfs_prot.h>
typedef nfs_fh fhandle_t;
#include <rpcsvc/mount.h>
#define NFSCLIENT
#include <nfs/mount.h>
#include <netconfig.h>
#include <netdir.h>
#include <locale.h>
#include <setjmp.h>
#include "automount.h"
#include <rpcsvc/nlm_prot.h>

#define MAXHOSTS  20
#define MAXSUBNETS 20

struct mapfs *find_server();
struct filsys *already_mounted();
void addtomnttab();
char *hasmntopt();
extern int trace;
extern int verbose;
extern dev_t tmpdev;
void free_knconf();
void pingmount_catcher();

static long last_mnttab_time = 0;

nfsstat
do_mount(dir, me, rootfs, linkpath)
	struct autodir *dir;
	struct mapent *me;
	struct filsys **rootfs;
	char **linkpath;
{
	char mntpnt[MAXPATHLEN];
	static char linkbuf[MAXPATHLEN];
	enum clnt_stat pingmount();
	struct filsys *fs, *tfs;
	struct mapfs *mfs;
	struct mapent *m, *mapnext;
	nfsstat status = NFSERR_NOENT;
	char *prevhost;
	int imadeit;
	struct stat stbuf;

	*rootfs = NULL;
	*linkpath = "";
	prevhost = "";

	for (m = me ; m ; m = mapnext) {
		mapnext = m->map_next;
		(void) sprintf(mntpnt, "%s%s%s%s", tmpdir,
			       dir->dir_name, me->map_root, m->map_mntpnt);

		                /* check whether the mntpnt is already mounted on */

		for (fs = HEAD(struct filsys, fs_q); fs;
		     fs = NEXT(struct filsys, fs)) {
			if (strcmp(mntpnt, fs->fs_mntpnt) == 0) {
				mfs = me->map_fs ;
				(void) sprintf(linkbuf,
					       "%s%s%s%s",
					       tmpdir,
					       dir->dir_name,
					       me->map_root,
					       mfs->mfs_subdir);
				if (trace > 1)
					(void) fprintf(stderr,
						       gettext("renew link for %s\n"),
						       linkbuf);

				*rootfs = fs;
				*linkpath = linkbuf;
				return (NFS_OK);
			}
		}
	}

	for (m = me ; m ; m = mapnext) {
		mapnext = m->map_next;
		
		(void) sprintf(mntpnt, "%s%s%s%s", tmpdir,
			dir->dir_name, me->map_root, m->map_mntpnt);

		tfs = NULL;
		mfs = find_server(m, &tfs, m == me, prevhost, dir);
		if (mfs == NULL)
			continue;
		
		/*
		 * It may be possible to return a symlink
		 * to an existing mount point without
		 * actually having to do a mount.
		 */
	
		if (me->map_next == NULL && *me->map_mntpnt == '\0') {

			/* Is it my host ? */
			if (strcmp(mfs->mfs_host, self) == 0 ||
			    strcmp(mfs->mfs_host, "localhost") == 0) {
				struct stat statbuf;
				(void) strcpy(linkbuf, mfs->mfs_dir);
				(void) strcat(linkbuf, mfs->mfs_subdir);
				if (!check_hier(linkbuf) && 
				    stat(linkbuf, &statbuf) == 0) {
					*linkpath = linkbuf;
					if (trace > 1)
						(void) fprintf(stderr,
							       gettext("It's on my host\n"));
					return (NFS_OK);
				} else {
					mfs->mfs_ignore = 1;
					prevhost = "";
					mapnext = m;
					continue;
				}
			}

			/*
			 * An existing mount point?
			 * XXX Note: this is a bit risky - the
			 * mount may belong to another automount
			 * daemon - it could unmount it anytime and
			 * this symlink would then point to an empty
			 * or non-existent mount point.
			 */
			if (tfs != NULL) {
				if (trace > 1)
					(void) fprintf(stderr,
					gettext("already mounted %s:%s on %s (%s)\n"),
					tfs->fs_host, tfs->fs_dir,
					tfs->fs_mntpnt, tfs->fs_opts);

				(void) strcpy(linkbuf, tfs->fs_mntpnt);
				(void) strcat(linkbuf, mfs->mfs_subdir);
				*linkpath = linkbuf;
				*rootfs = tfs;
				return (NFS_OK);
			}
		}

		if (nomounts) {
			return (NFSERR_PERM);
		}
		 /* Create the mount point if necessary */

		imadeit = 0;
		if (stat(mntpnt, &stbuf) != 0) {
			if (mkdir_r(mntpnt) == 0) {
				imadeit = 1;
				if (stat(mntpnt, &stbuf) < 0) {
					syslog(LOG_ERR,
					"Couldn't stat created mountpoint %s: %m",
					mntpnt);
					continue;
				}
			} else {
				if (verbose)
					syslog(LOG_ERR,
					"Couldn't create mountpoint %s: %m",
					mntpnt);
				if (trace > 1)
					(void) fprintf(stderr,
					gettext("couldn't create mntpnt %s\n"),
					mntpnt);
				continue;
			}
		}
		if (verbose && *rootfs == NULL && tmpdev != stbuf.st_dev)
			syslog(LOG_ERR, "WARNING: %s already mounted on",
				mntpnt);

		/*  Now do the mount */

		tfs = NULL;
		status = nfsmount(mfs->mfs_host, mfs->mfs_dir,
				mntpnt, m->map_mntopts, &tfs);

		if (status == NFS_OK) {
			if (*rootfs == NULL) {
				*rootfs = tfs;
				(void) sprintf(linkbuf, "%s%s%s%s",
					tmpdir, dir->dir_name,
					me->map_root,
					mfs->mfs_subdir);
				*linkpath = linkbuf;
			}
			tfs->fs_rootfs = *rootfs;
			tfs->fs_mntpntdev = stbuf.st_dev;
			if (stat(mntpnt, &stbuf) < 0) {
				syslog(LOG_ERR, "Couldn't stat: %s: %m",
					mntpnt);
			} else {
				tfs->fs_mountdev = stbuf.st_dev;
			}
			prevhost = mfs->mfs_host;
		} else {
			if (imadeit)
				safe_rmdir(mntpnt);
			mfs->mfs_ignore = 1;
			prevhost = "";
			mapnext = m;
			continue;	/* try another server */
		}
	}
	if (*rootfs != NULL) {
		addtomnttab(*rootfs);
		return (NFS_OK);
	}
	return (status);
}

getsubnet_byaddr(ptr, subnet)
struct in_addr *ptr;
u_int *subnet;
{
	int  j;
	u_long i, netmask;
	u_char *bytes;
	u_int u[4];
	struct in_addr net;
	char key[128], *mask;

	mask = NULL;
	i = ntohl(ptr->s_addr);
	bytes = (u_char *)(&net);
	if (IN_CLASSA(i)) {
		net.s_addr = htonl(i & IN_CLASSA_NET);
		sprintf(key, "%d.0.0.0", bytes[0]);
	} else 	if (IN_CLASSB(i)) {
		net.s_addr = htonl(i & IN_CLASSB_NET);
		sprintf(key, "%d.%d.0.0", bytes[0], bytes[1]);
	} else 	if (IN_CLASSC(i)) {
		net.s_addr = htonl(i & IN_CLASSC_NET);
		sprintf(key, "%d.%d.%d.0", bytes[0], bytes[1], bytes[2]);
	}
	if (getnetmask_byaddr(key, &mask) != 0) 
		return (-1);

	bytes = (u_char *) (&netmask);
	sscanf(mask, "%d.%d.%d.%d", &u[0], &u[1], &u[2], &u[3]);
	if (mask)
		free((char *) mask);
	for (j = 0; j < 4; j++)
		bytes[j] = u[j];
	netmask = ntohl(netmask);
	if (IN_CLASSA(i)) 
		*subnet = IN_CLASSA_HOST & netmask & i;
	else if (IN_CLASSB(i)) {
		*subnet = IN_CLASSB_HOST & netmask & i;
	} else if (IN_CLASSC(i)) 
		*subnet = IN_CLASSC_HOST & netmask & i;
	
	return (0);
}

u_int *
get_myhosts_subnets()
{
	static int my_subnet_cnt = 0;
	static u_int my_subnets[MAXSUBNETS + 1];
	struct hostent *myhost_ptr;
	struct in_addr *ptr;

	if (my_subnet_cnt)  {
		return (my_subnets);
	}
        myhost_ptr = (struct hostent *)gethostbyname(self);
	while ((ptr = (struct in_addr *) *myhost_ptr->h_addr_list++) != NULL) {
		if (my_subnet_cnt < MAXSUBNETS) {
			if (getsubnet_byaddr(ptr,
					     &my_subnets[my_subnet_cnt]) == 0)
				my_subnet_cnt++;
		}
	}
	my_subnets[my_subnet_cnt] = (u_int ) NULL;
	return (my_subnets);

}

subnet_matches(mysubnets, hs)
u_int *mysubnets;
struct hostent *hs;
{
	struct in_addr *ptr;
	u_int subnet;
	
	while ((ptr = (struct in_addr *) *hs->h_addr_list++) != NULL) {
		if (getsubnet_byaddr(ptr, &subnet) == 0)
			while (*mysubnets != (u_int) NULL)
				if (*mysubnets++ == subnet) 
					return (1);
	}

	return (0);
}


get_mysubnet_servers(mfs_head, hosts_ptr)
struct mapfs *mfs_head;
struct host_names *hosts_ptr;
{
	NCONF_HANDLE *nc;
	struct netconfig *nconf, *getnetconfig();
	u_int *mysubnets = (u_int *) NULL;
	struct mapfs *mfs;
	struct hostent *hs;	
	int i, cnt;

	cnt = 0;
	nc = setnetconfig();
	if (nc == NULL)
		return (0);
	while (nconf = getnetconfig(nc)) {
		if ((nconf->nc_semantics == NC_TPI_CLTS) &&
		    (strcmp(nconf->nc_protofmly, NC_INET) == 0) &&
		    (strcmp(nconf->nc_proto, NC_UDP) == 0)) {
			mysubnets = get_myhosts_subnets();
			for (mfs = mfs_head, i = 0;
			     mfs && (i < MAXHOSTS); i++, mfs = mfs->mfs_next) {
				if (mfs->mfs_ignore)
					continue;
				hs = (struct hostent *) 
					gethostbyname(mfs->mfs_host);
				if (hs == NULL) 
					continue;
				if (subnet_matches(mysubnets, hs)) {
					hosts_ptr->host = mfs->mfs_host;
					hosts_ptr->penalty = mfs->mfs_penalty;
					hosts_ptr++;
					cnt++;
				}
			}
			hosts_ptr->host = (char *) NULL; /* terminate list */
		}
	}
					
	if (nc)
		endnetconfig(nc);
	return (cnt);
	
}



get_mynet_servers(mfs_head, hosts_ptr)
struct mapfs *mfs_head;
struct host_names *hosts_ptr;
{
	NCONF_HANDLE *nc;
	struct netconfig *nconf, *getnetconfig();
	struct mapfs *mfs;
	struct hostent *hs;	
	int mynet = 0;
	int i, cnt;

	cnt = 0;
	nc = setnetconfig();
	if (nc == NULL)
		return (0);
	while (nconf = getnetconfig(nc)) {
		if ((nconf->nc_semantics == NC_TPI_CLTS) &&
		    (strcmp(nconf->nc_protofmly, NC_INET) == 0) &&
		    (strcmp(nconf->nc_proto, NC_UDP) == 0)) {
			hs = gethostbyname(self);
			mynet = inet_netof(*((struct in_addr *) *hs->h_addr_list));
 			for (mfs = mfs_head, i = 0;
			     mfs && (i < MAXHOSTS); i++,  mfs = mfs->mfs_next) {
				if (mfs->mfs_ignore)
					continue;
				hs = (struct hostent *) 
					gethostbyname(mfs->mfs_host);
				if (hs == NULL) 
					continue;
				if (mynet == inet_netof(*((struct in_addr *)
							  *hs->h_addr_list))) {
					hosts_ptr->host = mfs->mfs_host;
					hosts_ptr->penalty = mfs->mfs_penalty;
					hosts_ptr++;
					cnt++;
				}
			}
			hosts_ptr->host = (char *) NULL; /* terminate lilst */
		}
	}
			
	if (nc)
		endnetconfig(nc);
	return (cnt);
}


struct mapfs *
find_server(me, fsp, rootmount, preferred, dir)
	struct mapent *me;
	struct filsys **fsp;
	int rootmount;
	char *preferred;
	struct autodir *dir;
{
	int entrycount;
	struct mapfs *mfs, *mfs_one;
	struct host_names trymany();
	struct mnttab mnt;
	struct host_names host_array[MAXHOSTS + 1], best_host;
	/* 
	 * last entry reserved for terminating list
	 * in case there are MAXHOST servers
	 */
	int subnet_cnt, net_cnt;

	/*
	 * get addresses & see if any are myself
	 * or were mounted from previously in a
	 * hierarchical mount.
	 */
	entrycount =  subnet_cnt = net_cnt = 0;
	mfs_one = NULL;
	for (mfs = me->map_fs; mfs; mfs = mfs->mfs_next) {
		if (mfs->mfs_ignore)
			continue;
		mfs_one = mfs;
		if (strcmp(mfs->mfs_host, "localhost") == 0 ||
		    strcmp(mfs->mfs_host, self) == 0 ||
		    strcmp(mfs->mfs_host, preferred) == 0)
			return (mfs);
		entrycount++;
	}
	if (entrycount == 0)
		return (NULL);

	/* see if any already mounted */
	if (rootmount) {
		for (mfs = me->map_fs; mfs; mfs = mfs->mfs_next) {
			if (mfs->mfs_ignore)
				continue;
		   	 if (*fsp = already_mounted(mfs->mfs_host, 
		  	      mfs->mfs_dir, me->map_mntopts)) 
				 return (mfs);
	    	}
	}
	if (entrycount == 1)
		return (mfs_one);

	subnet_cnt =  get_mysubnet_servers(me->map_fs, host_array);
	
	if (subnet_cnt > 0) {
		best_host = trymany(host_array, mount_timeout / 2, dir);
		if (best_host.host) /* got one */
			for (mfs = me->map_fs; mfs; mfs = mfs->mfs_next)
				if (best_host.host == mfs->mfs_host) {
					return (mfs);
				}
	}
	if (subnet_cnt == entrycount)
		return (NULL);

	net_cnt =  get_mynet_servers(me->map_fs, host_array);

	if (net_cnt > subnet_cnt) {
		best_host = trymany(host_array, mount_timeout / 2, dir);
		if (best_host.host) /* got one */
			for (mfs = me->map_fs; mfs; mfs = mfs->mfs_next)
				if (best_host.host == mfs->mfs_host) {
					return (mfs);
				}
	}
	if (entrycount > net_cnt) {
		int i = 0;
		for (mfs = me->map_fs; mfs && (i < MAXHOSTS); 
		     mfs = mfs->mfs_next) {
			if (mfs->mfs_ignore)
				continue;
			host_array[i].host = mfs->mfs_host;
			host_array[i++].penalty = mfs->mfs_penalty;
		}
		host_array[i].host = (char *) NULL; /* terminate the list */
		best_host = trymany(host_array, mount_timeout / 2, dir);
		if (best_host.host) /* got one */
			for (mfs = me->map_fs; mfs; mfs = mfs->mfs_next)
				if (best_host.host == mfs->mfs_host) {
					return (mfs);
				}
	}
	return (NULL);
}

/*
 * Read the mnttab and correlate with internal fs info
 */
void
read_mnttab()
{
	struct stat stbuf;
	struct filsys *fs, *fsnext;
	FILE *mnttab;
	struct mnttab mt;
	int found, c;
	char *tmphost, *tmppath, *p, tmpc;
	int r;

	/* reset the present flags */
	for (fs = HEAD(struct filsys, fs_q); fs;
	     fs = NEXT(struct filsys, fs))
		fs->fs_present = 0;

	/* now see what's been mounted */

	mnttab = fopen(MNTTAB, "r");
	if (mnttab == NULL) {
		syslog(LOG_ERR, "%s: %m", MNTTAB);
		return;
	}

	for (c = 1 ;; c++) {
		if (r = getmntent(mnttab, &mt)) {
			if (r < 0)
				break;	/* EOF */
			syslog(LOG_ERR, "WARNING: %s: line %d: bad entry",
				MNTTAB, c);
			continue;
		}

		if (strcmp(mt.mnt_fstype, MNTTYPE_NFS) != 0)
			continue;
		p = strchr(mt.mnt_special, ':');
		if (p == NULL)
			continue;
		tmpc = *p;
		*p = '\0';
		tmphost = mt.mnt_special;
		tmppath = p+1;
		if (tmppath[0] != '/')
			continue;
		found = 0;
		for (fs = HEAD(struct filsys, fs_q); fs;
		     fs = NEXT(struct filsys, fs)) {
			if (strcmp(mt.mnt_mountp, fs->fs_mntpnt) == 0 &&
			    strcmp(tmphost, fs->fs_host) == 0 &&
			    strcmp(tmppath, fs->fs_dir) == 0 &&
			    (fs->fs_mine ||
			      strcmp(mt.mnt_mntopts, fs->fs_opts) == 0)) {
				fs->fs_present = 1;
				found++;
				break;
			}
		}
		if (!found) {
			fs = alloc_fs(tmphost, tmppath,
				mt.mnt_mountp, mt.mnt_mntopts);
			if (fs == NULL)
				break;
			fs->fs_present = 1;
		}
		*p = tmpc;
	}
	(void) fclose(mnttab);

	/* free fs's that are no longer present */
	for (fs = HEAD(struct filsys, fs_q); fs; fs = fsnext) {
		fsnext = NEXT(struct filsys, fs);
		if (!fs->fs_present) {
			if (fs->fs_mine)
				syslog(LOG_ERR,
					"%s:%s no longer mounted\n",
					fs->fs_host, fs->fs_dir);
			if (trace > 1)
				(void) fprintf(stderr,
					gettext("%s:%s no longer mounted\n"),
					fs->fs_host, fs->fs_dir);
			flush_links(fs);
			free_filsys(fs);
		}
	}

	if (stat(MNTTAB, &stbuf) != 0) {
		syslog(LOG_ERR, "Cannot stat %s: %m", MNTTAB);
		return;
	}
	last_mnttab_time = stbuf.st_mtime;
}

/*
 *  If mnttab has changed update internal fs info
 */
void
check_mnttab()
{
	struct stat stbuf;

	if (stat(MNTTAB, &stbuf) < 0) {
		syslog(LOG_ERR, "Cannot stat %s: %m", MNTTAB);
		return;
	}
	if (stbuf.st_mtime != last_mnttab_time)
		read_mnttab();

	/* Reset the signal in case we got here via SIGHUP */
	signal(SIGHUP,  check_mnttab);
}

/*
 * Search the mount table to see if the given file system is already
 * mounted. 
 */
struct filsys *
already_mounted(host, fsname, opts)
	char *host;
	char *fsname;
	char *opts;
{
	struct filsys *fs;
	struct stat stbuf;
	struct mnttab m1, m2;
	int has1, has2;
	int fd;
	struct autodir *dir;
	int mydir;
	extern int verbose;

	check_mnttab();
	m1.mnt_mntopts = opts;
	for (fs = HEAD(struct filsys, fs_q); fs; fs = NEXT(struct filsys, fs)){
		if (strcmp(fsname, fs->fs_dir) != 0)
			continue;
		if (strcmp(host, fs->fs_host) != 0)
			continue;

		/*
		 * Check it's not on one of my mount points.
		 * I might be mounted on top of a previous 
		 * mount of the same file system.
		 */

		for (mydir = 0, dir = HEAD(struct autodir, dir_q); dir;
			dir = NEXT(struct autodir, dir)) {
			if ((strcmp(dir->dir_name, fs->fs_mntpnt) == 0) ||
			    (subdir(dir->dir_name, fs->fs_mntpnt))) {
				mydir = 1;
				if (verbose)
					syslog(LOG_ERR,
					"%s:%s already mounted on %s",
					host, fsname, fs->fs_mntpnt);
				break;
			}
		}
		if (mydir)
			continue;

		m2.mnt_mntopts = fs->fs_opts;
		has1 = hasmntopt(&m1, MNTOPT_RO) != NULL;
		has2 = hasmntopt(&m2, MNTOPT_RO) != NULL;
		if (has1 != has2)
			continue;
		has1 = hasmntopt(&m1, MNTOPT_NOSUID) != NULL;
		has2 = hasmntopt(&m2, MNTOPT_NOSUID) != NULL;
		if (has1 != has2)
			continue;
		has1 = hasmntopt(&m1, MNTOPT_SOFT) != NULL;
		has2 = hasmntopt(&m2, MNTOPT_SOFT) != NULL;
		if (has1 != has2)
			continue;
		has1 = hasmntopt(&m1, MNTOPT_INTR) != NULL;
		has2 = hasmntopt(&m2, MNTOPT_INTR) != NULL;
		if (has1 != has2)
			continue;
		has1 = hasmntopt(&m1, MNTOPT_NOINTR) != NULL;
		has2 = hasmntopt(&m2, MNTOPT_NOINTR) != NULL;
		if (has1 != has2)
			continue;
		has1 = hasmntopt(&m1, MNTOPT_SECURE) != NULL;
		has2 = hasmntopt(&m2, MNTOPT_SECURE) != NULL;
		if (has1 != has2)
			continue;

		return (fs);
	}
	return (0);
}

nfsunmount(fs)
	struct filsys *fs;
{
	struct timeval timeout;
	CLIENT *cl;
	enum clnt_stat rpc_stat;

	cl = clnt_create(fs->fs_host, MOUNTPROG, MOUNTVERS, "datagram_v");
	if (cl == NULL) {
		syslog(LOG_ERR, "%s:%s %s",
		    fs->fs_host, fs->fs_dir,
		    clnt_spcreateerror("server not responding"));
		return;
	}
	if (bindresvport(cl) < 0) {
		syslog(LOG_ERR, "umount %s:%s: %s",
		    fs->fs_host, fs->fs_dir,
		    "Couldn't bind to reserved port");
		clnt_destroy(cl);
		return;
	}
	cl->cl_auth = authsys_create_default();
	timeout.tv_usec = 0;
	timeout.tv_sec = 25;
	rpc_stat = clnt_call(cl, MOUNTPROC_UMNT, xdr_path, (caddr_t)&fs->fs_dir,
	    xdr_void, (char *)NULL, timeout);
	AUTH_DESTROY(cl->cl_auth);
	clnt_destroy(cl);
	if (rpc_stat != RPC_SUCCESS)
		syslog(LOG_ERR, "%s", clnt_sperror(cl, "unmount"));
}


enum clnt_stat 
pingmount(hostname)
	char *hostname;
{
	CLIENT *cl = NULL;
	struct timeval tottime, rpc_to_old;
	enum clnt_stat clnt_stat;
	struct timeval rpc_to_new = {15, 0};
	
	static char goodhost[MXHOSTNAMELEN+1];
	static char deadhost[MXHOSTNAMELEN+1];
	static time_t goodtime, deadtime;
	int cache_time = 60;  /* sec */
	
	if (goodtime > time_now && strcmp(hostname, goodhost) == 0)
			return (RPC_SUCCESS);
	if (deadtime > time_now && strcmp(hostname, deadhost) == 0)
			return (RPC_TIMEDOUT);

	if (trace > 1)
		(void) fprintf(stderr, "ping %s ", hostname);

	__rpc_control(1, (char *) &rpc_to_old);
	__rpc_control(2, (char *) &rpc_to_new);

	cl = clnt_create(hostname, NFS_PROGRAM, NFS_VERSION, "datagram_v");
	if (cl == NULL) {
		if (verbose)
			syslog(LOG_ERR, "pingmount: %s%s", 
			       hostname, clnt_spcreateerror(""));
		clnt_stat = RPC_TIMEDOUT;
		__rpc_control(2, (char *) &rpc_to_old);
	} else {
		__rpc_control(2, (char *) &rpc_to_old);
		tottime.tv_sec = 10;
		tottime.tv_usec = 0;
		clnt_stat = clnt_call(cl, NULLPROC,
			xdr_void, 0, xdr_void, 0, tottime);
		clnt_destroy(cl);
	}

	if (clnt_stat == RPC_SUCCESS) {
		(void) strcpy(goodhost, hostname);
		goodtime = time_now + cache_time;
	} else {
		(void) strcpy(deadhost, hostname);
		deadtime = time_now + cache_time;
	}

	if (trace > 1)
		(void) fprintf(stderr, "%s\n", clnt_stat == RPC_SUCCESS ?
			"OK" : "NO RESPONSE");

	return (clnt_stat);
}

struct host_names got_one;

/* ARGSUSED */
catchfirst(ptr)
struct host_names *ptr;
{
	got_one = *ptr;
	return (1);
}

/*
 * ping a bunch of hosts at once and find out who
 * responds first
 */
struct host_names
trymany(host_array, timeout, dir)
     struct host_names *host_array;
	int timeout;
	struct autodir *dir;
{
	enum clnt_stat nfs_cast();
	enum clnt_stat clnt_stat;

	if (trace > 1) {
		struct host_names *h;

		(void) fprintf(stderr, "nfs_cast: ");
		for (h = host_array; h->host; h++)
			(void) fprintf(stderr, "%s ", h->host);
		(void) fprintf(stderr, "\n");
	}
	
	got_one.host = NULL;
	clnt_stat = nfs_cast(host_array, catchfirst, timeout);
	if (trace > 1) {
		(void) fprintf(stderr, "nfs_cast: got %s\n",
			(int) clnt_stat ? "no response" : got_one.host);
	}
	if (clnt_stat)
		syslog(LOG_ERR, "%s: servers not responding: %s", dir->dir_name, 
			clnt_sperrno(clnt_stat));
	return (got_one);
}

/*
 * Return 1 if the path s2 is a subdirectory of s1.
 */
subdir(s1, s2)
	char *s1, *s2;
{
	while (*s1 == *s2)
		s1++, s2++;
	return (*s1 == '\0' && *s2 == '/');
}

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

	if((cl=clnt_create(fshost, NLM_PROG, NLM_VERS, "datagram_v")) == NULL)
		return (1);

	rpc_stat = clnt_call(cl, NLM_GRANTED, 
			xdr_nlm_testargs, (caddr_t)&rlm_args, 
			xdr_nlm_res, (caddr_t)&rlm_res, timeout);
	clnt_destroy(cl);

	if(rpc_stat == RPC_CANTDECODEARGS)
		return (0);
	return(1);
}

nfsstat
nfsmount(host, dir, mntpnt, opts, fsp)
	char *host, *dir, *mntpnt, *opts;
	struct filsys **fsp;
{
	struct filsys *fs;
	char netname[MAXNETNAMELEN+1];
	char remname[MAXPATHLEN];
	struct mnttab m;
	struct nfs_args args;
	int flags;
	static struct fhstatus fhs;
	struct timeval timeout;
	static CLIENT *cl = NULL;
	enum clnt_stat rpc_stat;
	enum clnt_stat pingmount();
	nfsstat status;
	struct stat stbuf;
	struct netbuf *get_addr();
	struct netconfig *nconf;
	struct knetconfig *get_knconf();
	void netbuf_free();
	static time_t time_valid = 0;
	int cache_time = 60;	/* sec */
	static char prevhost[MXHOSTNAMELEN+1];
	static u_long prev_vers = 0;
	u_long vers;
	int	newhost;
	static int	lockflag = 0;

	/* Make sure mountpoint is safe to mount on */
	if (lstat(mntpnt, &stbuf) < 0) {
		syslog(LOG_ERR, "Couldn't stat %s: %m", mntpnt);
		return (NFSERR_NOENT);
	}
	/* A symbolic link could be dangerous e.g. -> /usr */
	if ((stbuf.st_mode & S_IFMT) == S_IFLNK) {
		if (realpath(mntpnt, remname) == NULL) {
			syslog(LOG_ERR, "%s: realpath failed: %m",
				mntpnt);
			return (NFSERR_NOENT);
		}
		if (!subdir(tmpdir, remname)) {
			syslog(LOG_ERR,
				"%s:%s -> %s : dangerous symbolic link",
				host, dir, remname);
			return (NFSERR_NOENT);
		}
	}
	
	if (pingmount(host) != RPC_SUCCESS) {
		syslog(LOG_ERR, "host %s not responding", host);
		return (NFSERR_NOENT);
	}
	(void) sprintf(remname, "%s:%s", host, dir);
	m.mnt_mntopts = opts;

	vers = hasmntopt(&m, MNTOPT_POSIX) != NULL ?
		MOUNTVERS_POSIX : MOUNTVERS;
	 
	newhost = strcmp(host, prevhost);
	/*
	 * Get a client handle if it's a new host or if
	 * the handle is too old.
	 */
	 if (cl == NULL ||
	     newhost ||
	     vers != prev_vers || time_now > time_valid) {
		 prev_vers = vers;
		 
		 if (cl) {
			 if (cl->cl_auth) {
				 AUTH_DESTROY(cl->cl_auth);
			 }
			 clnt_destroy(cl);
		 }
		 cl = clnt_create(host, MOUNTPROG, vers, "udp");
		 if (cl == NULL) {
			 syslog(LOG_ERR, "%s %s", remname,
				clnt_spcreateerror("server not responding"));
			 return (NFSERR_NOENT);
		 }
		 if (bindresvport(cl) < 0) {
			 syslog(LOG_ERR, "mount %s:%s: %s", host, dir,
				"Couldn't bind to reserved port");
			 clnt_destroy(cl);
			 cl = NULL;
			 return (NFSERR_NOENT);
		 }
		 cl->cl_auth = authsys_create_default();

		 (void) strcpy(prevhost, host);
		time_valid = time_now + cache_time;
	 }

	/*
	 * Get fhandle of remote path from server's mountd
	 */
	timeout.tv_usec = 0;
	timeout.tv_sec = mount_timeout;
	rpc_stat = clnt_call(cl, MOUNTPROC_MNT, xdr_path, (caddr_t)&dir,
	    xdr_fhstatus, (caddr_t)&fhs, timeout);
	if (rpc_stat != RPC_SUCCESS) {
		/*
		 * Given the way "clnt_sperror" works, the "%s" immediately
		 * following the "not responding" is correct.
		 */
		syslog(LOG_ERR, "%s server not responding%s", remname,
		    clnt_sperror(cl, ""));
		clnt_destroy(cl);
		cl = NULL;
		return (NFSERR_NOENT);
	}

	if (errno = fhs.fhs_status)  {
                if (errno == EACCES) {
			status = NFSERR_ACCES;
                } else {
			syslog(LOG_ERR, "%s: %m", remname);
			status = NFSERR_IO;
                }
                return (status);
        }        

	/*
	 * set mount args
	 */
	memset(&args, 0, sizeof(args));
	args.fh = (caddr_t)&fhs.fhs_fh;
	args.flags = NFSMNT_INT;	/* default is "intr" */
	args.hostname = host;
	args.flags |= NFSMNT_HOSTNAME;

	args.addr = get_addr(host, NFS_PROGRAM, NFS_VERSION, &nconf);
	if (args.addr == NULL) {
		syslog(LOG_ERR, "%s: no NFS service", host);
		return (NFSERR_NOENT);
	}

	args.flags |= NFSMNT_KNCONF;
	args.knconf = get_knconf(nconf);
	if (args.knconf == NULL) {
		netbuf_free(args.addr);
		return (NFSERR_NOSPC);
	}

	if (hasmntopt(&m, MNTOPT_SOFT) != NULL) {
		args.flags |= NFSMNT_SOFT;
	}
	if (hasmntopt(&m, MNTOPT_NOINTR) != NULL) {
		args.flags &= ~(NFSMNT_INT);
	}
	if (hasmntopt(&m, MNTOPT_NOAC) != NULL) {
		args.flags |= NFSMNT_NOAC;
	}
	if (hasmntopt(&m, MNTOPT_NOCTO) != NULL) {
		args.flags |= NFSMNT_NOCTO;
	}
	if (hasmntopt(&m, MNTOPT_KERB) != NULL) {
		args.flags |= NFSMNT_KERBEROS;
 	}
	if (hasmntopt(&m, MNTOPT_SECURE) != NULL) {
		args.flags |= NFSMNT_SECURE;
	}
	if ((args.flags & NFSMNT_SECURE) && (args.flags & NFSMNT_KERBEROS)) {
		syslog(LOG_ERR, "conflicting options: secure and kerberos\n");
		return (NFSERR_IO);
	}
	if ((args.flags & (NFSMNT_SECURE | NFSMNT_KERBEROS)) != 0) {
		if (args.flags & NFSMNT_KERBEROS) {
			(void) sprintf(netname, "nfs.%s", host);
		} else {
			/* NFSMNT_SECURE 
			 * XXX: need to support other netnames
			 * outside domain and not always just use
			 * the default conversion.
			 */
			if (!host2netname(netname, host, NULL)) {
				netbuf_free(args.addr);
				free_knconf(args.knconf);
				/* really unknown host */
				return (NFSERR_NOENT);
			}
		}
                args.netname = netname;
		args.syncaddr = get_addr(host, RPCBPROG, RPCBVERS, &nconf);
		if (args.syncaddr) {
			args.flags |= NFSMNT_RPCTIMESYNC;
		} else {
			/* If it's a UDP transport
			 * then use the time service
			 */
			if (strcmp(nconf->nc_protofmly, NC_INET) == 0 &&
			    strcmp(nconf->nc_proto, NC_UDP) == 0) {
				struct nd_hostserv hs;
				static struct nd_addrlist *retaddrs;

				hs.h_host = host;
				hs.h_serv = "rpcbind";
				if (netdir_getbyname(nconf, &hs, &retaddrs)
				    != ND_OK) {
					netbuf_free(args.addr);
					free_knconf(args.knconf);
					syslog(LOG_ERR,
					   "%s: no time service", host);
					return (NFSERR_IO);
				}
				args.syncaddr = retaddrs->n_addrs;
				((struct sockaddr_in *) args.syncaddr->buf)->sin_port
				   = IPPORT_TIMESERVER;
			} else {
				netbuf_free(args.addr);
				free_knconf(args.knconf);
				syslog(LOG_ERR,
				   "%s: no time service", host);
				return (NFSERR_IO);
			}
		}
	} /* end of secure stuff */

	if (hasmntopt(&m, MNTOPT_GRPID) != NULL) {
		args.flags |= NFSMNT_GRPID;
	}
	if (args.rsize = nopt(&m, MNTOPT_RSIZE)) {
		args.flags |= NFSMNT_RSIZE;
	}
	if (args.wsize = nopt(&m, MNTOPT_WSIZE)) {
		args.flags |= NFSMNT_WSIZE;
	}
	if (args.timeo = nopt(&m, MNTOPT_TIMEO)) {
		args.flags |= NFSMNT_TIMEO;
	}
	if (args.retrans = nopt(&m, MNTOPT_RETRANS)) {
		args.flags |= NFSMNT_RETRANS;
	}
	if (args.acregmax = nopt(&m, MNTOPT_ACTIMEO)) {
		args.flags |= NFSMNT_ACREGMAX;
		args.flags |= NFSMNT_ACDIRMAX;
		args.flags |= NFSMNT_ACDIRMIN;
		args.flags |= NFSMNT_ACREGMIN;
		args.acdirmin = args.acregmin = args.acdirmax
			= args.acregmax;
	} else {
		if (args.acregmin = nopt(&m, MNTOPT_ACREGMIN)) {
			args.flags |= NFSMNT_ACREGMIN;
		}
		if (args.acregmax = nopt(&m, MNTOPT_ACREGMAX)) {
			args.flags |= NFSMNT_ACREGMAX;
		}
		if (args.acdirmin = nopt(&m, MNTOPT_ACDIRMIN)) {
			args.flags |= NFSMNT_ACDIRMIN;
		}
		if (args.acdirmax = nopt(&m, MNTOPT_ACDIRMAX)) {
			args.flags |= NFSMNT_ACDIRMAX;
		}
	}

	if (vers == MOUNTVERS_POSIX) {
		struct pathcnf *get_pathconf();
		
		args.pathconf = get_pathconf(cl, dir, remname);
		if (args.pathconf == (struct pathcnf *) 0)
			return(NFSERR_IO);
		args.flags |= NFSMNT_POSIX;
	}

	flags = 0;
	flags |= (hasmntopt(&m, MNTOPT_RO) == NULL) ? 0 : MS_RDONLY;
	flags |= (hasmntopt(&m, MNTOPT_NOSUID) == NULL) ? 0 : MS_NOSUID;

	/* decide whether to use remote host's lockd or do local locking */
	if(newhost) {
		if(!remote_lock(host)) {
			syslog(LOG_ERR,"No network locking on %s : contact admin to install server change", host);
			lockflag = NFSMNT_LLOCK;
		}
		else
			lockflag = 0;
	}
	args.flags |= lockflag;

	if (trace > 1) {
		(void) fprintf(stderr, "mount %s %s (%s)\n",
			remname, mntpnt, opts);
	}
	if (mount("", mntpnt, flags | MS_DATA, MNTTYPE_NFS,
		&args, sizeof (args)) < 0) {
		netbuf_free(args.addr);
		netbuf_free(args.syncaddr);
		free_knconf(args.knconf);
		syslog(LOG_ERR, "Mount of %s on %s: %m", remname, mntpnt);
		return (NFSERR_IO);
	}
	if (trace > 1) {
		(void) fprintf(stderr, "mount %s OK\n", remname);
	}
	if (*fsp)
		fs = *fsp;
	else {
		fs = alloc_fs(host, dir, mntpnt, opts);
		if (fs == NULL) {
			netbuf_free(args.addr);
			netbuf_free(args.syncaddr);
			free_knconf(args.knconf);
			return (NFSERR_NOSPC);
		}
	}
	fs->fs_type = MNTTYPE_NFS;
	fs->fs_mine = 1;
	fs->fs_nfsargs = args;
	fs->fs_mflags = flags;
	fs->fs_nfsargs.hostname = fs->fs_host;
	fs->fs_nfsargs.fh = (caddr_t)&fs->fs_rootfh;
	memcpy(&fs->fs_rootfh, &fhs.fhs_fh, sizeof fs->fs_rootfh);
	*fsp = fs;

	return (NFS_OK);
}

struct pathcnf *
get_pathconf(cl, path, fsname)
	CLIENT *cl;
	char *path, *fsname;
{
	static struct pathcnf p;
	enum clnt_stat rpc_stat;
	struct timeval timeout;

	timeout.tv_sec = 10;
	timeout.tv_usec = 0;
	rpc_stat = clnt_call(cl, MOUNTPROC_PATHCONF, 
	    xdr_path, (caddr_t) &path, xdr_pathcnf, (caddr_t) &p, timeout);
	if (rpc_stat != RPC_SUCCESS) {
			syslog(LOG_ERR,
				"pathconf: %s: server not responding: %s",
				fsname,
				clnt_sperror(cl, ""));
		return ((struct pathcnf *) 0);
	}
	if (_PC_ISSET(_PC_ERROR, p.pc_mask)) {
		syslog(LOG_ERR, "pathconf: no info for %s", fsname);
		return ((struct pathcnf *) 0);
	}
	return (&p);
}


struct knetconfig *
get_knconf(nconf)
	struct netconfig *nconf;
{
	struct stat stbuf;
	struct knetconfig *k;

	if (stat(nconf->nc_device, &stbuf) < 0) {
		syslog(LOG_ERR, "get_knconf: stat %s: %m", nconf->nc_device);
		return (NULL);
	}
	k = (struct knetconfig *) malloc(sizeof(*k));
	if (k == NULL)
		goto nomem;
	k->knc_semantics = nconf->nc_semantics;
	k->knc_protofmly = strdup(nconf->nc_protofmly);
	if (k->knc_protofmly == NULL)
		goto nomem;
	k->knc_proto = strdup(nconf->nc_proto);
	if (k->knc_proto == NULL)
		goto nomem;
	k->knc_rdev = stbuf.st_rdev;

	return (k);

nomem:
	syslog(LOG_ERR, "get_knconf: no memory");
	free_knconf(k);
	return (NULL);
}

void
free_knconf(k)
	struct knetconfig *k;
{
	if (k == NULL)
		return;
	if (k->knc_protofmly)
		free(k->knc_protofmly);
	if (k->knc_proto)
		free(k->knc_proto);
	free(k);
}

void
netbuf_free(nb)
	struct netbuf *nb;
{
	if (nb == NULL)
		return;
	if (nb->buf)
		free(nb->buf);
	free(nb);
}

/*
 * Get the network address for the service identified by "prog"
 * and "vers" on "hostname".  The netconfig address is returned
 * in the value of "nconfp".
 * If the hostname is the same as the last call, then the same
 * transport is used as last time (same netconfig entry).
 */

struct netbuf *
get_addr(hostname, prog, vers, nconfp)
	char *hostname;
	int prog, vers;
	struct netconfig **nconfp;
{
	static char prevhost[MXHOSTNAMELEN+1];
	static struct netconfig *nconf;
	static NCONF_HANDLE *nc = NULL;
	struct netbuf *nb = NULL;
	struct t_bind *tbind = NULL;
	struct netconfig *getnetconfig();
	struct netconfig *getnetconfigent();
	enum clnt_stat cs;
	struct timeval tv;
	int fd = -1;

	if (strcmp(hostname, prevhost) != 0) {
		if (nc)
			endnetconfig(nc);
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
				break;
			}
		}
		if (nconf == NULL)
			goto done;
		(void) strcpy(prevhost, hostname);
	}

	fd = t_open(nconf->nc_device, O_RDWR, NULL);
	if (fd < 0)
		goto done;

	tbind = (struct t_bind *) t_alloc(fd, T_BIND, T_ADDR);
	if (tbind == NULL)
		goto done;
	
	if (rpcb_getaddr(prog, vers, nconf, &tbind->addr, hostname) == 0) {
		goto retry;
	}
	*nconfp = nconf;

	/*
	 * Make a copy of the netbuf to return
	 */
	nb = (struct netbuf *) malloc(sizeof(struct netbuf));
	if (nb == NULL) {
		syslog(LOG_ERR, "no memory");
		goto done;
	}
	*nb = tbind->addr;
	nb->buf = (char *)malloc(nb->len);
	if (nb->buf == NULL) {
		syslog(LOG_ERR, "no memory");
		free(nb);
		nb = NULL;
		goto done;
	}
	(void) memcpy(nb->buf, tbind->addr.buf, tbind->addr.len);

done:
	if (tbind)
		t_free((char *) tbind, T_BIND);
	if (fd >= 0)
		(void) t_close(fd);
	return (nb);
}

nfsstat
remount(fs)
	struct filsys *fs;
{
	char remname[1024];
	struct stat stbuf;

	if (fs->fs_nfsargs.fh == 0) 
		return (nfsmount(fs->fs_host, fs->fs_dir,
				fs->fs_mntpnt, fs->fs_opts, &fs));
	(void) sprintf(remname, "%s:%s", fs->fs_host, fs->fs_dir);
	if (trace > 1) {
		(void) fprintf(stderr, gettext("remount %s %s (%s)\n"),
			remname, fs->fs_mntpnt, fs->fs_opts);
	}
	if (pingmount(fs->fs_host) != RPC_SUCCESS) {
		if (verbose || fs->fs_unmounted++ < 5)
			syslog(LOG_ERR,
				"remount %s on %s: server not responding",
				remname, fs->fs_mntpnt);
		if (trace > 1)
			(void) fprintf(stderr, gettext("remount FAILED: server not responding\n"));
		return (NFSERR_IO);
	}
	if (stat(fs->fs_mntpnt, &stbuf) < 0) {
		syslog(LOG_ERR, "remount: couldn't stat: %s: %m", 
			fs->fs_mntpnt);
		return (NFSERR_IO);
	}
	if (mount("", fs->fs_mntpnt, fs->fs_mflags | MS_DATA, MNTTYPE_NFS, 
	    &fs->fs_nfsargs, sizeof(fs->fs_nfsargs)) < 0) {
		if (verbose || fs->fs_unmounted++ < 5)
			syslog(LOG_ERR,
				"remount of %s on %s: %m",
				remname, fs->fs_mntpnt);
		if (trace > 1)
			perror(gettext("remount FAILED "));
		return (NFSERR_IO);
	}

	fs->fs_mntpntdev = stbuf.st_dev;
	if (stat(fs->fs_mntpnt, &stbuf) < 0) {
		syslog(LOG_ERR, "remount: couldn't stat: %s: %m",
			fs->fs_mntpnt);
		return (NFSERR_IO);
	}
	fs->fs_mountdev = stbuf.st_dev;

	if (trace > 1) {
		(void) fprintf(stderr, gettext("remount %s OK\n"), remname);
	}
	return (NFS_OK);
}

#define TIME_MAX 16

/*
 * Add one or more entries to /etc/mnttab
 */
void
addtomnttab(rootfs)
	struct filsys *rootfs;
{
	FILE *fp;
	struct filsys *fs;
	struct stat stbuf;
	struct mnttab mnt;
	char remname[MAXPATHLEN];
	char tbuf[TIME_MAX];
	char opts[1024];
	
	fp = fopen(MNTTAB, "a");
	if (fp == NULL) {
		syslog(LOG_ERR, "%s: %m", MNTTAB);
		return;
	}

	if (lockf(fileno(fp), F_LOCK, 0L) < 0) {
		syslog(LOG_ERR, "cannot lock %s: %m", MNTTAB);
		(void) fclose(fp);
		return;
	}
	(void) fseek(fp, 0L, 2); /* guarantee at EOF */

	(void) sprintf(tbuf, "%ld", time(0L));
	mnt.mnt_time = tbuf;

	for (fs = TAIL(struct filsys, fs_q); fs; fs = PREV(struct filsys, fs)) {
		if (fs->fs_rootfs != rootfs)
			continue;

		(void) sprintf(remname, "%s:%s", fs->fs_host, fs->fs_dir);
		mnt.mnt_special = remname;
		mnt.mnt_mountp = fs->fs_mntpnt;
		mnt.mnt_fstype = MNTTYPE_NFS;

		(void) sprintf(opts, "%s,%s=%x", fs->fs_opts,
			MNTOPT_DEV, fs->fs_mountdev);
		mnt.mnt_mntopts = opts;

		if (putmntent(fp, &mnt) <= 0) {
			(void) fclose(fp);
			syslog(LOG_ERR, "%s: %m", MNTTAB);
			return;
		}
	}
	(void) fclose(fp);
	if (stat(MNTTAB, &stbuf) < 0)
		syslog(LOG_ERR, "%s: %m", MNTTAB);
	else
		last_mnttab_time = stbuf.st_mtime;
}

struct mnttab *
dupmnttab(mnt)
	struct mnttab *mnt;
{
	struct mnttab *new;
	void freemnttab();

	new = (struct mnttab *)malloc(sizeof(*new));
	if (new == NULL)
		goto alloc_failed;
	memset((char *)new, 0, sizeof(*new));
	new->mnt_special = strdup(mnt->mnt_special);
	if (new->mnt_special == NULL)
		goto alloc_failed;
	new->mnt_mountp = strdup(mnt->mnt_mountp);
	if (new->mnt_mountp == NULL)
		goto alloc_failed;
	new->mnt_fstype = strdup(mnt->mnt_fstype);
	if (new->mnt_fstype == NULL)
		goto alloc_failed;
	if (mnt->mnt_mntopts) {
		new->mnt_mntopts = strdup(mnt->mnt_mntopts);
		if (new->mnt_mntopts == NULL)
			goto alloc_failed;
	}
	new->mnt_time = strdup(mnt->mnt_time);
	if (new->mnt_time == NULL)
		goto alloc_failed;

	return (new);

alloc_failed:
	syslog(LOG_ERR, "dupmnttab: memory allocation failed");
	freemnttab(new);
	return (NULL);
}

/*
 * Free a single mnttab structure
 */
void
freemnttab(mnt)
	struct mnttab *mnt;
{
	if (mnt) {
		if (mnt->mnt_special)
			free(mnt->mnt_special);
		if (mnt->mnt_mountp)
			free(mnt->mnt_mountp);
		if (mnt->mnt_fstype)
			free(mnt->mnt_fstype);
		if (mnt->mnt_mntopts)
			free(mnt->mnt_mntopts);
		if (mnt->mnt_time)
			free(mnt->mnt_time);
		free(mnt);
	}
}

/*
 * Free a list of mnttab structures
 */
void
freemntlist(mntl)
	struct mntlist *mntl;
{
	struct mntlist *mntl_tmp;

	while (mntl) {
		freemnttab(mntl->mntl_mnt);
		mntl_tmp = mntl;
		mntl = mntl->mntl_next;
		free(mntl_tmp);
	}
}

/*
 *
 */
struct mntlist *
mkmntlist()
{
	FILE *mnttab;
	struct mnttab mnt;
	struct mntlist *mntl_head = NULL;
	struct mntlist *mntl_prev, *mntl;

	mnttab = fopen(MNTTAB, "r+");
	if (mnttab == NULL) {
		syslog(LOG_ERR, "%s: %m", MNTTAB);
		return;
	}

	if (lockf(fileno(mnttab), F_LOCK, 0L) < 0) {
		syslog(LOG_ERR, "cannot lock %s: %m", MNTTAB);
		(void) fclose(mnttab);
		return;
	}

	/*
	 * Build a list of mnntab structs
	 */
	while (getmntent(mnttab, &mnt) == 0) {
		mntl = (struct mntlist *) malloc(sizeof(*mntl));
		if (mntl == NULL)
			goto alloc_failed;
		if (mntl_head == NULL)
			mntl_head = mntl;
		else
			mntl_prev->mntl_next = mntl;
		mntl_prev = mntl;
		mntl->mntl_next = NULL;
		mntl->mntl_mnt = dupmnttab(&mnt);
		if (mntl->mntl_mnt == NULL)
			goto alloc_failed;
	}

	(void) fclose(mnttab);
	return (mntl_head);

alloc_failed:
	freemntlist(mntl_head);
	(void) fclose(mnttab);
	return (NULL);
}

/*
 * Remove one or more entries from the mount table.
 * If mntpnt is non-null then remove the entry
 * for that mount point.
 * Otherwise use rootfs - it is the root fs of
 * a mounted hierarchy.  Remove all entries for
 * the hierarchy.
 */
void
clean_mnttab(mntpnt, rootfs)
	char *mntpnt;
	struct filsys *rootfs;
{
	FILE *mnttab;
	struct mnttab mnt;
	struct stat stbuf;
	struct filsys *fs;
	struct mntlist *mntl_head = NULL;
	struct mntlist *mntl_prev, *mntl;
	int delete;

	mnttab = fopen(MNTTAB, "r+");
	if (mnttab == NULL) {
		syslog(LOG_ERR, "%s: %m", MNTTAB);
		return;
	}

	if (lockf(fileno(mnttab), F_LOCK, 0L) < 0) {
		syslog(LOG_ERR, "cannot lock %s: %m", MNTTAB);
		(void) fclose(mnttab);
		return;
	}

	/*
	 * Read the entire mnttab into memory except for the
	 * entries we're trying to delete.
	 */
	while (getmntent(mnttab, &mnt) == 0) {

		if (mntpnt) {
			if (strcmp(mnt.mnt_mountp, mntpnt) == 0)
				continue;
		} else {
			delete = 0;
			for (fs = rootfs ; fs ; fs = NEXT(struct filsys, fs)) {
				if (strcmp(mnt.mnt_mountp, fs->fs_mntpnt) == 0) {
					delete = 1;
					break;
				}
			}
			if (delete)
				continue;
		}
		mntl = (struct mntlist *) malloc(sizeof(*mntl));
		if (mntl == NULL)
			goto alloc_failed;
		if (mntl_head == NULL)
			mntl_head = mntl;
		else
			mntl_prev->mntl_next = mntl;
		mntl_prev = mntl;
		mntl->mntl_next = NULL;
		mntl->mntl_mnt = dupmnttab(&mnt);
		if (mntl->mntl_mnt == NULL)
			goto alloc_failed;
	}

	/* now truncate the mnttab and write almost all of it back */

	rewind(mnttab);
	if (ftruncate(fileno(mnttab), 0) < 0) {
		syslog(LOG_ERR, "truncate %s: %m", MNTTAB);
		(void) fclose(mnttab);
		return;
	}

	for (mntl = mntl_head ; mntl ; mntl = mntl->mntl_next) {
		if (putmntent(mnttab, mntl->mntl_mnt) <= 0) {
			syslog(LOG_ERR, "putmntent: %m");
			(void) fclose(mnttab);
			return;
		}
	}
	(void) fclose(mnttab);
	freemntlist(mntl_head);

	if (stat(MNTTAB, &stbuf) < 0)
		syslog(LOG_ERR, "%s: %m", MNTTAB);
	else
		last_mnttab_time = stbuf.st_mtime;
	return;

alloc_failed:
	freemntlist(mntl_head);
	(void) fclose(mnttab);
	return;
}
/*
 * Return the value of a numeric option of the form foo=x, if
 * option is not found or is malformed, return 0.
 */
nopt(mnt, opt)
	struct mnttab *mnt;
	char *opt;
{
	int val = 0;
	char *equal;
	char *str;

	if (str = hasmntopt(mnt, opt)) {
		if (equal = strchr(str, '=')) {
			val = atoi(&equal[1]);
		} else {
			syslog(LOG_ERR, "Bad numeric option '%s'", str);
		}
	}
	return (val);
}
