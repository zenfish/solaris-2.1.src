#ident	"@(#)lookup.c	1.17	92/07/14 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * This file contains the file lookup code for NFS.
 */


#include <rpc/types.h>
#include <rpc/auth.h>
#include <rpc/xdr.h>
#include <rpc/rpc_msg.h>
#include <sys/t_lock.h>
#include <rpc/clnt.h>
#include <nfs_prot.h>
#include <mount.h>
#include <pathname.h>
#include <sys/errno.h>
#include <sys/promif.h>
#include <local.h>

/*
 * starting at current directory (root for us), lookup the pathname.
 * return the file handle of said file.
 */
static char lkup_path[NFS_MAXPATHLEN];	/* pn_alloc doesn't */
static char symlink_path[NFS_MAXPATHLEN];	/* ditto */
static char path_tmp[NFS_MAXPATHLEN];	/* used for symlinks */

int
lookup(pathname, cur_file)
	char *pathname;		/* pathname to lookup */
	struct nfs_file *cur_file;

{
	extern char lkup_path[];
	struct pathname pnp;
	register int error = 0;
	pnp.pn_buf = &lkup_path[0];

	bzero(pnp.pn_buf, NFS_MAXPATHLEN);

	error = pn_get(pathname, &pnp);
	if (error)
		return (error);
	error = lookuppn(&pnp, cur_file);
	return (error);
}

int
lookuppn(pnp, cfile)
	struct pathname *pnp;
	struct nfs_file *cfile;

{
	extern void nfs_error();
	extern enum clnt_stat rpc_call();
	extern char path_tmp[];
	enum clnt_stat status;
	char component[NFS_MAXNAMLEN+1];	/* buffer for component */
	int nlink = 0;
	int lookup_flags;
	diropargs dirop;
	diropargs *diropp = &dirop;
	int error = 0;
	diropres res_lookup;
	extern struct nfs_file roothandle;	/* from nfs_mountroot() */
	extern struct nfs_file current_file;	/* current file */

	*cfile = roothandle;	/* structure copy - start at the root. */
begin:
	/*
	 * Each time we begin a new name interpretation (e.g.
	 * when first called and after each symbolic link is
	 * substituted), we allow the search to start at the
	 * root directory if the name starts with a '/', otherwise
	 * continuing from the current directory.
	 */
	component[0] = '\0';
	if (pn_peekchar(pnp) == '/') {
		*cfile = roothandle;
		pn_skipslash(pnp);
	}

next:
	/*
	 * Make sure we have a directory.
	 */
	if (cfile->type != NFDIR) {
		error = ENOTDIR;
		goto bad;
	}
	/*
	 * Process the next component of the pathname.
	 */
	error = pn_stripcomponent(pnp, component);
	if (error)
		goto bad;

	/*
	 * Check for degenerate name (e.g. / or "")
	 * which is a way of talking about a directory,
	 * e.g. "/." or ".".
	 */
	if (component[0] == '\0') {
		return (0);
	}

	/*
	 * Handle "..": two special cases.
	 * 1. If at root directory (e.g. after chroot)
	 *    then ignore it so can't get out.
	 * 2. If this vnode is the root of a mounted
	 *    file system, then replace it with the
	 *    vnode which was mounted on so we take the
	 *    .. in the other file system.
	 */
	if (strcmp(component, "..") == 0) {
		if (cfile == &roothandle)
			goto skip;
	}

	/*
	 * Perform a lookup in the current directory.
	 */
	bcopy (&cfile->fh, &diropp->dir, FHSIZE);
	diropp->name = component;
	status = rpc_call((u_long)NFS_PROGRAM, (u_long)NFS_VERSION,
	    (u_long)NFSPROC_LOOKUP, xdr_diropargs, (caddr_t)diropp,
	    xdr_diropres, (caddr_t)&res_lookup, 0, 0, 0, AUTH_UNIX);
	if (status != RPC_SUCCESS) {
		printf("lookup: RPC error.\n");
		return (-1);
	}
	if (res_lookup.status != NFS_OK) {
		nfs_error(res_lookup.status);
		return (res_lookup.status);
	}

	/*
	 * If we hit a symbolic link and there is more path to be
	 * translated or this operation does not wish to apply
	 * to a link, then place the contents of the link at the
	 * front of the remaining pathname.
	 */
	if (res_lookup.diropres_u.diropres.attributes.type == NFLNK) {
		struct pathname linkpath;
		/*
		 * pn_alloc() doesn't allocate space anymore.
		 */
		linkpath.pn_buf = &path_tmp[0];

		nlink++;
		if (nlink > MAXSYMLINKS) {
			error = ELOOP;
			goto bad;
		}
		error = getsymlink(&res_lookup.diropres_u.diropres.file,
		    &linkpath);
		if (error)
			goto bad;
		if (pn_pathleft(&linkpath) == 0)
			(void) pn_set(&linkpath, ".");
		error = pn_combine(pnp, &linkpath);	/* linkpath before pn */
		if (error)
			goto bad;
		goto begin;
	}

	bcopy(&res_lookup.diropres_u.diropres.file, &cfile->fh, FHSIZE);
	cfile->type = (int)res_lookup.diropres_u.diropres.attributes.type;
	cfile->status = res_lookup.status;

skip:
	/*
	 * Skip to next component of the pathname.
	 * If no more components, return last directory (if wanted)  and
	 * last component (if wanted).
	 */
	if (pn_pathleft(pnp) == 0) {
		(void) pn_set(pnp, component);
		return (0);
	}
	/*
	 * skip over slashes from end of last component
	 */
	pn_skipslash(pnp);

	goto next;
bad:
	/*
	 * Error.
	 */
	return (error);

}

/*
 * Gets symbolic link into pathname.
 */
int
getsymlink(fh, pnp)
	struct nfs_fh *fh;
	struct pathname *pnp;
{
	extern void nfs_error();
	extern enum clnt_stat rpc_call();
	extern char symlink_path[];
	enum clnt_stat status;
	register int error;
	struct readlinkres linkres;
	int resid = NFS_MAXPATHLEN;

	/*
	 * linkres needs buffer to place path data into:
	 */
	linkres.readlinkres_u.data = &symlink_path[0];

	pn_alloc(pnp); /* this really just sets up the structure, no alloc */

	status = rpc_call((u_long)NFS_PROGRAM, (u_long)NFS_VERSION,
	    (u_long)NFSPROC_READLINK, xdr_nfs_fh, (caddr_t)fh,
	    xdr_readlinkres, (caddr_t)&linkres, 0, 0, 0, AUTH_UNIX);
	if (status != RPC_SUCCESS) {
		printf("getsymlink: RPC call failed.\n");
		return (-1);
	}
	if (linkres.status != NFS_OK) {
		nfs_error(linkres.status);
		return (linkres.status);
	} else {
		resid -= (strlen(linkres.readlinkres_u.data) + 1);
		bcopy (linkres.readlinkres_u.data, pnp->pn_buf,
		    NFS_MAXPATHLEN - resid);
	}
	pnp->pn_pathlen = NFS_MAXPATHLEN - resid;
	return (linkres.status);
}
