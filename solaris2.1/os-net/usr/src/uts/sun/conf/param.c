/*
 * Copyright (c) 1989-1991, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)param.c	2.89	92/08/26 SMI"	/* from SunOS */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/signal.h>
#include <sys/sysmacros.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include <sys/var.h>
#include <sys/callo.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
#include <sys/fs/ufs_inode.h>
#include <sys/fs/ufs_quota.h>
#include <sys/dedump.h>
#include <sys/dumphdr.h>
#include <sys/conf.h>
#include <sys/class.h>
#include <sys/ts.h>
#include <sys/rt.h>
#include <sys/exec.h>
#include <sys/exechdr.h>
#include <sys/buf.h>
#include <sys/resource.h>
#include <vm/seg.h>
#include <sys/vmparam.h>
#include <sys/utsname.h>
#include <sys/kmem.h>

#include <sys/map.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <sys/shm.h>

/*
 * System parameter formulae.
 *
 * This file is copied into each directory where we compile
 * the kernel; it should be modified there to suit local taste
 * if necessary.
 *
 * Compiled with -DMAXUSERS=xx
 */

int	hz = HZ;
int	usec_per_tick = MICROSEC / HZ;	/* microseconds per clock tick */
int	nsec_per_tick = NANOSEC / HZ;	/* nanoseconds per clock tick */

/*
 * Tables of initialization functions, called from main().
 */
extern void tclinit(void);
extern void tcoinit(void);
extern void tcooinit(void);

void	(*io_init[])(void) = {
	tclinit,
	tcoinit,
	tcooinit,
	0
};

extern void kstat_init(void);
extern void mt_trace_init(void);
extern void binit(void);
extern void space_init(void);
extern void cred_init(void);
extern void dnlc_init(void);
extern void vfsinit(void);
extern void finit(void);
extern void strinit(void);
#ifdef TRACE
extern void inittrace(void);
#endif /* TRACE */
extern void init_clock_thread(void);
extern void softcall_init(void);
extern void sadinit(void);
extern void loginit(void);
extern void ttyinit(void);

void	(*init_tbl[])(void) = {
	kstat_init,
	mt_trace_init,
	init_clock_thread,
	binit,
	space_init,
	cred_init,
	dnlc_init,
	vfsinit,
	finit,
	strinit,
#ifdef TRACE
	inittrace,
#endif /* TRACE */
	softcall_init,
	sadinit,
	loginit,
	ttyinit,
	0
};

void	(*io_start[])(void) = {
	0
};

#ifndef	MAXUSERS
#define	MAXUSERS	8
#endif
int maxusers = MAXUSERS;    /* maxusers is an int for dynamic configuration */
int autoup = 30;	/*
			 * used in struct var for dynamic config of
			 * The age a delayed-write buffer must be in
			 * seconds before bdflush will write it out.
			 */
int bufhwm = 0;		/*
			 * tuneable variable for struct var for
			 * v_bufhwm. high water mark for buffer
			 * cache mem usage in units of K bytes.
			 */

/*
 * Process table.
 */
#undef NPROC
#define	NPROC (10 + 16 * MAXUSERS)
int max_nprocs;		/* set in param_init() */
#undef MAXUPRC
#define	MAXUPRC	(NPROC - 5)
int maxuprc;		/* set in param_init() */
int nsegkp;
int thread_freelist_max;
int nthread = 0;

/*
 * buf[] 'n stuff.
 */

#define	NBUF  100
#define	NHBUF  64

int nhbuf = NHBUF;
int p_nbuf = NBUF;

struct hbuf *hbuf;

/*
 * UFS tunables
 */
int ufs_iincr = 30;				/* */
int ufs_allocinode = 0;				/* */
int ufs_ninode;		/* set in param_init() */
int ncsize;		/* set in param_init() # of dnlc entries */

struct dquot *dquot, *dquotNDQUOT;		/* */
int ndquot;		/* set in param_init() */

/*
 * Exec switch table. This is used by the generic exec module
 * to switch out to the desired executable type, based on the
 * magic number. The currently supported types are ELF, a.out
 * (both NMAGIC and ZMAGIC), and interpreter (#!) files.
 */

