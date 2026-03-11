/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)ddi.c	1.43	92/10/13 SMI"	/* from SVr4.0 1.39 */

/*
 * UNIX Device Driver Interface functions
 *
 * This file contains functions that are to be added to the kernel
 * to put the interface presented to drivers in conformance with
 * the DDI standard. Of the functions added to the kernel, 17 are
 * function equivalents of existing macros in sysmacros.h, map.h,
 * stream.h, and param.h
 *
 * 17 additional functions --  drv_getparm(), drv_setparm(), setmapwant(),
 * physiock(), getrbuf(), freerbuf(),
 * getemajor(), geteminor(), etoimajor(), itoemajor(), drv_usectohz(),
 * drv_hztousec(), drv_usecwait(), drv_priv(), kvtoppid() and pollwakeup()
 * -- are specified by DDI to exist in the kernel and are implemented here.
 *
 * Note that putnext() and put() are not in this file. The C version of
 * these routines are in uts/common/os/putnext.c and assembly versions
 * might exist for some architectures.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/time.h>
#include <sys/psw.h>
#include <sys/immu.h>
#include <sys/systm.h>
#include <sys/cpuvar.h>
#include <sys/map.h>
#include <sys/signal.h>
#include <sys/pcb.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/buf.h>
#include <sys/proc.h>
#include <sys/cmn_err.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/uio.h>
#include <sys/kmem.h>
#include <sys/conf.h>
#include <sys/cred.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/poll.h>
#include <sys/session.h>
#include <sys/ddi.h>
#include <sys/mkdev.h>

/*
 * local version of RD(), WR()
 */
#define	_RD(qp)	((qp)->q_flag&QREADR?(qp):(qp)-1)
#define	_WR(qp)	((qp)->q_flag&QREADR?(qp)+1:(qp))


/* function: getmajor()
 * macro in: sysmacros.h
 * purpose:  return internal major number corresponding to device
 *	number (new format) argument
 */

major_t
getmajor(dev)
register dev_t dev;
{
	return ((major_t) ((dev>>NBITSMINOR) & MAXMAJ));
}




/* function: getemajor()
 * macro in: sysmacros.h
 * purpose:  return external major number corresponding to device
 *	number (new format) argument
 */

major_t
getemajor(dev)
register dev_t dev;
{
	return ((major_t) ((dev>>NBITSMINOR) & MAXMAJ));
}



/* function: getminor()
 * macro in: sysmacros.h
 * purpose:  return internal minor number corresponding to device
 *	number (new format) argument
 */

minor_t
getminor(dev)
register dev_t dev;
{
	return ((minor_t)(dev & MAXMIN));
}



/* function: geteminor()
 * macro in: sysmacros.h
 * purpose:  return external minor number corresponding to device
 *	number (new format) argument
 */

minor_t
geteminor(dev)
register dev_t dev;
{
	return ((minor_t)(dev & MAXMIN));
}


/* function: etoimajor()
 * purpose:  return internal major number corresponding to external
 *	major number argument or -1 if the external major number
 *	exceeds the bdevsw and cdevsw count
 */

int
etoimajor(emajnum)
register major_t emajnum;
{
	if ((int)emajnum > MAXMAJ || (int)emajnum >= devcnt)
		return (-1); /* invalid external major */

	return ((int)emajnum);
}



/* function: itoemajor()
 * purpose:  return external major number corresponding to internal
 *	major number argument or -1 if no external major number
 *	can be found after lastemaj that maps to the internal
 *	major number. Pass a lastemaj val of -1 to start
 *	the search initially. (Typical use of this function is
 *	of the form:
 *
 *		lastemaj = -1;
 *		while ((lastemaj = itoemajor(imag, lastemaj)) != -1)
 *			{ process major number }
 */

int
itoemajor(imajnum, lastemaj)
register major_t imajnum;
int lastemaj;
{
	if (imajnum >= devcnt)
		return (-1);

	/*
	 * if lastemaj == -1 then start from beginning of
	 * the (imaginary) MAJOR table
	 */
	if (lastemaj < -1)
		return (-1);

#ifdef notdef
	/*
	 * increment lastemaj and search for MAJOR table entry that
	 * equals imajnum. return -1 if none can be found.
	 */
	while (++lastemaj < NMAJORENTRY)
	    if (imajnum == (int) MAJOR[lastemaj])
		return (lastemaj);
#else
	/*
	 * given that there's a 1-1 mapping of internal to external
	 * major numbers, searching is somewhat pointless ... let's
	 * just go there directly.
	 */
	if (++lastemaj < devcnt && imajnum < devcnt)
		return (imajnum);
#endif
	return (-1);
}



