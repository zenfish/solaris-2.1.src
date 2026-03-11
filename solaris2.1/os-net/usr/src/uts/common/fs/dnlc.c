/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)dnlc.c	1.18	92/08/25 SMI"	/* SVr4.0 1.14	*/

#include <sys/types.h>
#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/systm.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/cred.h>
#include <sys/dnlc.h>
#include <sys/kmem.h>
#include <sys/user.h>
#include <sys/debug.h>
#include <sys/cmn_err.h>

/*
 * Directory name lookup cache.
 * Based on code originally done by Robert Elz at Melbourne.
 *
 * Names found by directory scans are retained in a cache
 * for future reference.  It is managed LRU, so frequently
 * used names will hang around.  Cache is indexed by hash value
 * obtained from (vp, name) where the vp refers to the
 * directory containing the name.
 *
 * For simplicity (and economy of storage), names longer than
 * some (small) maximum length are not cached; they occur
 * infrequently in any case, and are almost never of interest.
 */

/*
 * NC_HASHAVELEN is the average length desired for this chain, from
 * which the size of the nc_hash table is derived at create time.
 */
#define	NC_HASHAVELEN	4

/*
 * Macros to insert, remove cache entries from hash, LRU lists.
 */
#define	INS_HASH(ncp, nch)	_insque(ncp, nch)
#define	RM_HASH(ncp)		_remque(ncp)

#define	INS_LRU(ncp1, ncp2)	nc_inslru((struct ncache *) ncp1, \
				    (struct ncache *) ncp2)
#define	RM_LRU(ncp)		nc_rmlru((struct ncache *) ncp)

#define	NULL_HASH(ncp)		(ncp)->hash_next = (ncp)->hash_prev = (ncp)

/*
 * Hash table of name cache entries for fast lookup, dynamically
 * allocated at startup.
 */
struct nc_hash	{
	struct ncache *hash_next;
	struct ncache *hash_prev;
} *nc_hash;

/*
 * The name cache itself, dynamically allocated at startup.
 */
struct ncache *ncache;

static krwlock_t	nc_hash_lock;	/* Protects nc_hash */

/*
 * LRU list of cache entries for aging.
 */
struct nc_lru {
	struct ncache *hash_next;	/* hash chain, unused */
	struct ncache *hash_prev;
	struct ncache *lru_next;	/* LRU chain */
	struct ncache *lru_prev;
} nc_lru;

/*
 * This lock is used to protect the nc_lru when we are holding the read
 * cache lock.  When we are holding the write cache lock we don't need
 * to acquire this lock.  This means the cache lock must be held whenever
 * you play with the lru list.
 */
static kmutex_t nc_lru_lock;

/*
 * This table holds a list of vnodes to be released without holding other
 * locks. Used by dnlc_purge_vp() and dnlc_purge_vfsp.
 *
 * We don't want to hold the dnlc cache lock while vn_rele()
 * performs any I/O (e.g. nfs_inactive).
 * Some xxx_inactive routines (e.g. spec_inactive)
 * will try to get higher level filesystem locks which can lead to
 * hierarchy violations such as:
 * inode.i_rwlock > nc_lru_lock > inode.i_rwlock.
 */
static vnode_t	**nc_rele;	/* array of vnode_t ptrs */
static int	nc_rsize;	/* size of nc_rele */
static kmutex_t	nc_rele_lock;	/* protects nc_rele */


struct ncstats ncstats;
int nc_hashsz;		/* size of hash table */

static int doingcache = 1;

#if defined(__STDC__)

static int		dnlc_hash(char *, struct vnode *);
static void		dnlc_rm(struct ncache *);
static struct ncache	*dnlc_search(vnode_t *, char *, int, int, cred_t *);

static void		nc_inshash(struct ncache *, struct ncache *);
static void		nc_rmhash(struct ncache *);
static void		nc_inslru(struct ncache *, struct ncache *);
static void		nc_rmlru(struct ncache *);

#else

static int		dnlc_hash();
static void		dnlc_rm();
static struct ncache	*dnlc_search();

static void		nc_inshash();
static void		nc_rmhash();
static void		nc_inslru();
static void		nc_rmlru();

#endif

