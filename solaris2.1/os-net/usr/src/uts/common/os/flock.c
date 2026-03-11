/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)flock.c	1.23	92/08/14 SMI"	/* from SVr4.0 1.17 */

/*
 * This file contains all of the file/record locking specific routines.
 *
 * All record lock lists (referenced by a pointer in the vnode) are
 * ordered by starting position relative to the beginning of the file.
 *
 * In this file the name "l_end" is a macro and is used in place of
 * "l_len" because the end, not the length, of the record lock is
 * stored internally.
 *
 * The clock lock 'flock_lock' serializes all access to record locking.
 */

#include "sys/types.h"
#include "sys/t_lock.h"
#include "sys/param.h"
#include "sys/errno.h"
#include "sys/vfs.h"
#include "sys/cred.h"
#include "sys/vnode.h"
#include "sys/file.h"
#include "sys/fstyp.h"
#include "sys/signal.h"
#include "sys/proc.h"
#include "sys/user.h"
#include "sys/fcntl.h"
#include "sys/kmem.h"
#include "sys/flock.h"
#include "sys/conf.h"
#include "sys/systm.h"
#include "sys/tuneable.h"

/*
 * Hook to support File and Record Locking over NFS
 */
#include <rpc/types.h>
#include <netinet/in.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <rpc/rpc.h>
#include <klm/lockmgr.h>
#include <klm/klm_prot.h>
#include <nfs/nfs.h>
#include <nfs/nfs_clnt.h>
#include <nfs/rnode.h>

#define	UNLKSYSPID	(pid_t)1111111111

/* check if lock a & b belong to the same owner	*/
#define	SAMEOWNER(a, b)	(((a)->l_pid == (b)->l_pid) && \
				((a)->l_sysid == (b)->l_sysid))

/* check if lock a is blocked by lock b */
#define	BLOCKED(a, b) \
	(!(((a)->l_end < ((b))->l_start) || ((a)->l_start > (b)->l_end)) && \
	((b)->l_type == F_WRLCK || \
	((b)->l_type == F_RDLCK && (a)->l_type == F_WRLCK)))


#define	END(L)		((L == MAXEND) ? MAXEND : L+1)

/* BACKUP needs to be used w/ conjunction w/ RE_POSN	*/
/* BACKUP make a copy of the exisiting lock F & save	*/
/* it in T, & save T's posn in list in I		*/
#define	BACKUP(F, T, I)	{ \
	if ((F)->stat.granted_flag == 1) { \
		if ((T = get_filock(&((F)->set))) == NULL) \
			return (ENOLCK); \
			I = (F)->prev; \
	} \
}

/* RE_POSN dequeues the lock F & calls adj_lock() for re-insertion into	*/
/* the vnode V.  if the re-insertion results in F being blocked, the 	*/
/* copy of lock F (T, made by BACKUP) is inserted into the list as	*/
/* place holder w/ granbted_flag sets to 0 indicating that the lock was	*/
/* was granted but is in sleep queue.  if the re-insertion succeeds,	*/
/* that is the lock F is granted, then T is freed.			*/
#define	RE_POSN(V, L, F, D, LD, T, I, R)	{ \
	dequeue_lock(L, F); \
	if ((R = adj_lock(V, F, D, LD)) == 1) { \
		insert_lock(L, T, I); \
		(T)->stat.granted_flag = 0; \
	} else if (T != NULL) { \
		--flckinfo.reccnt; \
		kmem_free((caddr_t)T, sizeof (filock_t)); \
	} \
}

/* region types */
#define	S_BEFORE	010
#define	S_START		020
#define	S_MIDDLE	030
#define	S_END		040
#define	S_AFTER		050
#define	E_BEFORE	001
#define	E_START		002
#define	E_MIDDLE	003
#define	E_END		004
#define	E_AFTER		005

extern  kmutex_t flock_lock;		/* protect/synchronize file locking */
extern	struct	flckinfo flckinfo;	/* configuration and acct info */
struct	filock	*sleeplcks;		/* head of chain of sleeping locks */
struct attacher *free_attacher = NULL;	/* head of free attacher list */

typedef struct vplist {
	struct vnode	*vp;
	struct	filock	*sleep_start;
	struct	filock	*sleep_end;
	struct vplist	*next;
	struct vplist	*prev;
} vplist;
struct vplist *active_vplist;		/* head of chain of vnode list */
struct vplist *free_vplist = NULL;

/* to keep track of granted locks to be supplied to local lock mgr thru	*/
/* fcntl(F_RSETLKW, F_UNLCK) calls					*/
static struct grant_lock	grant_locks;
static int			num_grant_locks = 0;
static int			max_grant_space = MAX_GRANT_LOCKS;
static struct grant_lock	*grant_locks_p = &grant_locks;

extern int klm_lockctl();

static void insert_lock();
static struct filock *get_filock();
static struct filock *insflck();
static void dequeue_lock();
static void delflck();
static int regflck();
static struct filock *insert_sleepq();
static struct filock *queue_lock();
static void dequeue_sleep_lock();
static void adj_sleep_locks();
static int adj_lock();
static void rm_lock();
static int down_grade();
static int flckadj();
static void rem_broadcast();
static struct filock *find_blocker();
static struct filock *test_block();
int reclock();
void kill_proc_locks();
static struct vplist *insvp();
static struct vplist *delvp();
static void pr_vfilock();
static void print_vplist();
int chklock();
static void print_sleeplocks();
static void print_blockinglist();
static int do_grant_locks();

int convoff();
static int deadflck();
int cleanlocks();

int lock_debug_on = 0;

/*
 * Insert lock (new) after given lock (insrtp).  If insrtp is NULL place the
 * new lock at the beginning of the list and update the head ptr to
 * list which is stored at the address given by lck_list.
 */
static
void
insert_lock(lck_list, new, insrtp)
	struct	filock	**lck_list;
	struct	filock	*new;
	struct	filock	*insrtp;
{
	ASSERT(MUTEX_HELD(&flock_lock));

	if (insrtp == NULL) {
		new->next = *lck_list;
		if (new->next != NULL)
			new->next->prev = new;
		*lck_list = new;
	} else {
		new->next = insrtp->next;
		if (insrtp->next != NULL)
			insrtp->next->prev = new;
		insrtp->next = new;
	}
	new->prev = insrtp;

	return;
}

/*
 * alloc'ed an filock to store the lock info from lckdat
 */
static
struct filock *
get_filock(lckdat)
	struct	flock	*lckdat;
{
	struct	filock	*new;

	if ((flckinfo.reccnt >= tune.t_flckrec) ||
	    ((new = (filock_t *)kmem_zalloc(sizeof (filock_t), KM_NOSLEEP))
	    == NULL))
		return (NULL);
	++flckinfo.reccnt;
	++flckinfo.rectot;
	new->set = *lckdat;
	new->set.l_pid = lckdat->l_pid;
	new->set.l_sysid = lckdat->l_sysid;
	new->set.l_rpid = lckdat->l_rpid;
	new->stat.granted_flag = 0;
	new->stat.blk = NULL;
	new->stat.blocking_list = new->stat.my_attacher = NULL;
	new->prev = new->next = NULL;

	return (new);
}

/*
 * insert a new lock (lckdat) into the lck_list at the position after insrtp
 * lock.  if insrtp is null, the new lock is positioned at the beginning of the
 * list.
 */
static
struct filock *
insflck(lck_list, lckdat, insrtp)
	struct	filock	**lck_list;
	struct	flock	*lckdat;
	struct	filock	*insrtp;
{
	register struct filock *new;

