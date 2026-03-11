/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)kstat_fr.c	1.4	92/09/04 SMI"

/*
 * Kernel statistics framework
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/systm.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/sysmacros.h>
#include <sys/cmn_err.h>
#include <sys/kstat.h>
#include <sys/sysinfo.h>
#include <sys/cpuvar.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include <sys/vnode.h>
#include <sys/vfs.h>
#include <sys/dnlc.h>
#include <sys/var.h>
#include <sys/vmmeter.h>

/*
 * Global kstat chain, protected by kstat_chain_lock
 */

kstat_t *kstat_chain = NULL;
kmutex_t kstat_chain_lock;

/*
 * Every install/delete kstat bumps kstat_chain_id.  This is used by:
 *
 * (1)	/dev/kstat, to detect changes in the kstat chain across ioctls;
 *
 * (2)	kstat_install(), to assign a KID (kstat ID) to each new kstat.
 *	/dev/kstat uses the KID as a cookie for kstat lookups.
 */

kid_t kstat_chain_id = -1;

/*
 * We keep track of whether there are active kstat clients, so that any
 * kstat refresh daemons can tell when they're no longer needed.  For
 * example, some hardware counters wrap around reasonably quickly (less
 * than a second); to keep these up to date, a kstat's update routine
 * may fire up a refresh daemon the first time it is called.  By looking
 * at kstat_clients, the daemon can determine whether it is still needed.
 *
 * kstat_clients is set by the first /dev/kstat open(), and cleared by
 * the last /dev/kstat close().
 */

int kstat_clients = 0;

/*
 * Extended kstat structure; for internal use only.  Allows us to keep
 * track of total allocation size, hash table stuff, etc.
 */

#define	KSTAT_HASH_BYNAME	0
#define	KSTAT_HASH_BYKID	1
#define	KSTAT_HASH_TYPES	2

typedef struct ekstat {
	kstat_t		ks;
	ulong_t		allocation_size;
	struct	ekstat	*hash_next[KSTAT_HASH_TYPES];
} ekstat_t;

/*
 * Hashing structures
 */

#define	KSTAT_HASH_SIZE		64		/* Must be power of 2 */
#define	KSTAT_HASH_MASK		(KSTAT_HASH_SIZE - 1)

static	int	kstat_namehash_func(ekstat_t *);
static	int	kstat_kidhash_func(ekstat_t *);

static	int	(*kstat_hash_func[KSTAT_HASH_TYPES])(ekstat_t *) = {
	kstat_namehash_func,
	kstat_kidhash_func
};

static	ekstat_t	*kstat_kidhash_table[KSTAT_HASH_SIZE];
static	ekstat_t	*kstat_namehash_table[KSTAT_HASH_SIZE];

static	ekstat_t	**kstat_hash_table[KSTAT_HASH_TYPES] = {
	kstat_namehash_table,
	kstat_kidhash_table
};

static	void	kstat_hash_insert(ekstat_t *, int);
static	void	kstat_hash_delete(ekstat_t *, int);
static	kstat_t	*kstat_hash_lookup(ekstat_t *, int);

/*
 * kstat_init: called at startup to create various system kstats
 */

extern	struct	ncstats	ncstats;
extern	kstat_named_t	*rcstat_ptr;
extern	ulong_t		rcstat_ndata;
extern	kstat_named_t	*rsstat_ptr;
extern	ulong_t		rsstat_ndata;
extern	kstat_named_t	*segmapcnt_ptr;
extern	ulong_t		segmapcnt_ndata;
extern	clock_t	lbolt;
extern	int	deficit;
extern	int	clk_intr;
extern	int	vac;
extern	u_int	filecnt;
extern	u_int	nproc;
extern	long	avenrun[];

