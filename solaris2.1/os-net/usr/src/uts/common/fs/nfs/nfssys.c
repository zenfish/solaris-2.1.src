/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)nfssys.c	1.10	92/08/14 SMI"	/* SVr4.0 1.5	*/

/*
 *  		PROPRIETARY NOTICE (Combined)
 *
 *  This source code is unpublished proprietary information
 *  constituting, or derived under license from AT&T's Unix(r) System V.
 *
 *
 *
 *		Copyright Notice
 *
 *  Notice of copyright on this source code product does not indicate
 *  publication.
 *
 *  	(c) 1986, 1987, 1988, 1989  Sun Microsystems, Inc.
 *  	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#include "sys/types.h"
#include "rpc/types.h"
#include "sys/systm.h"
#include "sys/vfs.h"
#include "sys/errno.h"
#include "sys/cred.h"
#include "sys/siginfo.h"
#include "nfs/nfs.h"
#include "nfs/export.h"
#include "nfs/nfssys.h"
#include "sys/thread.h"

extern int module_keepcnt;

extern int	nfs_svc(struct nfs_svc_args *);
extern void	exit(int, int);
extern int	exportfs(register struct exportfs_args *, register cred_t *);
extern int	nfs_getfh(register struct nfs_getfh_args *, cred_t *);
extern int	nfs_cnvt(register struct nfs_cnvt_args *, cred_t *);
extern int	nfs_revoke_auth(int, uid_t, cred_t *);

/*ARGSUSED*/
int
nfssys(uap, rvp)
	register struct nfssysa	*uap;
	rval_t			*rvp;
{
	module_keepcnt++;

	switch ((int) uap->opcode) {
		case NFS_SVC:
			/* NFS server daemon */
			{
				struct nfs_svc_args    nsa;

				/* export a file system */
				if (copyin((caddr_t) uap->nfssysarg_svc,
				    (caddr_t) &nsa, sizeof (nsa))) {
					module_keepcnt--;
					return (EFAULT);
				} else {
					module_keepcnt--;
					return (nfs_svc(&nsa));
				}
			}

		case ASYNC_DAEMON: {
			/*
			 * XXX - This should be deleted as soon
			 * as the biod's are removed from the build.
			 * XXX - This "simulates" the biod's as far as
			 * the user is concerned, obviating the need to
			 * change the startup scripts that fire up biod's.
			 * -- craigs
			 */
			module_keepcnt--;
			exit(CLD_EXITED, 0);
			/*NOTREACHED*/
		}

		case EXPORTFS:
			/* export a file system */
			{
				struct exportfs_args    ea;
				int			result;

				/* export a file system */
				if (copyin((caddr_t) uap->nfssysarg_exportfs,
					    (caddr_t) &ea, sizeof (ea))) {
					module_keepcnt--;
					return (EFAULT);
				} else {
					result = exportfs(&ea, CRED());
					module_keepcnt--;
					return (result);
				}
			}

		case NFS_GETFH:
			/* get a file handle */
			{
				struct nfs_getfh_args	nga;
				int			result;

				/* export a file system */
				if (copyin((caddr_t) uap->nfssysarg_getfh,
				    (caddr_t) &nga, sizeof (nga))) {
					module_keepcnt--;
					return (EFAULT);
				} else {
					result = nfs_getfh(&nga, CRED());
					module_keepcnt--;
					return (result);
				}
			}

		case NFS_CNVT:
			/* open a file referred to by a file handle */
			{
				int		result;
				result = nfs_cnvt(uap->nfssysarg_cnvt, CRED());
				module_keepcnt--;
				return (result);
			}

		case NFS_REVAUTH:
			/* revoke the cached credentials for the given uid */
			{
				struct nfs_revauth_args	nra;
				int			result;

				if (copyin((caddr_t) uap->nfssysarg_revauth,
					    (caddr_t) &nra, sizeof (nra))) {
					module_keepcnt--;
					return (EFAULT);
				} else {
					result = nfs_revoke_auth(nra.authtype,
							nra.uid, CRED());
					module_keepcnt--;
					return (result);
				}
			}

		default:
			module_keepcnt--;
			return (EINVAL);
	}
}