	ASSERT(MUTEX_HELD(&flock_lock));
	if ((new = get_filock(lckdat)) == NULL)
		return (NULL);
	insert_lock(lck_list, new, insrtp);
	return (new);
}


/*
 * dequeue the lock (fl) from the list (lck_list)
 */
static
void
dequeue_lock(lck_list, fl)
	struct filock  **lck_list;
	struct filock  *fl;
{
	ASSERT(MUTEX_HELD(&flock_lock));
	if (fl->prev != NULL)
		fl->prev->next = fl->next;
	else
		*lck_list = fl->next;
	if (fl->next != NULL)
		fl->next->prev = fl->prev;

	fl->next = fl->prev = NULL;
	return;
}

/*
 * Delete lock (fl) from the record lock list. If fl is the first lock
 * in the list, remove it and update the head ptr to the list which is
 * stored at the address given by lck_list.
 * note: fl's alloc'ed space is freed here.
 */
static
void
delflck(vp, lck_list, fl)
	struct vnode	*vp;
	struct filock  	**lck_list;
	struct filock  	*fl;
{
	struct attacher *l;

	ASSERT(MUTEX_HELD(&flock_lock));

	if (fl->stat.my_attacher == NULL)
		dequeue_lock(lck_list, fl);
	else
		dequeue_sleep_lock(vp, fl);

	for (l = fl->stat.blocking_list; l != NULL; l = l->next)
		l->my_filock->stat.blk = NULL;

	--flckinfo.reccnt;
	kmem_free((caddr_t)fl, sizeof (filock_t));
	return;
}

/*
 * regflck sets the type of span of this (un)lock relative to the specified
 * already existing locked section.
 * There are five regions:
 *
 *	S_BEFORE	S_START		S_MIDDLE	S_END	S_AFTER
 *	010		020		030		040	050
 *	E_BEFORE	E_START		E_MIDDLE	E_END	E_AFTER
 *	01		02		03		04	05
 * 			|-------------------------------|
 *
 * relative to the already locked section.  The type is two octal digits,
 * the 8's digit is the start type and the 1's digit is the end type.
 */
static
int
regflck(ld, flp)
	struct flock *ld;
	struct filock *flp;
{
	register int regntype;

	ASSERT(MUTEX_HELD(&flock_lock));

	if (ld->l_start > flp->set.l_start) {
		if (ld->l_start-1 == flp->set.l_end)
			return (S_END|E_AFTER);
		if (ld->l_start > flp->set.l_end)
			return (S_AFTER|E_AFTER);
		regntype = S_MIDDLE;
	} else if (ld->l_start == flp->set.l_start)
		regntype = S_START;
	else
		regntype = S_BEFORE;

	if (ld->l_end < flp->set.l_end) {
		if (ld->l_end == flp->set.l_start-1)
			regntype |= E_START;
		else if (ld->l_end < flp->set.l_start)
			regntype |= E_BEFORE;
		else
			regntype |= E_MIDDLE;
	} else if (ld->l_end == flp->set.l_end)
		regntype |= E_END;
	else
		regntype |= E_AFTER;

	return  (regntype);
}

/*
 * the lock (lckdat) is blocked by the lock (blocker).  queue this blocked
 * lock in the blocker's queue at the position insrtp.
 * if the queueing fails, we return null to the caller.
 */
static
struct filock *
insert_sleepq(vp, lckdat, blocker, insrt)
	struct vnode	*vp;
	struct flock	*lckdat;
	struct filock	*blocker;
	struct filock	*insrt;
{
	struct filock	*new;

	ASSERT(MUTEX_HELD(&flock_lock));

	if ((new = get_filock(lckdat)) != NULL) {
		if (queue_lock(vp, new, blocker, insrt))
			return (new);
		/* if queueing fails, free this newly acquired lock &	*/
		/* return null, in effect return ENOLCK to fcntl	*/
		kmem_free((caddr_t)new, sizeof (filock_t));
	}
	return (NULL);
}

/*
 * queue the new lock (flp) in the queue of the lock thats blocking it(blocker).
 * the new lock is to be positioned after the lock (insrtp) in the queue.
 * if insrtp is null, the new lock will be the head of this queue.
 * the way a lock is being queued is by means of the attacher.  the attacher
 * is the holder of the lock in the queue.  a queue of locks that r being
 * blocked is made up of a list of attachers, each attacher points to its
 * filock that contains the lock info.
 */
static
struct filock *
queue_lock(vp, flp, blocker, insrt)
	struct vnode	*vp;
	struct filock	*flp;
	struct filock	*blocker;
	struct filock	*insrt;
{
	struct filock 	*f;
	struct filock 	*slpinsrt;
	struct attacher *attach;
	struct vplist 	*vpp;

	ASSERT(MUTEX_HELD(&flock_lock));

	/* get the vplist that holds this vnode */
	if ((vpp = insvp(vp)) == NULL)
		return (NULL);

	/* alloc'ed space for the attacher.  the attacher is the one that */
	/* is put on the queue.  each attacher holds a pointer to its	  */
	/* filock							  */
	if (free_attacher) {
		attach = free_attacher;
		free_attacher = free_attacher->next;
	} else if ((attach = (attacher_t *)
			kmem_zalloc(sizeof (attacher_t), KM_NOSLEEP)) == NULL)
		return (NULL);

	/* since the lock flp is blocked, we need to put it in the	*/
	/* sleep list (sleeplcks). note that since sleeplcks is global,	*/
	/* ie. used by all the vnodes that contain blocked locks, we	*/
	/* need to adjust the sleep_start & sleep_end list of the	*/
	/* particular vnode (vp) that this lock is affecting.		*/
	/* sleep_start & sleep_end point to the begining & ending locks	*/
	/* that r on the sleeplcks list that belong to this vnode	*/
	/* respectively							*/
	if (vpp->sleep_start == NULL) {	/* same as vpp->sleep_end == NULL */
		/* if this vnode has no sleeping lock */
		vpp->sleep_start = vpp->sleep_end = flp;
		flp->next = sleeplcks;
		flp->prev = NULL;
		if (sleeplcks != NULL)
			sleeplcks->prev = flp;
		sleeplcks = flp;
	} else {
		/* find the place in this vnode's sleeping list where this */
		/* flp lock can be put					   */
		slpinsrt = NULL;
		f = vpp->sleep_start;
		while  (f->set.l_start < flp->set.l_start) {
			slpinsrt = f;
			if (f == vpp->sleep_end)
				break;
			else
				f = f->next;
		}

		/* if flp is to be put in the from of the list, adjust 	*/
		/* the sleep_start of this vnode			*/
		if (slpinsrt == NULL) {
			slpinsrt = vpp->sleep_start->prev;
			vpp->sleep_start = flp;
		}

		/* insert flp at the posn pointed by slpinsrt */
		insert_lock(&sleeplcks, flp, slpinsrt);

		/* flp may be posn'ed at the end of this vnode's sleep	*/
		/* list, adjust the sleep_end pointer			*/
		if (slpinsrt != NULL) {
			if (vpp->sleep_end->next == flp)
				vpp->sleep_end = flp;
		}
	}

	/* fill in the info that connects the attacher to flp, & vice versa */
	flp->stat.my_attacher = attach;
	attach->my_filock = flp;
	attach->next = attach->prev = NULL;