struct {
	kstat_named_t ncpus;
	kstat_named_t lbolt;
	kstat_named_t deficit;
	kstat_named_t clk_intr;
	kstat_named_t vac;
	kstat_named_t filecnt;
	kstat_named_t nproc;
	kstat_named_t avenrun_1min;
	kstat_named_t avenrun_5min;
	kstat_named_t avenrun_15min;
} system_misc_kstat = {
	{ "ncpus",		KSTAT_DATA_ULONG },
	{ "lbolt",		KSTAT_DATA_ULONG },
	{ "deficit",		KSTAT_DATA_ULONG },
	{ "clk_intr",		KSTAT_DATA_ULONG },
	{ "vac",		KSTAT_DATA_ULONG },
	{ "filecnt",		KSTAT_DATA_ULONG },
	{ "nproc",		KSTAT_DATA_ULONG },
	{ "avenrun_1min",	KSTAT_DATA_ULONG },
	{ "avenrun_5min",	KSTAT_DATA_ULONG },
	{ "avenrun_15min",	KSTAT_DATA_ULONG }
};

static int header_kstat_copy(kstat_t *, kstat_t *, int);
static int system_misc_kstat_update(kstat_t *, int);
static int cpu_stat_kstat_update(kstat_t *, int);

#define	VALID_CPU(i)	((cpu[i] != NULL) && (cpu[i]->cpu_flags & CPU_EXISTS))

void
kstat_init(void)
{
	kstat_t *ksp;
	int i;
	char name[KSTAT_STRLEN];

	mutex_init(&kstat_chain_lock, "kstat_chain_lock", MUTEX_DEFAULT, NULL);

	/*
	 * The mother of all kstats.  The first kstat in the system, which
	 * always has KID 0, has the headers for all kstats (including itself)
	 * as its data.  Thus, the kstat driver does not need any special
	 * interface to extract the kstat chain.
	 */

	ksp = kstat_create("unix", 0, "kstat_headers", "kstat", KSTAT_TYPE_RAW,
		0, KSTAT_FLAG_VIRTUAL | KSTAT_FLAG_VAR_SIZE);
	if (ksp) {
		ksp->ks_copy = header_kstat_copy;
		kstat_install(ksp);
	} else {
		cmn_err(CE_WARN, "cannot create header kstat");
	}

	ksp = kstat_create("unix", 0, "kstat_types", "kstat",
		KSTAT_TYPE_NAMED, KSTAT_NUM_TYPES, 0);
	if (ksp) {
		kstat_named_t *kn = KSTAT_NAMED_PTR(ksp);

		kstat_named_init(&kn[KSTAT_TYPE_RAW],		"raw",
			KSTAT_DATA_ULONG);
		kstat_named_init(&kn[KSTAT_TYPE_NAMED],		"name=value",
			KSTAT_DATA_ULONG);
		kstat_named_init(&kn[KSTAT_TYPE_INTR],		"interrupt",
			KSTAT_DATA_ULONG);
		kstat_named_init(&kn[KSTAT_TYPE_IO],		"i/o",
			KSTAT_DATA_ULONG);
		kstat_named_init(&kn[KSTAT_TYPE_TIMER],		"event timer",
			KSTAT_DATA_ULONG);

		kn[KSTAT_TYPE_RAW].value.ul	= KSTAT_TYPE_RAW;
		kn[KSTAT_TYPE_NAMED].value.ul	= KSTAT_TYPE_NAMED;
		kn[KSTAT_TYPE_INTR].value.ul	= KSTAT_TYPE_INTR;
		kn[KSTAT_TYPE_IO].value.ul	= KSTAT_TYPE_IO;
		kn[KSTAT_TYPE_TIMER].value.ul	= KSTAT_TYPE_TIMER;

		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "sysinfo", "misc", KSTAT_TYPE_RAW,
		sizeof (sysinfo_t), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &sysinfo;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "vminfo", "vm", KSTAT_TYPE_RAW,
		sizeof (vminfo_t), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &vminfo;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "kmeminfo", "kvm", KSTAT_TYPE_RAW,
		sizeof (kmeminfo_t), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &kmeminfo;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "rpc_client", "rpc", KSTAT_TYPE_NAMED,
		rcstat_ndata, KSTAT_FLAG_VIRTUAL | KSTAT_FLAG_WRITABLE);
	if (ksp) {
		ksp->ks_data = (void *) rcstat_ptr;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "rpc_server", "rpc", KSTAT_TYPE_NAMED,
		rsstat_ndata, KSTAT_FLAG_VIRTUAL | KSTAT_FLAG_WRITABLE);
	if (ksp) {
		ksp->ks_data = (void *) rsstat_ptr;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "segmap", "vm", KSTAT_TYPE_NAMED,
		segmapcnt_ndata, KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) segmapcnt_ptr;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "ncstats", "misc", KSTAT_TYPE_RAW,
		sizeof (struct ncstats), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &ncstats;
		kstat_install(ksp);
	}