/*
 * Initialize the directory cache.
 * Put all the entries on the LRU chain and clear out the hash links.
 */
void
dnlc_init()
{
	register struct ncache *ncp;
	register int i;

	mutex_init(&nc_rele_lock, "nc_rele_lock", MUTEX_DEFAULT, DEFAULT_WT);

	/*
	 * Compute hash size rounding to the next power of two.
	 */
	nc_hashsz = ncsize / NC_HASHAVELEN;
	nc_hashsz = 1 << highbit(nc_hashsz);
	nc_rsize = 2 * ncsize;	/* each ncache entry holds 2 vnodes */
	if (ncsize <= 0 ||
	    ((ncache = (struct ncache *)
	    kmem_zalloc(ncsize * sizeof (*ncache), KM_SLEEP)) == NULL) ||
	    ((nc_hash = (struct nc_hash *)
	    kmem_zalloc(nc_hashsz * sizeof (*nc_hash), KM_SLEEP)) == NULL) ||
	    ((nc_rele = (vnode_t **)
	    kmem_zalloc(nc_rsize * sizeof (vnode_t *), KM_SLEEP)) == NULL)) {
		doingcache = 0;
		cmn_err(CE_NOTE, "No memory for name cache\n");
		return;
	}

	rw_init(&nc_hash_lock, "dnlc hash lock", RW_DEFAULT, DEFAULT_WT);
	mutex_init(&nc_lru_lock, "nc_lru_lock", MUTEX_DEFAULT, DEFAULT_WT);

	rw_enter(&nc_hash_lock, RW_WRITER);
	nc_lru.lru_next = (struct ncache *) &nc_lru;
	nc_lru.lru_prev = (struct ncache *) &nc_lru;

	for (i = 0; i < ncsize; i++) {
		ncp = &ncache[i];
		INS_LRU(ncp, &nc_lru);
		NULL_HASH(ncp);
		ncp->dp = ncp->vp = NULL;
	}
	for (i = 0; i < nc_hashsz; i++) {
		ncp = (struct ncache *) &nc_hash[i];
		NULL_HASH(ncp);
	}
	rw_exit(&nc_hash_lock);
}

/*
 * Add a name to the directory cache.
 */
void
dnlc_enter(dp, name, vp, cred)
	register vnode_t *dp;
	register char *name;
	vnode_t *vp;
	cred_t *cred;
{
	register unsigned int namlen;
	register struct ncache *ncp;
	register int hash;
	vnode_t *sdp;
	vnode_t *svp;

	if (!doingcache)
		return;
	if ((namlen = strlen(name)) > NC_NAMLEN) {
		ncstats.long_enter++;
		return;
	}

	hash = dnlc_hash(name, dp);

	/*
	 * Entry is very rarely already in the cache (1% typically)
	 * so assume it's not there and go right for the write lock
	 */
	rw_enter(&nc_hash_lock, RW_WRITER);
	if (dnlc_search(dp, name, namlen, hash, cred) != NULL) {
		ncstats.dbl_enters++;
		rw_exit(&nc_hash_lock);
		return;
	}
	/*
	 * Now add the entry to the cache.
	 */
	ncp = nc_lru.lru_next;
	if (ncp == (struct ncache *) &nc_lru) {	/* LRU queue empty */
		ncstats.lru_empty++;
		rw_exit(&nc_hash_lock);
		return;
	}
	/*
	 * Remove from LRU, hash chains.
	 */
	RM_LRU(ncp);
	RM_HASH(ncp);

	sdp = ncp->dp;
	svp = ncp->vp;
	if (ncp->cred != NULL)
		crfree(ncp->cred);
	/*
	 * Hold the vnodes we are entering and
	 * fill in cache info.
	 */
	ncp->dp = dp;
	VN_HOLD(dp);
	ncp->vp = vp;
	VN_HOLD(vp);
	ncp->namlen = namlen;
	bcopy(name, ncp->name, (unsigned)namlen);
	ncp->cred = cred;
	ncp->hash = hash;
	if (cred)
		crhold(cred);
	/*
	 * Insert in LRU, hash chains.
	 */
	INS_LRU(ncp, nc_lru.lru_prev);
	INS_HASH(ncp, &nc_hash[hash & (nc_hashsz - 1)]);

	rw_exit(&nc_hash_lock);
	/*
	 * Drop hold on old vnodes (if we had any).
	 */
	if (sdp != NULL)
		VN_RELE(sdp);
	if (svp != NULL)
		VN_RELE(svp);
	ncstats.enters++;
}