	/* now, we're ready to insert this attacher (the lock)	*/
	/* into the blocker's queue				*/
	if (insrt != NULL) {
		/* insert the attacher at the location after the lock	*/
		/* insrt's attacher					*/
		attach->next = insrt->stat.my_attacher->next;
		insrt->stat.my_attacher->next = attach;
		if (attach->next != NULL)
			attach->next->prev = attach;
		attach->prev = insrt->stat.my_attacher;
	} else {
		/* if insrt is null, insert the attacher at the beginning */
		/* of the queue						  */
		if (blocker->stat.blocking_list == NULL)
			blocker->stat.blocking_list = attach;
		else {
			attach->next = blocker->stat.blocking_list;
			blocker->stat.blocking_list = attach;
			attach->next->prev = attach;
		}
	}

	/* set who is flp's blocker */
	flp->stat.blk = blocker;
	return (flp);
}

/*
 * to dequeue a sleeping lock (flp)
 * note: this is plain dequeue, no freeing of memory is done.
 */
static
void
dequeue_sleep_lock(vp, flp)
	struct vnode	*vp;
	struct filock	*flp;
{
	struct vplist 	*vpp;
	struct attacher	*attach;

	ASSERT(MUTEX_HELD(&flock_lock));

	/* get the vplist that hold this vnode vp */
	if ((vpp = insvp(vp)) == NULL)
		return;

	/* before dequeueing flp from the global sleeplcks, we need	*/
	/* to adjust the sleep_start & the sleep_end pointer of		*/
	/* this vnode							*/
	if (vpp->sleep_start == vpp->sleep_end) {
		/* if flp is the only one in the list */
		if (vpp->sleep_start == flp)
			vpp->sleep_start = vpp->sleep_end = NULL;
	} else {
		if (vpp->sleep_start == flp)
			vpp->sleep_start = vpp->sleep_start->next;
		if (vpp->sleep_end == flp)
			vpp->sleep_end = vpp->sleep_end->prev;
	}

	/* unlink the lock flp's attacher from the list/queue, in effect */
	/* unlinking the lock flp from the list				 */
	attach = flp->stat.my_attacher;
	if (attach->next != NULL)
		attach->next->prev = attach->prev;
	if (attach->prev != NULL)
		attach->prev->next = attach->next;
	else if (attach->my_filock->stat.blk != NULL)
		attach->my_filock->stat.blk->stat.blocking_list = attach->next;

	/* instead of freeing the space of attacher, we add in	*/
	/* free_attacher list for re-use			*/
	attach->prev = attach->next = NULL;
	attach->next = free_attacher;
	free_attacher = attach;

	/* now, flp has no attacher that holds it */
	flp->stat.my_attacher = NULL;
	flp->stat.blk = NULL;

	/* the only link that remains for flp is in the global sleeplcks */
	/* we'll call the generic dequeue_lock to unlink flp		 */
	/* note: no freeing of memory is to be done			 */
	dequeue_lock(&sleeplcks, flp);
	return;
}

/*
 * when a lock has been removed or cleared, we need to adjust those locks
 * (blocking_list) that r queued on this lock's queue list.
 * these blockign locks may end up being granted or queued on other lock's
 * queue.
 */
static
void
adj_sleep_locks(vp, blocking_list)
	struct vnode	*vp;
	struct attacher	*blocking_list;
{
	struct attacher	*s;
	struct attacher	*ss;
	struct filock 	*f;
	struct grant_lock	*grant_tmp_p;
	struct filock	*ff = NULL;

	ASSERT(MUTEX_HELD(&flock_lock));

	/* go thru each of the lock in the blocking list */
	for (s = blocking_list; s != NULL; s = ss) {
		ss = s->next;
		f = s->my_filock;

		/* first of all, we need to dequeue this lock from the 	*/
		/* locking system.  in effect, we r treating this lock 	*/
		/* f as a new lock to be judged if its to be granted   	*/
		/* or queued						*/
		dequeue_sleep_lock(vp, f);

		/* if the lock is to be granted, we need to grant it	*/
		/* the method of granting varies on this lock being	*/
		/* local or remote.					*/
		/* if this lock is queue, adj_lock() handles it so we	*/
		/* don't have to worry here				*/
		if (adj_lock(vp, f, 1, &ff) == 0) {

			/* if the lock is local, wake it up */
			if (f->set.l_sysid == 0) {
				cv_signal(&f->cv);
			} else {
			/*
			 * if the lock is remote, store the locks to be granted
			 * in grant_locks_p.
			 * notification of these granting locks is done at the
			 * end of the grandparent routine reclock()
			 */
				if (++num_grant_locks > max_grant_space) {
				/*
				 * if we need extra space to the lock info,
				 * alloc'ed it
				 * will be freed by nxt fcntl() calls or in
				 * reclock()
				 */
					grant_tmp_p = (grant_lock_t *)
				kmem_zalloc(sizeof (grant_lock_t), KM_NOSLEEP);
					grant_tmp_p->next = grant_locks_p;
					grant_locks_p = grant_tmp_p;
					max_grant_space += MAX_GRANT_LOCKS;
				}
				/*
				 * store the ptr of the data_lock of the lock
				 * to be granted
				 */
				grant_locks_p->grant_lock_list[
				(num_grant_locks-1)%MAX_GRANT_LOCKS] = f;
			}
		}

	}
	return;
}

/*
 * we need to judge the outcome of the lock request (flp), whether it is
 * to be granted or queued
 * if flag > 0, we need to chk if any of the locks queued on flp can be
 * 		granted.  this is especially critical in the case where flp
 *		is down-graded from an exclusive to a shared lock.
 * if flag is 0, we don't have to worry about the queued locks, as they
 *		 will stay queued on flp.
 *
 * we return 0 if flp is granted, & 1 if its queued.
 */
static
int
adj_lock(vp, flp, flag, flp_filock)
	struct vnode	*vp;
	struct filock	*flp;
	int		flag;
	struct filock	**flp_filock;
{
	struct filock		*blocker;
	struct filock 		*insrt;
	struct filock		**lock_list;
	int			retval;
	struct filock		*sf;

	ASSERT(MUTEX_HELD(&flock_lock));

	lock_list = &vp->v_filocks;

	/* find the blocker of the lock flp */
	if ((blocker = find_blocker(*lock_list, &(flp->set), &insrt)) == NULL) {
		/* if there is no blocker, insert this lock at the granted */
		/* posn after lock insrt				   */
		flp->stat.granted_flag = 1;
		insert_lock(lock_list, flp, insrt);

		/* if flag we need to readjust the blocking locks, eg.	*/
		/* this lock flp has been down-graded, so some of the	*/
		/* queued locks may possibly be granted.  indirect	*/
		/* recursive call is being done here.			*/
		if (flag)
			adj_sleep_locks(vp, flp->stat.blocking_list);

		*flp_filock = flp;
		/* set the return value */
		retval = 0;
	} else if (SAMEOWNER(&(flp->set), &(blocker->set))) {

		/* if the blocker belongs to the same owner, a possibility */
		/* of merging locks here, call flckadj() to investigate    */
		/* we return the value returned by flckadj()		   */
		retval = flckadj(vp, lock_list, insrt, &flp->set, blocker,
				flp_filock);
		adj_sleep_locks(vp, flp->stat.blocking_list);

		/* we set granted flag here to -1 to signal that this	*/
		/* flp can be freed.  reason for not reeing it here is	*/
		/* that someone may have done a cv_wait_sig()		*/
		flp->stat.granted_flag = -1;
	} else {
		/* flp is being blocked by blocker, & is to be inserted */
		/* after the lock insrt					*/
		*flp_filock = flp;
		flp->stat.granted_flag = 0;
		queue_lock(vp, flp, blocker, insrt);
		retval = 1;
	}

