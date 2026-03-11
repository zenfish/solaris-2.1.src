#ident	"@(#)mt_init.c	1.22	92/09/23 SMI"

/*
 * define and initialize MT data.
 */

#include <sys/param.h>
#include <sys/proc.h>
#include <sys/thread.h>
#include <sys/kmem.h>
#include <sys/cpuvar.h>
#include <vm/as.h>
#include <vm/seg_kmem.h>
#include <sys/t_lock.h>
#include <sys/avintr.h>

/*
 * lockinfo:  an array of hash buckets for finding lockinfo_t pointers (lips).
 * space isn't allocated when locktrace == 0.
 */
extern lockinfo_t **lockinfo;

kmutex_t schedlock;	/* locks the dispatch and sleep queues. */
kmutex_t pidlock;	/* locks process tree, signal queues, process groups */
			/* sessions, and process states. */
kmutex_t reaplock;	/* protects thread_deathrow */
kmutex_t lwplock;	/* used to implement user level condition variables */
			/* and mutexes. */
kmutex_t calloutlock;	/* callout lock */
kmutex_t delay_lock;	/* protects delay() wakeups */
kmutex_t anon_lock;	/* locks anon hash list, the anoninfo structure and */
			/* and swapinfo structures. */
kmutex_t swap_lock;	/* serializes swapadd and swapdel */
kmutex_t cleanup_lock;	/* locks the linked list of clean buffers */
kmutex_t as_kmemlock;	/* protects kmem alloc freelist for struct as */
kmutex_t seg_kmemlock;	/* protects kmem alloc freelist for struct seg */
kmutex_t segvn_kmemlock;	/* protects kmem alloc freelist for segvn */
kmutex_t segkp_kmemlock;	/* protects kmem alloc freelist for segkp */
kmutex_t spec_kmemlock;	/* protects kmem alloc freelist for specfs */
kmutex_t fb_kmemlock;	/* protects kmem alloc freelist for fbio */
kmutex_t pn_kmemlock;	/* protects kmem alloc freelist for pathlist */
kmutex_t pageio_kmemlock; /* protects kmem alloc freelist for pageio bufs */
kmutex_t anon_kmemlock;	/* protects kmem alloc freelist for anonmap */

extern	kmutex_t freemem_lock;	/* protects all global variables associated */
				/* with freemem.  */

kmutex_t async_lock;		/* protects async request list */

kmutex_t unsafe_driver;		/* protects mt_unsafe drivers */
kmutex_t poll_lock;		/* monitor for pollcode; maybe too coarse */

kmutex_t ualock;		/* uadmin serialization lock */
kmutex_t udevlock;		/* lock for getudev */

kmutex_t flock_lock;		/* file/record locking monitor */
kmutex_t config_lock;		/* klm config lock */

kmutex_t rt_calloutlock;	/* realtime callout lock */

kmutex_t av_lock;		/* autovector interrupt update lock */

kmutex_t adjtime_lock; 		/* for tickdelta and timedelta */

extern kmutex_t aclock;		/* accounting lock */
extern kmutex_t kma_lock;	/* lock for kmem_alloc */

/* global device locks XXX should not go here?? */
kmutex_t	pt_excl;

kmutex_t	mm_lock;	/* locks access to /dev/{mem, kmem, eeprom} */
extern kmutex_t log_lock;	/* for stream logging driver */

kmutex_t prf_lock;	/* protects putbuf, skmsg buffers and related indexes */

#ifdef	MP
extern kmutex_t framebuffer_lock; /* single thread writes to the frame buffer */
#endif	MP

int ncpus = 1;
int interruptthread = 0;
int locktrace = 0;	/* patch to 1 if lock tracing desired */

static struct mutex_init_table {
	kmutex_t	*addr;
	char		*name;
};

