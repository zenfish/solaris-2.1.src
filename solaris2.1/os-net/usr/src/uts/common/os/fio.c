/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)fio.c	1.30	92/08/13 SMI"	/* SVr4.0 1.25	*/

#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/conf.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/proc.h>
#include <sys/var.h>
#include <sys/cpuvar.h>
#include <sys/open.h>
#include <sys/cmn_err.h>
#include <sys/priocntl.h>
#include <sys/procset.h>
#include <sys/debug.h>
#include <sys/kmem.h>


unsigned int filecnt;
static struct file *file;
static kmutex_t fiolock;
static int getf_internal(int, struct file **, int);

/*
 * Convert a user supplied file descriptor into a pointer to a file
 * structure.  Only task is to check range of the descriptor (soft
 * resource limit was enforced at open time and shouldn't be checked
 * here).
 */
int
getf(fd, fpp)
	register int fd;
	struct file **fpp;
{
	return (getf_internal(fd, fpp, 0));
}

int
getandset(fd, fpp)
	register int fd;
	struct file **fpp;
{
	return (getf_internal(fd, fpp, 1));
}

static int
getf_internal(register int fd, struct file **fpp, int setfd2NULL)
{
	register struct ufchunk *ufp;
	register struct file *fp;
	register struct user *up;
	register int lwpcnt;

	if (fd < 0)
		return (EBADF);

	up = PTOU(curproc);
	/*
	 * This is a performance hack.  If lwpcnt is 1 then we are the only
	 * lwp so don't bother acquiring u_flock because there is no other
	 * thread that can mess with uf_ofile.
	 */
	lwpcnt = curproc->p_lwpcnt;
	/*
	 * Most commonly fd will be small -- optimize this case.  Note
	 * that code elsewhere must guarantee (up->u_nofiles >= NFPCHUNK).
	 */
	if (fd < NFPCHUNK)  {
		if (lwpcnt != 1)
			mutex_enter(&up->u_flock);
		if ((fp = up->u_flist.uf_ofile[fd]) == NULLFP) {
			if (lwpcnt != 1)
				mutex_exit(&up->u_flock);
			return (EBADF);
		}
		mutex_enter(&fp->f_tlock);
		fp->f_refcnt++;
		if (setfd2NULL) {
			up->u_flist.uf_ofile[fd] = NULLFP;
			up->u_flist.uf_pofile[fd] &= ~FRESERVED;
		}
		mutex_exit(&fp->f_tlock);
#ifdef C2_AUDIT
		/*
		 * archive per file audit data
		 */
		if (audit_active)
			audit_getf(fp, fpp);
#endif
		if (lwpcnt != 1)
			mutex_exit(&up->u_flock);
		*fpp = fp;
		return (0);
	}

	if (lwpcnt != 1)
		mutex_enter(&up->u_flock);
	if (fd >= up->u_nofiles) {
		if (lwpcnt != 1)
			mutex_exit(&up->u_flock);
		return (EBADF);
	}

	ufp = &up->u_flist;
	do  {
		fd -= NFPCHUNK;
		ufp = ufp->uf_next;
	} while (fd >= NFPCHUNK);

	if ((fp = ufp->uf_ofile[fd]) == NULLFP) {
		if (lwpcnt != 1)
			mutex_exit(&up->u_flock);
		return (EBADF);
	}

	mutex_enter(&fp->f_tlock);
	fp->f_refcnt++;
	if (setfd2NULL) {
		ufp->uf_ofile[fd] = NULLFP;
		ufp->uf_pofile[fd] &= ~FRESERVED;
	}
	mutex_exit(&fp->f_tlock);
#ifdef C2_AUDIT
	/*
	 * archive per file audit data
	 */
	if (audit_active)
		audit_getf(fp, fpp);
#endif
	if (lwpcnt != 1)
		mutex_exit(&up->u_flock);
	*fpp = fp;
	return (0);
}


/*
 * Decrement f_refcnt.
 */
void
releasef(fp)
	file_t *fp;
{
	mutex_enter(&fp->f_tlock);
	fp->f_refcnt--;
	cv_signal(&fp->f_done);
	mutex_exit(&fp->f_tlock);
}

/*
 * Close all open file descriptors for the current process.
 */