	return (retval);
}

/*
 * the lock (flp) is to be removed/freed from the list (lck_list), ie. from
 * the system
 */
static
void
rm_lock(vp, lck_list, flp)
	struct vnode	*vp;
	struct filock	**lck_list;
	struct filock 	*flp;
{
	struct filock 	*blocker;
	struct filock 	*insrt;
	struct filock 	*f;
	struct attacher	*adjust_list;

	ASSERT(MUTEX_HELD(&flock_lock));

	/* save the list that holds the locks that r queued on flp */
	adjust_list = flp->stat.blocking_list;

	/* remove/free flp from the system */
	delflck(vp, lck_list, flp);

	/* we need to adjust those locks that r queued on flp */
	adj_sleep_locks(vp, adjust_list);
	return;
}


/*
 * down_grade returns > 0 if the old lock is changed from exclusive to shared.
 * all other cases, return 0.
 * note: if there is a change of locking type, the old lock type is set to the
 *	 new type.
 */
static
int
down_grade(oldlck, newlck)
	struct flock	*oldlck;
	struct flock	*newlck;
{
	int	flag;

	flag = 0;
	if (newlck->l_type != oldlck->l_type) {
		/* if a down grade occurs */
		if (oldlck->l_type == F_WRLCK)
			flag = 1;

		/* change the old lock type to the new type */
		oldlck->l_type = newlck->l_type;
	}
	return (flag);
}

/*
 * Adjust file lock from region specified by 'ld', in the record
 * lock list indicated by the head ptr stored at the address given
 * by lck_list. Start updates at the lock given by 'insrtp'. It is
 * assumed the list is ordered on starting position, relative to
 * the beginning of the file, and no updating is required on any
 * locks in the list previous to the one pointed to by insrtp.
 * Insrtp is a result from the routine blocked().  Flckadj() scans
 * the list looking for locks owned by the process requesting the
 * new (un)lock :
 *
 *	- If the new record (un)lock overlays an existing lock of
 *	a different type, the region overlaid is released.
 *
 *	- If the new record (un)lock overlays or adjoins an existing
 *	lock of the same type, the existing lock is deleted
 *	and its region is coalesced into the new (un)lock.
 *
 * When the list is sufficiently scanned and the new lock is not
 * an unlock, the new lock is inserted into the appropriate
 * position in the list.
 */
static
int
flckadj(vp, lck_list, insrtp, ld, blocker, ld_filock)
	struct vnode 		*vp;
	struct filock		**lck_list;
	register struct filock	*insrtp;
	struct flock		*ld;
	struct filock 		*blocker;
	struct filock		**ld_filock;
{
	register struct filock	*flp;
	struct filock		*tmp_flp;
	struct filock		*tmp_flp_insrtp;
	struct filock		*nflp;
	struct attacher 	*l;
	int 			regtyp;
	int			tmpend;
	int			tmptype;
	struct filock		*new;
	int			retval;

	ASSERT(MUTEX_HELD(&flock_lock));
	if (ld->l_type == F_UNLCK)
		nflp = *lck_list;
	else
		nflp = blocker;

