/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)connld.c	1.18	92/08/26 SMI"	/* SVr4 1.8	*/

/*
 * This module establishes a unique connection on
 * a STREAMS-based pipe.
 */
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/fstyp.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/fs/fifonode.h>

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/conf.h>
#include <sys/modctl.h>

extern struct streamtab conninfo;

static struct fmodsw fsw = {
	"connld",
	&conninfo,
	D_NEW | D_MTSAFE
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_strmodops;

static struct modlstrmod modlstrmod = {
	&mod_strmodops, "Streams-based pipes", &fsw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlstrmod, NULL
};

static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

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

#endif /* BUILD_STATIC */

/*
 * Define local and external routines.
 */
int connopen(), connclose(), connput();
struct vnode *connvnode();
extern int fifo_close(), fifo_stropen();
extern int strclose(), do_sendfp(), falloc();
extern void setf(), unfalloc();
extern struct qinit strdata;

/*
 * Define STREAMS header information.
 */
static struct module_info conn_info = {
	1003,
	"conn",
	0,
	INFPSZ,
	STRHIGH,
	STRLOW
};
static struct qinit connrinit = {
	connput,
	NULL,
	connopen,
	connclose,
	NULL,
	&conn_info,
	NULL
};
static struct qinit connwinit = {
	connput,
	NULL,
	NULL,
	NULL,
	NULL,
	&conn_info,
	NULL
};
struct streamtab conninfo = {
	&connrinit,
	&connwinit
};

/*
 * For each invocation of connopen(), create a new pipe. One end of the pipe
 * is sent to the process on the other end of this STREAM. The vnode for
 * the other end is returned to the open() system call as the vnode for
 * the opened object.
 *
 * On the first invocation of connopen(), a flag is set and the routine
 * returns 0, since the first open corresponds to the pushing of the module.
 */
/*ARGSUSED*/
int
connopen(rqp, devp, flag, sflag, crp)
queue_t *rqp;
dev_t *devp;
int flag;
int sflag;
cred_t *crp;
{
	register int error = 0;
	struct vnode *vp1;
	struct vnode *vp2;
	struct vnode *streamvp = NULL;
	extern int makepipe();
	struct file *filep;
	struct fifonode *streamfnp = NULL;
	struct fifonode *matefnp = NULL;
	int fd;

	module_keepcnt++;

	if ((streamvp = connvnode(rqp)) == NULL) {
		module_keepcnt--;
		return (EINVAL);
	}
	/*
	 * CONNLD is only allowed to be pushed onto a "pipe" that has both
	 * of its ends open.
	 */
	if (streamvp->v_type != VFIFO) {
		module_keepcnt--;
		return (EINVAL);
	}
	if (!(VTOF(streamvp)->fn_flag & ISPIPE) ||
		!(VTOF(streamvp)->fn_mate)) {
			module_keepcnt--;
			return (EPIPE);
	}
	/*
	 * If this is the first time CONNLD was opened while on this stream,
	 * it is being pushed. Therefore, set a flag and return 0.
	 */
	if ((int)rqp->q_ptr == 0) {
		rqp->q_ptr = (caddr_t)1;
		qprocson(rqp);
		return (0);
	}
	/*
	 * Get two vnodes that will represent the pipe ends for the new pipe.
	 */
	if (makepipe(&vp1, &vp2)) {
		module_keepcnt--;
		return (ENOMEM);
	}
	/*
	 * Allocate a file descriptor and file pointer for one of the pipe
	 * ends. The file descriptor will be used to send that pipe end to
	 * the process on the other end of this stream.
	 */
	if (error = falloc(vp1, FWRITE|FREAD, &filep, &fd)) {
		VN_RELE(vp1);
		VN_RELE(vp2);
		module_keepcnt--;
		return (error);
	}
	/*
	 * Clear out the reserved slot since I don't need the fd.
	 */
	setf(fd, NULLFP);
	filep->f_refcnt++;
	mutex_exit(&filep->f_tlock);
	/*
	 * Create two new stream heads and attach them to the two vnodes for
	 * the new pipe.
	 */
	if ((error = fifo_stropen(&vp1, 0, filep->f_cred, 0)) ||
		(error = fifo_stropen(&vp2, 0, filep->f_cred, 0))) {
			if (vp1->v_stream)
				strclose(vp1, 0, filep->f_cred);
			goto out2;
	}
	/*
	 * Twist queue pointers so that write queue points to read queue.
	 */
	vp1->v_stream->sd_wrq->q_next = RD(vp2->v_stream->sd_wrq);
	vp2->v_stream->sd_wrq->q_next = RD(vp1->v_stream->sd_wrq);
	/*
	 * Tell each pipe end about its mate.
	 */
	VTOF(vp1)->fn_mate = vp2;
	VTOF(vp2)->fn_mate = vp1;
	/*
	 * Send one end of the new pipe to the process on the other
	 * end of this pipe and block until the other process
	 * received it.
	 * If the other process exits without receiving it, fail this open
	 * request.
	 */
	streamfnp = VTOF(streamvp);
	ASSERT(MUTEX_HELD(&streamfnp->fn_lock->flk_lock));
	matefnp = VTOF(streamfnp->fn_mate);
	matefnp->fn_flag |= FIFOSEND;
	error = do_sendfp(streamvp->v_stream, filep, crp);
	if (error != 0)
		goto out;

	while (matefnp->fn_flag & FIFOSEND) {
		if (!cv_wait_sig(&matefnp->fn_unique_cv,
		    &streamfnp->fn_lock->flk_lock)) {
			error = EINTR;
			goto out;
		}
		if (streamfnp->fn_mate == NULL) {
			error = ENXIO;
			goto out;
		}
	}
	/*
	 * all is okay...return new pipe end to user
	 */
	streamfnp->fn_unique = vp2;
	streamfnp->fn_flag |= FIFOPASS;

	/*
	 * Have to get the write lock back to call unfalloc.
	 */
	mutex_enter(&filep->f_tlock);
	filep->f_refcnt--;
	cv_signal(&filep->f_done);
	unfalloc(filep);
	return (0);
out:
	streamfnp->fn_unique = NULL;
	streamfnp->fn_flag &= ~FIFOPASS;
	matefnp->fn_flag &= ~FIFOSEND;
	fifo_close(vp2, 0, 0, (offset_t)0, filep->f_cred);
out2:
	closef(filep);  /* this will call fifo_close and VN_RELE on vp1 */
	VN_RELE(vp2);
	module_keepcnt--;
	return (error);
}

/*ARGSUSED*/
int
connclose(q, cflag, crp)
queue_t *q;
int cflag;
cred_t *crp;
{
	qprocsoff(q);
	module_keepcnt--;
	return (0);
}

/*
 * Use same put procedure for write and read queues.
 */
int
connput(q, bp)
queue_t *q;
mblk_t *bp;
{
	putnext(q, bp);
	return (0);
}

/*
 * Get the vnode for the stream connld is pushed onto. Follow the
 * read queue until the stream head is reached. The vnode is taken
 * from the stdata structure, which is obtained from the q_ptr field
 * of the queue.
 */
struct vnode *
connvnode(qp)
queue_t *qp;
{
	return (STREAM(qp)->sd_vnode);
}