/*
 * Look up a name in the directory name cache.
 *
 * Return a doubly-held vnode if found- 1 hold so that it may
 * remain in the cache for other users, the other hold so that
 * the cache is not re-cycled and the identity of the vnode is
 * lost before the caller can use the vnode.
 */
vnode_t *
dnlc_lookup(dp, name, cred)
	vnode_t *dp;
	register char *name;
	cred_t *cred;
{
	register int namlen;
	register int hash;
	register struct ncache *ncp;
	vnode_t *vp;

	if (!doingcache)
		return (NULL);
	if ((namlen = strlen(name)) > NC_NAMLEN) {
		ncstats.long_look++;
		return (NULL);
	}
	hash = dnlc_hash(name, dp);

	rw_enter(&nc_hash_lock, RW_READER);
	if ((ncp = dnlc_search(dp, name, namlen, hash, cred)) == NULL) {
		ncstats.misses++;
		rw_exit(&nc_hash_lock);
		return (NULL);
	}

	ncstats.hits++;
	/*
	 * Put a hold on the vnode now so it's identity can't change
	 * before the caller has a chance to put a hold on it.
	 */
	vp = ncp->vp;
	VN_HOLD(vp);

	/*
	 * Move this slot to the end of LRU chain.
	 * We could move it to the head of the hash chain
	 * but this would require the write version of the
	 * cache lock.
	 */
	mutex_enter(&nc_lru_lock);
	RM_LRU(ncp);
	INS_LRU(ncp, nc_lru.lru_prev);
	mutex_exit(&nc_lru_lock);
	rw_exit(&nc_hash_lock);

	return (vp);
}

/*
 * Remove an entry in the directory name cache.
 */
void
dnlc_remove(dp, name)
	vnode_t *dp;
	register char *name;
{
	register int namlen;
	register struct ncache *ncp;
	int hash;

	if (!doingcache)
		return;
	if ((namlen = strlen(name)) > NC_NAMLEN)
		return;
	hash = dnlc_hash(name, dp);

	rw_enter(&nc_hash_lock, RW_WRITER);
	while (ncp = dnlc_search(dp, name, namlen, hash, ANYCRED)) {
		vnode_t	*vp = ncp->vp;
		vnode_t	*dp = ncp->dp;

		dnlc_rm(ncp);
		rw_exit(&nc_hash_lock);
		VN_RELE(vp);
		VN_RELE(dp);
		rw_enter(&nc_hash_lock, RW_WRITER);
	}
	rw_exit(&nc_hash_lock);
}

/*
 * Purge the entire cache.
 */
void
dnlc_purge()
{
	register struct nc_hash *nch;
	register struct ncache *ncp;

	if (!doingcache)
		return;
	ncstats.purges++;

start:
	rw_enter(&nc_hash_lock, RW_WRITER);
	for (nch = nc_hash; nch < &nc_hash[nc_hashsz]; nch++) {
		ncp = nch->hash_next;
		if (ncp != (struct ncache *) nch) {
			vnode_t *vp = ncp->vp;
			vnode_t *dp = ncp->dp;

			if (ncp->dp == NULL || ncp->vp == NULL)
				cmn_err(CE_PANIC, "dnlc_purge: NULL vp");
			dnlc_rm(ncp);
			rw_exit(&nc_hash_lock);
			VN_RELE(vp);
			VN_RELE(dp);
			goto start;
		}
	}
	rw_exit(&nc_hash_lock);
}

/*
 * Purge any cache entries referencing a vnode.
 */