	while (flp = nflp) {
		nflp = flp->next;
		/*
		 * Special case of by passing pid check when pid == UNLKSYSPID
		 * for handling F_UNLKSYS
		 */
		if (ld->l_pid == UNLKSYSPID || SAMEOWNER(&(flp->set), ld)) {

			/* Release already locked region if necessary */
			/*
			 * we're in here if :
			 * 1) blocker != NULL & SAMEOWNER, ie. merging locks, or
			 * 2) doing unlock
			 */

			switch (regtyp = regflck(ld, flp)) {
			case S_BEFORE|E_BEFORE:
			case S_AFTER|E_AFTER:
				/*
				 * unlocking: continue down the list
				 * if not unlocking, there is no overlapping,
				 * so will not have entered this loop
				 */
				break;

			case S_BEFORE|E_START:
			case S_END|E_AFTER:
				/*
				 * if same type, extend the lock
				 * if not the same type, its not overlapping,
				 * so will be a new lock, will not have entered
				 * this loop
				 */
				if (ld->l_type == flp->set.l_type) {
					BACKUP(flp, tmp_flp, tmp_flp_insrtp);
					/* adjust the size of the lock */
					if (regtyp == (S_BEFORE|E_START))
						flp->set.l_start = ld->l_start;
					else
						flp->set.l_end = ld->l_end;

					/* need to reposn the lock */
					RE_POSN(vp, lck_list, flp, 0, ld_filock,
					tmp_flp, tmp_flp_insrtp, retval);
					return (retval);
				}

				/*
				 * if unlocking: continue down the list
				 */
				break;

			case S_START|E_END:
				/*
				 * if locking:
				 * Don't bother if this is in the middle of
				 * an already similarly set section.
				 */
				if (ld->l_type == flp->set.l_type) {
					*ld_filock = flp;
					return (0);
				} else if (ld->l_type != F_UNLCK) {
					/* re-adjust the lock */
					dequeue_lock(lck_list, flp);
					if ((retval = adj_lock(vp, flp,
						down_grade(&(flp->set), ld),
						ld_filock)) == 0)
						adj_sleep_locks(vp,
						flp->stat.blocking_list);
					return (retval);
				}

				/*
				 * if unlocking: rm the lock
				 */
				rm_lock(vp, lck_list, flp);
				break;

			case S_START|E_AFTER:
			case S_BEFORE|E_END:
				/*
				 * if unlocking: rm the lock
				 */
				if (ld->l_type == F_UNLCK)
					rm_lock(vp, lck_list, flp);
				else {
					BACKUP(flp, tmp_flp, tmp_flp_insrtp);
					if (regtyp == (S_START|E_AFTER))
						flp->set.l_end = ld->l_end;
					else
						flp->set.l_start = ld->l_start;

					/* need to reposn the lock	*/
					RE_POSN(vp, lck_list, flp,
					down_grade(&(flp->set), ld), ld_filock,
					tmp_flp, tmp_flp_insrtp, retval);
					return (retval);
				}
				break;

			case S_BEFORE|E_AFTER:
				/*
				 * if unlocking: rm the lock
				 */
				if (ld->l_type == F_UNLCK)
					rm_lock(vp, lck_list, flp);
				else {
					BACKUP(flp, tmp_flp, tmp_flp_insrtp);
					flp->set.l_start = ld->l_start;
					flp->set.l_end = ld->l_end;

					RE_POSN(vp, lck_list, flp,
					down_grade(&(flp->set), ld), ld_filock,
					tmp_flp, tmp_flp_insrtp, retval);
					return (retval);
				}
				break;

			case S_START|E_MIDDLE:
			case S_MIDDLE|E_END:
				/*
				 * if same type,
				 * Don't bother if this is in the middle of
				 * an already similarly set section.
				 */
				if (ld->l_type == flp->set.l_type) {
					*ld_filock = flp;
					return (0);
				} else if (ld->l_type == F_UNLCK) {
					if (regtyp == (S_START|E_MIDDLE))
						flp->set.l_start = ld->l_end+1;
					else
						flp->set.l_end = ld->l_start-1;
					/*
					 * unlock some locked region, need to
					 * adjust the blocking lock list
					 */
					adj_sleep_locks(vp,
						flp->stat.blocking_list);
				} else {
					if (regtyp == (S_START|E_MIDDLE))
						flp->set.l_start = ld->l_end+1;
					else
						flp->set.l_end = ld->l_start-1;

					/* we have a new lock (new), posn */
					/* it				  */
					if ((new = get_filock(ld)) == NULL)
						return (ENOLCK);
					retval = adj_lock(vp, new, 0,
							ld_filock);

					/* need to adjust the queued	*/
					/* or blocking locks		*/
					adj_sleep_locks(vp,
						flp->stat.blocking_list);
					return (retval);
				}
				break;

			case S_MIDDLE|E_MIDDLE:
				/*
				 * if same type,
				 * Don't bother if this is in the middle of
				 * an already similarly set section.
				 */
				if (ld->l_type == flp->set.l_type) {
					*ld_filock = flp;
					return (0);
				}

				/*
				 * if not same type, we r breaking a region
				 * into 3 parts A, B & C in that order.
				 * A & C will be of the same lock type, B
				 * is either being unlocked or of diff. type
				 * from A & C.
				 * ie. B is what the new lock request is about.
				 */
				tmpend = flp->set.l_end;

				/* flp is set to be of region A 	*/
				/* A being the front portion after the 	*/
				/* breakup by B				*/
				flp->set.l_end = ld->l_start - 1;

				/* region C is of same type as A	*/
				/* C being the end portion of the orig  */
				/* region after the breakup by B	*/
				ld->l_start = ld->l_end + 1;
				ld->l_end = tmpend;
				tmptype = ld->l_type;
				ld->l_type = flp->set.l_type;

				/* since C is owned already before the 	*/
				/* breakup, we regain the ownership &  	*/
				/* hence just insert a lock at the posn	*/
				/* after flp, ie. A			*/
				if ((new = insflck(lck_list, ld, flp)) != NULL)
					new->stat.granted_flag = 1;

				/* now, we handle the region B */
				ld->l_type = tmptype;
				if (ld->l_type != F_UNLCK) {
					/* if B is of diff. type, call 	*/
					/* adj_lock to posn it		*/
					ld->l_end = ld->l_start - 1;
					ld->l_start = flp->set.l_end + 1;
					if ((new = get_filock(ld)) == NULL)
						return (ENOLCK);
					retval = adj_lock(vp, new, 0,
							ld_filock);

					/* need to chk if any of blocking */
					/* locks can be granted after the */
					/* breakup mess			  */
					adj_sleep_locks(vp,
						flp->stat.blocking_list);
					return (retval);
				} else
					/* if region B is unlocked, chk */
					/* if any blocking locks can be */
					/* granted			*/
					adj_sleep_locks(vp,
						flp->stat.blocking_list);
				break;

			case S_BEFORE|E_MIDDLE:
			case S_MIDDLE|E_AFTER:
				/*
				 * if same type, extend the lock
				 */
				if (ld->l_type == flp->set.l_type) {
					BACKUP(flp, tmp_flp, tmp_flp_insrtp);
					if (regtyp == (S_BEFORE|E_MIDDLE))
						flp->set.l_start = ld->l_start;
					else
						flp->set.l_end = ld->l_end;

					/* adjust the lock after this 	*/
					/* enlargement			*/
					RE_POSN(vp, lck_list, flp, 0, ld_filock,
					tmp_flp, tmp_flp_insrtp, retval);
					return (retval);
				} else if (ld->l_type == F_UNLCK) {
					if (regtyp == (S_BEFORE|E_MIDDLE))
						flp->set.l_start = ld->l_end+1;
					else
						flp->set.l_end = ld->l_start-1;
					/*
					 * unlock some locked region, need to
					 * adjust the blocking lock list
					 */
					adj_sleep_locks(vp,
						flp->stat.blocking_list);
				} else {
					if (regtyp == (S_BEFORE|E_MIDDLE))
						flp->set.l_start = ld->l_end+1;
					else
						flp->set.l_end = ld->l_start-1;

					/* original region has been	*/
					/* broken into 2 pieces, so	*/
					/* after adjust original lock	*/
					/* flp, need to insert this new	*/
					/* lock ld			*/
					if ((new = get_filock(ld)) == NULL)
						return (ENOLCK);
					retval = adj_lock(vp, new, 0,
							ld_filock);
					adj_sleep_locks(vp,
						flp->stat.blocking_list);
					return (retval);
				}

				break;
			}
		}
	}

	/* inserting a brand new lock */
	if (ld->l_type != F_UNLCK) {
		if (flp = insrtp) {
			do {
				if (flp->set.l_start < ld->l_start)
					insrtp = flp;
				else
					break;
			} while (flp = flp->next);
		}
		if ((flp = insflck(lck_list, ld, insrtp)) == NULL)
			return (ENOLCK);
		flp->stat.granted_flag = 1;
		*ld_filock = flp;
	}

	return (0);
}

/*
 * Notify the lock manager if this is a remote lock
 */
static
void
rem_broadcast(vp)
	struct vnode *vp;
{
	lockhandle_t 		lh;
	struct flock 		ld;

	lh.lh_vp = vp;
	lh.lh_servername = VTOMI(vp)->mi_hostname;
	bcopy((caddr_t)VTOFH(vp), (caddr_t)&lh.lh_id, sizeof (fhandle_t));

	/* call lock mgr to grant locks */
	while (do_grant_locks(&ld) == 0)
		klm_lockctl(&lh, &ld, KLM_GRANTED, curproc->p_cred,
					curproc->p_pid);
	return;
}

/*
 * blocked() checks whether a new lock (lckdat) would be
 * blocked by a previously set lock owned by another process.
 * Insrt is set to point to the lock where lock list updating
 * should begin to place the new lock.
 */
static
struct filock *
find_blocker(flp, lckdat, insrt)
	struct filock	*flp;
	struct flock  	*lckdat;
	struct filock 	**insrt;
{
	register struct filock	*f;
	struct filock 		*blocker;

	ASSERT(MUTEX_HELD(&flock_lock));
	*insrt = NULL;
	blocker = NULL;
	for (f = flp; f != NULL; f = f->next) {
		/* the list is to be ordered in ascending order */
		/* so, find the posn where lckdat is to be 	*/
		/* inserted					*/
		if (lckdat->l_start > f->set.l_start)
			*insrt = f;

		if (SAMEOWNER(lckdat, &(f->set))) {
			/* if both locks belong to the same owner, we're */
			/* only interested in the blocking one if:	 */
			/* i) both locks overlap, or			 */
			/* ii) they can be joined & of the same type	 */
			if (!((lckdat->l_end < f->set.l_start-1) ||
				(lckdat->l_start > END(f->set.l_end)))) {
				if (!(((lckdat->l_end == f->set.l_start-1) ||
					(lckdat->l_start ==
					END(f->set.l_end))) &&
					(lckdat->l_type != f->set.l_type))) {
					*insrt = NULL;
					return (f);
				}
			}
		} else if (BLOCKED(lckdat, &(f->set))) {
			/* if they r not of the same owner, they have to */
			/* overlap & has diff. types			 */
			blocker = f;
		}
	}

	if (blocker != NULL) {
		/* if there is a blocker, we need to traverse further	*/
		/* to find if lckdat may be blocked by any of the	*/
		/* locks queued in the blocker's queue			*/
		/* if found, return the blocker in the queue		*/
		*insrt = NULL;
		return (test_block(lckdat, blocker, insrt));
	} else
		return (NULL);
}

