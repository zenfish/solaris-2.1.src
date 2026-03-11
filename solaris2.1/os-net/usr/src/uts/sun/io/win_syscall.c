/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)win_syscall.c	1.11	92/07/28 SMI"
		/* SunOS-4.1 1.2	*/

/*
 * SunWindows kernel equivalents of selected user process level calls,
 * i.e, dup and read.
 */

#include <sys/param.h>
#include <sys/user.h>
#include <sys/uio.h>
#include <sys/file.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/fs/snode.h>
#include <sys/sysmacros.h>	/* for MIN */

/*
 * Kludge to do reads on streams from within the kernel; used by the
 * window system.  Never blocks; reads are always treated as no-delay
 * reads.  Never lowers interrupt priority; this routine is run from
 * a "timeout" routine.
 */
int
strkread(stp, bufptr, len_ptr)
	register struct stdata *stp;
	caddr_t bufptr;
	int *len_ptr;
{
	register mblk_t *bp, *nbp;
	register int n;
	char rflg;
	register int len;

	if (stp->sd_flag&(STRDERR|STPLEX))
		return ((stp->sd_flag&STPLEX) ? EINVAL : stp->sd_rerror);

	/* loop terminates when len == 0 or when no more data */
	len = *len_ptr;
	rflg = 0;
	enterq(RD(stp->sd_wrq));
	for (;;) {
		if (!(bp = getq(RD(stp->sd_wrq))))
			goto done;

		switch (bp->b_datap->db_type) {

		case M_DATA:
			/*
			 * Strip off leading zero-length message
			 * blocks, making sure that at least one
			 * block remains.
			 */
			while (bp->b_cont && (bp->b_rptr >= bp->b_wptr)) {
				nbp = bp;
				bp = bp->b_cont;
				freeb(nbp);
			}

			if ((bp->b_wptr - bp->b_rptr) == 0) {
				/*
				 * if already read data put zero
				 * length message back on queue else
				 * free msg and return 0.
				 */
				if (rflg)
					putbq(RD(stp->sd_wrq), bp);
				else
					freemsg(bp);
				goto done;
			}

			rflg = 1;
			while (bp && len) {
				if (n = MIN(len, bp->b_wptr - bp->b_rptr))
					bcopy((caddr_t)bp->b_rptr, bufptr,
					    (u_int)n);

				bp->b_rptr += n;
				bufptr += n;
				len -= n;
				while (bp && (bp->b_rptr >= bp->b_wptr)) {
					nbp = bp;
					bp = bp->b_cont;
					freeb(nbp);
				}
			}

			/*
			 * The data may have been the leftover of a PCPROTO, so
			 * if none are left reset the STRPRI flag just in case.
			 */
			if (bp) {
				/*
				 * Have remaining data in message.
				 */
				putbq(RD(stp->sd_wrq), bp);
			} else
				stp->sd_flag &= ~STRPRI;

			if (len == 0)
				goto done;
			continue;

		case M_PROTO:
		case M_PCPROTO:
		case M_PASSFP:
			/*
			 * Only data messages are readable.
			 * Any others generate an error.
			 */
			putbq(RD(stp->sd_wrq), bp);
			leaveq(RD(stp->sd_wrq));
			return (EBADMSG);

		default:
			/*
			 * Garbage on stream head read queue
			 */
			freemsg(bp);
			break;
		}
	}

done:
	leaveq(RD(stp->sd_wrq));
	if ((*len_ptr -= len) == 0)
		return (EWOULDBLOCK);	/* nothing read */
	return (0);
}


/*
 * Dup file descriptor for device opened by user for kernel use.
 * XXX: Should create your own specfs vnode for this and use VOP_OPEN/VOP_CLOSE.
 */
int
kern_dupfd(int fd, struct file **fpp)
{
	register struct file *fp;
	int error;
	extern int getf(int, struct file **);

	if ((error = getf(fd, fpp)) != 0)  {
#ifdef WINDEVDEBUG
		printf("getf error number %d\n", error);
#endif
		*fpp = NULL;
		return (error);
	}

	fp = *fpp;
	mutex_enter(&fp->f_tlock);
	fp->f_count++;
	mutex_exit(&fp->f_tlock);

	releasef(fp);
	*fpp = fp;
	return (0);
}

int
kern_read(vp, buf, len_ptr)
	struct	vnode *vp;
	caddr_t	buf;
	int	*len_ptr;
{
	int error;

	error = strkread(vp->v_stream, buf, len_ptr);
	/*
	 * If any data was read, mark the vnode as accessed.
	 */
	if (*len_ptr != 0)
		smark(VTOS(vp), SACC);
	return (error);
}