extern int aoutexec(), intpexec(), elfexec();
extern int aoutcore(), elfcore();

short elfmagic = 0x7f45;
short intpmagic = 0x2321;
short aout_nmagic = NMAGIC;
short aout_zmagic = ZMAGIC;
short nomagic = 0;

char *execswnames[] = {
	"elfexec", "intpexec", "aoutexec", "aoutexec", NULL, NULL, NULL, NULL
};

struct execsw execsw[] = {
	&elfmagic, NULL, NULL, NULL,
	&intpmagic, NULL, NULL, NULL,
	&aout_zmagic, NULL, NULL, NULL,
	&aout_nmagic, NULL, NULL, NULL,
	&nomagic, NULL, NULL, NULL,
	&nomagic, NULL, NULL, NULL,
	&nomagic, NULL, NULL, NULL,
	&nomagic, NULL, NULL, NULL,
};
int nexectype = sizeof (execsw) / sizeof (execsw[0]);	/* # of exec types */
kmutex_t execsw_lock;	/* Used for allocation of execsw entries */

int exec_ncargs = NCARGS;

/*
 * Timeouts.
 */
#ifndef NCALLOUT
#define	NCALLOUT (16 + NPROC)
#endif

int ncallout;		/* set in param_init() */

struct callo	*callout;
struct callo	*rt_callout;

/*
 * Default resource limits.
 *
 *	Softlimit	Hardlimit
 */
struct rlimit rlimits[RLIM_NLIMITS] = {
	RLIM_INFINITY,	RLIM_INFINITY,	/* max CPU time */
	RLIM_INFINITY,	RLIM_INFINITY,	/* max file size */
	DFLDSIZ,	MAXDSIZ,	/* max data size */
	DFLSSIZ,	MAXSSIZ,	/* max stack */
	RLIM_INFINITY,	RLIM_INFINITY,	/* max core file size */
	0x40,		0x400,		/* max file descriptors */
	RLIM_INFINITY,	RLIM_INFINITY,	/* max mapped memory */
};

/*
 * file and record locking
 */

struct flckinfo flckinfo = {
	0,
	0,
};
/*
 * flox isn't used in the kernel can it go away??
 */
#if 0
struct filock flox[100];
#endif

/*
 * Streams tunables
 */
int	nstrpush = 9;
int	maxsepgcnt = 1;

/*
 * strmsgsz is the size for the maximum streams message a user can create.
 * for Release 4.0, a value of zero will indicate no upper bound.  This
 * parameter will disappear entirely in the next release.
 */

int	strmsgsz = 0x10000;
int	strctlsz = 1024;
int	rstchown = 1;		/* POSIX_CHOWN_RESTRICTED is enabled */
int	ngroups_max = NGROUPS_MAX_DEFAULT;

int	nservers = 0;		/* total servers in system */
int	n_idleservers = 0;	/* idle servers in system */
int	n_sr_msgs = 0;		/* receive descriptors in msg queue */

#define	NSTRPIPE 60		/* XXX - need right number for this! */
int spcnt = NSTRPIPE;
struct sp {
	queue_t *sp_rdq;	/* this stream's read queue */
	queue_t *sp_ordq;	/* other stream's read queue */
} sp_sp[NSTRPIPE];

/*
 * This is for the streams message debugging module.
 */

int dump_cnt = 5;
struct dmp *dump;

/*
 * strthresh is a cap to the amount of dynamic memory that the
 * streams subsystem can consume.  Once passed, pushes, opens of
 * streams devices, and writes will fail for non-root processes.
 * strthresh is in bytes; a value of 0 means no limit
 */

long strthresh = 0;

/*
 * Message queues.
 * Declaration of the msginfo data structure and initialization has
 * been moved to msgsys.kmod (msg.c).
 */


/*
 * Semaphores.
 * Declaration of the seminfo data structure and initialization has
 * been moved to semsys.kmod (sem.c).
 */

/*
 * Shared memory.
 * Declaration and initialization of the shminfo data structure has
 * been moved to shmsys.kmod (shm.c).
 */