/* function: makedevice()
 * macro in: sysmacros.h
 * purpose:  encode external major and minor number arguments into a
 *	new format device number
 */

dev_t
makedevice(maj, minor)
register major_t maj;
register minor_t minor;
{
	return ((dev_t) ((maj<<NBITSMINOR) | (minor&MAXMIN)));
}

/* cmpdev - compress new device format to old device format */

o_dev_t
cmpdev(dev)
register dev_t dev;
{
major_t major_d;
minor_t minor_d;

	major_d = (dev >> NBITSMINOR);
	minor_d = (dev & MAXMIN);
	if (major_d > OMAXMAJ || minor_d > OMAXMIN)
		return (NODEV);
	return (((major_d << ONBITSMINOR) | minor_d));
}


dev_t
expdev(dev)
register dev_t dev;
{
major_t major_d;
minor_t minor_d;

	major_d = ((dev >> ONBITSMINOR) & OMAXMAJ);
	minor_d = (dev & OMAXMIN);
	return (((major_d << NBITSMINOR) | minor_d));
}


/*
 * XXX - rmap stuff is new.
 */
/* function: rminit()
 * macro in: map.h
 * purpose:  initialize the size of a map (the number of slots
 *	available is actually 1 less than the mapsiz arg
 *	because the first contains bookkeeping information.)
 */

void
rminit(mp, mapsiz)
register struct map *mp;
unsigned long mapsiz;
{
	mapfree(mp) = mapsiz-2; /* offset from start of map (mp[1]) */
				/* of last slot in map */
}



/* function: rmwant()
 * macro in: map.h
 * purpose:  return the number of processes waiting for free space in map
 *	(mp->m_want)
 */

unsigned long
rmwant(mp)
register struct map *mp;
{
	return (mapwant(mp));
}


/* function: datamsg()
 * macro in: stream.h
 * purpose:  return true (1) if the message type input is a data
 *	message type, 0 otherwise
 */
#undef datamsg
int
datamsg(register unsigned char db_type)
{
	return (db_type == M_DATA || db_type == M_PROTO ||
		db_type == M_PCPROTO || db_type == M_DELAY);
}


/* function: OTHERQ()
 * macro in: stream.h
 * purpose:  return a pointer to the other queue in the queue pair
 *	of qp
 */

queue_t *
OTHERQ(q)
register queue_t *q;
{
	return ((q)->q_flag&QREADR? (q)+1: (q)-1);
}




/* function: RD()
 * macro in: stream.h
 * purpose:  return a pointer to the read queue in the queue pair
 *	of qp.
 */

queue_t *
RD(q)
register queue_t *q;
{
	if (q->q_flag & QREADR)
		return (q);
	else
		return (q-1);
}


/* function: splstr()
 * macro in: stream.h
 * purpose:  set spl to protect critical regions of streams code
 */

int
splstr()
{
	return (spltty());
}


/* function: WR()
 * macro in: stream.h
 * purpose:  return a pointer to the write queue in the queue pair
 *	of qp.
 */

queue_t *
WR(q)
register queue_t *q;
{
	if (q->q_flag & QREADR)
		return (q + 1);
	else
		return (q);
}



/* function: drv_getparm()
 * purpose:  store value of kernel parameter associated with parm in
 *	valuep and return 0 if parm is UPROCP, PPGRP,
 *	LBOLT, PPID, PSID, TIME; return -1 otherwise
 */

int
drv_getparm(parm, valuep)
register unsigned long parm;
register unsigned long *valuep;

{
	switch (parm) {
	case UPROCP:
		*valuep = (unsigned long) ttoproc(curthread);
		break;
	case PPGRP:
		*valuep = (unsigned long)ttoproc(curthread)->p_pgrp;
		break;
	case LBOLT:
		*valuep = (unsigned long) lbolt;
		break;
	case TIME:
		*valuep = (unsigned long) hrestime.tv_sec;
		break;
	case PPID:
		*valuep = (unsigned long) ttoproc(curthread)->p_pid;
		break;
	case PSID:
		*valuep = (unsigned long) ttoproc(curthread)->p_sessp->s_sid;
		break;
	default:
		return (-1);
	}

	return (0);
}