void
dnlc_purge_vp(vp)
	register vnode_t *vp;
{
	register struct ncache *ncp;
	register int	index = 0;
	register int	i;

	if (!doingcache)
		return;

	mutex_enter(&nc_rele_lock);

	rw_enter(&nc_hash_lock, RW_WRITER);
	for (ncp = nc_lru.lru_next; ncp != (struct ncache *) &nc_lru;
	    ncp = ncp->lru_next) {
		if (ncp->dp == vp || ncp->vp == vp) {
			/*
			 * Remember which vnodes to VN_RELE
			 */
			if (index >= nc_rsize)
				cmn_err(CE_PANIC, "dnlc_purge_vp: nc_rele");
			nc_rele[index++] = ncp->vp;
			nc_rele[index++] = ncp->dp;
			dnlc_rm(ncp);
		}
	}
	rw_exit(&nc_hash_lock);

	/* Release holds on all the vnodes now */
	for (i = 0; i < index; i++) {
		VN_RELE(nc_rele[i]);
		nc_rele[i] = NULL;
	}
	mutex_exit(&nc_rele_lock);
}

/*
 * Purge cache entries referencing a vfsp.  Caller supplies a count
 * of entries to purge; up to that many will be freed.  A count of
 * zero indicates that all such entries should be purged.  Returns
 * the number of entries that were purged.
 */
int
dnlc_purge_vfsp(vfsp, count)
	register struct vfs *vfsp;
	register int count;
{
	register struct ncache *ncp;
	register int n = 0;
	int	i, index = 0;

	if (!doingcache)
		return (0);

	mutex_enter(&nc_rele_lock);

	rw_enter(&nc_hash_lock, RW_WRITER);
	for (ncp = nc_lru.lru_next; ncp != (struct ncache *) &nc_lru;
	    ncp = ncp->lru_next) {
		if ((ncp->dp != NULL && ncp->dp->v_vfsp == vfsp) ||
		    (ncp->vp != NULL && ncp->vp->v_vfsp == vfsp)) {
			n++;
			nc_rele[index++] = ncp->vp;
			nc_rele[index++] = ncp->dp;
			dnlc_rm(ncp);
			if (count != 0 && n >= count)
				break;
		}
	}
	rw_exit(&nc_hash_lock);

	/* Release holds on all the vnodes now */
	for (i = 0; i < index; i++) {
		VN_RELE(nc_rele[i]);
		nc_rele[i] = NULL;
	}
	mutex_exit(&nc_rele_lock);

	return (n);
}

/*
 * Purge 1 entry from the dnlc that is part of the filesystem(s)
 * represented by 'vop'. The purpose of this routine is to allow
 * users of the dnlc to free a vnode that is being held by the dnlc.
 *
 * If we find a vnode that we release which will result in
 * freeing the underlying vnode (count was 1), return 1, 0
 * if no appropriate vnodes found.
 *
 * XXX vop is not the 'right' identifier for a filesystem.
 */
int
dnlc_fs_purge1(vop)
	struct vnodeops *vop;
{
	register struct ncache *ncp;

	if (!doingcache)
		return (0);

	rw_enter(&nc_hash_lock, RW_WRITER);
	for (ncp = nc_lru.lru_next;
	    ncp != (struct ncache *) &nc_lru; ncp = ncp->lru_next) {
		if (ncp->vp && ncp->vp->v_op == vop) {
			vnode_t *vp = ncp->vp;
			vnode_t *dp = ncp->dp;

			/*
			 * Skip if there are pages associated with vp
			 * or there are multiple users of the vp
			 * (used as a hint).
			 */
			if (vp->v_pages || vp->v_count > 1)
				continue;
			dnlc_rm(ncp);
			rw_exit(&nc_hash_lock);
			VN_RELE(vp);
			VN_RELE(dp);
			return (1);
		}
	}
	rw_exit(&nc_hash_lock);
	return (0);
}

/*
 * Iterator/purge function for the dnlc. Iterate over all the entries
 * in the cache applying "func" to each "real" entry ("real" ==
 * has an associated vnode). Stop the iteration
 * when func returns 1 and purge the entry.
 * returns 1 if entry purged, 0 otherwise.
 */
int
dnlc_iter_purge(func, arg)
int (*func)();
int arg;
{
	register struct ncache *ncp;

	if (!doingcache)
		return (0);

	rw_enter(&nc_hash_lock, RW_WRITER);
	for (ncp = nc_lru.lru_next;
	    ncp != (struct ncache *) &nc_lru; ncp = ncp->lru_next) {
		if (ncp->vp) {
			if (func(ncp, arg)) {
				vnode_t *vp = ncp->vp;
				vnode_t *dp = ncp->dp;

				dnlc_rm(ncp);
				rw_exit(&nc_hash_lock);
				VN_RELE(vp);
				VN_RELE(dp);
				return (1);
			}
		}
	}
	rw_exit(&nc_hash_lock);
	return (0);
}