static struct mutex_init_table mutex_init_table[] = {
	&p0.p_lock,		"proc 0",
	&p0.p_crlock,		"proc 0 crlock",
	&pidlock,		"global process lock",
	&calloutlock,		"callout lock",
	&delay_lock,		"delay lock",
	&lwplock,		"user level lwp lock",
	&unsafe_driver,		"MT-unsafe driver mutex",
	&ualock,		"uadmin lock",
	&udevlock,		"getudev lock",
	&poll_lock,		"monitor for poll code",
	&flock_lock,		"monitor for file/record locking",
	&config_lock,		"klm config lock",
	/*
	 * VM related locks
	 */
	&kas.a_contents,	"kernel as contents lock",
	&anon_lock,		"anon and swap lock",
	&swap_lock,		"swap serialization lock",
	&freemem_lock,		"freemem lock",
	&async_lock,		"async reg lock",
	/*
	 * kmem_fast_alloc freelist locks
	 */
	&kma_lock,		"kmem alloc",
	&as_kmemlock,		"kmem as freelist",
	&seg_kmemlock,		"kmem seg freelist",
	&segvn_kmemlock,	"kmem segvn freelist",
	&segkp_kmemlock,	"kmem segkp freelist",
	&spec_kmemlock,		"kmem specfs freelist",
	&fb_kmemlock,		"kmem fbio freelist lock",
	&pn_kmemlock,		"pathname freelist lock",
	&pageio_kmemlock,	"pageio buf freelist lock",
	&anon_kmemlock,		"anonmap freelist lock",

	/*
	 * Miscellaneous locks
	 */
	&adjtime_lock,		"adjtime_lock lock",

	&log_lock,		"streams logging lock",
	&aclock,		"acct lock",
	&rt_calloutlock,	"realtime callout lock",
	&av_lock,		"autovect lock",

	/*
	 * global device locks
	 */
	&pt_excl,		"master/slave pty table",
	&mm_lock,		"/dev/mem lock",
	NULL,			NULL
};

/*
 * Initialize global locks in the system
 */
void
mt_lock_init()
{
	struct mutex_init_table *mp;
	struct condvar_init_table *cp;
	int i;
	char buf[100];

	/*
	 * Initialize kernel address space lock and
	 * global page locks.
	 */
	rw_init(&kas.a_lock, "kernel as lock", RW_DEFAULT, NULL);
	page_lock_init();

#ifdef	MP
	mutex_init(&framebuffer_lock, "frame buffer lock",
	    MUTEX_SPIN_DEFAULT, (void *)ipltospl(SPL7));
#endif	MP

	/*
	 * Initialize reap queue lock and cleanup lock
	 */
	mutex_init(&reaplock, "reap queue lock",
	    MUTEX_SPIN_DEFAULT, (void *)ipltospl(LOCK_LEVEL));
	mutex_init(&cleanup_lock, "cleanup lock",
	    MUTEX_SPIN_DEFAULT, (void *)ipltospl(LOCK_LEVEL));

	/*
	 * Initialize per-CPU statistics locks for master cpu.  The locks
	 * for other cpus will be initialized when they are set to run.
	 */
	sprintf(buf, "master cpu statistics lock");
	mutex_init(&(CPU->cpu_stat.cpu_stat_lock), buf,
	    MUTEX_DEFAULT, NULL);

	mutex_init(&prf_lock, "printf lock",
	    MUTEX_SPIN_DEFAULT, (void *)ipltospl(SPL7));

	for (mp = mutex_init_table; mp->addr != NULL; mp++)
		mutex_init(mp->addr, mp->name, MUTEX_DEFAULT, NULL);
	rw_mutex_init();
}

/*
 * Initialize lock tracing data.
 */
void
mt_trace_init()
{
	if (locktrace) {
		locktrace = 0;
		lockinfo = (lockinfo_t **) kmem_zalloc(PAGESIZE, KM_NOSLEEP);
		if (lockinfo != 0) {
			alloc_lips();
			locktrace = 1;
		}
	}
}