/* function: drv_setparm()
 * purpose:  set value of kernel parameter associated with parm to
 *	value and return 0 if parm is SYSRINT, SYSXINT,
 *	SYSMINT, SYSRAWC, SYSCANC, SYSOUTC; return -1 otherwise;
 *	we splhi()/splx() to make this operation atomic
 */


int
drv_setparm(parm, value)
register unsigned long parm;
register unsigned long value;
{
	switch (parm) {
	case SYSRINT:
		CPU_STAT_ADD(CPU, cpu_sysinfo.rcvint, value);
		break;
	case SYSXINT:
		CPU_STAT_ADD(CPU, cpu_sysinfo.xmtint, value);
		break;
	case SYSMINT:
		CPU_STAT_ADD(CPU, cpu_sysinfo.mdmint, value);
		break;
	case SYSRAWC:
		CPU_STAT_ADD(CPU, cpu_sysinfo.rawch, value);
		break;
	case SYSCANC:
		CPU_STAT_ADD(CPU, cpu_sysinfo.canch, value);
		break;
	case SYSOUTC:
		CPU_STAT_ADD(CPU, cpu_sysinfo.outch, value);
		break;
	default:
		return (-1);
	}

	return (0);
}


/* function: physiock()
 * purpose:  perform raw device I/O on block devices
 *
 * The arguments are
 *	- the strategy routine for the device
 *	- a buffer, which is usually NULL, or else a special buffer
 *	  header owned exclusively by the device for this purpose
 *	- the device number
 *	- read/write flag
 *	- size of the device (in blocks)
 *	- uio structure containing the I/O parameters
 *
 * Returns 0 on success, or a non-zero errno on failure.
 */


int
physiock(strat, bp, dev, rw, devsize, uiop)
void (*strat)();
register struct buf *bp;
dev_t dev;
int rw;
daddr_t devsize;
register struct uio *uiop;
{
	register struct iovec *iov;
	register unsigned over, cnt, iovlen;
	register off_t upper, limit;
	struct a {
		int	fdes;
		char	*cbuf;
		unsigned count;
	} *uap; /* arg list for read/write system call */

	/*
	 * determine if offset is at or past end of device
	 * if past end of device return ENXIO. Also, if at end
	 * of device and writing, return ENXIO. If at end of device
	 * and reading, nothing more to read -- return 0
	 */

	limit = devsize << SCTRSHFT;
	if (uiop->uio_offset >= (off_t) limit)
	{
		if (rw == B_WRITE)
			return (ENXIO);
		return (0);
	}

	/*
	 * adjust count of request so that it does not take I/O past
	 * end of device. Also update the count argument to the user's
	 * read(2) system call.
	 */

	iovlen = 0;
	for (cnt = 0, iov = uiop->uio_iov;
	    cnt < uiop->uio_iovcnt; cnt++, iov++)
		iovlen += (off_t) iov->iov_len;

	upper = uiop->uio_offset + iovlen;

	if (upper > limit) {
		over = upper - limit;
		uap = (struct a *)ttolwp(curthread)->lwp_ap;
		uap->count -= over;
		for (cnt = 0, iov = uiop->uio_iov;
		    cnt < uiop->uio_iovcnt; cnt++, iov++)
			if (iov->iov_len <= over)
				over -= iov->iov_len;
			else if (over > 0) {
				iov->iov_len -= over;
				over = 0;
			} else /* over == 0 */
				iov->iov_len = 0;
	}


	/*
	 * request in uio has been adjusted to fit device size. Now
	 * perform a uiophysio() and return the error number it
	 * returns
	 */
#if 0
	return (uiophysio(strat, bp, dev, rw, uiop));
#else
	return (0);
#endif
}


/*
 * function: rmsetwant()
 * purpose:  increment the count on the wait flag (mp->m_want) of
 *	map pointed to by mp
 *
 * XXX	See 1095029 - This routine is on the demolition list.
 *	Use rmalloc_wait(9F) instead.
 */

void
rmsetwant(register struct map *mp)
{
	mutex_enter(&maplock(mp));
	mapwant(mp)++;
	mutex_exit(&maplock(mp));
}


/* function: getrbuf
 * purpose:  allocate space for buffer header and return pointer to it.
 *	preferred means of obtaining space for a local buf header.
 *	returns pointer to buf upon success, NULL for failure
 */