/*
 * recursively traverse the blocking list of lock (flp) to find the blocker
 * for lckdat, if found, return the blocker & the posn in the queue where
 * lckdat is to be inserted
 * the list is ordered in ascending order by the l_start field.
 */
static
struct filock *
test_block(lckdat, flp, insrt)
	struct flock  	*lckdat;
	struct filock	*flp;
	struct filock 	**insrt;
{
	register struct attacher	*l;
	struct filock			*f;

	*insrt = NULL;
	for (l = flp->stat.blocking_list; l != NULL; l = l->next) {
		f = l->my_filock;
		if (lckdat->l_start > f->set.l_start)
			*insrt = f;
		if (BLOCKED(lckdat, &(f->set)))
			return (test_block(lckdat, f, insrt));
	}

	return (flp);
}

/*
 * get and set file/record locks
 *
 * cmd & SETFLCK indicates setting a lock.
 * cmd & SLPFLCK indicates waiting if there is a blocking lock.
 */
int
reclock(vp, lckdat, cmd, flag, offset)
	struct	vnode	*vp;
	struct	flock 	*lckdat;
	int		cmd;
	int		flag;
	off_t		offset;
{
	register struct filock	**lock_list;
	register struct filock	*f;
	struct filock		*sf = NULL;
	struct	filock		*blocker, *insrt = NULL;
	int 			retval;
	short 			whence;
	int			not_release;
	int			queued;
	int			retcode;

#ifdef DEBUG
	if (lock_debug_on & 0x1) {
		printf("reclock(): vp %x cmd %d flag %d offset %d\n",
			vp, cmd, flag, offset);
		printf("           start %d len %d pid %d sysid %x\n",
			lckdat->l_start, lckdat->l_len, lckdat->l_pid,
			lckdat->l_sysid);
	}
#endif
	/*
	 * l_xxx is set to >0 if a previous unlock by lockmgr results in
	 * granting other lock mgr results.  lockmgr will call fcntl()
	 * repeatedly to get the info of the granted locks
	 * when the last granted lock is reported to lockmgr, l_xxx is
	 * set to <0
	 */
	if ((cmd & RCMDLCK) && (lckdat->l_xxx  == GRANT_LOCK_FLAG)) {
		return (do_grant_locks(lckdat));
	}

	mutex_enter(&flock_lock);
	not_release = TRUE;

	/* check access permissions */
	if ((cmd & SETFLCK) &&
	    ((lckdat->l_type == F_RDLCK && (flag & FREAD) == 0) ||
	    (lckdat->l_type == F_WRLCK && (flag & FWRITE) == 0))) {
		mutex_exit(&flock_lock);
		return (EBADF);
	}

	/* Convert start to be relative to beginning of file */
	whence = lckdat->l_whence;
	if (retval = convoff(vp, lckdat, 0, offset)) {
		mutex_exit(&flock_lock);
		return (retval);
	}

	/* Convert l_len to be the end of the rec lock l_end */
	if (lckdat->l_len < 0) {
		lckdat->l_start += lckdat->l_len;
		lckdat->l_len = -(lckdat->l_len);
	}

	if (lckdat->l_len == 0)
		lckdat->l_end = MAXEND;
	else
		lckdat->l_end += (lckdat->l_start - 1);

	/* check for arithmetic overflow */
	if ((lckdat->l_start < 0) || (lckdat->l_start > lckdat->l_end)) {
		mutex_exit(&flock_lock);
		return (EINVAL);
	}

	lock_list = &vp->v_filocks;
	switch (lckdat->l_type) {
	case F_RDLCK:
	case F_WRLCK:
		/* first find if the lock request region has been	*/
		/* locked by someone other than ourselves		*/
		for (f = *lock_list; f != NULL; f = f->next) {
			if (!SAMEOWNER(lckdat, &(f->set)) &&
				BLOCKED(lckdat, &(f->set)))
					break;
		}

		/* if we are setting a lock	*/
		if ((cmd & SETFLCK) || (cmd & INOFLCK)) {
			/* if the region is locked and we don't want	*/
			/* to wait					*/
			if (!(cmd & SLPFLCK) && (f != NULL))
				retval = EAGAIN;
			else if (deadflck(f, lckdat)) {
				retval = EDEADLK;
			} else {
			/* otherwise, the region is not locked or	*/
			/* we want to wait anyhow			*/

				/* find the blocker */
				blocker = find_blocker(*lock_list, lckdat,
							&insrt);
				queued = 1;
				if ((blocker == NULL) ||
					((blocker != NULL) &&
					SAMEOWNER(lckdat, &(blocker->set)))) {
					/* if the new lock request can	*/
					/* be granted or can be merged	*/
					/* w/ existing locks		*/
					if (cmd & SETFLCK) {
						if (flckadj(vp, lock_list,
							insrt, lckdat, blocker,
							&sf) == 0)
							queued = 0;
						(void) insvp(vp);
					} else {
						lckdat->l_type = F_UNLCK;
						queued = 0;
					}
				} else if (deadflck(blocker, lckdat)) {
					/* do deadlock detection here	*/
					/* if no deadlock, queue the	*/
					/* lock				*/
					retval = EDEADLK;
				} else if ((sf = insert_sleepq(vp, lckdat,
						blocker, insrt)) == NULL)
					retval = ENOLCK;

				/* if there is error, we quit	*/
				if (retval)
					break;

				if (queued & (sf != NULL)) {
					if (cmd & RCMDLCK) {
					/* for remote locks, we just return */
						mutex_exit(&flock_lock);
						return (EINTR);
					}
#ifndef LOCKNEST
					if (cmd & INOFLCK) {
						VOP_RWUNLOCK(vp,
						    lckdat->l_type == F_RDLCK ?
						    0 : 1);
					}
#endif
					/* for local locks, we sleep */
					while (sf->stat.granted_flag != 1) {
						if (!cv_wait_sig(&sf->cv,
						    &flock_lock)) {
							rm_lock(vp, lock_list,
							    sf);
							retval = EINTR;
							break;
						}
						/* we r signal'ed to free sf */
						if (sf->stat.granted_flag ==
						    -1){
							kmem_free((caddr_t)sf,
							    sizeof (filock_t));
							break;
						}
					}
#ifndef LOCKNEST
					if (cmd & INOFLCK) {
						VOP_RWLOCK(vp,
						    lckdat->l_type == F_RDLCK ?
						    0 : 1);
						lckdat->l_type = F_UNLCK;
					}
#endif
					mutex_exit(&flock_lock);
					not_release = FALSE;

				}
			}
		} else {
			/* if this is just a get lock status	*/
			if (f == NULL)
				/* there is no lock	*/
				lckdat->l_type = F_UNLCK;
			else
				/* return info of the lock holder	*/
				*lckdat = f->set;
		}
		break;
	case F_UNLCK:
		/* removing a file record lock */
		if (cmd & SETFLCK) {
			/* first, we try to remove the requested */
			/* lock from the sleeping queue, then    */
			/* the granted list			 */
			retval = flckadj(vp, &sleeplcks, sleeplcks, lckdat,
					NULL, &sf);
			retval = flckadj(vp, lock_list, *lock_list, lckdat,
					NULL, &sf);
		}
		if (!vp->v_filocks)
			(void) delvp(vp);
		break;
	case F_UNLKSYS:
		/* Recovery mechanism to release remote locks when */
		/* NFS client crashes and restart. NFS server will */
		/* clear old locks and grant new locks. */
		kill_proc_locks(vp, lckdat);
		break;
	default:
		/* invalid lock type */
		retval = EINVAL;
		break;
	}

	if (not_release)
		mutex_exit(&flock_lock);

	/* Restore l_len */
	if (lckdat->l_end == MAXEND)
		lckdat->l_len = 0;
	else
		lckdat->l_len -= (lckdat->l_start-1);

	/* XXX do we need to reset l_start if l_len was < 0? */
	(void) convoff(vp, lckdat, whence, offset);

	if (cmd == 0 && retval == 0 && lckdat->l_type != F_UNLCK) {
		/*
		 * According to POSIX, after a successful GETFLCK
		 * l_whence should be SEEK_SET.
		 */
		lckdat->l_whence = 0;	/* must match SEEK_SET in unistd.h */
	}

#ifdef DEBUG
	if (lock_debug_on & 0x2) {
		print_vplist(vp);
		print_sleeplocks();
	}
#endif

	/* if there r locks to be granted as	*/
	/* a result of this reclock() call	*/
	if (num_grant_locks > 0) {
		/* if the current cmd is from lock mgr, we set a flag	*/
		/* in lckdat to tell lock mgr of granted locks avail.	*/
		/* lock mgr will repeat its fcntl() calls to pick up	*/
		/* these granted locks					*/
		if (cmd & RCMDLCK)
			/* set flag to indicate	 existence of locks	*/
			lckdat->l_xxx = GRANT_LOCK_FLAG;
		else
			/* if the current cmd is not from local		*/
			/* lock	mgr we send a granted request		*/
			/* to the lock mgr for all the grantedlocks	*/
			rem_broadcast(vp);
	}
	return (retval);
}