void
closeall(flag)
	register int flag;
{
	register i;
	file_t *fp;
	register struct ufchunk *ufp;
	register struct proc *p = curproc;

	/*
	 * Don't worry about holding the u_flock because this routine only
	 * gets called when exiting so there should only be one lwp.
	 */
	ASSERT(p->p_lwprcnt == 1);
	for (ufp = &PTOU(p)->u_flist; ufp != NULL; ufp = ufp->uf_next)
		for (i = 0; i < NFPCHUNK; i++) {
			if ((fp = ufp->uf_ofile[i]) != NULLFP) {
				if (flag)
					ufp->uf_ofile[i] = NULLFP;
				mutex_enter(&fp->f_tlock);
				fp->f_refcnt++;
				mutex_exit(&fp->f_tlock);
				closef(fp);
			}
		}
}

/*
 * Internal form of close.  Decrement reference count on file
 * structure.  Decrement reference count on the vnode following
 * removal of the referencing file structure.
 */
int
closef(fp)
	register struct file *fp;
{
	register struct vnode *vp;
	register int error;
	int count;
	int flag;
	offset_t offset;

	/*
	 * Sanity check.
	 */
	if (fp == NULL)
		return (0);

#ifdef C2_AUDIT
	/*
	 * audit close of file (may be exit)
	 */
	if (audit_active)
		audit_closef(fp);
#endif

	mutex_enter(&fp->f_tlock);
	if (fp->f_count <= 0) {
		fp->f_refcnt--;
		cv_signal(&fp->f_done);
		mutex_exit(&fp->f_tlock);
		return (0);
	}
	count = fp->f_count--;
	flag = fp->f_flag;
	offset = fp->f_offset;
	if (fp->f_refcnt <= 0)
		cmn_err(CE_PANIC, "fp->f_refcnt <= 0");
#ifdef ASYNCIO
	stop_aio(ttoproc(curthread), fp);	/* stop any async I/O */
#endif /* ASYNCIO */


	vp = fp->f_vnode;
	if (count == 1) {

		/*
		 * If count == 1, f_count == 0 since lock is held
		 */
		while (fp->f_refcnt > 1 && fp->f_count == 0)
			cv_wait(&fp->f_done, &fp->f_tlock);

		/*
		 * We must check f_count again because one of the readers
		 * could have bumped up the count. The VDUP case of copen
		 * and some streams code among others will bump the count.
		 * If that happens we are no longer the last close so we
		 * should just call VOP_CLOSE and return.
		 */
		ASSERT(fp->f_refcnt >= 1);
		if (fp->f_count >= 1)
			count = fp->f_count + 1;
	}

	error = VOP_CLOSE(vp, flag, count, offset, fp->f_cred);

	if (count > 1) {
		fp->f_refcnt--;
		cv_signal(&fp->f_done);
		mutex_exit(&fp->f_tlock);
		return (error);
	}
	if ((fp->f_refcnt != 1) || (fp->f_count != 0))
		cmn_err(CE_PANIC, "(fp->f_refcnt != 1) || (fp->f_count != 0)");
	mutex_exit(&fp->f_tlock);

#ifdef XENIX_MERGE
	if (vp->v_type == VXNAM)
		closesem(fp, vp);
	vp->v_flag &= ~VXLOCKED;
#endif XENIX_MERGE

	VN_RELE(vp);
#ifdef C2_AUDIT
	/*
	 * deallocate resources to audit_data
	 */
	if (audit_active)
		audit_unfalloc(fp);
#endif
	crfree(fp->f_cred);
	fp->f_count = 0;
	mutex_enter(&fiolock);
	if (fp->f_prev)
		fp->f_prev->f_next = fp->f_next;
	else
		file = fp->f_next;
	if (fp->f_next)
		fp->f_next->f_prev = fp->f_prev;
	filecnt--;
	mutex_destroy(&fp->f_tlock);
	mutex_exit(&fiolock);
	kmem_free((caddr_t)fp, sizeof (file_t));
	return (error);
}

/*
 * Allocate a user file descriptor greater than or equal to "start" (supplied).
 * It marks the slot FRESERVED so that other threads won't grab the same
 * file descriptor.
 */