#ifdef VAC
	ksp = kstat_create("unix", 0, "flushmeter", "hat", KSTAT_TYPE_RAW,
		sizeof (struct flushmeter), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &flush_cnt;
		kstat_install(ksp);
	}
#endif	/* VAC */

	ksp = kstat_create("unix", 0, "var", "misc", KSTAT_TYPE_RAW,
		sizeof (struct var), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &v;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "flckinfo", "misc", KSTAT_TYPE_RAW,
		sizeof (struct flckinfo), KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &flckinfo;
		kstat_install(ksp);
	}

	ksp = kstat_create("unix", 0, "system_misc", "misc", KSTAT_TYPE_NAMED,
		sizeof (system_misc_kstat) / sizeof (kstat_named_t),
		KSTAT_FLAG_VIRTUAL);
	if (ksp) {
		ksp->ks_data = (void *) &system_misc_kstat;
		ksp->ks_update = system_misc_kstat_update;
		kstat_install(ksp);
	}

	for (i = 0; i < NCPU; i++) {

		sprintf(name, "cpu_stat%d", i);
		ksp = kstat_create("unix", 0, name, "misc", KSTAT_TYPE_RAW,
			sizeof (cpu_stat_t), KSTAT_FLAG_VIRTUAL);
		if (ksp) {
			ksp->ks_update = cpu_stat_kstat_update;
			ksp->ks_private = (void *) i;
			kstat_install(ksp);
		}
	}
}

void
kstat_set_string(char *dst, char *src)
{
	bzero(dst, KSTAT_STRLEN);
	(void) strncpy(dst, src, KSTAT_STRLEN - 1);
}

void
kstat_named_init(kstat_named_t *knp, char *name, uchar_t data_type)
{
	kstat_set_string(knp->name, name);
	knp->data_type = data_type;
}

void
kstat_timer_init(kstat_timer_t *ktp, char *name)
{
	kstat_set_string(ktp->name, name);
}

int
kstat_copyin(char *src, char *dst, size_t size)
{
	return (copyin(src, dst, size));
}

int
kstat_copyout(char *src, char *dst, size_t size)
{
	return (copyout(src, dst, size));
}

int
default_kstat_copy(kstat_t *ksp, kstat_t *user_ksp, int rw)
{
	ulong_t limit = user_ksp->ks_data_size;
	char *kdata = (char *) ksp->ks_data;
	char *udata = (char *) user_ksp->ks_data;
	kstat_io_t kio;
	kstime_t cur_time;

	user_ksp->ks_ndata = ksp->ks_ndata;
	user_ksp->ks_data_size = ksp->ks_data_size;

	if (rw == KSTAT_WRITE) {
		if (limit != ksp->ks_data_size)
			return (ENOMEM);
		if (kstat_copyin(udata, kdata, limit))
			return (EFAULT);
		return (0);
	}

	if (ksp->ks_data_size > limit)
		return (ENOMEM);

	switch (ksp->ks_type) {

	    case KSTAT_TYPE_RAW:
	    case KSTAT_TYPE_NAMED:
	    case KSTAT_TYPE_INTR:
	    case KSTAT_TYPE_TIMER:
		if (kstat_copyout(kdata, udata, ksp->ks_data_size))
			return (EFAULT);
		break;

	    case KSTAT_TYPE_IO:
		bcopy(kdata, (char *) &kio, sizeof (kstat_io_t));
		/*
		 * apply corrections to deal with
		 * incomplete transactions
		 */
		cur_time = kstat_time();
		if (kio.wcnt != 0) {
			kstime_t wfix = cur_time - kio.wlastupdate;
			kio.wtime += wfix;
			kio.wlentime += kio.wcnt * wfix;
		}
		kio.wlastupdate = cur_time;
		if (kio.rcnt != 0) {
			kstime_t rfix = cur_time - kio.rlastupdate;
			kio.rtime += rfix;
			kio.rlentime += kio.rcnt * rfix;
		}
		kio.rlastupdate = cur_time;

		if (kstat_copyout((char *) &kio, udata, sizeof (kstat_io_t)))
			return (EFAULT);
		break;

	    default:
		return (EIO);
	}
	return (0);
}