struct buf *
getrbuf(sleep)
register long sleep;
{

	register struct buf *bp;

	bp = (struct buf *) kmem_alloc(sizeof (struct buf), sleep);
	if (bp == NULL) return ((struct buf *) NULL);

	/* zero out buffer header storage allocated */
	struct_zero((caddr_t)bp, sizeof (struct buf));

	/* Initialize semaphores */
	sema_init(&bp->b_sem, 0, "bp semaphore",
				SEMA_DEFAULT, NULL);
	sema_init(&bp->b_io, 0, "bp io semaphore",
				SEMA_DEFAULT, NULL);
	return (bp);
}


/* function: freerbuf
 * purpose:  free up space allocated by getrbuf()
 */

void
freerbuf(bp)
struct buf *bp;
{
	kmem_free((void *)bp, sizeof (struct buf));
}

/* function: btop
 * macro in: param.h
 * purpose:  convert byte count input to logical page units
 *	(byte counts that are not a page-size multiple
 *	are rounded down)
 */

unsigned long
btop (numbytes)
register unsigned long numbytes;
{
	return (numbytes >> PAGESHIFT);
}



/* function: btopr
 * macro in: param.h
 * purpose:  convert byte count input to logical page units
 *	(byte counts that are not a page-size multiple
 *	are rounded up)
 */

unsigned long
btopr (numbytes)
register unsigned long numbytes;
{
	return ((numbytes+PAGEOFFSET) >> PAGESHIFT);
}



/* function: ptob
 * macro in: param.h
 * purpose:  convert size in pages to to bytes.
 */

unsigned long
ptob (numpages)
register unsigned long numpages;
{
	return (numpages << PAGESHIFT);
}



#define	MAXCLOCK_T 0x7FFFFFFF

/* function: drv_hztousec
 * purpose:  convert from system time units (given by parameter HZ)
 *	to microseconds. This code makes no assumptions about the
 *	relative values of HZ and ticks and is intended to be
 *	portable.
 *
 *	A zero or lower input returns 0, otherwise we use the formula
 *	microseconds = (hz/HZ) * 1000000. To minimize overflow
 *	we divide first and then multiply. Note that we want
 *	upward rounding, so if there is any fractional part,
 *	we increment the return value by one. If an overflow is
 *	detected (i.e.  resulting value exceeds the
 *	maximum possible clock_t, then truncate
 *	the return value to MAXCLOCK_T.
 *
 *	No error value is returned.
 *
 *	This function's intended use is to remove driver object
 *	file dependencies on the kernel parameter HZ.
 *	many drivers may include special diagnostics for
 *	measuring device performance, etc., in their ioctl()
 *	interface or in real-time operation. This function
 *	can express time deltas (i.e. lbolt - savelbolt)
 *	in microsecond units.
 *
 */

clock_t
drv_hztousec(ticks)
register clock_t ticks;
{
	clock_t quo, rem;
	register clock_t remusec, quousec;

	if (ticks <= 0) return (0);

	quo = ticks / HZ; /* number of seconds */
	rem = ticks % HZ; /* fraction of a second */
	quousec = 1000000 * quo; /* quo in microseconds */
	remusec = 1000000 * rem; /* remainder in millionths of HZ units */

	/* check for overflow */
	if (quo != quousec / 1000000) return (MAXCLOCK_T);
	if (rem != remusec / 1000000) remusec = MAXCLOCK_T;

	/* adjust remusec since it was in millionths of HZ units */
	remusec = (remusec % HZ) ? remusec/HZ + 1 : remusec/HZ;

	/*
	 * check for overflow again. If sum of quousec and remusec
	 * would exceed MAXCLOCK_T then return MAXCLOCK_T
	 */

	if ((MAXCLOCK_T - quousec) < remusec) return (MAXCLOCK_T);

	return (quousec + remusec);
}


/* function: drv_usectohz
 * purpose:  convert from microsecond time units to system time units
 *	(given by parameter HZ) This code also makes no assumptions
 *	about the relative values of HZ and ticks and is intended to
 *	be portable.
 *
 *	A zero or lower input returns 0, otherwise we use the formula
 *	hz = (microsec/1000000) * HZ. Note that we want
 *	upward rounding, so if there is any fractional part,
 *	we increment by one. If an overflow is detected, then
 *	the maximum clock_t value is returned. No error value
 * 	s returned.
 *
 *	The purpose of this function is to allow driver objects to
 *	become independent of system parameters such as HZ, which
 *	may change in a future release or vary from one machine
 *	family member to another.
 */