int
ufalloc(start, fdp)
	int start;
	int *fdp;
{
	register struct user *up = PTOU(curproc);
	register struct ufchunk *ufp;
	register int filelimit = up->u_rlimit[RLIMIT_NOFILE].rlim_cur;
	register int i, j;
	int listend;

	mutex_enter(&up->u_flock);
top:
	i = start;
	listend = 0;
	if (i < up->u_nofiles) {
		ufp = &up->u_flist;
		for (j = i; j >= NFPCHUNK; j -= NFPCHUNK)
			ufp = ufp->uf_next;
		while (j < NFPCHUNK) {
			if (i >= filelimit)
				goto overlimit;
			if (ufp->uf_ofile[j] == NULL &&
			    (ufp->uf_pofile[j] & FRESERVED) != FRESERVED) {
				ufp->uf_pofile[j] = FRESERVED;
				mutex_exit(&up->u_flock);
				*fdp = i;
				return (0);
			}
			i++;
			j++;
			if (j >= NFPCHUNK) {
				j = 0;
				if (ufp->uf_next == NULL) {
					listend = 1;
					break;
				} else
					ufp = ufp->uf_next;
			}
		}
	} else if (i >= filelimit)
		goto overlimit;
	if (up->u_nofiles >= filelimit)
		goto overlimit;

	/*
	 * We need to allocate another file chunk.
	 * We may loop through all of this code more than once,
	 * but this is presumably a rare event.
	 * We are holding the file lock mutex throughout this
	 * operation, which is not necessarily needed.
	 */
	if (!listend)
		for (ufp = &up->u_flist; ufp->uf_next; ufp = ufp->uf_next)
			;
	if ((ufp->uf_next = (struct ufchunk *)kmem_zalloc(
	    sizeof (struct ufchunk), 0)) == NULL) {
		mutex_exit(&up->u_flock);
		return (ENOMEM);
	}
	up->u_nofiles += NFPCHUNK;
	goto top;

overlimit:
	mutex_exit(&up->u_flock);
	return (EMFILE);
}

/*
 * Allocate a user file descriptor and a file structure.
 * Initialize the descriptor to point at the file structure.
 *
 * file table overflow -- if there are no available file structures.
 */
int
falloc(vp, flag, fpp, fdp)
	struct vnode *vp;
	int flag;
	struct file **fpp;
	int *fdp;
{
	register struct file *fp;
	int fd;
	register int error;

	if (error = ufalloc(0, &fd))
		return (error);
	if ((fp = (file_t *)kmem_alloc(sizeof (file_t), 0)) == NULL) {
		/*
		 * Deallocate the fd just reserved by ufalloc().
		 */
		setf(fd, NULLFP);
		cmn_err(CE_NOTE, "KERNEL: Could not allocate file table entry");
		CPU_STAT_ADD(CPU, cpu_sysinfo.fileovf, 1);
		return (ENFILE);
	}
	mutex_init(&fp->f_tlock, "short term fp lock", MUTEX_DEFAULT,
		DEFAULT_WT);
	/*
	 * falloc returns the fp write locked so lets do it now before
	 * we add it to the file list.
	 */
	mutex_enter(&fp->f_tlock);
	fp->f_count = 1;
	fp->f_flag = flag;
	fp->f_vnode = vp;
	fp->f_offset = 0;
	fp->f_refcnt = 0;
	cv_init(&fp->f_done, "fp cv", CV_DEFAULT, NULL);
	fp->f_audit_data = 0;
	crhold(fp->f_cred = CRED());
#ifdef C2_AUDIT
	/*
	 * allocate resources to audit_data
	 */
	if (audit_active)
		audit_falloc(fp);
#endif
	*fpp = fp;
	*fdp = fd;
	mutex_enter(&fiolock);
	if (file)
		file->f_prev = fp;
	fp->f_next = file;
	fp->f_prev = NULLFP;
	file = fp;
	filecnt++;
	mutex_exit(&fiolock);
	return (0);
}

void
finit()
{
	mutex_init(&fiolock, "file table lock", MUTEX_DEFAULT, DEFAULT_WT);
	file = NULLFP;
	filecnt = 0;
}

void
unfalloc(fp)
	register struct file *fp;
{
	ASSERT(MUTEX_HELD(&fp->f_tlock));
	if (--fp->f_count <= 0) {
		mutex_enter(&fiolock);
		if (fp->f_prev)
			fp->f_prev->f_next = fp->f_next;
		else
			file = fp->f_next;
		if (fp->f_next)
			fp->f_next->f_prev = fp->f_prev;
		filecnt--;
		mutex_exit(&fiolock);
#ifdef C2_AUDIT
		/*
		 * deallocate resources to audit_data
		 */
		if (audit_active)
			audit_unfalloc(fp);
#endif
		crfree(fp->f_cred);
		mutex_destroy(&fp->f_tlock);
		kmem_free(fp, sizeof (file_t));
	} else
		mutex_exit(&fp->f_tlock);
}

/*
 * Given a file descriptor, set the user's
 * file pointer to the given parameter.
 */
void
setf(fd, fp)
	int fd;
	struct file *fp;
{
	register int i;
	register struct ufchunk *ufp;

#ifdef C2_AUDIT
	if (audit_active)
		audit_setf(fp, fd);
#endif /* C2_AUDIT */