/*
 * Hook to support File and Record Locking crash/recovery mechanism over NFS
 * here, we want to remove all locks by sysid in ld.
 */
void
kill_proc_locks(vp, ld)
	struct vnode	*vp;
	struct flock 	*ld;
{
	struct vplist 	*vpptr;
	struct flock 	tlock;
	struct filock 	*t, *tt;
	struct filock	**lck_list;
	int 		e;
	struct filock	*sf;

#ifdef DEBUG
	if (lock_debug_on & 0x1) {
		printf("kill_proc_locks(): vp %x\n", vp);
		printf("                   start %d len %d pid %d sysid %x\n",
			ld->l_start, ld->l_len, ld->l_pid, ld->l_sysid);
	}
	if (lock_debug_on & 0x2)
		print_vplist(vp);
#endif

	vpptr = active_vplist;
	while (vpptr != NULL) {
		if (vpptr->vp) {
			for (t = vpptr->vp->v_filocks; t != NULL; t = tt) {
				tt = t->next;
				if (t->set.l_sysid == ld->l_sysid) {
					tlock.l_start = ld->l_start;
					tlock.l_len = ld->l_len;
					tlock.l_sysid = ld->l_sysid;
					tlock.l_whence = ld->l_whence;
					tlock.l_type = F_UNLCK;
					tlock.l_pid = UNLKSYSPID;
					lck_list = &vpptr->vp->v_filocks;
					e = flckadj(vpptr->vp, lck_list,
						*lck_list, &tlock, NULL, &sf);
					if (e) {
						printf("unlock failed :");
						printf(" %d.\n", e);
					}
				}
			}
			/*
			 * delvp will remove vpptr from active_vplist
			 * and put it on free_vplist.
			 * The return vpptr is the next on active_vplist.
			 * If we don't do delvp, need to advance vpptr.
			 */
			if (!vpptr->vp->v_filocks)
				vpptr = delvp(vpptr->vp);
			else
				vpptr = vpptr->next;
		} else
			vpptr = vpptr->next;
	}
	return;
}

/*
 * insvp() is to create a vplist that holds the vnode & the sleep lists
 * for lock activities on the vnode, & adds it to the active_vplist.
 * if there is an exisiting one, we simply return the found vplist
 */
static
struct vplist *
insvp(vp)
	struct vnode *vp;
{
	register struct vplist	*new, *ptr;

	/*
	 * Search for vp
	 */
	for (ptr = active_vplist; ptr != NULL; ptr = ptr->next) {
		if (ptr->vp == vp)
			return (ptr);
	}

	if (ptr == NULL) {
		if (free_vplist) {
			new = free_vplist;
			free_vplist = new->next;
			bzero((caddr_t) new, sizeof (*new));
		} else {
			if ((new =
			    (struct vplist *)kmem_zalloc(sizeof (struct vplist),
			    KM_NOSLEEP)) == NULL)
				return (NULL);
		}
		new->vp = vp;
		new->next = active_vplist;
		if (new->next != NULL)
			new->next->prev = new;
		active_vplist = ptr = new;
		VN_HOLD(vp);
	}
	return (ptr);
}

/*
 * delvp() removes the vplist of vnode (vp) from the active_vplist.
 * the freed vplist is added to the free list for re-use.
 */
static
struct vplist *
delvp(vp)
	struct vnode *vp;
{
	struct vplist	*ptr, *nxt;

	for (ptr = active_vplist; ptr != NULL; ptr = ptr->next) {
		if (ptr->vp == vp)
			break;
	}

	/*
	 * The next ptr. When ptr is removed from active list and put on free
	 * list, ptr->next will be refering to the free list and not the
	 * active list. Therefore, we need to save it first and then return
	 * it back to caller.
	 */
	if (ptr == NULL)
		return ((struct vplist *)NULL);
	nxt = ptr->next;
	if (ptr->prev != NULL)
		ptr->prev->next = ptr->next;
	else
		active_vplist = ptr->next;
	if (ptr->next != NULL)
		ptr->next->prev = ptr->prev;

	ptr->next = free_vplist;
	free_vplist = ptr;
	VN_RELE(vp);

	return (nxt);
}

/*
 * print contents of an filock, marker is used for beautify the print format
 */
static
void
pr_vfilock(marker, a)
	char		*marker;
	struct filock 	*a;
{
	if (a != NULL) {
		printf("%s(%x), ", marker, a);
		printf(" type=%d, whence=%d, pid=%d, sysid=%x, ",
			a->set.l_type, a->set.l_whence, a->set.l_pid,
			a->set.l_sysid);
		printf(" ranges= [%d, %d) granted_flag=%d\n",
			a->set.l_start, a->set.l_len,
			a->stat.granted_flag);
		printf(" stat.blk=%x stat.blking=%x stat.attacher=%x ",
			a->stat.blk, a->stat.blocking_list,
			a->stat.my_attacher);
		printf(" next=%x prev=%x\n", a->next, a->prev);
	} else {
		printf("VFILOCK is NULL.\n");
	}
	return;
}

/*
 * print_vplist() prints all contents of a vplist that contains the vnode vp.
 */
static
void
print_vplist(vp)
struct vnode	*vp;
{
	struct vplist 	*ptr;
	struct filock 	*a;