clock_t
drv_usectohz(microsecs)
register clock_t microsecs;
{
	clock_t quo, rem;
	register clock_t remhz, quohz;

	if (microsecs <= 0) return (0);

	quo = microsecs / 1000000; /* number of seconds */
	rem = microsecs % 1000000; /* fraction of a second */
	quohz = HZ * quo; /* quo in HZ units */
	remhz = HZ * rem; /* remainder in millionths of HZ units */

	/* check for overflow */
	if (quo != quohz / HZ) return (MAXCLOCK_T);
	if (rem != remhz / HZ) remhz = MAXCLOCK_T;

	/* adjust remhz since it was in millionths of HZ units */
	remhz = (remhz % 1000000) ? remhz/1000000 + 1 : remhz/1000000;


	if ((MAXCLOCK_T - quohz) < remhz)
		return (MAXCLOCK_T);
	return (quohz + remhz);
}


/*
 * Function to notify system of an event so processes sleeping
 * in poll() can be awakened.
 *
 * HH - modified to keep poll_lock through the call to the wakeup function.
 * 	this avoids restarting at the head of the list each time, which can
 *	cause polldats at the end of the list to starve.  an alternative
 *	solution is to construct a wakeup list with poll_lock locked, unlock
 *	and call each pdp's wakeup function, then destroy the new list.  this
 *	is expensive, and unnecessary given the fact that pollrun is the only
 *	wakeup function used.
 *
 * FIX THIS, HH - it is incorrect but necessary to give up the unsafe_driver
 *	lock: we must release it to avoid deadlock with poll(), which calls
 *	the driver's poll routine with poll_lock held. unsafe_driver is evil.
 */
void
pollwakeup(php, event)
	register struct pollhead *php;
	register short event;
{
	register struct polldat	*pdp;
	register struct polldat	*next_pdp;
	extern void 		polldel();
	uint			wake_all = 0;
	uint			unsafe = UNSAFE_DRIVER_LOCK_HELD();

	if (unsafe)
		mutex_exit(&unsafe_driver);

	if (event == POLLHUP || event == POLLERR)
		wake_all = 1;

	mutex_enter(&poll_lock);

	for (pdp = php->ph_list; pdp; pdp = next_pdp) {
		next_pdp = pdp->pd_next;
		if ((pdp->pd_events & event) || wake_all) {
			pdp->pd_fn(pdp->pd_arg);
			polldel(php, pdp);
		}
	}

	mutex_exit(&poll_lock);

	if (unsafe)
		mutex_enter(&unsafe_driver);
}



/* function: drv_priv()
 * purpose:  determine if the supplied credentials identify a privileged
 *	process.  To be used only when file access modes and
 *	special minor device numbers are insufficient to provide
 *	protection for the requested driver function.  Returns 0
 *	if the privilege is granted, otherwise EPERM.
 */

int
drv_priv(cr)
cred_t *cr;
{
	return ((cr->cr_uid == 0) ? 0 : EPERM);
}

/* XXX - drv_usecwait() moved to uts/m32/ml/wait.c */

#ifdef	sun
/*
 * drv_usecwait implemented in each architecture's machine
 * specific code somewhere. For sparc, it is the alternate entry
 * to usec_delay (eventually usec_delay goes away). See
 * sparc/os/ml/sparc_subr.s
 */
#endif

/*
 * bcanputnext, canputnext assume called from timeout, bufcall,
 * or esballoc free routines.  since these are driven by
 * clock interrupts, instead of system calls the appropriate plumbing
 * locks have not been acquired.
 */
int
bcanputnext(queue_t *q, unsigned char band)
{
	int	ret;

	claimq(q);
	ret = bcanput(q->q_next, band);
	releaseq(q);
	return (ret);
}