/*
 * Copy out the data section of kstat 0, which consists of the list
 * of all kstat headers.  These headers *must* be copied out in order
 * of increasing KID.  Currently, we achieve this by noting that new
 * kstats (highest KID) are always added to the head of kstat_chain,
 * so we can simply fill the user's buffer backwards.
 */
static int
header_kstat_copy(kstat_t *header_ksp, kstat_t *user_ksp, int rw)
{
	ulong_t	limit = user_ksp->ks_data_size;
	char *buf = (char *) user_ksp->ks_data;
	ulong_t	kstat_chain_length = 0;
	ulong_t	kstat_chain_size = 0;
	kstat_t *ksp;

	if (rw == KSTAT_WRITE)
		return (EACCES);

	for (ksp = kstat_chain; ksp; ksp = ksp->ks_next) {
		if (ksp->ks_kid == -1)
			continue;
		kstat_chain_length++;
		kstat_chain_size += sizeof (kstat_t);
	}

	/*
	 * Normally, the ks_copy routine only modifies the ks_ndata
	 * and ks_data_size fields of user_ksp.  However, in the case of
	 * the header kstat, we fill in the entire thing (except ks_data,
	 * which the user has already set) if ks_next is NULL; this allows
	 * users to bootstrap with a half-baked kstat.
	 */
	if (user_ksp->ks_next == NULL)
		*user_ksp = *header_ksp;
	user_ksp->ks_data = (void *) buf;	/* restore original value */
	user_ksp->ks_ndata = kstat_chain_length;
	user_ksp->ks_data_size = kstat_chain_size;
	if (kstat_chain_size > limit)
		return (ENOMEM);
	buf += kstat_chain_size;	/* copyout in increasing KID order */
	for (ksp = kstat_chain; ksp; ksp = ksp->ks_next) {
		if (ksp->ks_kid == -1)
			continue;
		buf -= sizeof (kstat_t);
		if (kstat_copyout((char *) ksp, buf, sizeof (kstat_t)))
			return (EFAULT);
	}
	return (0);
}

static int
system_misc_kstat_update(kstat_t *ksp, int rw)
{
	if (rw == KSTAT_WRITE)
		return (EACCES);
	system_misc_kstat.ncpus.value.ul		= (ulong_t) ncpus;
	system_misc_kstat.lbolt.value.ul		= (ulong_t) lbolt;
	system_misc_kstat.deficit.value.ul		= (ulong_t) deficit;
	system_misc_kstat.clk_intr.value.ul		= (ulong_t) clk_intr;
	system_misc_kstat.vac.value.ul			= (ulong_t) vac;
	system_misc_kstat.filecnt.value.ul		= (ulong_t) filecnt;
	system_misc_kstat.nproc.value.ul		= (ulong_t) nproc;
	system_misc_kstat.avenrun_1min.value.ul		= (ulong_t) avenrun[0];
	system_misc_kstat.avenrun_5min.value.ul		= (ulong_t) avenrun[1];
	system_misc_kstat.avenrun_15min.value.ul	= (ulong_t) avenrun[2];
	return (0);
}

static int
cpu_stat_kstat_update(kstat_t *ksp, int rw)
{
	int cpunum;

	if (rw == KSTAT_WRITE)
		return (EACCES);
	cpunum = (int) ksp->ks_private;
	if (!VALID_CPU(cpunum))
		return (EIO);
	ksp->ks_data = (void *) &cpu[cpunum]->cpu_stat;
	return (0);
}

/*
 * kstat_create: allocate and initialize a kstat structure
 */

