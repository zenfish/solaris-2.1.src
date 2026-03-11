#ident	"@(#)lockinfo.c	1.8	92/07/14 SMI"

/*
 * Lockinfo module. Support for lock tracing.
 */

#include <sys/thread.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>

/*
 * lockinfo will contain a page worth of lockinf_t hash buckets.
 * lockinfo pointers (lips) are kmem_alloc'd and placed into a hash
 * bucket based on the locks name (address).
 */
#define	HASHLOCKSZ	((PAGESIZE-4)>>2)
#define	HASHLOCK(x)	(((x)>>4)&(HASHLOCKSZ))

lockinfo_t **lockinfo;
int lockinfotblsize = PAGESIZE;
/*
 * points to a linked list of free lockinfo_t structures (lips).
 */
lockinfo_t *freelips;
void alloc_lips();
static void freelip();

/*
 * Error checking upon entry to mutex or rw lock
 */
void
locktrace_enter(lp, locktype)
	int	lp;
	int	locktype;
{
	lockinfo_t	*lip;

	if ((lip = getlip(lp, curthread)) == 0)
		return;
	lip->pc = caller2();
	lip->sp = _get_sp();
}

/*
 * Error checking upon exit from mutex/rw lock
 */
void
locktrace_exit(lp, locktype)
	int	lp;
	int	locktype;
{
	lockinfo_t	*lip;

	if ((lip = getlip(lp, curthread)) == 0)
		return;
	if (locktype == 'm') {  /* mutex  lock */
		if (!MUTEX_HELD((kmutex_t *)(lp))) {
			locktrace = 0;
			cmn_err(CE_PANIC, "mutex_exit(): mutex is not locked");
		}
		if (lip->owner != curthread) {
			locktrace = 0;
			cmn_err(CE_PANIC, "mutex_exit(): owner != curthread");
		}
		lip->pc = caller2();
		lip->sp = _get_sp();
		freelip(lp, curthread);
	} else if (locktype == 'r') {   /* readers lock */
		if (lip->owner != curthread) {
			locktrace = 0;
			cmn_err(CE_PANIC, "rw_read_exit(): owner != curthread");
		}
		freelip(lp, curthread);
	} else if (locktype == 'w') {   /* writers lock */
		if (lip->owner != curthread) {
			locktrace = 0;
			cmn_err(CE_PANIC,
			"rw_write_exit(): owner != curthread");
		}
		freelip(lp, curthread);
	}
}


/*
 * find a lockinfo pointer (lip) that was created by owner.
 * otherwise allocate another lip with this "name" whoose owner
 * is null.
 */
lockinfo_t *
getlip(id, owner)
	int id;
	kthread_id_t owner;
{
	lockinfo_t *lip;	/* lockinfo pointer */
	int lii;
	int sv;
	int s;

	s = lip_lock();
	if (lockinfo == 0) {
		locktrace = 0;
		/*
		 * disable lock tracing to avoid re-entrying getlip() by
		 * kmem_zalloc.
		 */
		lockinfo = (lockinfo_t **)kmem_zalloc(PAGESIZE, KM_NOSLEEP);
		if (lockinfo == 0) {
			/* Better luck next time */
			lip_unlock(s);
			return (0);
		}
		alloc_lips();
		locktrace = 1;
	}
	lii = HASHLOCK(id);
	/*
	 * Lookup lock based on id (addr)
	 */
	for (lip = lockinfo[lii]; lip != 0; lip = lip->next) {
		if (lip->id == id && (lip->owner == owner ||
			lip->owner == (kthread_id_t)0)) {
			lip->owner = owner;	/* in case it was 0 */
			lip_unlock(s);
			return (lip);
		}
	}
	if (freelips == 0) {
		locktrace = 0;
		lip_unlock(s);
		cmn_err(CE_NOTE, "getlip: out of free lock info structs");
		locktrace = 1;
		return (0);	/* ran out */
	}
	lip = freelips;
	freelips = freelips->next;
	lip->id = id;
	lip->hashbucket = lii;
	lip->next = lockinfo[lii];
	lip->owner = owner;
	lockinfo[lii] = lip;
	lip_unlock(s);
	return (lip);
}

/*
 * try to find a lip that matches "name" and "owner".
 * returns zero when no match is found.
 */
lockinfo_t *
matchlip(id, owner)
	int id;
	kthread_id_t owner;
{
	int lii;
	lockinfo_t *lip;
	int s;

	s = lip_lock();
	lii = HASHLOCK(id);
	for (lip = lockinfo[lii]; lip != 0; lip = lip->next) {
		if (lip->id == id && lip->owner == owner) {
			lip_unlock(s);
			return (lip);
		}
	}
	lip_unlock(s);
	return (0);
}

/*
 * remove a lockinfo_t structure from the hash table and put the
 * lip on the freelist.
 */
static void
freelip(id, owner)
	int id;
	kthread_id_t owner;
{
	lockinfo_t *lip;	/* lockinfo pointer */
	lockinfo_t **plip;	/* previous lockinfo pointer */
	int s;

	s = lip_lock();
	plip = &lockinfo[HASHLOCK(id)];
	for (lip = *plip; lip != 0; lip = lip->next) {
		if (lip->id == id && (lip->owner == owner ||
			lip->owner == (kthread_id_t)0))
			break;
		plip = &lip->next;
	}

	if (lip != 0) {
		*plip = lip->next;
		lip->next = freelips;
		freelips = lip;
	}
	lip_unlock(s);
}

int nlippages = 5;
/*
 * allocate a bunch of lockinfo structures (lips) and link them
 * to a free list.
 */
void
alloc_lips()
{
	int nlippg; 	/* number of lips per page */
	int nlips;	/* number of lips allocated */
	int i;
	lockinfo_t *lips;

	lips = (lockinfo_t *)kmem_zalloc(nlippages * PAGESIZE, KM_NOSLEEP);
	if (lips == (lockinfo_t *)0) {
		cmn_err(CE_NOTE, "alloc_lips: No memory");
		return;
	}
	nlippg = PAGESIZE/sizeof (lockinfo_t);
	nlips = nlippg * nlippages;
	for (i = 0; i < nlips-1; i++)
		(lips + i)->next = lips + (i+1);
	freelips = lips;
}