	mutex_enter(&u.u_flock);
	if (fd < 0 || fd >= u.u_nofiles)
		cmn_err(CE_PANIC, "fd < 0 || fd >= u.u_nofiles");
	ufp = &u.u_flist;
	for (i = fd; i >= NFPCHUNK; i -= NFPCHUNK)
		ufp = ufp->uf_next;
	ufp->uf_ofile[i] = fp;

	/*
	 * Clear the reserved bit since we don't need it any more.
	 */
	ufp->uf_pofile[i] &= ~FRESERVED;
	mutex_exit(&u.u_flock);
}

/*
 * Given a file descriptor, return the user's file flags.
 */
char
getpof(fd)
	int fd;
{
	register int i;
	register struct ufchunk *ufp;
	char flag;

	mutex_enter(&u.u_flock);
	if (fd >= u.u_nofiles) {
		mutex_exit(&u.u_flock);
		return (0);
	}
	ufp = &u.u_flist;
	for (i = fd; i >= NFPCHUNK; i -= NFPCHUNK)
		ufp = ufp->uf_next;
	flag = ufp->uf_pofile[i];
	mutex_exit(&u.u_flock);
	return (flag);
}

/*
 * Given a file descriptor and file flags,
 * set the user's file flags.
 */

void
#ifdef __STDC__
setpof(int fd, char flags)
#else
setpof(fd, flags)
	int fd;
	char flags;
#endif
{
	register int i;
	register struct ufchunk *ufp;

	mutex_enter(&u.u_flock);
	if (fd < 0 || fd >= u.u_nofiles)
		cmn_err(CE_PANIC, "fd < 0 || fd >= u.u_nofiles");
	ufp = &u.u_flist;
	for (i = fd; i >= NFPCHUNK; i -= NFPCHUNK)
		ufp = ufp->uf_next;
	ufp->uf_pofile[i] = flags;
	mutex_exit(&u.u_flock);
}

/*
 * Allocate a file descriptor and assign it to the vnode "*vpp",
 * performing the usual open protocol upon it and returning the
 * file descriptor allocated.  It is the responsibility of the
 * caller to dispose of "*vpp" if any error occurs.
 */
int
fassign(vpp, mode, fdp)
	struct vnode **vpp;
	int mode;
	int *fdp;
{
	struct file *fp;
	register int error;
	int fd;

	if (error = falloc((struct vnode *)NULL, mode & FMASK, &fp, &fd))
		return (error);
	if (error = VOP_OPEN(vpp, mode, fp->f_cred)) {
		setf(fd, NULLFP);
		unfalloc(fp);
		return (error);
	}
	fp->f_vnode = *vpp;
	mutex_exit(&fp->f_tlock);
	/*
	 * Fill in the slot falloc reserved.
	 */
	setf(fd, fp);
	*fdp = fd;
	return (0);
}

/*
 * This is called from fork to bump up the counts on all of the file pointers
 * since there is a new process pointing at them.  Since it is called
 * when there is only 1 lwp we don't need to hold the u_flock.  Fork
 * used to call getf for every fd.  This routine is much more efficient than
 * that and also reduces the amount of locking.
 */
void
bump_fcnts(p)
	struct proc *p;
{
	register int i;
	register struct ufchunk *ufp;
	struct file *fp;

	for (ufp = &PTOU(p)->u_flist; ufp != NULL; ufp = ufp->uf_next)
		for (i = 0; i < NFPCHUNK; i++) {
			if ((fp = ufp->uf_ofile[i]) != NULLFP) {
				mutex_enter(&fp->f_tlock);
				fp->f_count++;
				mutex_exit(&fp->f_tlock);
			}
		}
}

/*
 * This is called from exec to close all fd's that have the FCLOSEXEC flag
 * set.  Since it is called when there is only 1 lwp we don't need to hold
 * the u_flock.  Exec * used to call getf for every fd.  As with bump_fcnts
 * above, this routine is much more efficient than that and also reduces
 * the amount of locking.
 */
void
close_exec(p)
	struct proc *p;
{
	register int i;
	register struct ufchunk *ufp;
	struct file *fp;

	for (ufp = &PTOU(p)->u_flist; ufp != NULL; ufp = ufp->uf_next)
		for (i = 0; i < NFPCHUNK; i++) {
			if ((ufp->uf_pofile[i] & FCLOSEXEC) &&
			    (fp = ufp->uf_ofile[i]) != NULLFP) {
				ufp->uf_ofile[i] = NULLFP;
				mutex_enter(&fp->f_tlock);
				fp->f_refcnt++;
				mutex_exit(&fp->f_tlock);
				closef(fp);
			}
		}
}