int
canputnext(q)
	register queue_t *q;
{
	queue_t	*qofsq = q;
	queue_t	*mate = NULL;
	syncq_t *sq = q->q_syncq;

	TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_IN,
	    "canputnext?:%s(%X)\n", QNAME(q), q);

	mutex_enter(SQLOCK(sq));
	q = q->q_next;

	if (!q) {
		mutex_exit(SQLOCK(sq));
		return (0);
	}

	while (q->q_next && !q->q_qinfo->qi_srvp) {
		if (mate == NULL && q->q_next &&
		    STREAM(q) != STREAM(q->q_next)) {
			sq->sq_count++;
			ASSERT(sq->sq_count != 0);	/* Wraparound */
			mutex_exit(SQLOCK(sq));
			mate = q->q_next;
			mutex_enter(SQLOCK(mate->q_syncq));
		}
		q = q->q_next;
	}
	if (!(q->q_flag & QFULL)) {
		if (mate) {
			mutex_exit(SQLOCK(mate->q_syncq));
			releaseq(qofsq);
		} else
			mutex_exit(SQLOCK(sq));
		TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_OUT, "canput:%X %d", q, 1);
		return (1);
	}

	/* the above is the fast and most frequently used path */
	if (mate) {
		mate->q_syncq->sq_count++;
		ASSERT(mate->q_syncq->sq_count != 0);	/* Wraparound */
		mutex_exit(SQLOCK(mate->q_syncq));
	} else {
		sq->sq_count++;
		ASSERT(sq->sq_count != 0);	/* Wraparound */
		mutex_exit(SQLOCK(sq));
	}

	mutex_enter(QLOCK(q));
	if (q->q_flag & QFULL) {
		q->q_flag |= QWANTW;
		mutex_exit(QLOCK(q));
		TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_OUT, "canput:%X %d", q, 0);
		if (mate)
			releaseq(mate);
		releaseq(qofsq);

		return (0);
	}
	mutex_exit(QLOCK(q));
	TRACE_2(TR_FAC_STREAMS_FR, TR_CANPUT_OUT, "canput:%X %d", q, 1);
	if (mate)
		releaseq(mate);
	releaseq(qofsq);

	return (1);
}


int
putnextctl1(q, type, param)
queue_t *q;
{
	int	ret;

	claimq(q);
	if (q->q_flag & QUNSAFE) {
		mutex_exit(&unsafe_driver);
	} else
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	ret = putctl1(q->q_next, type, param);
	if (q->q_flag & QUNSAFE) {
		mutex_enter(&unsafe_driver);
	} else
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	releaseq(q);
	return (ret);
}

int
putnextctl(q, type)
queue_t *q;
{
	int	ret;

	claimq(q);
	if (q->q_flag & QUNSAFE) {
		mutex_exit(&unsafe_driver);
	} else
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	ret = putctl(q->q_next, type);
	if (q->q_flag & QUNSAFE) {
		mutex_enter(&unsafe_driver);
	} else
		ASSERT(!UNSAFE_DRIVER_LOCK_HELD() || panicstr);
	releaseq(q);
	return (ret);
}

/*
 * mt-safe open has progressed to the point where it is
 * safe to send/receive messages.
 *
 * "qprocson enables the put and service routines of the driver
 * or module... Prior to the call to qprocson, the put and service
 * routines of a newly pushed module or newly opened driver are
 * disabled.  For the module, messages flow around it as if it
 * were not present in the stream... qprocson must be called by
 * the first open of a module or driver after allocation and
 * initialization of any resource on which the put and service
 * routines depend."
 */
void
qprocson(q)
queue_t	*q;
{
	ASSERT(q->q_flag & QREADR);
	/*
	 * could be re-open
	 */
	if (q->q_next == NULL && WR(q)->q_next == NULL) {
		unblockq(q);
		insertq(STREAM(q), q);
	}
}

/*
 * mt-safe close has reached a point where it can no longer
 * allow put/service into the queue.
 *
 * "qprocsoff disables the put and service routines of the driver
 * or module... When the routines are disabled in a module, messages
 * flow around the module as if it were not present in the stream.
 * qprocsoff must be called by the close routine of a driver or module
 * before deallocating any resources on which the driver/module's
 * put and service routines depend.  qprocsoff will remove the
 * queue's service routines from the list of service routines to be
 * run and waits until any concurrent put or service routines are
 * finished."
 */
void
qprocsoff(q)
queue_t	*q;
{
	ASSERT(q->q_flag & QREADR);
	if (q->q_flag & QWCLOSE) {
		/* Called more than once */
		return;
	}
	disable_svc(q);
	removeq(q);
	blockq(q);		/* Prevent drain_syncq from running */
}

/*
 * "freezestr() freezes the state of the entire STREAM  containing
 *  the  queue  pair  q.  A frozen STREAM blocks any thread
 *  attempting to enter any open, close, put or service  routine
 *  belonging  to  any  queue instance in the STREAM, and blocks
 *  any thread currently within the STREAM if it attempts to put
 *  messages  onto  or take messages off of any queue within the
 *  STREAM (with the sole exception  of  the  caller).   Threads
 *  blocked  by  this  mechanism  remain  so until the STREAM is
 *  thawed by a call to unfreezestr().
 *
 * Use strblock to set SQ_BLOCKED in all syncqs in the stream (prevents
 * further entry into put, service, open, and close procedures) and
 * grab (and hold) all the QLOCKs in the stream (to block putq, getq etc.)
 *
 * Note: this has to be the only code that acquires one QLOCK while holding
 * another QLOCK (otherwise we would have locking hirarchy/ordering violations.)
 */