/*
 * Kernel profiler buffers.
 * prfctr and prfsym aren't used anywhere in the kernel
 * can these go away or are they futures??
 */
#if NPROF > 0
#ifndef PRFMAX
#define	PRFMAX	2048
#endif

int	maxprf = PRFMAX;
unsigned prfctr[PRFMAX + 1];
unsigned prfsym[PRFMAX];
#endif

/*
 * Socket module definitions.
 *
 * XXX - need correct name & number for "NSOCK".
 */
#include <sys/tiuser.h>
#include <sys/sockmod.h>

#define	NSOCK 64	/* XXX */

#if 0
int so_cnt = NSOCK;	/* XXX dynamically allocated */
struct so_so *so_so;
#endif

/*
 * This has to be allocated somewhere; allocating
 * them here forces loader errors if this file is omitted.
 */
struct	inode *ufs_inode;

/*
 * XXX - miscellaneous stuff normally defined in master.d.
 * Many of these are probably wrong right now.
 */

#define	MAXCLSYSPRI	99
#define	MINCLSYSPRI	60
#define	MAXUP		25

pri_t maxclsyspri = MAXCLSYSPRI;
pri_t minclsyspri = MINCLSYSPRI;

/*
 * generic scheduling stuff
 *
 * Configurable parameters for RT and TS are in the respective
 * scheduling class modules.
 */
#include <sys/disp.h>

int maxclass_sz = SA(MAX((sizeof (rtproc_t)), (sizeof (tsproc_t))));
int maxclass_szd = (SA(MAX((sizeof (rtproc_t)), (sizeof (tsproc_t)))) /
	sizeof (double));
char	sys_name[] = "SYS";
char	ts_name[] = "TS";
char	rt_name[] = "RT";

extern void sys_init();
extern classfuncs_t sys_classfuncs;

sclass_t sclass[] = {
	"SYS",	sys_init,	&sys_classfuncs, STATIC_SCHED,
	"",	NULL,	NULL,	NULL,
	"",	NULL,	NULL,	NULL,
	"",	NULL,	NULL,	NULL,
	"",	NULL,	NULL,	NULL,
	"",	NULL,	NULL,	NULL,
};
int loaded_classes = 1;		/* for loaded classes */
kmutex_t class_lock;		/* lock for class[] */

int nclass = sizeof (sclass) / sizeof (sclass_t);
char initcls[] = "TS";
char *initclass = initcls;

/*
 * High Resolution Timers
 */
uint	timer_resolution = 100;

/*
 * Streams log driver
 */
#include <sys/log.h>
#ifndef NLOG
#define	NLOG 16
#endif

int		log_cnt = NLOG+CLONEMIN+1;
struct log	log_log[NLOG+CLONEMIN+1];

/*
 * Tunable system parameters.
 */
#include <sys/tuneable.h>

/*
 * The integers tune_* are done this way so that the tune
 * data structure may be "tuned" if necessary from the /etc/system
 * file. The tune data structure is initialized in param_init();
 */

tune_t tune;

int tune_t_gpgslo = 25;		/*
				 * If freemem < t_getpgslow, then start
				 * to steal pages from processes.
				 */

int tune_t_fsflushr = 5;	/*
				 * Rate at which fsflush is run in
				 * seconds.
				 */

int tune_t_minarmem = 25;	/*
				 * The minimum available resident (not
				 * swappable) memory to maintain in
				 * order to avoid deadlock.  In pages.
				 */

int tune_t_minasmem = 25;	/*
				 * The minimum available swappable
				 * memory to maintain in order to avoid
				 * deadlock.  In pages.
				 */

int tune_t_flckrec = 512;	/* max # of active frlocks */

struct map *kernelmap;
struct map *ekernelmap;
u_int pages_pp_maximum = 200;
int ksyms_image_size = 0x80000;

int boothowto;			/* boot flags passed to kernel */
daddr_t swplo;			/* starting disk address of swap area */
struct vnode *dumpvp;		/* ptr to vnode of dump device */
struct var v;			/* System Configuration Information */

/*
 * System Configuration Information
 */