kstat_t *
kstat_create(char *ks_module, int ks_instance, char *ks_name, char *ks_class,
	uchar_t ks_type, ulong_t ks_ndata, uchar_t ks_flags)
{
	ulong_t ks_data_size, total_size;
	kstat_t *new, *ksp;
	ekstat_t *enew;
	char namebuf[KSTAT_STRLEN + 16];

	switch (ks_type) {
	    case KSTAT_TYPE_RAW:
		ks_data_size = 1;
		break;
	    case KSTAT_TYPE_NAMED:
		ks_data_size = sizeof (kstat_named_t);
		break;
	    case KSTAT_TYPE_INTR:
		if (ks_ndata != 1)
			return (NULL);
		ks_data_size = sizeof (kstat_intr_t);
		break;
	    case KSTAT_TYPE_IO:
		if (ks_ndata != 1)
			return (NULL);
		ks_data_size = sizeof (kstat_io_t);
		break;
	    case KSTAT_TYPE_TIMER:
		ks_data_size = sizeof (kstat_timer_t);
		break;
	    default:
		/* invalid type */
		return (NULL);
	}

	if (ks_flags & KSTAT_FLAG_VAR_SIZE) {
		if (!(ks_flags & KSTAT_FLAG_VIRTUAL))
			return (NULL);
		ks_ndata = 0;
	}

	ks_data_size *= ks_ndata;
	total_size = sizeof (ekstat_t) +
		((ks_flags & KSTAT_FLAG_VIRTUAL) ? 0 : ks_data_size);

	if ((enew = (ekstat_t *) kmem_zalloc(total_size, KM_SLEEP)) == NULL)
		return (NULL);
	new = &enew->ks;

	/*
	 * If ks_name == NULL, set the ks_name to <module><instance>.
	 */

	if (ks_name == NULL) {
		char buf[KSTAT_STRLEN];
		kstat_set_string(buf, ks_module);
		sprintf(namebuf, "%s%d", buf, ks_instance);
		ks_name = namebuf;
	}

	new->ks_crtime		= kstat_time();
	kstat_set_string(new->ks_module, ks_module);
	new->ks_instance	= ks_instance;
	kstat_set_string(new->ks_name, ks_name);
	new->ks_type		= ks_type;
	kstat_set_string(new->ks_class, ks_class);
	new->ks_flags		= ks_flags;
	new->ks_ndata		= ks_ndata;
	if (ks_flags & KSTAT_FLAG_VIRTUAL)
		new->ks_data	= NULL;
	else
		new->ks_data	= (void *) (enew + 1);
	new->ks_data_size	= ks_data_size;
	new->ks_lock		= NULL;
	new->ks_update		= NULL;
	new->ks_private		= NULL;
	new->ks_copy		= default_kstat_copy;

	enew->allocation_size	= total_size;
	enew->hash_next[KSTAT_HASH_BYNAME]	= NULL;
	enew->hash_next[KSTAT_HASH_BYKID]	= NULL;

	/*
	 * Check for module.instance.name namespace collision; if none,
	 * add new kstat to kstat_chain with a KID of -1.
	 */

	mutex_enter(&kstat_chain_lock);
	if (kstat_hash_lookup(enew, KSTAT_HASH_BYNAME) != NULL) {
		mutex_exit(&kstat_chain_lock);
		kmem_free(enew, total_size);
		cmn_err(CE_WARN, "kstat namespace collision: <%s, %d, %s>",
			ks_module, ks_instance, ks_name);
		return (NULL);
	}
	new->ks_kid	= -1;
	new->ks_next	= kstat_chain;
	kstat_chain	= new;
	kstat_hash_insert(enew, KSTAT_HASH_BYNAME);
	mutex_exit(&kstat_chain_lock);

	return (new);
}

/*
 * kstat_install: add an initialized kstat to the system's kstat chain
 */

void
kstat_install(kstat_t *new)
{
	mutex_enter(&kstat_chain_lock);
	new->ks_kid = ++kstat_chain_id;
	kstat_hash_insert((ekstat_t *) new, KSTAT_HASH_BYKID);
	mutex_exit(&kstat_chain_lock);
}

/*
 * kstat_delete: remove a kstat from the system
 */

