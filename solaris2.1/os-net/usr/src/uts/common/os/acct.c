/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)acct.c	1.18	92/07/14 SMI" /* from SVR4.0 1.18 */

#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/acct.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/file.h>
#include <sys/vnode.h>
#include <sys/debug.h>
#include <sys/proc.h>
#include <sys/resource.h>

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>
#include <sys/syscall.h>

extern sysacct();

static struct sysent acctsysent = {
	1,
	0,
	sysacct
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_syscallops;

static struct modlsys modlsys = {
	&mod_syscallops, "accounting", &acctsysent
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlsys, NULL
};

static int module_keepcnt = 0;	/* ok to unload when not busy */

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

extern struct acct	acctbuf;
extern struct vnode	*acctvp;
extern kmutex_t		aclock;

/*
 * Perform process accounting functions.
 */

struct accta {
	char	*fname;
};

/* ARGSUSED */
int
sysacct(uap, rvp)
	register struct accta *uap;
	rval_t *rvp;
{
	struct vnode *vp;
	int error = 0;


	if (!mutex_tryenter(&aclock))
		return (0);
	if (!suser(CRED())) {
		mutex_exit(&aclock);
		return (EPERM);
	}

	module_keepcnt++;		/* can't unload now */
	if (uap->fname == NULL) {
		if (acctvp) {
			error =
			    VOP_CLOSE(acctvp, FWRITE, 1, (offset_t) 0, CRED());
			if (error != 0)
				goto out;
			VN_RELE(acctvp);
			acctvp = NULL;
		}
	} else {
		if (error = vn_open(uap->fname, UIO_USERSPACE, FWRITE,
		    0, &vp, (enum create)0)) {
			/* SVID  compliance */
			if (error == EISDIR)
				error = EACCES;
			goto out;
		}
		if (acctvp && VN_CMP(acctvp, vp)) {
			error = EBUSY;
			goto closevp;
		}
		if (vp->v_type != VREG) {
			error = EACCES;
			goto closevp;
		}
		if (acctvp) {
			error =
			    VOP_CLOSE(acctvp, FWRITE, 1, (offset_t)0, CRED());
			if (error != 0)
				goto closevp;
			VN_RELE(acctvp);
		}
		acctvp = vp;
	}
	goto out;
closevp:
	(void) VOP_CLOSE(vp, FWRITE, 1, (offset_t)0, CRED());
	VN_RELE(vp);
out:
	mutex_exit(&aclock);
	module_keepcnt--;		/* ok to unload now */
	return (error);
}

/*
 * Produce a pseudo-floating point representation
 * with 3 bits base-8 exponent, 13 bits fraction.
 */

static int
compress(t)
	register time_t t;
{
	register exp = 0, round = 0;

	while (t >= 8192) {
		exp++;
		round = t&04;
		t >>= 3;
	}
	if (round) {
		t++;
		if (t >= 8192) {
			t >>= 3;
			exp++;
		}
	}
	return ((exp<<13) + t);
}

/*
 * On exit, write a record on the accounting file.
 */

void
#ifdef __STDC__
acct(char st)
#else
acct(st)
	char st;
#endif
{
	register struct vnode *vp;
	register struct cred *cr;
	register struct proc *p;

	/*
	 * This only gets called from exit after all lwp's have exited so no
	 * cred locking is needed.
	 */
	p = curproc;
	mutex_enter(&aclock);
	if ((vp = acctvp) == NULL) {
		mutex_exit(&aclock);
		return;
	}
	bcopy(u.u_comm, acctbuf.ac_comm, sizeof (acctbuf.ac_comm));
	acctbuf.ac_btime = u.u_start;
	acctbuf.ac_utime = compress(ttoproc(curthread)->p_utime);
	acctbuf.ac_stime = compress(ttoproc(curthread)->p_stime);
	acctbuf.ac_etime = compress(lbolt - u.u_ticks);
	acctbuf.ac_mem = compress(u.u_mem);
	acctbuf.ac_io = compress(p->p_ru.ioch);
	acctbuf.ac_rw = compress(p->p_ru.inblock + p->p_ru.oublock);
	cr = CRED();
	acctbuf.ac_uid = cr->cr_ruid;
	acctbuf.ac_gid = cr->cr_rgid;
	acctbuf.ac_tty = cttydev(ttoproc(curthread));
	acctbuf.ac_stat = st;
	acctbuf.ac_flag = (u.u_acflag | AEXPND);
	(void) vn_rdwr(UIO_WRITE, vp, (caddr_t) &acctbuf,
	    sizeof (acctbuf), 0, UIO_SYSSPACE, IO_APPEND,
	    RLIM_INFINITY, cr, (int *)NULL);
	mutex_exit(&aclock);
}