char hw_serial[11];		/* read from prom at boot time */
char architecture[] = "sparc";
char hw_provider[] = "Sun_Microsystems";
char srpc_domain[SYS_NMLN] = "";

/* rfs tuneable parameters havbe moved to rf_comm.c */

#ifdef XENIX_COMPAT
int	emgetmap = 0;
int	emsetmap = 0;
int	emuneap = 0;
#endif

void
param_calc(maxusers)
int maxusers;
{
	/*
	 * We need to dynamically change any variables now so that
	 * the setting of maxusers propagates to the other variables
	 * that are dependent on maxusers.
	 */

	max_nprocs = (10 + 16 * maxusers);
	ufs_ninode = (max_nprocs + 16 + maxusers) + 64;
	ndquot =  ((maxusers * NMOUNT) / 4) + max_nprocs;
	maxuprc = (max_nprocs - 5);
	thread_freelist_max = 30; /* small on purpose */
	nsegkp = max_nprocs * 4;
	ncallout = (16 + max_nprocs);
	ncsize = (max_nprocs + 16 + maxusers) + 64; /* # of dnlc entries */
}

void
param_init()
{
	hbuf = (struct hbuf *) kmem_zalloc(nhbuf *
	    sizeof (struct hbuf), KM_SLEEP);
	dump = (struct dmp *) kmem_zalloc(dump_cnt *
	    sizeof (struct dmp), KM_SLEEP);
	callout = (struct callo *) kmem_zalloc(ncallout *
	    sizeof (struct callo), KM_SLEEP);
	rt_callout = (struct callo *) kmem_zalloc(ncallout *
	    sizeof (struct callo), KM_SLEEP);

	/*
	 * Set each individual element of struct var v to be the
	 * default value. Each struct element This is done this way
	 *  so that a user can set the assigned integer value in the
	 * /etc/system file *IF* tuning is needed.
	 */
	v.v_buf = p_nbuf;	/* v_buf - number of I/O buffers */
	v.v_call = ncallout;	/* v_call - # of callout entries */
	v.v_proc = max_nprocs;	/* v_proc - max # of processes system wide */
	v.v_filler = 0;		/* (unused) */
	v.v_nglobpris = 0;	/* v_nglobpris (set dynamically) */
	v.v_maxsyspri = (int)maxclsyspri;  /* max global pri for sysclass */
	v.v_clist = 0;		/* v_clist not used */
	v.v_maxup = maxuprc;	/* v_maxup - max procs per user */
	v.v_hbuf = nhbuf;	/* v_hbuf - # of hash buffers */
	v.v_hmask = nhbuf-1;	/* v_hmask - hash mask for buffers */
	v.v_sptmap = 0;		/* v_sptmap - not used */
	v.v_maxpmem = 0;	/* v_maxpmem - not used */
	v.v_autoup = autoup;	/* v_autoup - delay for delayed writes */
	v.v_xsdsegs = 0;	/* v_xsdsegs - xenix compat (unused) */
	v.v_xsdslots = 0;	/* v_sdslots - xenix compat (unused) */

	/*
	 * Set each individual element of struct tune to be the
	 * default value. Each struct element This is done this way
	 *  so that a user can set the assigned integer value in the
	 * /etc/system file *IF* tuning is needed.
	 */
	tune.t_gpgslo = tune_t_gpgslo;
	tune.t_fsflushr = tune_t_fsflushr;
	tune.t_minarmem = tune_t_minarmem;
	tune.t_minasmem = tune_t_minasmem;
	tune.t_flckrec = tune_t_flckrec;
}

/*
 * check certain configurable parameters.
 */
void
param_check(void)
{
	if (ngroups_max < NGROUPS_UMIN || ngroups_max > NGROUPS_UMAX)
		ngroups_max = NGROUPS_MAX_DEFAULT;
}

/* XXX - this should move to a file under the sparc or machine directory */
#if defined(sparc)
#if defined(NSWPMEG)
int	npmgrpssw = NSWPMEG;
#else /* defined(NSWPMEG) */
int	npmgrpssw = 0;	  /* startup will set an appropriate default */
#endif /* defined(NSWPMEG) */
#endif /* defined(sparc) */