void
kstat_delete(kstat_t *kspdel)
{
	mutex_enter(&kstat_chain_lock);

	kstat_hash_delete((ekstat_t *) kspdel, KSTAT_HASH_BYKID);
	kstat_hash_delete((ekstat_t *) kspdel, KSTAT_HASH_BYNAME);

	if (kspdel == kstat_chain) {
		kstat_chain = kspdel->ks_next;
	} else {
		kstat_t *ksp;
		for (ksp = kstat_chain; ksp; ksp = ksp->ks_next) {
			if (ksp->ks_next == kspdel) {
				ksp->ks_next = kspdel->ks_next;
				break;
			}
		}
		if (ksp == NULL) {
			mutex_exit(&kstat_chain_lock);
			cmn_err(CE_WARN, "attempt to delete nonexistent kstat");
			return;
		}
	}

	kmem_free(kspdel, ((ekstat_t *) kspdel)->allocation_size);
	kstat_chain_id++;
	mutex_exit(&kstat_chain_lock);
}

/*
 * hash a kstat by (module, instance, name)
 */

static int
kstat_namehash_func(ekstat_t *eksp)
{
	char c, *cp;
	int h = eksp->ks.ks_instance;

	for (cp = eksp->ks.ks_name; (c = *cp) != 0; cp++)
		h += c;
	return (h & KSTAT_HASH_MASK);
}

/*
 * hash a kstat by KID
 */

static int
kstat_kidhash_func(ekstat_t *eksp)
{
	return ((eksp->ks.ks_kid) & KSTAT_HASH_MASK);
}

/*
 * Add a new entry to a kstat hash table
 */

static void
kstat_hash_insert(ekstat_t *enew, int hash_type)
{
	int index;

	index = (*kstat_hash_func[hash_type])(enew);
	enew->hash_next[hash_type] = kstat_hash_table[hash_type][index];
	kstat_hash_table[hash_type][index] = enew;
}

/*
 * Delete an entry from a kstat hash table
 */

static void
kstat_hash_delete(ekstat_t *edel, int hash_type)
{
	int index;
	ekstat_t *eksp;

	index = (*kstat_hash_func[hash_type])(edel);
	eksp = kstat_hash_table[hash_type][index];

	if (eksp == edel) {
		kstat_hash_table[hash_type][index] = edel->hash_next[hash_type];
	} else {
		while (eksp != NULL) {
			if (eksp->hash_next[hash_type] == edel) {
				eksp->hash_next[hash_type] =
				    edel->hash_next[hash_type];
				break;
			}
			eksp = eksp->hash_next[hash_type];
		}
		if (eksp == NULL) {
			cmn_err(CE_WARN, "can't find kstat %x in hash table %d",
				edel, hash_type);
			return;
		}
	}
}

/*
 * Look up an entry in a kstat hash table
 */

static kstat_t *
kstat_hash_lookup(ekstat_t *esrch, int hash_type)
{
	ekstat_t *eksp;
	int index;

	index = (*kstat_hash_func[hash_type])(esrch);
	eksp = kstat_hash_table[hash_type][index];
	switch (hash_type) {
	    case KSTAT_HASH_BYNAME:
		while (eksp != NULL) {
			if (eksp->ks.ks_instance == esrch->ks.ks_instance &&
			    !strcmp(eksp->ks.ks_name, esrch->ks.ks_name) &&
			    !strcmp(eksp->ks.ks_module, esrch->ks.ks_module)) {
				return (&eksp->ks);
			}
			eksp = eksp->hash_next[hash_type];
		}
		break;
	    case KSTAT_HASH_BYKID:
		while (eksp != NULL) {
			if (eksp->ks.ks_kid == esrch->ks.ks_kid) {
				return (&eksp->ks);
			}
			eksp = eksp->hash_next[hash_type];
		}
		break;
	}
	return (NULL);
}

/*
 * Find a kstat by (module, instance, name).  kstat_chain_lock must be
 * held on entry.
 */

kstat_t *
kstat_lookup_byname(char *ks_module, int ks_instance, char *ks_name)
{
	ekstat_t eks;

	kstat_set_string(eks.ks.ks_module, ks_module);
	eks.ks.ks_instance = ks_instance;
	kstat_set_string(eks.ks.ks_name, ks_name);
	return (kstat_hash_lookup(&eks, KSTAT_HASH_BYNAME));
}

/*
 * Find a kstat by KID.  kstat_chain_lock must be held on entry.
 */

kstat_t *
kstat_lookup_bykid(kid_t ks_kid)
{
	ekstat_t eks;

	eks.ks.ks_kid = ks_kid;
	return (kstat_hash_lookup(&eks, KSTAT_HASH_BYKID));
}