void
freezestr(q)
queue_t *q;
{
	struct stdata *stp = STREAM(q);

	strblock(q);
	for (q = stp->sd_wrq; q != NULL; q = SAMESTR(q) ? q->q_next : NULL) {
		mutex_enter(QLOCK(q));
		mutex_enter(QLOCK(RD(q)));
	}
}

/*
 * Undo what freezestr did.
 * Have to drop the QLOCKs before the strunblock since strunblock will
 * potentially call other put procedures.
 */
void
unfreezestr(q)
queue_t *q;
{
	struct stdata *stp = STREAM(q);
	queue_t	*q1;

	for (q1 = stp->sd_wrq; q1 != NULL;
	    q1 = SAMESTR(q1) ? q1->q_next : NULL) {
		mutex_exit(QLOCK(q1));
		mutex_exit(QLOCK(RD(q1)));
	}
	strunblock(q);
}

/*
 * Used by open and close procedures to "sleep" waiting for messages to
 * arrive. Note: can only be used in open and close procedures.
 *
 * Lower the gate and let in either messages on the syncq (if there are
 * any) or put/service procedures.
 *
 * If the queue has an outer perimeter this will not prevent entry into this
 * syncq (since outer_enter does not set SQ_WRITER on the syncq that gets the
 * exclusive access to the outer perimeter.)
 *
 * Return 0 is the cv_wait_sig was interrupted; otherwise 1.
 */
int
qwait_sig(q)
	queue_t	*q;
{
	syncq_t		*sq, *outer;
	u_long		flags;
	int		ret = 1;

	/*
	 * Drain the syncq if possible. Otherwise reset SQ_EXCL and
	 * wait for a thread to leave the syncq.
	 */
	sq = q->q_syncq;
	ASSERT(sq);
	ASSERT(sq->sq_outer == NULL || sq->sq_outer->sq_flags & SQ_WRITER);
	outer = sq->sq_outer;
	if (outer)
		outer_exit(outer, sq);

	mutex_enter(SQLOCK(sq));
	flags = sq->sq_flags;

	if (flags & (SQ_QUEUED|SQ_STAYAWAY|SQ_HOT|SQ_UNSAFE)) {
		if ((flags & SQ_QUEUED) && !(flags & SQ_STAYAWAY)) {
			drain_syncq(sq);
			if (outer) {
				sq->sq_count--;
				if (sq->sq_flags & SQ_WANTWAKEUP) {
					cv_broadcast(&sq->sq_wait);
					sq->sq_flags &= ~SQ_WANTWAKEUP;
				}
				mutex_exit(SQLOCK(sq));
				outer_enter(outer, sq, SQ_GOAWAY);
				mutex_enter(SQLOCK(sq));
				sq->sq_count++;
				mutex_exit(SQLOCK(sq));
			} else
				mutex_exit(SQLOCK(sq));
			return (1);
		}
		if (flags & SQ_HOT) {
			if (outer) {
				sq->sq_count--;
				if (sq->sq_flags & SQ_WANTWAKEUP) {
					cv_broadcast(&sq->sq_wait);
					sq->sq_flags &= ~SQ_WANTWAKEUP;
				}
				mutex_exit(SQLOCK(sq));
				outer_enter(outer, sq, SQ_GOAWAY);
				mutex_enter(SQLOCK(sq));
				sq->sq_count++;
				mutex_exit(SQLOCK(sq));
			} else
				mutex_exit(SQLOCK(sq));
			return (1);
		}
		if (flags & SQ_UNSAFE)
			mutex_exit(&unsafe_driver);
	}
	ASSERT(flags & SQ_EXCL);
	flags &= ~SQ_EXCL;
	/* Unblock any thread blocked in an enterq or outer_enter */
	if (flags & SQ_WANTWAKEUP) {
		cv_broadcast(&sq->sq_wait);
		flags &= ~SQ_WANTWAKEUP;
	}
	sq->sq_flags = flags;
	if (outer)
		sq->sq_count--;

	do {
		sq->sq_flags |= SQ_WANTWAKEUP;
		ret = cv_wait_sig(&sq->sq_wait, SQLOCK(sq));
	} while (sq->sq_flags & SQ_GOAWAY);

	sq->sq_flags |= SQ_EXCL;
	mutex_exit(SQLOCK(sq));
	if (outer) {
		outer_enter(outer, sq, SQ_GOAWAY);
		mutex_enter(SQLOCK(sq));
		sq->sq_count++;
		mutex_exit(SQLOCK(sq));
	}
	if (flags & SQ_UNSAFE)
		mutex_enter(&unsafe_driver);
	return (ret);
}