/*
 * Obliterate a cache entry.
 */
static void
dnlc_rm(ncp)
	register struct ncache *ncp;
{
	ASSERT(RW_WRITE_HELD(&nc_hash_lock));
	/*
	 * Remove from LRU, hash chains.
	 */
	RM_LRU(ncp);
	INS_LRU(ncp, &nc_lru);
	/*
	 * Remove from hash chain and make a dummy chain
	 */
	RM_HASH(ncp);
	NULL_HASH(ncp);
	ncp->dp = NULL;
	ncp->vp = NULL;
	if (ncp->cred != NOCRED) {
		crfree(ncp->cred);
		ncp->cred = NOCRED;
	}
}

/*
 * Utility routine to search for a cache entry. Return a locked
 * ncache entry if found, NULL otherwise.
 */
static struct ncache *
dnlc_search(dp, name, namlen, hash, cred)
	register vnode_t *dp;
	register char *name;
	register int namlen;
	int hash;
	cred_t *cred;
{
	register struct nc_hash *nhp;
	register struct ncache *ncp;

	nhp = &nc_hash[hash & (nc_hashsz - 1)];

	ASSERT(RW_LOCK_HELD(&nc_hash_lock));

	for (ncp = nhp->hash_next; ncp != (struct ncache *) nhp;
	    ncp = ncp->hash_next) {
		if (ncp->hash == hash && /* fast chk signature */
		    ncp->dp == dp && ncp->namlen == namlen &&
		    (cred == ANYCRED || ncp->cred == cred) &&
		    bcmp(ncp->name, name, namlen) == 0)
			return (ncp);
	}
	return (NULL);
}

/*
 * Name cache hash list insertion and deletion routines.  These should
 * probably be recoded in assembly language for speed.
 */
static void
nc_inshash(ncp, hp)
	register struct ncache *ncp;
	register struct ncache *hp;
{
	ASSERT(RW_WRITE_HELD(&nc_hash_lock));
	ncp->hash_next = hp->hash_next;
	ncp->hash_prev = hp;
	hp->hash_next->hash_prev = ncp;
	hp->hash_next = ncp;
}

static void
nc_rmhash(ncp)
	register struct ncache *ncp;
{
	ASSERT(RW_WRITE_HELD(&nc_hash_lock));
	ncp->hash_prev->hash_next = ncp->hash_next;
	ncp->hash_next->hash_prev = ncp->hash_prev;
}

/*
 * Insert into LRU list.
 */
static void
nc_inslru(ncp2, ncp1)
	register struct ncache *ncp2;
	register struct ncache *ncp1;
{
	register struct ncache *ncp3;

	ASSERT(RW_WRITE_HELD(&nc_hash_lock) || MUTEX_HELD(&nc_lru_lock));
	ncp3 = ncp1->lru_next;
	ncp1->lru_next = ncp2;
	ncp2->lru_next = ncp3;
	ncp3->lru_prev = ncp2;
	ncp2->lru_prev = ncp1;
}

/*
 * Remove from LRU list.
 */
static void
nc_rmlru(ncp)
	register struct ncache *ncp;
{
	ASSERT(RW_WRITE_HELD(&nc_hash_lock) || MUTEX_HELD(&nc_lru_lock));
	ncp->lru_prev->lru_next = ncp->lru_next;
	ncp->lru_next->lru_prev = ncp->lru_prev;
}

/*
 * The dnlc hashing function.
 */
static int
dnlc_hash(char *namep, struct vnode *vp)
{
	int	hash;
	int	v = (int)vp;

	hash = *namep++;
	while (*namep) {
		hash *= 7;
		hash += *namep++;
	}
	hash = (hash * 7) + v;
	hash = (hash * 7) + (v >> 8);
	hash = (hash * 7) + (v >> 16);
	hash = (hash * 7) + (v >> 24);
	return (hash);
}