/*
 * Returns a kstat timestamp.
 */

kstime_t
kstat_time(void)
{
	return ((kstime_t) gethrtime());
}

/*
 * wait queue enter
 */

void
kstat_waitq_enter(kstat_io_t *kiop)
{
	kstime_t new, delta;
	ulong_t wcnt;

	new = kstat_time();
	delta = new - kiop->wlastupdate;
	kiop->wlastupdate = new;
	wcnt = kiop->wcnt++;
	if (wcnt != 0) {
		kiop->wlentime += delta * wcnt;
		kiop->wtime += delta;
	}
}

/*
 * wait queue exit
 */

void
kstat_waitq_exit(kstat_io_t *kiop)
{
	kstime_t new, delta;
	ulong_t wcnt;

	new = kstat_time();
	delta = new - kiop->wlastupdate;
	kiop->wlastupdate = new;
	wcnt = kiop->wcnt--;
	ASSERT((int) wcnt > 0);
	kiop->wlentime += delta * wcnt;
	kiop->wtime += delta;
}

/*
 * run queue enter
 */

void
kstat_runq_enter(kstat_io_t *kiop)
{
	kstime_t new, delta;
	ulong_t rcnt;

	new = kstat_time();
	delta = new - kiop->rlastupdate;
	kiop->rlastupdate = new;
	rcnt = kiop->rcnt++;
	if (rcnt != 0) {
		kiop->rlentime += delta * rcnt;
		kiop->rtime += delta;
	}
}

/*
 * run queue exit
 */

void
kstat_runq_exit(kstat_io_t *kiop)
{
	kstime_t new, delta;
	ulong_t rcnt;

	new = kstat_time();
	delta = new - kiop->rlastupdate;
	kiop->rlastupdate = new;
	rcnt = kiop->rcnt--;
	ASSERT((int) rcnt > 0);
	kiop->rlentime += delta * rcnt;
	kiop->rtime += delta;
}

/*
 * wait queue exit + run queue enter, in one function
 */

void
kstat_waitq_to_runq(kstat_io_t *kiop)
{
	kstime_t new, delta;
	ulong_t wcnt, rcnt;

	new = kstat_time();

	delta = new - kiop->wlastupdate;
	kiop->wlastupdate = new;
	wcnt = kiop->wcnt--;
	ASSERT((int) wcnt > 0);
	kiop->wlentime += delta * wcnt;
	kiop->wtime += delta;

	delta = new - kiop->rlastupdate;
	kiop->rlastupdate = new;
	rcnt = kiop->rcnt++;
	if (rcnt != 0) {
		kiop->rlentime += delta * rcnt;
		kiop->rtime += delta;
	}
}

/*
 * Move a request from the run queue back to the wait queue
 */

void
kstat_runq_back_to_waitq(kstat_io_t *kiop)
{
	kstime_t new, delta;
	ulong_t wcnt, rcnt;

	new = kstat_time();

	delta = new - kiop->rlastupdate;
	kiop->rlastupdate = new;
	rcnt = kiop->rcnt--;
	ASSERT((int) rcnt > 0);
	kiop->rlentime += delta * rcnt;
	kiop->rtime += delta;

	delta = new - kiop->wlastupdate;
	kiop->wlastupdate = new;
	wcnt = kiop->wcnt++;
	if (wcnt != 0) {
		kiop->wlentime += delta * wcnt;
		kiop->wtime += delta;
	}
}

/*
 * event timer start
 */

void
kstat_timer_start(kstat_timer_t *ktp)
{
	ktp->start_time = kstat_time();
}

/*
 * event timer stop
 */

void
kstat_timer_stop(kstat_timer_t *ktp)
{
	kstime_t	etime;
	u_longlong_t	num_events;

	ktp->stop_time = etime = kstat_time();
	etime -= ktp->start_time;
	num_events = ktp->num_events;
	if (etime < ktp->min_time || num_events == 0)
		ktp->min_time = etime;
	if (etime > ktp->max_time)
		ktp->max_time = etime;
	ktp->elapsed_time += etime;
	ktp->num_events = num_events + 1;
}