	printf("******** VPLIST :\n");
	for (ptr = active_vplist; ptr != NULL; ptr = ptr->next) {
		if (ptr->vp == vp) {
			printf("vp=%x sleep_start=%x sleep_end=%x ", ptr->vp,
				ptr->sleep_start, ptr->sleep_end);
			printf("next=%x prev=%x\n", ptr->next, ptr->prev);
			if (!ptr->vp->v_filocks)
				printf("vp->v_filocks NULL\n");
			else {
				/* print the granted locks */
				printf("**** vp->v_filocks:\n");
				for (a = ptr->vp->v_filocks; a != NULL;
					a = a->next)
					pr_vfilock (">", a);
				printf("**** end list\n");

				/* print the queued locks */
				for (a = ptr->vp->v_filocks; a != NULL;
					a = a->next) {
					if (a->stat.blocking_list != NULL)
						print_blockinglist (a);
				}
			}
		}
	}
	printf("\n******** FREE VPLIST :\n");
	for (ptr = free_vplist; ptr != NULL; ptr = ptr->next) {
		if (ptr->vp) {
			printf("ptr->vp %x\n", ptr->vp);
			if (!ptr->vp->v_filocks)
				printf("vp->v_filocks NULL\n");
			else
				printf("vp->v_filocks NOT NULL\n");
		}
	}
	return;
}

/*
 * print the global sleeplcks list
 */
static
void
print_sleeplocks()
{
	struct filock	*a;

	if (sleeplcks == NULL)
		printf("\n******** sleeplocks NULL\n");
	else {
		printf("\n******** sleeplocks:\n");
		for (a = sleeplcks; a != NULL; a = a->next) {
			pr_vfilock(">", a);
		}
		printf("\n******** end sleeplocks:\n");
	}
	return;
}


/*
 * print_blockinglist() prints all locks that is queued on the lock f
 */
static
void
print_blockinglist(f)
	struct filock	*f;
{
	struct attacher	*s;

	pr_vfilock("", f);
	printf("blocking list:\n");
	for (s = f->stat.blocking_list; s != NULL; s = s->next)
		pr_vfilock("-->", s->my_filock);
	printf("blocking list end\n");

	for (s = f->stat.blocking_list; s != NULL; s = s->next) {
		if (s->my_filock->stat.blocking_list != NULL)
			print_blockinglist(s->my_filock);
	}
	return;
}

/*
 * Enforce record locking protocol on regular file vp.
 */
int
chklock(vp, iomode, offset, len, fmode)
	register struct vnode	*vp;
	int 			iomode;
	off_t 			offset;
	int 			len;
	int 			fmode;
{
	register int	i;
	struct flock 	bf;
	int 		error = 0;

	bf.l_type = (iomode & FWRITE) ? F_WRLCK : F_RDLCK;
	bf.l_whence = 0;
	bf.l_start = offset;
	bf.l_len = len;
	bf.l_pid = curproc->p_epid;
	bf.l_sysid = curproc->p_sysid;
	i = (fmode & (FNDELAY|FNONBLOCK)) ? INOFLCK : INOFLCK|SLPFLCK;
	if ((i = reclock(vp, &bf, i, 0, offset)) || bf.l_type != F_UNLCK)
		error = i ? i : EAGAIN;
	return (error);
}

/*
 * convoff - converts the given data (start, whence) to the
 * given whence.
 */
int
convoff(vp, lckdat, whence, offset)
	struct vnode 	*vp;
	struct flock 	*lckdat;
	int 		whence;
	off_t 		offset;
{
	int 		error;
	struct vattr 	vattr;

	vattr.va_mask = AT_SIZE;
	if (error = VOP_GETATTR(vp, &vattr, 0, CRED()))
		return (error);
	if (lckdat->l_whence == 1)
		lckdat->l_start += offset;
	else if (lckdat->l_whence == 2)
		lckdat->l_start += vattr.va_size;
	else if (lckdat->l_whence != 0)
		return (EINVAL);
	if (lckdat->l_start < 0)
		return (EINVAL);
	if (whence == 1)
		lckdat->l_start -= offset;
	else if (whence == 2)
		lckdat->l_start -= vattr.va_size;
	else if (whence != 0)
		return (EINVAL);
	lckdat->l_whence = (short)whence;
	return (0);
}

/*
 * deadflck does deadlock detection for a given record.
 */
static
int
deadflck(flp, lckdat)
	struct filock 	*flp;
	struct flock 	*lckdat;
{
	register struct filock 	*blck, *sf;
	pid_t			blckpid;
	long			blcksysid;

	ASSERT(MUTEX_HELD(&flock_lock));

	if ((flp == NULL) || (lckdat == NULL))
		return (0);

	blck = flp;	/* current blocking lock pointer */
	blckpid = blck->set.l_pid;
	blcksysid = blck->set.l_sysid;
	do {
		if (blckpid == lckdat->l_pid &&
		    blcksysid == lckdat->l_sysid)
			return (1);
		/*
		 * If the blocking process is sleeping on a locked region,
		 * change the blocked lock to this one.
		 */
		for (sf = sleeplcks; sf != NULL; sf = sf->next) {
			if (blckpid == sf->set.l_pid &&
			    blcksysid == sf->set.l_sysid) {
				blckpid = sf->stat.blk->set.l_pid;
				blcksysid = sf->stat.blk->set.l_sysid;
				break;
			}
		}
		blck = sf;
	} while (blck != NULL);
	return (0);
}

/*
 * Clean up record locks left around by process.
 */
int
cleanlocks(vp, pid, sysid)
	struct 	vnode 	*vp;
	pid_t 		pid;
	sysid_t 	sysid;
{
	register struct filock 	*flp, *nflp, **lock_list;
	struct attacher	*adjust_list;

#ifdef DEBUG
	if (lock_debug_on & 0x1)
		printf("cleanlocks(): vp %x\n", vp);
#endif

	mutex_enter(&flock_lock);
	lock_list = &vp->v_filocks;
	nflp = (struct filock *)0;
	for (flp = *lock_list; flp != NULL; flp = nflp) {
		nflp = flp->next;
		if (((flp->set.l_pid == pid) || (pid == IGN_PID)) &&
			flp->set.l_sysid == sysid) {
			adjust_list = flp->stat.blocking_list;
			delflck(vp, lock_list, flp);
			adj_sleep_locks(vp, adjust_list);
		}
	};
	(void) delvp(vp);	/* remove vp from active_vplist */
	mutex_exit(&flock_lock);
	return (0);
}

/*
 * do_grant_locks() will return in flock space ld, the lock that is to
 * be granted.  this is used by successive fcntl() calls by lock mgr to
 * obtain the blocked locks that r now granted.
 */
static
int
do_grant_locks(ld)
	struct flock	*ld; 	/* the flock structure */
{
	register struct flock	*t;	/* Temporaries */
	struct grant_lock	*grant_tmp_p;
	int 			grant_index;

	mutex_enter(&flock_lock);

	/* invalid args if no locks r reported & fcntl is called */
	/* to get the granted locks				 */
	if (num_grant_locks == 0) {
		mutex_exit(&flock_lock);
		return (EINVAL);
	}

	/* store the granted lock in the ld structure passed in */
	grant_index = (--num_grant_locks % MAX_GRANT_LOCKS);
	t = &(grant_locks_p->grant_lock_list[grant_index]->set);

	*ld = *t;
	if (ld->l_end == MAXEND)
		ld->l_len = 0;
	else
		ld->l_len -= (ld->l_start-1);

	if (grant_index == 0) {
		/* free up the alloc space if any that's used to */
		/* store the granted locks			 */
		if (grant_locks_p != &grant_locks) {
			grant_tmp_p = grant_locks_p->next;
			kmem_free((caddr_t)grant_locks_p,
				sizeof (grant_lock_t));
			grant_locks_p = grant_tmp_p;
			max_grant_space -= MAX_GRANT_LOCKS;
		}
	}
	/* signifies end of last granted lock */
	if (num_grant_locks == 0)
		ld->l_xxx = -1;

	mutex_exit(&flock_lock);
	return (0);
}