/*
 * Used by open and close procedures to "sleep" waiting for messages to
 * arrive. Note: can only be used in open and close procedures.
 *
 * Lower the gate and let in either messages on the syncq (if there are
 * any) or put/service procedures.
 *
 * If the queue has an outer perimeter this will not prevent entry into this
 * syncq (since outer_enter does not set SQ_WRITER on the syncq that gets the
 * exclusive access to the outer perimeter.)
 */
void
qwait(q)
	queue_t	*q;
{
	syncq_t		*sq, *outer;
	u_long		flags;

	/*
	 * Drain the syncq if possible. Otherwise reset SQ_EXCL and
	 * wait for a thread to leave the syncq.
	 */
	sq = q->q_syncq;
	ASSERT(sq);
	ASSERT(sq->sq_outer == NULL || sq->sq_outer->sq_flags & SQ_WRITER);
	outer = sq->sq_outer;
	if (outer)
		outer_exit(outer, sq);

	mutex_enter(SQLOCK(sq));
	flags = sq->sq_flags;

	if (flags & (SQ_QUEUED|SQ_STAYAWAY|SQ_HOT|SQ_UNSAFE)) {
		if ((flags & SQ_QUEUED) && !(flags & SQ_STAYAWAY)) {
			drain_syncq(sq);
			if (outer) {
				sq->sq_count--;
				if (sq->sq_flags & SQ_WANTWAKEUP) {
					cv_broadcast(&sq->sq_wait);
					sq->sq_flags &= ~SQ_WANTWAKEUP;
				}
				mutex_exit(SQLOCK(sq));
				outer_enter(outer, sq, SQ_GOAWAY);
				mutex_enter(SQLOCK(sq));
				sq->sq_count++;
				mutex_exit(SQLOCK(sq));
			} else
				mutex_exit(SQLOCK(sq));
			return;
		}
		if (flags & SQ_HOT) {
			if (outer) {
				sq->sq_count--;
				if (sq->sq_flags & SQ_WANTWAKEUP) {
					cv_broadcast(&sq->sq_wait);
					sq->sq_flags &= ~SQ_WANTWAKEUP;
				}
				mutex_exit(SQLOCK(sq));
				outer_enter(outer, sq, SQ_GOAWAY);
				mutex_enter(SQLOCK(sq));
				sq->sq_count++;
				mutex_exit(SQLOCK(sq));
			} else
				mutex_exit(SQLOCK(sq));
			return;
		}
		if (flags & SQ_UNSAFE)
			mutex_exit(&unsafe_driver);
	}
	ASSERT(flags & SQ_EXCL);
	flags &= ~SQ_EXCL;
	/* Unblock any thread blocked in an enterq or outer_enter */
	if (flags & SQ_WANTWAKEUP) {
		cv_broadcast(&sq->sq_wait);
		flags &= ~SQ_WANTWAKEUP;
	}
	sq->sq_flags = flags;
	if (outer)
		sq->sq_count--;
	do {
		sq->sq_flags |= SQ_WANTWAKEUP;
		cv_wait(&sq->sq_wait, SQLOCK(sq));
	} while (sq->sq_flags & SQ_GOAWAY);

	sq->sq_flags |= SQ_EXCL;
	mutex_exit(SQLOCK(sq));
	if (outer) {
		outer_enter(outer, sq, SQ_GOAWAY);
		mutex_enter(SQLOCK(sq));
		sq->sq_count++;
		mutex_exit(SQLOCK(sq));
	}
	if (flags & SQ_UNSAFE)
		mutex_enter(&unsafe_driver);
	return;
}

/*
 * This routine is the SVR4MP 'replacement' for
 * hat_getkpfnum.  The only major difference is
 * the return value for illegal addresses - since
 * sunm_getkpfnum() and srmmu_getkpfnum() both
 * return '-1' for bogus mappings, we can (more or
 * less) return the value directly.
 */
ppid_t
kvtoppid(caddr_t addr)
{
	return ((ppid_t) hat_getkpfnum(addr));
}
