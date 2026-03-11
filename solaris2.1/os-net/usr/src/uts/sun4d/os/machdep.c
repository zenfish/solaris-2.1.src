/*
 * Copyright (c) 1992, by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)machdep.c 1.158     92/10/01 SMI"

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/map.h>
#include <sys/mman.h>
#include <sys/vm.h>

#include <sys/disp.h>
#include <sys/class.h>

#include <sys/proc.h>
#include <sys/buf.h>
#include <sys/kmem.h>

#include <sys/reboot.h>
#include <sys/uadmin.h>

#include <sys/cred.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/callo.h>
#include <sys/msgbuf.h>

#include <sys/procfs.h>
#include <sys/acct.h>

#include <sys/vfs.h>
#include <sys/dnlc.h>
#include <sys/var.h>
#include <sys/cmn_err.h>
#include <sys/utsname.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>

#include <sys/dumphdr.h>
#include <sys/bootconf.h>
#include <sys/varargs.h>
#include <sys/async.h>
#include <sys/obpdefs.h>
#include <sys/promif.h>
#include <sys/comvec.h>
#include <sys/modctl.h>		/* for "procfs" hack */
#include <sys/kvtopdata.h>

#include <sys/consdev.h>
#include <sys/frame.h>

#define	SUNDDI_IMPL		/* so sunddi.h will not redefine splx() et al */
#include <sys/ddi_impldefs.h>
#include <sys/sunddi.h>
#include <sys/ddidmareq.h>
#include <sys/psw.h>
#include <sys/reg.h>
#include <sys/clock.h>
#include <sys/pte.h>
#include <sys/scb.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/stack.h>
#include <sys/eeprom.h>
#ifdef sun4m
#include <sys/intreg.h>
#include <sys/memerr.h>
#include <sys/buserr.h>
#include <sys/auxio.h>
#include <sys/trap.h>
#include <sys/module.h>
#include <sys/x_call.h>

#ifdef	IOC
#include <sys/iocache.h>
#endif	IOC
#else sun4m
#include <sys/memerr.h>
#include <sys/trap.h>
#include <sys/bcopy_if.h>
#endif sun4m
#include <vm/hat.h>
#include <vm/anon.h>
#include <vm/as.h>
#include <vm/page.h>
#include <vm/seg.h>
#include <vm/seg_kmem.h>
#include <vm/seg_map.h>
#include <vm/seg_vn.h>
#include <vm/seg_kp.h>
#include <sys/swap.h>
#include <sys/thread.h>
#include <sys/sysconf.h>
#include <sys/vm_machparam.h>
#include <vm/hat_srmmu.h>
#include <sys/iommu.h>
#include <sys/vtrace.h>
#include <sys/instance.h>

void debug_enter(char *);
static	void kncinit(void);
extern	void param_calc(int);
extern	void param_init();

static	caddr_t mapin_tod(u_int cpu_id);

extern	int ncpus;
extern	void idle_other_cpus(void);
extern	void resume_other_cpus(void);
extern	void stop_other_cpus(void);

extern	caddr_t system_tod;

extern	void level15_init(void);

int	bcopy_software_only = 0;	/* 0 => load bcopy module */
char	bcopy_module[32] = "misc/bcopy";
u_int	bcopy_version = BCOPY_IF_VERSION;
bcopy_if_t	*bcopy_if = 0;

/*
 * The following are "implementation architecture" dependent constants made
 * available here in the form of initialized data for use by "implementation
 * architecture" independent modules. See machparam.h.
 */
/* int		hz		= HZ; */ /* conflict with param.c !!! */
const unsigned int	_pagesize	= PAGESIZE;
const unsigned int	_pageshift	= PAGESHIFT;
const unsigned int	_pageoffset	= PAGEOFFSET;
const unsigned int	_pagemask	= PAGEMASK;
const unsigned int	_mmu_pagesize	= MMU_PAGESIZE;
const unsigned int	_mmu_pageshift	= MMU_PAGESHIFT;
const unsigned int	_mmu_pageoffset	= MMU_PAGEOFFSET;
const unsigned int	_mmu_pagemask	= MMU_PAGEMASK;

/*
 * Declare these as initialized data so we can patch them.
 */
int noprintf = 0;	/* patch to non-zero to suppress kernel printf's */
int nbuf = 0;
int physmem = 0;	/* memory size in pages, patch if you want less */
int kernprot = 1;	/* write protect kernel text */
int msgbufinit = 1;	/* message buffer has been initialized, ok to printf */
u_int phys_msgbuf;	/* physical address of msgbuf for libkvm */
int nrnode = 0;		/* maximum number of NFS rnodes */
int nopanicdebug = 0;	/* 0 = call debugger (if any) on panic, 1 = reboot */
int default_panic_timeout;

#define	PANIC_TIMEOUT (default_panic_timeout)

#ifdef sun4m
enum mc_type impl_mem;
#endif sun4m

extern int	initing;
extern u_int	nwindows;	/* computed in locore.s */
extern u_int	last_idle_cpu;  /* computed in disp.c */

#ifdef sun4m

extern int viking;
extern int tsunami;
extern int mxcc;

int use_cache = 1;		/* cache not reliable (605 bugs) with MP */
int vac_copyback = 1;
char	*cache_mode;

int use_vik_prefetch = 0;
int use_mxcc_prefetch = 1;
int use_table_walk = 1;
int use_store_buffer = 1;
int use_ic = 1;
int use_dc = 1;
int use_ec = 1;
int use_multiple_cmds = 1;
int use_rdref_only = 0;
int use_mix = 1;

#ifdef	IOC
/*
 * Enable IOC
 */
int use_ioc = 1;	/* variable to patch to have the kernel use i/o cache */
int cachenet = 1;	/* iocache the network */
int cachevme = 1;	/* iocache the vme */
int iocdebug = 0;	/* debugging flag for ioc code */
int iocenable = 0;	/* vestigial */
#else	!IOC
#define	use_ioc 0
#define	cachenet 0
#define	cachevme 0
#define	iocdebug 0
#endif	!IOC

#endif sun4m

int do_pg_coloring = 1;		/* patch to 0 to disable */

extern int maxusers;
extern kcondvar_t rm_cv;

caddr_t econtig;		/* end of first block of contiguous kernel */
caddr_t eecontig;		/* end of segkp, which is after econtig */
#ifdef sun4m
int vac_linesize;		/* size of a cache line */
int vac_nlines;			/* number of lines in the cache */
int vac_pglines;		/* number of cache lines in a page */
int vac_size;			/* cache size in bytes */
#endif sun4m

/* #ifndef	MP */
int Cpudelay = 0;		/* delay loop count/usec */
/* #endif MP */
int cpudelay = 0;		/* for compatibility with old macros */

int dvmasize = 255;		/* usable dvma space */

struct map *dvmamap;		/* map to manage usable dvma space */
extern char DVMA[];

/*
 * resource map for SRMMU side for iopbmem.
 */
struct map *kncmap;

u_int shm_alignment = 0;	/* VAC address consistency modulus */
struct memlist *phys_install;	/* Total installed physical memory */
struct memlist *phys_avail;	/* Available (unreserved) physical memory */
struct memlist *virt_avail;	/* Available (unmapped?) virtual memory */
#ifdef sun4m
int memexp_flag;		/* memory expansion card flag */
u_int		vac_mask;	/* VAC alignment consistency mask */
#endif sun4m

static caddr_t va;		/* used to be in startup */

struct bootops *bootops = 0;	/* passed in from boot in %o2 */

/*
 * Boot hands us the romp.
 */
#if !defined(SAS) && !defined(MPSAS)
union sunromvec *romp = (union sunromvec *)0;
struct debugvec *dvec = (struct debugvec *)0;
#else
union sunromvec *romp = (struct sunromvec *)0;
#endif

extern lksblk_t *lksblks_head;

extern int kmacctboot;
extern int kmacctflag;

int maxphys = 124 << 10;	/* XXX What is this used for? */
int klustsize = 124 << 10;	/* XXX "		    " */

/*
 * Most of these vairables are set to indicate whether or not a particular
 * architectural feature is implemented.  If the kernel is not configured
 * for these features they are #defined as zero. This allows the unused
 * code to be eliminated by dead code detection without messy ifdefs all
 * over the place.
 */

int vac = 0;			/* virtual address cache type (none == 0) */

#ifdef sun4m

int cache = 0;			/* address cache type (none = 0) */
int vme = 1;			/* system has vmebus (for bcopy optimization) */

extern int iom;
iommu_pte_t *ioptes, *eioptes; 	/* virtual addr of ioptes */
iommu_pte_t *phys_iopte;	/* phys addr of ioptes */

#endif sun4m

#ifdef	IOC
int ioc = 1;			/* I/O cache type (none == 0) */
#endif	IOC

#ifdef	BCOPY_BUF
int bcopy_buf = 0;		/* block copy buffer present */
#endif	BCOPY_BUF

/*
 * VM data structures
 */
int page_hashsz;		/* Size of page hash table (power of two) */
struct page *pp_base;		/* Base of system page struct array */
u_int pp_sz;			/* Size in bytes of page struct array */
struct	page **page_hash;	/* Page hash table */
struct	seg *segkmap;		/* Kernel generic mapping segment */
struct	seg ktextseg;		/* Segment used for kernel executable image */
struct	seg kvalloc;		/* Segment used for "valloc" mapping */
struct	seg *segkp;		/* Segment for pageable kernel virt. memory */
struct	memseg *memseg_base;
u_int	memseg_sz;		/* Used to translate a va to page */
struct	vnode unused_pages_vp;

/*
 * VM data structures allocated early during boot.
 */
caddr_t valloc_base;
u_int pagehash_sz;
struct memlist *memlist;
u_int memlist_sz;
u_int kernelmap_sz;
caddr_t startup_alloc_vaddr = (caddr_t)SYSBASE + MMU_PAGESIZE;
caddr_t startup_alloc_size;
u_int msgbuf_sz;
#ifdef sun4m
u_int pmeminstall;		/* total physical memory installed */
#endif sun4m

struct	pte *L1PT_pte = NULL;

static void load_l1(pa_t pa);
static pa_t load_l2(u_int va, pa_t pa, int alloc_only);
static pa_t load_l3(u_int va, pa_t pa, int alloc_only);
static void kphysm_init();
static void kvm_init();
#ifdef sun4m
static void iocache_on();
static void ioc_init();
static void ppmapinit();
#endif sun4m
caddr_t ppmapin(struct page *, u_int, caddr_t);
void ppmapout(caddr_t);

static void fiximp_obp(void);

/*
 * Globals for asynchronous fault handling
 */
#ifdef MP
/*
 * Synchronization used by the level-15 asynchronous fault
 * handling threads (one per CPU).  Each CPU which responds
 * to the broadcast level 15 interrupt, sets its entry in
 * aflt_sync.  Then, at the synchronization point, each CPU waits
 * for CPU 0 to set aflt_sync_go.
 */
u_int	aflt_sync[NCPU];
u_int	aflt_sync_go = 0;
int	procset = 1;
#endif MP

int	pokefault = 0;

/*
 * A dummy location where the flush_writebuffers routine
 * can perform a swap in order to flush the module write buffer.
 */
u_int	module_wb_flush;

/*
 * Saved beginning page frame for kernel .data and last page
 * frame for up to end[] for the kernel. These are filled in
 * by kvm_init().
 */
u_int kpfn_dataseg, kpfn_endbss;

/*
 * crash dump, libkvm support - see sys/kvtopdata.h for details
 */
struct kvtopdata kvtopdata;

/*
 * When nofault is set, if an asynchronous fault occurs, this
 * flag will get set, so that the probe routine knows something
 * went wrong.  It is up to the probe routine to reset this
 * once it's done messing around.
 */
u_int	aflt_ignored = 0;

/*
 * When the first system-fatal asynchronous fault is detected,
 * this variable is atomically set.
 */
u_int	system_fatal = 0;

/*
 * ... and info specifying the fault is stored here:
 */
struct async_flt sys_fatal_flt;

/*
 * Used to store a queue of non-fatal asynchronous faults to be
 * processed.
 */
struct	async_flt a_flts[NCPU][MAX_AFLTS];

/*
 * Incremented by 1 (modulo MAX_AFLTS) by the level-15 asynchronous
 * interrupt thread before info describing the next non-fatal fault
 * in a_flts[a_head].
 */
u_int	a_head[NCPU];

/*
 * Incremented by 1 (modulo MAX_AFLTS) by the level-12 asynchronous
 * fault handler thread before processing the next non-fatal fault
 * described by info in a_flts[a_tail].
 */
u_int	a_tail[NCPU];

/* Flag for testing directed interrupts */
int	test_dirint = 0;

#ifdef sun4m
/*
 * Interrupt Target Mask Register masks for each interrupt level.
 * Element n corresponds to interrupt level n.  To optimize the
 * interrupt code that manipulates this data structure, element 0 is
 * not used (no level 0 interrupts).
 */
u_int	itmr_masks[] = {0, SIR_L1, SIR_L2, SIR_L3, SIR_L4, SIR_L5,
			SIR_L6, SIR_L7, SIR_L8, SIR_L9, SIR_L10,
			SIR_L11, SIR_L12, SIR_L13, SIR_L14, SIR_L15};

/*
 * When set to non-zero, the nth element of this array indicates that
 * some CPU has masked level n interrupts (using the ITMR).
 * Set to the MID of the CPU that did the mask, so that upon returning
 * from the interrupt, a CPU can tell if it set the mask.  To optimize
 * the interrupt code that manipulates this data structure, element 0 is
 * not used (no level 0 interrupts).
 * The information contained here could have been represented with a
 * one-word bit mask, but then additional time consuming code would be
 * necessary to protect multiple CPUs accessing such a bit mask at the
 * same time.  Note that no two CPUs will ever be accessing the same
 * element simultaneously.
 */
u_char	ints_masked[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};


#endif sun4m
/*
 * Monitor pages may not be where this sez they are.
 * and the debugger may not be there either.
 *
 * Also, note that 'pages' here are *physical* pages,
 * which are 4k on sun4m. Thus, for us the first 4 pages
 * of physical memory are equivalent of the first two
 * 8k pages on the sun4.
 *
 *		  Physical memory layout
 *		(not necessarily contiguous)
 *
 *		_________________________
 *		|	monitor pages	|
 *    availmem -|-----------------------|
 *		|			|
 *		|	page pool	|
 *		|			|
 *		|-----------------------|
 *		|   configured tables	|
 *		|	buffers		|
 *   firstaddr -|-----------------------|
 *		|   hat data structures |
 *		|-----------------------|
 *		|    kernel data, bss	|
 *		|-----------------------|
 *		|    interrupt stack	|
 *		|-----------------------|
 *		|    kernel text (RO)	|
 *		|-----------------------|
 *		|    trap table (4k)	|
 *		|-----------------------|
 *	page 2-3|	 msgbuf		|
 *		|-----------------------|
 *	page 0-1|	reclaimed	|
 *		|_______________________|
 *
 *
 *		  Virtual memory layout.
 *		/-----------------------\
 *		|	INVALID		|
 * 0xFFFC0000  -|-----------------------|
 *		|	 DVMA		|			(1 M)
 * 0xFFF00000  -|-----------------------|- DVMA
 *		|	monitor		|			(2 M)
 * 0xFFD00000  -|-----------------------|- MONSTART
 *		|	unused		|			(14 M)
 * 0xFEF00000  -|-----------------------|
 *		|  OBP "large" mappings	|			(11 M)
 * 0xFE400000  -|-----------------------|
 *		|	segkmap		|	SEGMAPSIZE	(16 M)
 * 0xFD400000  -|-----------------------|- Syslimit/E_Syslimit
 *		|			|
 *		|	Sysmap		|	SYSPTSIZE * MMU_PAGESIZE
 *		|			|			(128 M)
 * 0xF5400000  -|-----------------------|- SYSBASE/Sysbase/E_Sysbase
 *		|    exec args area	|			(1 M)
 * 0xF5300000  -|-----------------------|- ARGSBASE
 *		| quick page map region |			(512 K)
 * 0xF5280000  -|-----------------------|- PPMAPBASE
 *		|    level-1 addr2	|
 * 0xF527D000  -|-----------------------|- V_L1PT_ADDR2
 *		|    level-1 addr	|
 * 0xF527C000  -|-----------------------|- V_L1PT_ADDR
 *		|    TBR addr cpu3	|
 *		|    TBR addr cpu2	|
 *		|    TBR addr cpu1	|
 *		|    TBR addr base	|
 * 0xF5278000  -|-----------------------|- V_WKBASE_ADDR
 *		|	unused		|
 * 0xF5200000  -|-----------------------|
 *		|	debugger	|			(1 M)
 * 0xF5100000  -|-----------------------|- DEBUGSTART
 *		|	 unused		|
 *		|-----------------------|
 *		|	 segkp		|
 *		|-----------------------|- econtig
 *		|    page structures	|
 *		|-----------------------|- end
 *		|	kernel		|
 *		|-----------------------|
 *		|   trap table (4k)	|
 * 0xE0004000  -|-----------------------|- start
 *		|	 msgbuf		|
 * 0xE0002000  -|-----------------------|- msgbuf
 *		|  user copy red zone	|
 *		|	(invalid)	|
 * 0xE0000000  -|-----------------------|- KERNELBASE
 *		|	user stack	|
 *		:			:
 *		:			:
 *		|	user data	|
 *		|-----------------------|
 *		|	user text	|
 * 0x00002000  -|-----------------------|
 *		|	invalid		|
 * 0x00000000  _|_______________________|
 */

extern char t0stack;
struct _kthread t0;
struct _klwp lwp0;
struct proc p0;

kthread_id_t clock_thread;	/* clock interrupt thread pointer */
kmutex_t memseg_lock;		/* lock for searching memory segments */
kmutex_t long_print_lock;	/* lock for calling cmn_err() with <128 chars */

void init_intr_threads(struct cpu *);
void init_clock_thread();
void init_panic_thread();

#ifdef sun4m

/*
 * workaround for harware bug Ross 605 SVR4
 */

extern int ross_mod_mcr;
extern int ross_hw_workaround2;
int ross_hd_bug;
int ross_iopb_workaround;

#endif sun4m

/*
 * Setup routine called right before main(). Interposing this function
 * before main() allows us to call it in a machine-independent fashion.
 */
void
mlsetup(struct regs *rp, int cpu_index)
{
	extern struct classfuncs sys_classfuncs;
	extern pri_t maxclsyspri;
	extern struct count14 *utimersp;
	extern void setcputype(void);

	extern struct cpu cpu0;
	struct cpu *self = &cpu0;

	cpu[cpu_index] = self;
	cpu0.cpu_id = cpu_index;
	/* self->cpu_id = cpu_index; */
	self->cpu_flags = CPU_EXISTS;

	/*
	 * initialize t0
	 */
	t0.t_stk = (caddr_t)rp - MINFRAME;
	t0.t_stksize = DEFAULTSTKSZ - SA(MINFRAME + sizeof (struct regs));
	t0.t_state = TS_ONPROC;
	t0.t_pri = maxclsyspri - 1;
	t0.t_epri = 0;
	t0.t_wchan0 = 0;
	t0.t_wchan = NULL;
	t0.t_tstile_id = NULL;
	t0.t_sobj_type = (u_char)SOBJ_NONE;
	t0.t_prioinv = NULL;
	t0.t_qnum = (u_char)0;
	t0.t_flag = 0;
	t0.t_schedflag = TLOAD;
	t0.t_procp = &p0;
	t0.t_lwp = &lwp0;
	t0.t_forw = &t0;
	t0.t_back = &t0;
	t0.t_cpu = self;
	t0.t_affinity = CPUSET(cpu_index);
	t0.t_affinitycnt = 1;
	t0.t_clfuncs = &sys_classfuncs.thread;

	lwp0.lwp_thread = &t0;
	lwp0.lwp_pcb.pcb_uwm = 0;
	lwp0.lwp_ar0 = (int *)rp;
	lwp0.lwp_procp = &p0;
	t0.t_tid = p0.p_lwpcnt = p0.p_lwprcnt = p0.p_lwptotal = 1;

	p0.p_exec = NULL;
	p0.p_stat = SRUN;
	p0.p_flag = SSYS;
	p0.p_tlist = &t0;
	p0.p_stksize = 2*PAGESIZE;
	p0.p_as = &kas;
	sigorset(&p0.p_ignore, &ignoredefault);

	self->cpu_thread = &t0;
	self->cpu_dispthread = &t0;
	self->cpu_idle_thread = &t0;
	self->cpu_flags = CPU_READY | CPU_RUNNING | CPU_ENABLE;
#ifdef sun4m
	self->cpu_m.in_prom = 0;
#endif sun4m

	set_cpu_revision();

#ifdef  TRACE
	self->cpu_trace.event_map = null_event_map;
#endif  /* TRACE */

	prom_init("kernel");
	setcputype();
#ifdef sun4m
	fiximp_obp();
#endif sun4m

#ifdef sun4m

	utimersp = v_counter_addr[0];
	setcpudelay();

	/*
	 * Set up system implementation dependent routines
	 *
	 * XXX	This should be done on the basis of properties, not cputype.
	 */
	system_setup(cputype);

	/*
	 * find out the memory controller
	 */
	if (!tsunami)
		impl_mem = get_impl_mem();

#endif sun4m

	/*
	 * If the boot flags say that the debugger is there, test and
	 * see if it really is by peeking at DVEC.  If it isn't, we
	 * turn off the RB_DEBUG flag; otherwise, we call the debugger
	 * scbsync() rountine.  [Moved here from startup() to facilitate
	 * earlier debugging.]
	 */
	bootflags();

	/*
	 * XXX	Eventually the msgbuf will be mapped at a variable
	 *	location.
	 *
	 * Map in the msgbuf to physical pages 2 and 3.
	 */
	pteload((caddr_t)&msgbuf, PTEOF(0, 2, MMU_STD_SRWX, 1));
	pteload((caddr_t)&msgbuf+MMU_PAGESIZE, PTEOF(0, 3, MMU_STD_SRWX, 1));

	level15_init();

	init_mon_clock();
}

/*
 * Enable some debugging messages concerning memory usage...
 */
#ifdef  DEBUGGING_MEM
static int debugging_mem;
static void
printmemlist(char *title, struct memlist *mp)
{
	if (debugging_mem) {
		prom_printf("%s:\n", title);
		while (mp != 0)  {
			prom_printf("\tAddress 0x%x, size 0x%x\n",
			    mp->address, mp->size);
			mp = mp->next;
		}
	}
}

#define	debug_pause(str)	if (prom_getversion() > 0) halt((str))
#define	MPRINTF(str)		if (debugging_mem) prom_printf((str))
#define	MPRINTF1(str, a)	if (debugging_mem) prom_printf((str), (a))
#define	MPRINTF2(str, a, b)	if (debugging_mem) prom_printf((str), (a), (b))
#define	MPRINTF3(str, a, b, c) \
	if (debugging_mem) prom_printf((str), (a), (b), (c))
#else	/* DEBUGGING_MEM */
#define	MPRINTF(str)
#define	MPRINTF1(str, a)
#define	MPRINTF2(str, a, b)
#define	MPRINTF3(str, a, b, c)
#endif	/* DEBUGGING_MEM */

/*
 * Start of routines that really should be in the hat
 * code, but are here to make it easier to compare with
 * sun4m's machdep and to merge changes.
 */

/*
 * This is just like srmmu_getkpfnum, but returns a pfn of -1
 * if the virtual address isn't mapped.
 */
u_int
va_to_pfn(u_int addr)
{
	pa_t pa;
	u_int pfn;
	int valid;

	valid = srmmu_xlate(CUR_CTX, (caddr_t) addr, &pa, NULL, NULL);

	if (!valid)
		return ((u_int) -1);

	/*
	 * pa is 36 bits, but once shifted to make a "page frame
	 * number" it will fit in the 32 bits of a u_int.
	 */
	pfn = pa >> MMU_PAGESHIFT;

	return (pfn);
}

pa_t
va_to_pa(u_int vaddr)
{
	pa_t pa;
	u_int pfn;

	if ((int) (pfn = va_to_pfn(vaddr)) == -1)
		return (-1);

	pa = ((pa_t) pfn << PAGESHIFT) | (vaddr & PAGEOFFSET);
	return (pa);
}

static void
hat_kern_setup(void)
{
	pa_t pa;
	u_int entry, i, *ip, kl1;

	mutex_enter(&hat_mutex);
	/*
	 * Get the level-1 table from prom's contex 0.
	 */
	entry = *((u_int *)&contexts[0]);
	pa = ptp_to_pa(entry);

	/*
	 * Copy in level 1 page tables.
	 *
	 * This is where the kernel looks at what the OBP has mapped
	 * and copies some of these mappings (the ones for the kernel)
	 * over to the kernel's hat structures.
	 */
	load_l1(pa);

#ifdef sun4m
	phys_msgbuf = va_to_pfn(&msgbuf) * PAGESIZE;
#endif sun4m

	ASSERT(L1PT_pte != NULL);

	/*
	 * Setup the kernel's context table pointer.
	 */
	if ((pa = va_to_pa((u_int)kl1pt)) == -1)
		prom_panic("Invalid physical address for level 1 table");

	kl1 = pa_to_ptp(pa);
	for (ip = (u_int *)contexts, i = 0; i < nctxs; ip++, i++)
		(void) swapl(kl1, ip);
#ifdef sun4m
#ifdef IS_VIKING
	if (viking)
		pac_flush(ioptes, (unsigned)eioptes - (unsigned)ioptes);
	if (viking && (mxcc == 0 || cache_table_walk == 0)) {
		pac_flush(contexts, (unsigned)eptes - (unsigned)contexts);
	} else
#endif IS_VIKING
	if (vac)
		vac_flush(contexts, (unsigned)eptes - (unsigned)contexts);

	mmu_setctp((pa >> MMU_STD_PTPSHIFT) << RMMU_CTP_SHIFT);
#endif sun4m
	/*
	 * We've just copied all the page tables, let's do
	 * an entire TLB flush to guarantee nothing is left
	 * over from the old tables.
	 */
	srmmu_flush_type(0, FT_ALL);

	mutex_exit(&hat_mutex);

	(void) hat_setup(&kas, HAT_ALLOC);
}

/*
 * Allocate and copy in the Kernel level-1 page table.
 */
static void
load_l1(pa)
	pa_t pa;
{
	int i;
	u_int entry;
	pa_t cur_l2_pa, new_l2_pa;
	pa_t l1_pa;
	u_int vaddr;

	/*
	 * The kernel level-1 page table has been allocated statically.
	 *
	 * There're NL1PTEPERPT entries in a level-1 table.
	 *
	 *	If the content of the entry is a PTP then
	 *	allocate a kernel level-2 table and copy in
	 *	prom's level-2 page table.
	 *
	 *	If the entry is a PTE, copy it.  If the entry
	 *	is invalid we allocate a level-2 table and put
	 *	in the ptp that points to it.  We want level-2 tables
	 *	for all kernel addresses so new kernel mappings show
	 *	up in all contexts.  If we didn't do this we would
	 *	have to modify all active level-1 tables when a kernel
	 *	level-2 table was allocated.
	 */

	for (i = 0; i < NL1PTEPERPT; i++, pa += sizeof (struct ptp)) {
		vaddr = MMU_L1_VA(i);

		/*
		 * Invalidate all level-1 entries below KERNELBASE.
		 */
		if (vaddr < (u_int)KERNELBASE) {
			kl1pt->ptpe[i].ptp.EntryType = MMU_ET_INVALID;
			continue;
		}

		entry = ldphys36(pa);
		if (PTE_ETYPE(entry) == MMU_ET_PTP) {
			cur_l2_pa = ptp_to_pa(entry);
			new_l2_pa = load_l2(vaddr, cur_l2_pa, 0);
			if (new_l2_pa != 0)
				kl1pt->ptpe[i].ptpe_int = pa_to_ptp(new_l2_pa);
			else
				kl1pt->ptpe[i].ptpe_int = 0;
		} else if (PTE_ETYPE(entry) == MMU_ET_INVALID) {
			new_l2_pa = load_l2(vaddr, (pa_t) 0, 1);
			if (new_l2_pa != 0)
				kl1pt->ptpe[i].ptpe_int = pa_to_ptp(new_l2_pa);
			else
				kl1pt->ptpe[i].ptpe_int = 0;
		} else
			kl1pt->ptpe[i].ptpe_int = entry;
	}
}


/*
 * Allocate and copy in a level-2 page table.
 */
static pa_t
load_l2(va, pa, alloc_only)
	u_int va;
	pa_t pa;
	int alloc_only;
{
	u_int entry;
	register struct ptbl *ptbl;
	register struct pte  *l2pte;
	u_int i, vaddr;
	pa_t l2_pa;
	pa_t cur_l3_pa, new_l3_pa;
	extern caddr_t econtig, eecontig;
	u_int wkbase_addr;

	/*
	 * Allocate a kernel level-2 table.
	 */
	wkbase_addr = (u_int)V_WKBASE_ADDR & ~(L3PTSIZE - 1);

	ptbl = srmmu_ptblreserve((caddr_t)va, 2);
	l2pte = ptbltopte(ptbl);

	/*
	 * There're NL2PTEPERPT entries in a level-2 table.
	 *
	 * 	If the content of the entry is a PTP,
	 *	allocate a kernel level-3 table and copy in
	 *	prom's level-3 page table.
	 *
	 *	Otherwise, in the case of PTE or INVALID,
	 *	copy in the content of the entry to the kernel level-2
	 *	page table.
	 */

	for (i = 0; i < NL2PTEPERPT; i++, pa += sizeof (struct ptp)) {
		/*
		 * If "alloc_only" is set, don't use the physical address.
		 */
		if (alloc_only)
			entry = MMU_ET_INVALID;
		else
			entry = ldphys36(pa);

		vaddr = va + MMU_L2_VA(i);

		switch (PTE_ETYPE(entry)) {
		case MMU_ET_PTP:
			cur_l3_pa = ptp_to_pa(entry);
			new_l3_pa = load_l3(vaddr, cur_l3_pa, 0);
			if (new_l3_pa != 0)
				entry = pa_to_ptp(new_l3_pa);
			else
				entry = 0;
			break;
		case MMU_ET_INVALID:	/* extra ptes for kernel */
			/*
			 * Allocate level-3 page tables to map the region
			 * between econtig and eecontig and the fixed virtual
			 * addresses.
			 */
			if ((vaddr >= (u_int)econtig && vaddr <
				(u_int)eecontig) ||
			    vaddr == wkbase_addr ||
			    vaddr >= (u_int)SYSBASE && vaddr <
				(u_int)Syslimit ||
			    vaddr >= (u_int)DVMABASE && vaddr <
				(u_int)(DVMABASE + mmu_ptob(dvmasize)) ||
			    vaddr >= (u_int)PPMAPBASE && vaddr <
				(u_int)(PPMAPBASE + PPMAPSIZE)) {
				new_l3_pa = load_l3(vaddr, (pa_t) 0, 1);
				if (new_l3_pa != 0)
					entry = pa_to_ptp(new_l3_pa);
				else
					entry = 0;
			}
			break;
		default:
			break;
		}

		if (PTE_ETYPE(entry) != MMU_ET_INVALID) {
			(ptetohme(&l2pte[i]))->hme_valid = 1;
			ptbl->ptbl_validcnt++;
			ptbl->ptbl_lockcnt++;
		}

		*((u_int *) &l2pte[i]) = entry;
	}

	(void) srmmu_xlate(0, (caddr_t) l2pte, &l2_pa, NULL, NULL);
	return (l2_pa);
}

/*
 * Allocate and copy in a level-3 page table.
 */
static pa_t
load_l3(va, pa, alloc_only)
	u_int va;
	pa_t pa;
	int alloc_only;
{
	u_int entry;
	register struct ptbl *ptbl;
	register struct pte  *l3pte;
	u_int i;
	pa_t l3_pa;
	extern caddr_t eecontig;

	/*
	 * Allocate a kernel level-3 table.
	 *
	 * The following range isn't mapped, so don't allocate a level-3
	 * in this case.
	 */

	ptbl = srmmu_ptblreserve((caddr_t)va, 3);
	l3pte = ptbltopte(ptbl);

	/*
	 * setup our L1PT_pte.
	 */
	if (L1PT_pte == NULL)
		set_L1PT_pte(va, l3pte);

	for (i = 0; i < NL3PTEPERPT; i++, pa += sizeof (struct pte)) {

		/*
		 * If "alloc_only" is set, don't use the physical address.
		 */
		if (alloc_only)
			entry = MMU_ET_INVALID;
		else
			entry = ldphys36(pa);

		if (PTE_ETYPE(entry) != MMU_ET_INVALID) {
			(ptetohme(&l3pte[i]))->hme_valid = 1;
			ptbl->ptbl_validcnt++;
			ptbl->ptbl_lockcnt++;
		}
		*((u_int *) &l3pte[i]) = entry;
	}

	(void) srmmu_xlate(0, (caddr_t) l3pte, &l3_pa, NULL, NULL);
	return (l3_pa);
}

/*
 * End of routines that should be in the hat code.
 */

extern int obpdebug;
char obpdebugger[32] = "misc/obpsym";

#ifdef sun4m
char tbr_wr_addr_inited = 0;
#endif sun4m

/*
 * Machine-dependent startup code
 */
void
startup(void)
{
	register int unixsize;
	register unsigned i;
	u_int npages;
	pa_t tmp_pa;
	u_int utmp_pa;
	struct segmap_crargs a;
	int tltv;			/* temp storage of locktrace value */
	int dbug_mem, memblocks;
	struct bsys_mem *boot_memp;
	struct memlist *bootlistp, *previous, *current;
	struct pte tpte;
	u_int bytes;
	u_int pp_giveback;
	struct memlist *pmem;
	u_int addr;
	caddr_t memspace, srmmu_tbl_begin;
	u_int memspace_sz;
	u_int nppstr, srmmu_tbl_size;
	u_int segkp_limit = 0;
	u_int align;
	void map_ctxtbl(void);
	u_int calc_memsize(void);
	u_int avmem;

	static void setup_kvpm();
#if defined(SAS)
	u_int mapaddr;
#else
	extern void vx_handler();
#endif /* !SAS */
	extern char end[], Syslimit[];
	extern void mt_lock_init();
	extern void mt_trace_init();
	extern int nsegkp;
	extern caddr_t mm_map;
	extern void impl_create_root_class(void);
	extern int ksyms_image_size;
	extern int kobj_map_space_len;
	extern int srmmu_use_inv;
	void check_options();

	if (BOP_GETVERSION(bootops) != BO_VERSION) {
		prom_printf(
		    "Warning: wrong /boot interface - need v%d found v%d\n",
		    BO_VERSION, BOP_GETVERSION(bootops));
		/* drive on - with fingers firmly crossed .. */
	}

	/*
	 * Can't turn on lock tracing until the VM system is ready to
	 * handle a kmem_alloc. Turn off locktracing if it was on until
	 * we are ready for it.
	 */
	tltv = locktrace;
	locktrace = 0;
	dki_lock_setup(lksblks_head);
	mt_lock_init();
	mt_rpcclnt_init();
	mt_rpcsvc_init();

	/*
	 * Initialize the turnstile allocation mechanism.
	 */
	tstile_init();

	kncinit();

#ifdef sun4m
	/*
	 * Initialize the address map for cache consistent mappings
	 * to random pages, must done after vac_size is set.
	 */
	ppmapinit();
#endif sun4m

	/*
	 * Install PROM callback handler (give both, promlib picks the
	 * appropriate handler.
	 */
	if (prom_sethandler(NULL, vx_handler) != 0)
		prom_panic("No handler for PROM?");

/*
 * XXX -
 * Eventually this code will be comming back once the msgbuf is allowed
 * to be at a variable location.  Right now though, it is wired down to
 * physical pages 2 and 3.
 *
 * XXX	It's not quite as easy as that.  Boot needs to offer an
 *	interface to non-volatile memory first.
 */
#ifdef	notdef
	/*
	 * Map in msgbuf.
	 */
	msgbuf_sz = roundup(sizeof (struct msgbuf), MMU_PAGESIZE);
	/* XXX Payne - added Flag */
	memspace = (caddr_t)BOP_ALLOC(bootops, (caddr_t)&msgbuf, msgbuf_sz,
		BO_NO_ALIGN);
	if (memspace != (caddr_t)&msgbuf)
		prom_panic("msgbuf alloc failure");
#endif

	/*
	 * take the most current snapshot we can by calling mem-update
	 */
	if (BOP_GETPROPLEN(bootops, "memory-update") == 0)
		BOP_GETPROP(bootops, "memory-update", NULL);

	/*
	 * Add up how much physical memory /boot has passed us.
	 */
	phys_install = (struct memlist *)bootops->boot_mem->physinstalled;

	phys_avail = (struct memlist *)bootops->boot_mem->physavail;

	virt_avail = (struct memlist *)bootops->boot_mem->virtavail;

	/*
	 * Initialize enough of the system to allow kmem_alloc
	 * to work by calling boot to allocate its memory until
	 * the time that kvm_init is completed.  The page structs
	 * are allocated after rounding up end to the nearest page
	 * boundary; kernelmap, and the memsegs are intialized and
	 * the space they use comes from the area managed by kernelmap.
	 * With appropriate initialization, they can be reallocated
	 * later to a size appropriate for the machine's configuration.
	 *
	 * At this point, memory is allocated for things that will never
	 * need to be freed, this used to be "valloced".  This allows a
	 * savings as the pages don't need page structures to describe
	 * them because them will not be managed by the vm system.
	 */
	valloc_base = (caddr_t)roundup((u_int)end, MMU_PAGESIZE);

	/*
	 * Get the list of physically available memory to size
	 * the number of page structures needed.
	 */
	for (current = bootops->boot_mem->physavail, npages = 0,
	    memblocks = 0; current; current = current->next) {
		npages += btopr(current->size);
		memblocks++;
	}

	/*
	 * If physmem is patched to be non-zero, use it instead of
	 * the monitor value unless physmem is larger than the total
	 * amount of memory on hand.
	 */
	if (physmem == 0 || physmem > npages)
		physmem = npages;

	/*
	 * The page structure hash table size is a power of 2
	 * such that the average hash chain length is PAGE_HASHAVELEN.
	 */
	page_hashsz = npages / PAGE_HASHAVELEN;
	page_hashsz = 1 << highbit(page_hashsz);
	pagehash_sz = sizeof (struct page *) * page_hashsz;

	/*
	 * The memseg list is for the chunks of physical memory that
	 * will be managed by the vm system.  The number calculated is
	 * a guess as boot may fragment it more when memory allocations
	 * are made before kvm_init(), twice as many are allocated
	 * than are currently needed.
	 */
	memseg_sz = sizeof (struct memseg) * memblocks * 2;
	pp_sz = sizeof (struct page) * npages;
	memspace_sz = pagehash_sz + memseg_sz + pp_sz;
	memspace_sz = roundup(memspace_sz, MMU_PAGESIZE);

	/*
	 * We don't need page structs for the memory we are allocating
	 * so we subtract an appropriate amount.
	 */
	nppstr = btop(memspace_sz - (btop(memspace_sz) * sizeof (struct page)));
	pp_giveback = nppstr * sizeof (struct page);

	memspace_sz -= pp_giveback;
	npages -= btopr(memspace_sz);
	pp_sz -= pp_giveback;

	memspace = (caddr_t)BOP_ALLOC(bootops, valloc_base, memspace_sz,
	    BO_NO_ALIGN);
	if (memspace != valloc_base)
		panic("system page struct alloc failure");
	bzero(memspace, memspace_sz);

	page_hash = (struct page **)memspace;
	memseg_base = (struct memseg *)((u_int)page_hash + pagehash_sz);
	pp_base = (struct page *)((u_int)memseg_base + memseg_sz);
	econtig = (caddr_t)roundup((u_int)pp_base + pp_sz, MMU_PAGESIZE);

	/*
	 * the memory lists from boot, and early versions of the kernelmap
	 * is allocated from the virtual address region managed by kernelmap
	 * so that later they can be freed and/or reallocated.
	 */
	boot_memp = bootops->boot_mem;
	memlist_sz = roundup(boot_memp->extent, MMU_PAGESIZE);
	bytes = boot_memp->extent % MMU_PAGESIZE;
	if (bytes + sizeof (struct memlist) > MMU_PAGESIZE)
		memlist_sz += MMU_PAGESIZE;
	kernelmap_sz = MMU_PAGESIZE;
	memspace_sz =  memlist_sz + kernelmap_sz;
	memspace = (caddr_t)BOP_ALLOC(bootops, startup_alloc_vaddr,
	    memspace_sz, BO_NO_ALIGN);
	startup_alloc_vaddr += memspace_sz;
	startup_alloc_size += memspace_sz;
	if (memspace == NULL)
		halt("Boot allocation failed.");
	bzero(memspace, memspace_sz);

	memlist = (struct memlist *)((u_int)memspace);
	kernelmap = (struct map *)((u_int)memlist + memlist_sz);

	mapinit(kernelmap, (long)(SYSPTSIZE - 1), (u_long)1,
		"kernel map", kernelmap_sz / sizeof (struct map));

	mutex_enter(&maplock(kernelmap));
	if (rmget(kernelmap, btop(startup_alloc_size), 1) == 0)
		panic("can't make initial kernelmap allocation");
	mutex_exit(&maplock(kernelmap));

	/*
	 * take the most current snapshot we can by calling mem-update
	 */
	if (BOP_GETPROPLEN(bootops, "memory-update") == 0)
		BOP_GETPROP(bootops, "memory-update", NULL);

	bootlistp = bootops->boot_mem->physavail;
	phys_avail = current = previous = memlist;

	/*
	 * XXX -
	 * First add a memory list element for physical pages below
	 * the msgbuf.  This all assumes that the message buffer is
	 * locked down to physical pages 2 and 3.  There are proposals
	 * to allow the msgbug to be at a variable location, so once
	 * one of these proposals is implemented, this code needs to
	 * be ripped out.
	 */
	if (address_in_memlist(bootlistp, 0x2000, 0x2000)) {
		if (bootlistp->address < 0x2000) {
			current->address = bootlistp->address;
			current->size = 0x2000 - bootlistp->address;
			current->next = (struct memlist *)0;
			current->prev = (struct memlist *)0;
			current++;
		}

		current->address = 0x4000;
		current->size = bootlistp->size - previous->size - 0x2000;
		current->next = (struct memlist *)0;
		current->prev = previous;
		previous->next = current;
		current++; previous++;
		bootlistp = bootlistp->next;
	} else
		halt("Can't deduct msgbuf from physical memory list");

	/*
	 * This block is used to copy the memory lists from boots
	 * address space into the kernels address space.  The lists
	 * represent the actual state of memory with boot and its
	 * resources deducted.  kvm_init will use these lists to
	 * initialize the vm system.
	 */
	for (; bootlistp;
	    bootlistp = (struct memlist *)bootlistp->next) {

		current->address = bootlistp->address;
		current->size = bootlistp->size;
		current->next = (struct memlist *)0;
		if (previous == current) {
			current->prev = (struct memlist *)0;
			current++;
		} else {
			current->prev = previous;
			previous->next = current;
			current++;
			previous++;
		}
	}

#if defined(SAS) || defined(MPSAS)
	/* for SAS, memory is contiguos */
	page_init(&pp, npages, pp_base, memseg_base);

	first_page = memsegs->pages_base;
	if (first_page < mapaddr + btoc(econtig - end))
		first_page = mapaddr + btoc(econtig - end);
	memialloc(first_page, mapaddr + btoc(econtig - end),
	    memseg->pages_end);
#else	/* SAS || MPSAS */

	/*
	 * Initialize the page structures from the memory lists.
	 */
	kphysm_init(pp_base, memseg_base, npages);
#endif	/* SAS || MPSAS */

	availsmem = freemem;
	availrmem = freemem;

	/*
	 * Initialize kernel memory allocator.
	 */
	kmem_init();

#ifdef sun4m
	/* check for memory expansion and set flag if it's there */
	for (memexp_flag = 0, pmem = phys_install; pmem; pmem = pmem->next) {
		if (pmem->address >= MEMEXP_START) {
			memexp_flag++;
			break;
		}
	}
#endif sun4m

	/*
	 * Remember what the physically available highest page is
	 * so that dumpsys works properly.
	 */
	for (physmax = 0, pmem = phys_install; pmem; pmem = pmem->next)
		if (physmax < mmu_btop(pmem->size + pmem->address))
			physmax = mmu_btop(pmem->size + pmem->address);

	/*
	 * we scale panic timeout by allow 30 seconds for every
	 * 512M of memory.
	 */
	PANIC_TIMEOUT = 3000 * (physmax/0x20000 + 1);

	/*
	 * Lets display the banner early so the user has some idea that
	 * UNIX is taking over the system.
	 */
	cmn_err(CE_CONT,
	    "\rSunOS Release %s Version %s [UNIX(R) System V Release 4.0]\n",
	    utsname.release, utsname.version);
	cmn_err(CE_CONT, "Copyright (c) 1983-1992, Sun Microsystems, Inc.\n");

#ifdef sun4m
	/*
	 * Check to see if this is a Ross module and next test if the
	 * impl and rev together is greater that ROSS_A8. New revs of
	 * 605 Ross modules have lower rev numbers.
	 */
	if (ross_mod_mcr && (((ross_mod_mcr >> 24) & 0x1F) > ROSS605_A8)) {
		cmn_err(CE_WARN,
		"DOWN-REV ROSS 605 CHIPS - PLEASE UPGRADE TO VERSION A.8\n");
		ross_iopb_workaround = 1;
	}
#endif sun4m

	/*
	 * Read system file, (to set maxusers, physmem.......)
	 *
	 * Variables that can be set by the system file shouldn't be
	 * used until after the following initialization!
	 */
	mod_read_system_file(boothowto & RB_ASKNAME);

	/*
	 * Run with obpdebug always.  Set it here because we'd like to
	 * avoid changing the generic /etc/system.  Take this out before FCS.
	 */
	obpdebug = 1;

	/*
	 * Calculate default settings of system parameters based upon
	 * maxusers, yet allow to be overridden via the /etc/system file.
	 */
	param_calc(maxusers);

	/*
	 * Initialize loadable module system and apply the 'set' commands
	 * gleaned from the /etc/system file.
	 */
	mod_setup();

	/*
	 * Initialize system parameters
	 */
	param_init();

	/*
	 * If obpdebug is set, load the obpsym debugger module, now.
	 */
	if (obpdebug)
		modload(NULL, obpdebugger);

	mutex_init(&long_print_lock, "long print lock",
	    MUTEX_DEFAULT, DEFAULT_WT);

	/*
	 * check that the machine state (supersparc/mxcc) is reasonable
	 */
	check_options(1);


#if !(defined(SAS) || defined(MPSAS))

	/*
	 * If debugger is in memory, note the pages it stole from physmem.
	 * XXX: Should this happen with V2 Proms?  I guess it would be
	 * set to zero in this case?
	 */
	if (boothowto & RB_DEBUG)
		dbug_mem = *dvec->dv_pages;
	else
		dbug_mem = 0;

#endif /* !(SAS || MPSAS) */

	/*
	 * maxmem is the amount of physical memory we're playing with.
	 */
	maxmem = physmem;

	/*
	 * Calculate how many page tables we will have.
	 * The algorithm is to have enough ptes to map all
	 * of memory 16 times over, with a ceiling of MAX_PTBLS.
	 */

	if (npts == 0) {
		npts = MIN(16 * (maxmem / NL3PTEPERPT), MAX_PTBLS);
	}

	/*
	 * Calculate the number of l1 page tables we want.
	 * Use 2% if mem, but not more than nproc+1.
	 */
	if (nl1pts == 0) {
		nl1pts = maxmem / btop(0x10000);
		nl1pts = MIN(nl1pts, v.v_proc + 1);
	}

#ifdef sun4m

	/*
	 * At this point, nctxs should be the max the hw allows.
	 * Lower it if it is greater than nproc+1.
	 * Also calculate the alignment of the context table.
	 * For viking, this is the size of the context table,
	 * but not less than 4k.
	 * For ross it's 16k.
	 */
	if (nctxs > v.v_proc + 1) {
		nctxs = v.v_proc + 1;
		while (nctxs & (nctxs - 1))
			nctxs = (nctxs | (nctxs - 1)) + 1;
	}
	if (viking)
		ctxalign = MAX(16384, sizeof (struct ptp) * nctxs);
	else if (tsunami)
		ctxalign = MMU_PAGESIZE;
	else
		ctxalign = 16384;

	/*
	 * NOTE:  Context table has to be aligned at
	 * its size boundary which differs for different modules.
	 *
	 * XXX -- Because we no longer have 1-1 physical to virtual mappings,
	 * we have to allocate twice as much memory here to meet the
	 * alignment requirements of page tables.
	 *
	 * XXX	Huh?  boot lets you ask the PROM to allocate aligned memory
	 *	Seems like you should be using BOP_ALLOC here ..
	 */

	/*
	 * XXX For Viking w/o E-$, we must not make any cached access to
	 * any srmmu tables. So we are careful not to use kmem_zalloc here.
	 * In fact, we should really pac_flush all the physical memory
	 * allocated to srmmu tables before we start use it.
	 *
	 * FIXME: kmem_alloc doesn't guarantee page alignment.
	 */
	nsrmmus = v.v_proc + 1;
	srmmu_tbl_size =
		(nctxs * sizeof (struct ptp) + ctxalign) +
		(nl1pts * sizeof (struct pte) * NL1PTEPERPT) +
		(npts * sizeof (struct pte) * NL3PTEPERPT);
	if ((va = (caddr_t)kmem_zalloc(srmmu_tbl_size, KM_NOSLEEP)) == NULL)
		prom_panic("Cannot allocate memory for srmmu tables");
	ASSERT(PAGOFF(va) == 0);
	srmmu_tbl_begin = va;

	/*
	 * Setup context table.
	 * Note that the table must be physically aligned.
	 */
	if ((tmp_pa = va_to_pa((u_int)va)) == -1)
		prom_panic("Invalid physical address for context table");
	contexts = (struct ptp *)
		((u_int)va + (roundup(tmp_pa, ctxalign) - tmp_pa));
	econtexts = contexts + nctxs;

	/*
	 * Setup l1 page tables.
	 * Give the first one to the kernel.
	 */
	va = (caddr_t) roundup((u_int)econtexts, sizeof (struct l1pt));
	kl1pt = (struct l1pt *)va;
	if ((l1pts_addr = va_to_pa((u_int)va)) == -1)
		prom_panic("Invalid physical address for level 1 tables");
	l1pts = (struct l1pt *)va;
	el1pts = l1pts + nl1pts;

#else sun4m

	nsrmmus = v.v_proc + 1;
	align = sizeof (struct pte) * NL1PTEPERPT;
	srmmu_tbl_size =
		align +
		(nl1pts * sizeof (struct pte) * NL1PTEPERPT) +
		(npts * sizeof (struct pte) * NL3PTEPERPT);
	if ((va = (caddr_t)kmem_zalloc(srmmu_tbl_size, KM_NOSLEEP)) == NULL)
		prom_panic("Cannot allocate memory for srmmu tables");

	map_ctxtbl();		/* sets contexts and econtexts */

	/*
	 * align tables
	 * Note: tmp_pa is 64 bits, but the kernel doesn't have "udiv64"
	 * so the roundup macro can't be used.  Since we're only trying
	 * to align something we can stick tmp_pa into utmp_pa, a u_int,
	 * and drop the upper four bits.  We really only need the bottom
	 * 10 bits to do the alignment calculation (with align == 1024).
	 */
	if ((tmp_pa = va_to_pa((u_int)va)) == -1)
		prom_panic("Invalid physical address for srmmu tables");
	utmp_pa = tmp_pa;
	va = (caddr_t) ((u_int)va + (u_int)(roundup(utmp_pa, align) - utmp_pa));

	/*
	 * Setup l1 page tables.
	 * Give the first one to the kernel.
	 */
	kl1pt = (struct l1pt *)va;
	l1pts = (struct l1pt *)va;
	el1pts = l1pts + nl1pts;
#endif sun4m

	/*
	 * Allocate the pte array.
	 * Note that level 2 and 3 page tables need to be on
	 * a 256 byte boundary.
	 */
	va = (caddr_t) roundup((u_int)el1pts, sizeof (struct l2pt));
	if ((pts_addr = va_to_pa((u_int)va)) == -1)
		prom_panic("Invalid physical address for level 3 tables");
	ptes = (struct pte *)va;
	eptes = ptes + (npts * NL3PTEPERPT);

	/*
	 * Allocation of SRMMU HAT data structures used to be done here,
	 * but is now done in hat_srmmu.c (srmmu_allocdata).
	 */

#ifdef sun4m
	/*
	 * XXX -- Because we can't guarantee 1-1 physical to virtual mappings,
	 * we have to allocate twice as much memory here to meet the
	 * alignment requirements of page tables.
	 *
	 * XXX	Huh?  boot lets you ask the PROM to allocate aligned memory
	 *	Seems like you should be using BOP_ALLOC here ..
	 *
	 * Similar to the srmmu tables, we must not make any cached
	 * access to the iommu table.
	 */
	if (iom) {
		if ((va = (caddr_t)
		    kmem_alloc(2 * sizeof (struct iommu_pte) * IOMMU_N_PTES,
		    KM_NOSLEEP)) == NULL) {
			prom_panic("Cannot allocate memory for iommu_pte_t");
		}
		ASSERT(PAGOFF(va) == 0);
		if ((tmp_pa = va_to_pa((u_int)va)) == -1)
			prom_panic("Invalid physical address for iommu table");
		phys_iopte = (iommu_pte_t *)roundup(tmp_pa,
		    sizeof (struct iommu_pte) * IOMMU_N_PTES);
		ioptes = (iommu_pte_t *)((u_int)va +
		    ((u_int)phys_iopte - tmp_pa));
		eioptes = ioptes + IOMMU_N_PTES;

		if ((dvmamap = (struct map *)
		    kmem_zalloc(sizeof (struct map) * SBUSMAP_FRAG,
		    KM_NOSLEEP)) == NULL) {
			prom_panic("Can't allocate memory for sbusmap structs");
		}

		/*
		 * We need this map to reserve a piece of vaddr in kas.
		 * This map is NOT backed up memory at this time. The
		 * actually memory is mapped at kncalloc() time. The
		 * reason we don't use kernelmap is that would mess up
		 * kernelmap with non-cache mappings on other machines
		 * (e.g. sun4m.).
		 */
		if ((kncmap = (struct map *)
		    kmem_zalloc(sizeof (struct map) * KNCMAP_FRAG,
		    KM_NOSLEEP)) == NULL) {
			prom_panic("Cannot allocate memory for kncmap structs");
		}
	}
#else sun4m
	/*
	 * We need this map to reserve a piece of vaddr in kas.
	 * This map is NOT backed up memory at this time. The
	 * actually memory is mapped at kncalloc() time. The
	 * reason we don't use kernelmap is that would mess up
	 * kernelmap with non-cache mappings on other machines
	 * (e.g. sun4m.).
	 */
	if ((kncmap = (struct map *)
	    kmem_zalloc(sizeof (struct map) * KNCMAP_FRAG,
	    KM_NOSLEEP)) == NULL) {
		prom_panic("Cannot allocate memory for kncmap structs");
	}
#endif sun4m

	/*
	 * Initialize the hat layer.
	 */
	hat_init();

	/*
	 * For the purpose of setting up the kernel's page tables, which
	 * is done in hat_kern_setup(), we have to determine the size of
	 * the segkp segment, even though it hasn't been created yet.
	 * Later on seg_alloc() will creat the segkp segment starting at
	 * econtig.
	 *
	 * XXX - Check if eecontig is page aligned.
	 */
	eecontig = (caddr_t)((u_int)econtig +
	    (nsegkp * (DEFAULTSTKSZ + ptob(1))) + kobj_map_space_len +
		    ksyms_image_size);

	/* Load kmem acct'ing if requested */
	if (kmacctboot) {
		kmacctboot = 0;
		kmacctflag = 0;
		if (modload("drv", "kmac") != -1)
			kmacctflag = 1;
	}

	if (modloadonly("fs", "specfs") == -1)
		halt("Can't load specfs");

	if (modloadonly("misc", "swapgeneric") == -1)
		halt("Can't load swapgeneric");

	dispinit(NULL);

	/*
	 * Initialize the instance number data base--this must be done
	 * after mod_setup and before the bootops are given up
	 */

	e_ddi_instance_init();

	/*
	 * Lets take this opportunity to load the the root device.
	 */
	impl_create_root_class();
	if (loadrootmodules() != 0)
		debug_enter("Can't load the root filesystem");

	/*
	 * Call back into boot and release boots resources.
	 */
	BOP_QUIESCE_IO(bootops);

	/*
	 * Copy physinstalled list into kernel space.
	 */
	for (bootlistp = bootops->boot_mem->physinstalled,
	    previous = current,
	    phys_install = current;
	    bootlistp; bootlistp = (struct memlist *)bootlistp->next) {

		current->address = (u_int)bootlistp->address;
		current->size = bootlistp->size;
		current->next = (struct memlist *)0;
		if (previous == current) {
			current->prev = (struct memlist *)0;
			current++;
		} else {
			current->prev = previous;
			previous->next = current;
			current++; previous++;
		}
	}

	/*
	 * Virtual available next.
	 */
	for (bootlistp = bootops->boot_mem->virtavail,
	    previous = current,
	    virt_avail = current;
	    bootlistp; bootlistp = (struct memlist *)bootlistp->next) {

		current->address = (u_int)bootlistp->address;
		current->size = bootlistp->size;
		current->next = (struct memlist *)0;
		if (previous == current) {
			current->prev = (struct memlist *)0;
			current++;
		} else {
			current->prev = previous;
			previous->next = current;
			current++; previous++;
		}
	}

	/*
	 * Last chance to ask our booter questions ..
	 */
	(void) BOP_GETPROP(bootops, "debugger-start", (caddr_t)&segkp_limit);

	/*
	 * We're done with boot.  Just after this point in time, boot
	 * gets unmapped, so we can no longer rely on its services.
	 * Zero the bootops to indicate this fact.
	 */
	bootops = (struct bootops *)NULL;

	/*
	 * Copy in prom's level 1, level 2, and level 3 page tables,
	 * set up extra level 2 and level 3 page tables for the kernel,
	 * and switch to the kernel's context.
	 */
	hat_kern_setup();

	/*
	 * Initialize VM system, and map kernel address space.
	 */
	kvm_init();

	/*
	 * Using the pte update algorithm that invalidates is fatal
	 * during kvm_init because it temporarily unmaps the code
	 * and data used in the algorithm.  To prevent that we don't
	 * allow the invalidate algorithm until after kvm_init.  Note
	 * the kernel is only running on one cpu during kvm_init so
	 * it is ok to use a simpler pte update that doesn't invalidate.
	 */
	srmmu_use_inv = 1;

#ifdef sun4m	/* XXX implement the tbr optimization later */
	/*
	 * Set the virtual addresses used for the tbr's of cpu's 1-3
	 * also setup the rw translation to point at scb.
	 */
	mmu_getpte(&scb, &tpte);
	mutex_enter(&hat_mutex);
	/*
	 * Note that cache coherency only applies when doing
	 * writes and that scb is only written by write_scb_int(),
	 * which perform cache flushes to ensure cache coherency
	 * therefore it is safe to use mmu_setpte() which
	 * bypasses cache coherency to make these mappings cacheable.
	 */
	tpte.Cacheable = 1;
	mmu_setpte(V_TBR_ADDR_CPU1, tpte);
	mmu_setpte(V_TBR_ADDR_CPU2, tpte);
	mmu_setpte(V_TBR_ADDR_CPU3, tpte);
	tpte.AccessPermissions = MMU_STD_SRWX;
	mmu_setpte(V_TBR_WR_ADDR, tpte);
	mutex_exit(&hat_mutex);

	/*
	 * Set a flag to tell write_scb_int() that it can access V_TBR_WR_ADDR.
	 */
	tbr_wr_addr_inited = 1;

#endif sun4m

	/*
	 * Setup a map for translating kernel virtual addresses;
	 * used by dump and libkvm.
	 */
	setup_kvpm();

	start_mon_clock();
	(void) splzs();			/* allow hi clock ints but not zs */

	/*
	 * XXX	*hopefully* all these ENABLED messages are going to get
	 *	totally cleaned away eventually ..
	 */

#ifdef sun4m
	cache_mode = (char *)0;
	if (cache & CACHE_VAC) {
		if (use_cache) {
			/*
			 * XXX	A note for sun4m VAC machines:
			 *
			 * When we were loaded by boot (who used prom_alloc())
			 * we came in on non-cached pages.  We should probably
			 * do something about turning the cacheable bit on,
			 * before we start loading modules etc. since we do a
			 * fair amount of work before we get to kvm_init() ..
			 */
			vac_init();
			turn_cache_on(getprocessorid());
			shm_alignment = vac_size;
			vac_mask = MMU_PAGEMASK & (shm_alignment - 1);
			if (cache_mode && cache_mode[0])
				cmn_err(CE_CONT, "?vac: enabled in %s mode\n",
				    cache_mode);
			else
				cmn_err(CE_CONT, "?vac: enabled\n");
		} else {
			vac = 0;		/* indicate cache is off */
			cache &= CACHE_IOCOHERENT;
			shm_alignment = PAGESIZE;
			printf("VAC DISABLED\n");
		}
	} else if (cache & CACHE_PAC) {
		if (use_cache) {
			pac_init();
			turn_cache_on(getprocessorid());
			if (cache_mode && cache_mode[0])
				cmn_err(CE_CONT, "?pac: enabled - %s\n",
				    cache_mode);
			else
				cmn_err(CE_CONT, "?pac: enabled\n");
			if (use_mix)
				bpt_reg(MBAR_MIX, 0);
			else
				bpt_reg(0, MBAR_MIX); /* Disable superscalar */
		} else {
			vac = 0;		/* indicate cache is off */
			cache &= CACHE_IOCOHERENT;	/* keep flag for ddi */
			if (cache_mode && cache_mode[0])
				cmn_err(CE_CONT, "%s PAC DISABLED\n",
					cache_mode);
			else
				cmn_err(CE_CONT, "PAC DISABLED\n");
		}
	}
	if (viking) {
		if (use_ic)
			cmn_err(CE_CONT, "?\tInstruction Cache ENABLED\n");
		else
			cmn_err(CE_CONT, "\tInstruction Cache DISABLED\n");
		if (use_dc)
			cmn_err(CE_CONT, "?\tData Cache ENABLED\n");
		else
			cmn_err(CE_CONT, "\tData Cache DISABLED\n");
		if (use_store_buffer)
			cmn_err(CE_CONT, "?\tStore Buffer ENABLED\n");
		else
			cmn_err(CE_CONT, "\tStore Buffer DISABLED\n");
		if (use_mix)
			cmn_err(CE_CONT, "?\tSuperscalar ENABLED\n");
		else
			cmn_err(CE_CONT, "\tSuperscalar DISABLED\n");
		if (use_vik_prefetch)
			cmn_err(CE_CONT, "?\tViking Data Prefetcher ENABLED\n");
		else
			cmn_err(CE_CONT, "\tViking Data Prefetcher DISABLED\n");
	}
	if (mxcc) {
		if (use_ec) {
			if (use_table_walk)
				cmn_err(CE_CONT,
					"?\tTable Walk Cacheable ENABLED\n");
			else
				cmn_err(CE_CONT,
					"\tTable Walk Cacheable DISABLED\n");
			cmn_err(CE_CONT, "?\tExternal Cache ENABLED\n");
		}
		else
			cmn_err(CE_CONT, "\tExternal Cache DISABLED\n");
		if (use_mxcc_prefetch)
			cmn_err(CE_CONT, "?\tMXCC Prefetch ENABLED\n");
		else
			cmn_err(CE_CONT, "\tMXCC Prefetch DISABLED\n");
		if (use_multiple_cmds)
			cmn_err(CE_CONT, "?\tMultiple Command ENABLED\n");
		else
			cmn_err(CE_CONT, "\tMultiple Command DISABLED\n");
	}

#ifdef IOC
	if (ioc) {
		if (use_ioc) {
			ioc_init();
			iocache_on();
			iocenable = 1;
		} else {
			iocenable = 0;
			ioc = 0;
		}
	}
#endif IOC
#endif sun4m

	/*
	 * Allocate a vm slot for the dev mem driver.
	 * XXX - this should be done differently, see ppcopy.
	 */
	i = rmalloc(kernelmap, 1);
	mm_map = (caddr_t)kmxtob(i);

	/*
	 * Miscellaneous asynchronous fault initialization.
	 */
	for (i = 0; i < NCPU; i++) {
#ifdef	MP
		aflt_sync[i] = 0;
#endif	MP
		a_head[i] = MAX_AFLTS - 1;
		a_tail[i] = MAX_AFLTS - 1;
	}

	/*
	 * Why is this here?
	 */
	if (nrnode == 0)
		nrnode = ncsize << 1;

	if ((ncache = (struct ncache*)kmem_zalloc(sizeof (struct ncache) *
	    ncsize, KM_NOSLEEP)) == NULL)
		prom_panic("Cannot allocate memory for ncache structs");

	/*
	 * If the following is true, someone has patched
	 * phsymem to be less than the number of pages that
	 * the system actually has.  Remove pages until system
	 * memory is limited to the requested amount.  Since we
	 * have allocated page structures for all pages, we
	 * correct the amount of memory we want to remove
	 * by the size of the memory used to hold page structures
	 * for the non-used pages.
	 */
	if (physmem < npages) {
		u_int diff, off;
		struct page *pp;

		cmn_err(CE_WARN, "limiting physmem to %d pages", physmem);

		off = 0;
		diff = npages - physmem;
		diff -= mmu_btopr(diff * sizeof (struct page));
		while (diff--) {
			pp = page_create(&unused_pages_vp, off,
				MMU_PAGESIZE, PG_WAIT | PG_EXCL);
			if (pp == NULL)
				cmn_err(CE_PANIC, "limited physmem too much!");
			page_io_unlock(pp);
			availrmem--;
			off += MMU_PAGESIZE;
		}
	}

#ifdef sun4m
#ifdef	DEBUG
	/*
	 * Print some pointless facts and figures about the modules.
	 * XXX	Do we really need this?
	 */
	{
		register dnode_t node;
		auto dnode_t sp[OBP_STACKDEPTH];
		pstack_t *stk;
		auto char module_name[80], *mn;	/* total guess */
		int mid, len;
		int a = 0;

		stk = prom_stack_init(sp, OBP_STACKDEPTH);
		node = (dnode_t)0;
		do {
			node = prom_nextnode(node);
			node = prom_findnode_bydevtype(node, "cpu", stk);
			if (node == OBP_BADNODE || node == OBP_NONODE)
				break;

			len = prom_getproplen(node, OBP_NAME);
			if (len > 0 && len < sizeof (module_name)) {
				mn = module_name;
				(void) prom_getprop(node, OBP_NAME, mn);
			} else
				mn = "unknown";
			cmn_err(CE_CONT, "?mod%d = %s (MBus id =", a, mn);

			if (prom_getproplen(node, "mid") == sizeof (int)) {
				prom_getprop(node, "mid", (caddr_t)&mid);
				cmn_err(CE_CONT, "? %d)\n", mid);
			} else
				cmn_err(CE_CONT, "? unknown)\n");
			a++;
		} while (node != OBP_NONODE);
		prom_stack_fini(stk);
	}
#endif	/* DEBUG */
#endif sun4m

	/*
	 * When printing memory, show the total as physmem less
	 * that stolen by a debugger.
	 */
	cmn_err(CE_CONT, "?mem = %dK (0x%x)\n",
		(calc_memsize() - mmu_ptob(dbug_mem)) >> 10,
		(calc_memsize() - mmu_ptob(dbug_mem)));

	/*
	 * unixsize doesn't include any modules, kmem_alloc'd memory,
	 * it is everything the kernel knows about that is not backed
	 * by page structures.
	 */
	unixsize = btoc(econtig - KERNELBASE);

	/*
	 * Clear allocated space, and make r/w entries
	 * for the space in the kernel map.
	 */
	if (unixsize >= physmem - 8*UPAGES) {
		cmn_err(CE_CONT, "unixsize = %x   physmem = %x\n",
			unixsize, physmem);
		halt("no memory");
	}

	/* this map is in "pages" */
	mapinit(kncmap, (long) KNCMAP_SIZE,
		(u_long) KNCMAP_BASE, "knc space", KNCMAP_FRAG);

	/*
	 * cmn_err doesn't do long long's and %u is treated
	 * just like %d, so we do this hack to get decimals
	 * > 2G printed.  Of course this will all break when
	 * we have > 4G, but that bridge is uncrossed.
	 */
	avmem = ctob((u_int)freemem);
	if (avmem >= 0x80000000)
		cmn_err(CE_CONT, "?avail mem = %d%d\n", avmem /
		    (1000 * 1000 * 1000), avmem % (1000 * 1000 * 1000));
	else
		cmn_err(CE_CONT, "?avail mem = %d\n", avmem);

	/*
	 * Initialize the segkp segment type.  We position it
	 * after the configured tables and buffers (whose end
	 * is given by econtig) and before Sysbase.
	 */

	/* XXX - cache alignment? */
	va = econtig;
	i = (nsegkp * (DEFAULTSTKSZ + ptob(1))) + kobj_map_space_len +
		ksyms_image_size;
	if (segkp_limit == 0)
		segkp_limit = (u_int)V_WKBASE_ADDR;
	if ((va + i) > (caddr_t)segkp_limit)
	    cmn_err(CE_PANIC,
		"startup: insufficient virtual address space for segkp");

	rw_enter(&kas.a_lock, RW_WRITER);
	segkp = seg_alloc(&kas, va, i);
	if (segkp == NULL)
		cmn_err(CE_PANIC, "startup: cannot allocate segkp");
	if (segkp_create(segkp, nsegkp) != 0)
		cmn_err(CE_PANIC, "startup: segkp_create failed");
	rw_exit(&kas.a_lock);

	/*
	 * Now create generic mapping segment.  This mapping
	 * goes SEGMAPSIZE beyond Syslimit.  But if the total
	 * virtual address is greater than the amount of free
	 * memory that is available, then we trim back the
	 * segment size to that amount
	 */
#ifdef sun4m
	va += i;
#else sun4m
	va = Syslimit;
#endif sun4m
	i = SEGMAPSIZE;
	if (i > mmu_ptob(freemem))
		i = mmu_ptob(freemem);
	rw_enter(&kas.a_lock, RW_WRITER);
	segkmap = seg_alloc(&kas, va, i);
	if (segkmap == NULL)
		cmn_err(CE_PANIC, "cannot allocate segkmap");
	a.prot = PROT_READ | PROT_WRITE;

	if (segmap_create(segkmap, (caddr_t)&a) != 0)
		panic("segmap_create segkmap");
	rw_exit(&kas.a_lock);

	/*
	 * DO NOT MOVE THIS BEFORE mod_setup() is called since
	 * _db_install() is in a loadable module that will be
	 * loaded on demand.
	 */
	{ extern int gdbon; if (gdbon) _db_install(); }

	/*
	 * Perform tasks that get done after most of the VM
	 * initialization has been done but before the clock
	 * and other devices get started.
	 */
	kern_setup1();

	/*
	 * Garbage collect any kmem-freed memory that really came from
	 * boot but was allocated before kvseg was initialized, and send
	 * it back into segkmem.
	 */
	kmem_gc();

	/*
	 * If enabled, initialize lock tracing.
	 */
	locktrace = tltv;
	mt_trace_init();

	/*
	 * Configure the root devinfo node.
	 */
	configure();		/* set up devices */

	init_intr_threads(CPU);

	init_soft_stuffs();		/* bletch */
	system_tod = mapin_tod(CPU->cpu_id);
}

post_startup()
{
	void bc_init(void);

	/*
	 * Block Copy init
	 */
	bc_init();

	/*
	 * Memory Error handling init
	 */
	memerr_init();

	/*
	 * load, start, & attach additional cpu's.
	 */
	ddi_install_driver("cpu");

	/*
	 * Perform forceloading tasks for /etc/system.
	 */
	mod_sysctl(SYS_FORCELOAD, NULL);

	/*
	 * ON4.0: Force /proc module in until clock interrupt handle fixed
	 * ON4.0: This must be fixed or restated in /etc/systems.
	 */
	modload("fs", "procfs");

	maxmem = freemem;

	(void) spl0();		/* allow interrupts */
}

#ifdef PGINPROF
/*
 * Return the difference (in microseconds)
 * between the current time and a previous
 * time as represented by the arguments.
 */
vmtime(otime, olbolt)
	register int otime, olbolt;
{

	return (((time-otime)*HZ + lbolt-olbolt)*(1000000/HZ));
}
#endif PGINPROF


/*
 * Panic is called on unresolvable fatal errors.
 * It prints "panic: mesg", and then reboots.
 * If we are called twice, then we avoid trying to
 * sync the disks as this often leads to recursive panics.
 */
void	do_panic();

int panic_timeout = 0;

/*
 * In case console is off, panicstr contains argument
 * to last call to panic.
 */
char	*panicstr = 0;
int panic_opt = RB_DUMP | RB_AUTOBOOT;
static va_list panicargs;

/*
 * This is the state of the world before the file systems are sync'd
 * and system state is dumped.  Should be put in panic data structure.
 */
label_t	panic_regs;		/* adb looks at these */
kthread_id_t panic_thread;
kthread_id_t panic_clock_thread;
struct cpu panic_cpu;
kmutex_t paniclock;

kthread_id_t panic_thread2;

/*
 * The panic functionality has been separated into 2 parts to avoid
 * unecessary double panics. For example, in trap, we often took a
 * recursive mutex panic because we needed a lock that was needed to
 * print out the register windows
 */

void
panic(char *fmt, ...)
{
	void do_panic(char *, va_list);
	va_list adx;

	va_start(adx, fmt);
	do_panic(fmt, adx);
	va_end(adx);
}

void
do_panic(char *fmt, va_list adx)
{
	extern void complete_panic();
	extern int setup_panic();

	if (setup_panic(fmt, adx) == 0)
		complete_panic(fmt, adx);

#ifdef	DEBUG
	if (!nopanicdebug)
		prom_enter_mon();
#endif	DEBUG
	mdboot(A_REBOOT, AD_BOOT, NULL);
}

int
setup_panic(char *fmt, va_list adx)
{
	extern void prf(char *, va_list, vnode_t*, int);
	extern int conslogging;
	extern int locktrace;
	int s;
	kthread_id_t tp;
	u_int pc;
	extern void prom_enter_mon();
#ifdef sun4m
	extern void vac_flushall();
	extern u_int cpu_nodeid[];
#endif sun4m
	extern void stop_other_cpus();
#ifdef sun4m
	extern int flushes_require_xcalls;
#endif sun4m
	int i;
	extern struct cpu cpu0;

#ifndef LOCKNEST
	noprintf = 1;   /* turn printfs off */
#ifdef NOT_USED
	s = splzs();
#endif NOT_USED

	/*
	 * Allow only threads on panicking cpu to blow through locks.
	 * Use counter to avoid endless looping if code should panic
	 * before panicstr is set.
	 */
	mutex_enter(&paniclock);
	if (panicstr) {
		/*
		 * why overwrite the original panic string?
		 */
#ifdef NOT_USED
		panicstr = fmt;
		panicargs = adx;
		(void) splx(s);
#endif NOT_USED
		/*
		 * flush/save this new panic thread state as much as
		 * we can but core dump may have dumped memory
		 * involved here then it still won't show the
		 * correct trace on adb. We try anyway.
		 */
		panic_thread2 = curthread;
		flush_windows();
		return (0);
	}
	conslogging = 0;
	locktrace = 0;
	panic_cpu = *curthread->t_cpu;
	panicstr = fmt;
	panicargs = adx;
	/*
	 * Insure that neither we are not preempted or swapped out
	 * while setting up the panic state. Should we holding
	 * schedlock ????
	 */
	curthread->t_affinity = CPUSET(CPU->cpu_id);
	curthread->t_swap++;
	curthread->t_preempt++;
	panic_thread = curthread;

	/*
	 * Order is important here. We need the cross-call to flush
	 * the caches. Once the QUIESCED bit is set, then all interrupts
	 * below level 9 are taken on the panic cpu. clock_thread is the
	 * exception.
	 */
	flush_windows();

#ifdef MP
#ifdef sun4m
	vac_flushall();
	xc_capture_cpus(CPUSET_ALL_BUT(panic_cpu.cpu_id));
	for (i = 0; i < NCPU; i++) {
		if (i != panic_cpu.cpu_id && cpu_nodeid[i] != -1 &&
		    cpu[i] != NULL &&
		    (cpu[i]->cpu_flags & CPU_EXISTS)) {
			cpu[i]->cpu_flags &= ~CPU_READY;
			cpu[i]->cpu_flags |= CPU_QUIESCED;
		}
	}
#else sun4m
	/*
	 * XXX for 4d, stop_other_cpus() actually means
	 * quience_other_cpus(). This is very much different
	 * from 4m.
	 */
	stop_other_cpus();
#endif sun4m
#endif MP

#ifdef sun4m
	/*
	 * For 4d, the other cpus will idling in kernel (hopefully)
	 * at this point. They should still be able to take interrupts.
	 */

	set_intmask(IR_ENA_INT, 1);	/* disable interrupts */
	set_itr_bycpu(panic_cpu.cpu_id);
	if (clock_thread)
		clock_thread->t_affinity = CPUSET(panic_cpu.cpu_id);
	set_intmask(IR_ENA_INT, 0);	/* enable interrupts */
	stop_other_cpus();
#endif sun4m


	/*
	 * Pass this point if the clockthread thread runnable but
	 * not ON_PROC then it will take interrupts on panic_cpu.
	 * Otherwise we create new clock thread to take interrupts
	 * on panic_cpu
	 */
	if (clock_thread &&
	    (clock_thread->t_state == TS_SLEEP || clock_thread->t_lock)) {
		if (cpu0.cpu_intr_thread) {
			tp = cpu0.cpu_intr_thread;
			cpu0.cpu_intr_thread = tp->t_link;
			tp->t_pri = clock_thread->t_pri;
			tp->t_cpu = &cpu0;
			cpu0.cpu_intr_stack = tp->t_stk -= SA(MINFRAME);
			panic_clock_thread = clock_thread;
			clock_thread = tp;
		} else {
			return (-1);
		}
	}

	/*
	 * If on interrupt stack, allocate new interrupt thread
	 * stack
	 */
	if (CPU->cpu_on_intr) {
		if (CPU->cpu_intr_thread) {
			tp = CPU->cpu_intr_thread;
			CPU->cpu_intr_thread = tp->t_link;
			CPU->cpu_intr_stack = tp->t_stk -= SA(MINFRAME);
			CPU->cpu_on_intr = 0;
		} else {
			return (-1);
		}
	}
	if (curthread->t_cred == NULL)
		curthread->t_cred = kcred;

#ifdef NOT_USED
	(void) splx(s);
#endif NOT_USED
	return (0);
#endif  LOCKNEST
}

void
complete_panic(char *fmt, va_list adx)
{
	static int in_sync = 0;
	static int in_dumpsys = 0;
	extern void prf(char *, va_list, vnode_t*, int);
	static int dump_cpu;

#ifdef NOT_USED
	int s;

	s = splzs();
	noprintf = 0;   /* turn printfs on */
#endif NOT_USED

	if (curthread->t_cred == NULL)
		curthread->t_cred = kcred;

	printf("panic[cpu%d]/thread=0x%x: ", CPU->cpu_id, curthread);
	prf(fmt, adx, (vnode_t *)NULL, PRW_CONS | PRW_BUF);
	printf("\n");

#ifdef NOT_USED
#ifdef DEBUG
	if (((boothowto & RB_DEBUG) || obpdebug) && (nopanicdebug == 0))
#else DEBUG
	/*
	 * we only stops when kernel is built with DEBUG on.
	 */
	if (((boothowto & RB_DEBUG)) && (nopanicdebug == 0))
#endif DEBUG
		debug_enter((char *)NULL);
#endif NOT_USED

	setjmp(&curthread->t_pcb);	/* save stack ptr for dump */
	if (curthread == panic_thread)
		panic_regs = panic_thread->t_pcb;

	if (bfreelist.b_forw && !in_sync) {
		extern void vfs_syncall();

		in_sync = 1;
		panic_timeout = PANIC_TIMEOUT;
		vfs_syncall();
	}

	if (!in_dumpsys) {
		extern void dumpsys();

		dump_cpu = CPU->cpu_id;
		in_dumpsys = 1;
		panic_timeout = PANIC_TIMEOUT * 10; /* FIX THIS, HH (* 10) */
		dumpsys();
		in_dumpsys = 2;
	}

	/*
	 * FIXME: a workaround (aka hack) to avoid that core dump
	 *	get aborted by panic in a interrupt thread.
	 */
	if (in_dumpsys == 1) {
		if (CPU-> cpu_id == dump_cpu) {
			printf("Dump Aborted.\n");
			prom_enter_mon();
		} else {
			printf("New intr panic caught.\n");
			for (;;);
		}
	}

#ifdef NOT_USED
	(void) splx(s);
#endif NOT_USED
}

#ifdef DEBUG
u_int xxcpu0high;
u_int xxcpu0cnt;
kthread_id_t xxcpu0thread;
#endif DEBUG

/*
 * Allow interrupt threads to run only don't allow them to nest
 * save the current interrupt count
 */
void
panic_hook()
{
	int s;

	u_int psr;

	extern struct cpu cpu0;

	if (CPU->cpu_id != panic_cpu.cpu_id &&
	    !(CPU->cpu_id == cpu0.cpu_id &&
	    (CPU->cpu_on_intr || curthread->t_flag & T_INTR_THREAD))) {
		if (CPU->cpu_id == cpu0.cpu_id) {
			psr = getpsr();
			if (psr & 0xf00) {
#ifdef DEBUG
				xxcpu0high = psr;
				xxcpu0cnt++;
				xxcpu0thread = curthread;
#endif DEBUG

				/*
				 * FIXME- to workaround a hang, we give up.
				 */
				if ((psr & 0xf00) >= 0xa00) {
					printf("ABORT: cpu0 psr=0x%x.\n", psr);
					prom_enter_mon();
				}
			}
		}

		for (;;);
	}

	if (panic_thread != curthread
		/* || CPU->cpu_on_intr > panic_cpu.cpu_on_intr */)
		return;

	s = spl0();
	(void) splx(s);
}

/*
 * Machine dependent code to reboot.
 * "mdep" is interpreted as a character pointer; if non-null, it is a pointer
 * to a string to be used as the argument string when rebooting.
 */
/*ARGSUSED*/
mdboot(int cmd, int fcn, int mdep)
{
	int s;
	char bootstrbuf[256 + 1];	/* size depends on prom version */
	char *bootstr = NULL;
	size_t len = 0;
	extern void reset_leaves(void);

	/*
	 * XXX - rconsvp is set to NULL to ensure that output messages
	 * are sent to the underlying "hardware" device using the
	 * monitor's printf routine since we are in the process of
	 * either rebooting or halting the machine.
	 */
	rconsvp = NULL;

	/*
	 * we don't call start_mon_clock() here since we need L14
	 * vector for OBP MBox to work.
	 */

#if defined(SAS) || defined(MPSAS)
	asm("t 255");
#else
	/* extreme priority; allow clock interrupts to monitor at level 14 */
	s = spl6();
	reset_leaves(); 		/* try and reset leaf devices */
	if (fcn == AD_HALT) {
		halt((char *)NULL);
		fcn &= ~RB_HALT;
		/* MAYBE REACHED */
	} else {
		if ((caddr_t)mdep != NULL) {
			if (copyinstr((caddr_t)mdep, bootstrbuf, 256,
					&len) == 0) {
				bootstrbuf[len] = 0;
				bootstr = bootstrbuf;
			}
		}

		if (bootstr == NULL) {
			switch (fcn) {

			case AD_BOOT:
				bootstr = "";
				break;

			case AD_IBOOT:
				bootstr = "-a";
				break;

			case AD_SBOOT:
				bootstr = "-s";
				break;

			case AD_SIBOOT:
				bootstr = "-sa";
				break;
			default:
				cmn_err(CE_WARN,
					"mdboot: invalid function %d\n", fcn);
				bootstr = "";
				break;
			}
		}
		prom_printf("rebooting...\n");
		prom_reboot(bootstr);
		/*NOTREACHED*/
	}
	(void) splx(s);
#endif /* SAS */
}

/*
 * Request a soft interrupt.
 * Processsing is done at the next softintr interrupt which is
 * interrupt level one. If the processor's interrupt level
 * is at its lowest (PIL == 0) then softclock() is called
 * directly (makes sense).
 */

timepoke()
{
	extern int rt_timein();

	softcall(rt_timein, (caddr_t)0);
}

#ifndef SAS
/*
 * Machine-dependent part of dump header initialization;
 * mark the static pages used by the kernel.
 */
/* ARGSUSED */
dumphdr_machinit(dp)
	struct dumphdr	*dp;
{
	u_int	lomem;
	u_int	lophys;
	u_int	i;
	struct memlist	*pmem;

	/*
	 * We mark all the pages below the first page (other than page 0)
	 * covered by a page structure.
	 *
	 * XXX - Fix this comment
	 * This gets us the message buffer and the kernel (text, data, bss),
	 * including the interrupt stack and proc[0]'s u area.
	 * (We also get page zero, which we may not need, but one page
	 * extra is no big deal.)
	 */
	pmem = bootops->boot_mem->physavail;
	lophys = mmu_btop(pmem->address);
	lomem = memsegs->pages_base;
	for (i = lophys; i < lomem; i++)
		dump_addpage(i);
}

/*
 * Machine-dependent portion of dump-checking;
 * verify that a physical address is valid.
 */
int
dump_checksetbit_machdep(addr)
	u_int	addr;
{
	struct memlist	*pmem;

	for (pmem = phys_install; pmem; pmem = pmem->next) {
		if (pmem->address <= addr &&
		    addr < (pmem->address + pmem->size))
			return (1);
	}
	return (0);
}

/*
 * Machine-dependent portion of dump-checking;
 * mark all pages for dumping.
 */
dump_allpages_machdep()
{
	u_int	i, j;
	struct memlist	*pmem;

	for (pmem = bootops->boot_mem->physavail; pmem; pmem = pmem->next) {
		i = mmu_btop(pmem->address);
		j = i + mmu_btop(pmem->size);
		for (; i < j; i++)
			dump_addpage(i);
	}
}

/*
 * Dump a page frame.
 */
int
dump_page(vp, pg, bn)
	struct vnode *vp;
	int pg;
	int bn;
{
	register caddr_t addr;
	register int err = 0;
	struct pte pte;

	addr = (caddr_t) (0 - MMU_PAGESIZE);

	*(u_int *)&pte = MMU_STD_INVALIDPTE;
	pte.EntryType = MMU_ET_PTE;
	pte.AccessPermissions = MMU_STD_SRX;
	pte.PhysicalPageNumber = pg;
	pte.Cacheable = 1;

	mmu_setpte(addr, pte);

	err = VOP_DUMP(vp, addr, bn, ctod(1));
	/* no cache flushing required */

	return (err);
}
#endif	/* SRMMU */

#ifdef	SRMMU
/*
 * XXX This is grotty, but for historical reasons, xxdump() routines
 * XXX (called by spec_dump) expect to be called with an object already
 * XXX in DVMA space, and break if it isn't.  This doesn't matter for
 * XXX nfs_dump, but to be general we do it for everyone.
 *
 * Dump an arbitrary kernel-space object.
 * We do this by mapping this object into DVMA space a page-worth's
 * of bytes at a time, since this object may not be on a page boundary
 * and may span multiple pages.  We must be careful because the object
 * (or trailing portion thereof) may not span a page boundary and the
 * next virtual address may map to i/o space, which could cause
 * heartache.
 * We assume that dvmasize is at least two pages.
 */
int
dump_kaddr(vp, kaddr, bn, count)
	struct vnode *vp;
	caddr_t kaddr;
	int bn;
	int count;
{
	register caddr_t addr;
	register int err = 0;
	register int offset;
	register int pfn0, pfn1;
	struct pte tpte, ptea[2];

	offset = (u_int)kaddr & MMU_PAGEOFFSET;
	addr = (caddr_t) (0 - 2 * MMU_PAGESIZE);

	*(u_int *)&ptea[0] = MMU_STD_INVALIDPTE;
	*(u_int *)&ptea[1] = MMU_STD_INVALIDPTE;
	ptea[1].EntryType = MMU_ET_PTE;
	ptea[1].AccessPermissions = MMU_STD_SRX;
	ptea[1].Cacheable = 1;	/* always memory */

	mmu_getpte(kaddr, &tpte);
	pfn1 = tpte.PhysicalPageNumber;
	ptea[1].PhysicalPageNumber = pfn1;

	while (count > 0 && !err) {
		ptea[0] = ptea[1];
		pfn0 = pfn1;

		mmu_setpte(addr, ptea[0]);
		mmu_getpte(kaddr + MMU_PAGESIZE, &tpte);

		/*
		 * XXX - bustype macro needs to be done.
		 */
		pfn1 = (tpte.EntryType &&
		    impl_bustype(tpte.PhysicalPageNumber) == BT_OBMEM) ?
		    tpte.PhysicalPageNumber : 0;

		ptea[1].PhysicalPageNumber = pfn1;

		mmu_setpte(addr + MMU_PAGESIZE, ptea[1]);

		err = VOP_DUMP(vp, addr + offset, bn, ctod(1));
		bn += ctod(1);
		count -= ctod(1);

		kaddr += MMU_PAGESIZE;
	}

	return (err);
}

#else /* SAS */
dumphdr_machinit() {}
dump_page() {}
dump_checksetbit_machdep() { return (1); }
dump_kaddr() {}
dump_allpages_machdep() {}

#endif /* !SAS */

#ifdef sun4m
#ifdef	MP
extern u_int cpu_nodeid[];

void
idle_other_cpus()
{
	int i;
	int cpuid = CPU->cpu_id;
	extern void vac_flushall();

	ASSERT(cpuid <= NCPU);

	vac_flushall();
	for (i = 0; i < NCPU; i++) {
		if (i != cpuid && cpu_nodeid[i] != -1 &&
		    cpu[i] != NULL && (cpu[i]->cpu_flags & CPU_EXISTS)) {
			prom_idlecpu(cpu_nodeid[i]);
		}
	}
}

void
resume_other_cpus()
{
	int i;
	int cpuid = CPU->cpu_id;

	ASSERT(cpuid <= NCPU);

	for (i = 0; i < NCPU; i++) {
		if (i != cpuid && cpu_nodeid[i] != -1 &&
		    cpu[i] != NULL && (cpu[i]->cpu_flags & CPU_EXISTS)) {
			prom_resumecpu(cpu_nodeid[i]);
		}
	}
}

void
stop_other_cpus()
{
	int i;
	int cpuid = CPU->cpu_id;

	ASSERT(cpuid <= NCPU);

	for (i = 0; i < NCPU; i++) {
		if (i != cpuid && cpu_nodeid[i] != -1 &&
		    cpu[i] != NULL && (cpu[i]->cpu_flags & CPU_EXISTS)) {
			prom_stopcpu(cpu_nodeid[i]);
		}
	}
}

#endif	MP
#endif sun4m

/*
 * Enter debugger.  Called when the user types L1-A or break or whenever
 * code wants to enter the debugger and possibly resume later.
 * If the debugger isn't present, enter the PROM monitor.
 */
void
debug_enter(char *msg)
{
	int s;

#ifdef	MP
	if (ncpus > 1 && panic_thread == NULL) {
		idle_other_cpus();
	}
#endif	/* MP */

	if (msg) {
		prom_printf("%s\n", msg);
	}

	s = splzs();
	if (boothowto & RB_DEBUG) {
		label_t debug_save = curthread->t_pcb;
		(void) setjmp(&curthread->t_pcb);
		{ func_t callit = (func_t)dvec; (*callit)(); }
		curthread->t_pcb = debug_save;
	} else {
		extern void prom_enter_mon();
		prom_enter_mon();
	}
	(void) splx(s);

#ifdef	MP
	if (ncpus > 1 && panic_thread == NULL) {
		resume_other_cpus();
	}
#endif	/* MP */
}

/*
 * Halt the machine and return to the monitor
 */
halt(s)
	char *s;
{
	extern void prom_exit_to_mon();

	flush_windows();
#ifdef	MP
	if (ncpus > 1) {
		stop_other_cpus();	/* send stop signal to other CPUs */
	}
#endif	MP
	if (s)
		prom_printf("(%s) \n", s);
	prom_printf("Halted\n\n");
	prom_exit_to_mon();
	/*NOTREACHED*/
}

#ifdef sun4m
/*
 * Enter monitor.  Called via cross-call from stop_cpus().
 */
int
mp_halt(msg)
	char	*msg;
{
	extern void prom_exit_to_mon();

	if (msg)
		prom_printf("%s\n", msg);
	prom_exit_to_mon();
}
#endif sun4m

#ifdef sun4m
int
impl_bustype(u_int pfn)
{
	register int bt;

	if (tsunami) {
		switch (pfn >> 16) {

		case 0:
			bt = BT_OBMEM;
			break;

		case 1:	/* "sort of" obio */
		case 7: /* really SBus slot 4 .. */
			bt = BT_OBIO;
			break;

		case 3:
		case 4:
		case 5:
		case 6:
			bt = BT_SBUS;
			break;

		default:
			bt = BT_UNKNOWN;
			break;
		}
	} else {
		switch (PTE_BUSTYPE(pfn)) {

		case 0:
			if (impl_mem == MC_MMC)
				bt = BT_OBMEM;
			else if (impl_mem == MC_EMC) {
				if (pfn < 0x20000)
					bt = BT_OBMEM;
				else
					bt = BT_OBIO;
			}
			break;

		case 0xa:
		case 0xb:
		case 0xc:
		case 0xd:
			bt = BT_VME;
			break;

		case 0xe:
			bt = BT_SBUS;
			break;

		case 0x8:
		case 0x9:
		case 0xf:
			bt = BT_OBIO;
			break;

		default:
			bt = BT_UNKNOWN;
			break;
		}
	}

	return (bt);
}
#endif sun4m

/*
 * Common routine for bp_map() and sbus_dma_map() which will read in the
 * pte's from the hardware mapping registers into the pte array given.
 * sun4m version returns bustype, sun4d version returns flag:
 *
 *	if(cknonobmem)
 *	-1:	invalid
 *	 0:	BT_OBMEM
 *	 1:	BT_SBUS
 *	else
 *	-1:	invalid
 *	 1:	valid
 */
int
impl_read_hwmap(as, addr, npf, pte, cknonobmem)
	struct as *as;
	caddr_t addr;
	int npf;
	register struct pte *pte;
	int cknonobmem;
{
	struct pte *hpte;
	int r = 0;
	int mybustype = -1;

	hpte = (struct pte *)NULL;

	while (npf-- > 0) {

		if (hpte == NULL ||
		    ((u_int)addr & (L3PTSIZE - 1)) < MMU_PAGESIZE) {
			mutex_enter(&hat_mutex);
			hpte = (struct pte *)srmmu_ptefind(as, addr);
			mutex_exit(&hat_mutex);
		} else
			hpte++;

		/*
		 * The hardware ptes should be in place.
		 */
		if (hpte == NULL) {
			cmn_err(CE_CONT, "impl_read_hwmap no pte\n");
			r = -1;
			break;
		}

		/*
		 * Read current ptes from the tables into pte array given.
		 */
		*pte = *hpte;
		if (!pte_valid(pte)) {
			cmn_err(CE_CONT, "impl_read_hwmap invalid pte\n");
			r = -1;
			break;
		}

		/*
		 * We make the translation writable, even if the current
		 * mapping is read only.  This is necessary because the
		 * new pte is blindly used in other places where it needs
		 * to be writable.
		 */
		pte->AccessPermissions = MMU_STD_SRWX;	/* XXX -  generous? */

		if (cknonobmem && mybustype == -1) {
			mybustype = impl_bustype(MAKE_PFNUM(pte));
			/*
			 * DVMA can happen to memory or Sbus.
			 */
			if (mybustype != BT_OBMEM && mybustype != BT_SBUS) {
				cmn_err(CE_CONT,
				    "impl_read_hwmap:bustype err\n");
				r = -1;
				break;
			}

		} if (cknonobmem) {
			if (impl_bustype(MAKE_PFNUM(pte)) != mybustype) {
				/*
				 * we don't allow mixing bus types.
				 */
				cmn_err(CE_CONT,
				    "impl_read_hwmap:mixed bustype\n");
				r = -1;
				break;
			}

			/*
			 * I don't think we need to enforce the "contiguous
			 * page rule.
			 */
		}

		pte++;
		addr += MMU_PAGESIZE;
	}

	if (cknonobmem && r == 0 && mybustype != BT_OBMEM)
		r = 1;
	return (r);
}

/*
 * Map the data referred to by the buffer bp into the kernel
 * at kernel virtual address kaddr. It used to map in data for
 * DVMA, among other things. Now it isn't clear that this
 * is called for anything but mapping data into the kernel's
 * address space.
 */

/*
 * PTECHUNKSIZE is just a convenient number of pages to deal with at a time.
 * No way does it reflect anything but that.
 */

#define	PTECHUNKSIZE	16

bp_map(bp, kaddr)
	register struct buf *bp;
	caddr_t kaddr;
{
	auto struct pte ptecache[PTECHUNKSIZE];
	register struct pte *pte = &ptecache[0];
	register struct pte *spte = (struct pte *) NULL;
	register page_t *pp = (page_t *)NULL;
	int npf, flags, cidx;
	struct seg *seg;
	struct as *as;
	unsigned int pfnum;
	caddr_t addr;

	/*
	 * If kaddr >= DVMA, that's bp_iom_map()'s job.
	 */
	if (kaddr >= DVMA)
		cmn_err(CE_PANIC, "bp_map: bad kaddr");

	/*
	 * Select where to find the pte values we need.
	 * They can either be gotten from a list of page
	 * structures hung off the bp, or are already
	 * available (in Sysmap), or must be read from
	 * the hardware.
	 */

	if (bp->b_flags & B_PAGEIO) {
		/*
		 * The way to get the pte's is to traverse
		 * the page structures and convert them to ptes.
		 *
		 * The original code commented against 'having
		 * to protect against interrupts messing up
		 * the array'. I don't think that that applies.
		 */
		pp = bp->b_pages;
	} else if ((bp->b_flags & B_PHYS) == 0) {
		u_int vaddr = (u_int) bp->b_un.b_addr;
		if (vaddr >= (u_int) Sysbase && vaddr < (u_int) Syslimit) {
			spte = &Sysmap[btop(vaddr - SYSBASE)];
		}
	}

	/*
	 * If the pte's aren't in Sysmap, or can't be gotten from page
	 * structures, then we have to read them from the hardware.
	 * We look at stuff in the bp to try and find the right
	 * address space for which bp->b_un.b_addr is meaningful.
	 */

	if ((spte == (struct pte *) NULL) && (pp == (page_t *) NULL)) {
		if (bp->b_proc == (struct proc *)NULL ||
		    (bp->b_flags & B_REMAPPED) != 0 ||
		    (as = bp->b_proc->p_as) == (struct as *)NULL) {
			as = &kas;
		}
		addr = (caddr_t) bp->b_un.b_addr;
		cidx = PTECHUNKSIZE;
	}


	/*
	 * We want to use mapin to set up the mappings now since some
	 * users of kernelmap aren't nice enough to unmap things
	 * when they are done and mapin handles this as a special case.
	 * If kaddr is in the kernelmap space, we use kseg so the
	 * software ptes will get updated.
	 *
	 * XXX - Fix this comment.
	 * Otherwise we use kdvmaseg.
	 * We should probably check to make sure it is really in
	 * one of those two segments, but it's not worth the effort.
	 */
	ASSERT(kaddr < Syslimit);
	flags = PTELD_NOSYNC;

	/* XXX - What about PTELD_INTREP */
	/*
	 * Loop through the number of page frames.
	 * Don't use a predecrement because we use
	 * npf in the loop.
	 */

	npf = btoc(bp->b_bcount + ((int)bp->b_un.b_addr & PAGEOFFSET));

	while (npf > 0) {
		/*
		 * First, fetch the pte we're interested in.
		 */
		if (spte) {
			pte = spte++;
		} else if (pp) {
			/*
			 * XXX - probably should get rid of last arg.
			 * to srmmu_mempte() in vm_hat.c so that it will
			 * be the same with other machines.
			 *
			 * XXX - We stuff in KERNELBASE for now since we know
			 * PAGEIO only goes to KERNEL space.
			 */
			srmmu_mempte(pp, PROT_WRITE | PROT_READ, pte,
			    (caddr_t)KERNELBASE);
			pp = pp->p_next;
		} else {
			if (cidx == PTECHUNKSIZE) {
				int np = MIN(npf, PTECHUNKSIZE);
				if (impl_read_hwmap(as, addr, np,
				    ptecache, 0) < 0)
					cmn_err(CE_PANIC,
					    "bp_map: read_hwmap failed");
				addr += mmu_ptob(np);
				cidx = 0;
			}
			pte = &ptecache[cidx++];
		}

		/*
		 * Now map it in
		 */
		pfnum = MAKE_PFNUM(pte);
		segkmem_mapin(&kvseg, kaddr, MMU_PAGESIZE,
		    PROT_READ | PROT_WRITE, pfnum, flags);

		/*
		 * adjust values of interest
		 */
		kaddr += MMU_PAGESIZE;
		npf--;
	}
}

/*
 * Allocate 'size' units from the given map so that
 * the vac alignment constraints for bp are maintained.
 *
 * Return 'addr' if successful, 0 if not.
 */

int
bp_alloc(map, bp, size)
	struct map *map;
	register struct buf *bp;
	int size;
{
	register struct map *mp;
	register u_long addr, mask;
	int align = -1;
	page_t *pp = NULL;

	ASSERT(MUTEX_HELD(&maplock(map)));

#ifdef VAC
	if (vac) {
		if ((bp->b_flags & B_PAGEIO) != 0) {
			/*
			 * Peek at the first page's alignment.
			 * We could work harder and check the alignment
			 * of all the pages.  If a conflict is found
			 * and the page is not kept (more than once
			 * if intrans), then try to do hat_pageunload()'s
			 * to allow the IO to be cached.  However,
			 * this is very unlikely and not worth the
			 * extra work (for now at least).
			 */
			pp = bp->b_pages;

			if (pp->p_mapping != NULL) {
				align = mmu_btop((int)
				    hmetovaddr(pp->p_mapping) &
				    (shm_alignment - 1));
			}
		} else if (bp->b_un.b_addr != NULL) {
			align = mmu_btop((int)bp->b_un.b_addr &
			    (shm_alignment - 1));
		}
	}

	if (align == -1)
#endif VAC
		return ((int)rmalloc_locked(map, (long)size));

#ifdef sun4m
	/*
	 * Look for a map segment containing a request that works.
	 * If none found, return failure.
	 * Since VAC has a much stronger alignment requirement,
	 * we'll use shm_alignment even ioc is on too.
	 */

	if (vac)
		mask = mmu_btop(shm_alignment) - 1;

	for (mp = mapstart(map); mp->m_size; mp++) {
		if (mp->m_size < size)
			continue;

		/*
		 * Find first addr >= mp->m_addr that
		 * fits the alignment constraints.
		 */
		addr = (mp->m_addr & ~mask) + align;
		if (addr < mp->m_addr)
			addr += mask + 1;

		/*
		 * See if it fit within the map.
		 */
		if (addr + size <= mp->m_addr + mp->m_size)
			break;
	}

	if (mp->m_size == 0)
		return (0);

	/* let rmget() do the rest of the work */
	return (rmget(map, (long)size, (u_long)addr));
#endif sun4m
}

/*
 * Called to convert bp for pageio/physio to a kernel addressable location.
 * We allocate virtual space from the kernelmap and then use bp_map to do
 * most of the real work.
 */
void
bp_mapin(bp)
	register struct buf *bp;
{
	int npf, o;
	long a;
	caddr_t kaddr;

	if ((bp->b_flags & (B_PAGEIO | B_PHYS)) == 0 ||
	    (bp->b_flags & B_REMAPPED) != 0)
		return;		/* no pageio/physio or already mapped in */

	if ((bp->b_flags & (B_PAGEIO | B_PHYS)) == (B_PAGEIO | B_PHYS))
		cmn_err(CE_PANIC, "bp_mapin");

	o = (int)bp->b_un.b_addr & PAGEOFFSET;
	npf = btoc(bp->b_bcount + o);

	/*
	 * Allocate kernel virtual space for remapping.
	 */
	mutex_enter(&maplock(kernelmap));
	while ((a = bp_alloc(kernelmap, bp, npf)) == 0) {
		mapwant(kernelmap) = 1;
		cv_wait(&map_cv(kernelmap), &maplock(kernelmap));
	}
	mutex_exit(&maplock(kernelmap));
	kaddr = Sysbase + mmu_ptob(a);

	/* map the bp into the virtual space we just allocated */
	bp_map(bp, kaddr);

	bp->b_flags |= B_REMAPPED;
	bp->b_un.b_addr = kaddr + o;
}

/*
 * bp_mapout will release all the resources associated with a bp_mapin call.
 * We call hat_unload to release the work done by bp_map which will insure
 * that the reference and modified bits from this mapping are not OR'ed in.
 */
void
bp_mapout(bp)
	register struct buf *bp;
{
	int npf;
	u_long a;
	caddr_t	addr;

	if (bp->b_flags & B_REMAPPED) {
		addr = (caddr_t)((int)bp->b_un.b_addr & PAGEMASK);
		bp->b_un.b_addr = (caddr_t)((int)bp->b_un.b_addr & PAGEOFFSET);
		npf = mmu_btopr(bp->b_bcount + (int)bp->b_un.b_addr);
		hat_unload(&kas, addr, (u_int)mmu_ptob(npf));
		a = mmu_btop(addr - Sysbase);
		bzero((caddr_t)&Usrptmap[a], (u_int)(sizeof (Usrptmap[0])*npf));
		rmfree(kernelmap, (long)npf, a);
		bp->b_flags &= ~B_REMAPPED;
	}
}

/*
 * Explicitly set these so they end up in the data segment.
 * We clear the bss *after* initializing these variables in locore.s.
 */
char mon_clock_on = 0;			/* disables profiling */

#ifdef sun4m
/*
 * At startup, we have the kernel vector installed in
 * the scb, but the hardware is like when the monitor
 * clock is going, so we need to make it all consistant.
 * when we are done, we give control back to the prom
 * since it needs level 14 interrupts to support the
 * prom_gettime() entry point which is needed by inetboot
 * when we load modules.
 */
init_mon_clock()
{
	extern trapvec kclock14_vec, mon_clock14_vec;

	/*
	 * Save the kernel's level 14 interrupt vector code and install
	 * the monitor's.  This lets the monitor run the console until
	 * we take it over.
	 */
	kclock14_vec = scb.interrupts[14 - 1];

	mon_clock_on = 0;	/* enable profiling */
	set_clk_mode(0, IR_ENA_CLK14); /* disable level 14 clk intr */
	scb.interrupts[14 - 1] = mon_clock14_vec;
	set_clk_mode(IR_ENA_CLK14, 0); /* enable level 14 clk intr */
	splzs();
}

start_mon_clock()
{
	extern trapvec mon_clock14_vec;

	if (!mon_clock_on) {
		mon_clock_on = 1;		/* disable profiling */
		write_scb_int(14, &mon_clock14_vec);	/* install mon vector */
		set_clk_mode(IR_ENA_CLK14, 0);	/* enable level 14 clk intr */
	}
}

stop_mon_clock()
{
	extern trapvec kclock14_vec;

	if (mon_clock_on) {
		mon_clock_on = 0;		/* enable profiling */
		set_clk_mode(0, IR_ENA_CLK14);	/* disable level 14 clk intr */
		write_scb_int(14, &kclock14_vec); /* install kernel vector */
	}
}
#endif sun4m

/*
 * Write the scb, which is the first page of the kernel.
 * Normally it is write protected, we provide a function
 * to fiddle with the mapping temporarily.
 *	1) lock out interrupts
 *	2) change protections to make writable
 *	3) write the desired vector into the scb
 *	4) change protections to make write-protected
 *	5) restore interrupts to their previous state
 */
write_scb_int(level, ip)
	register int level;
	struct trapvec *ip;
{
	register int s;
	register trapvec *sp;
	caddr_t addr;

#ifdef sun4m
	/*
	 * Don't touch anything if V_TBR_WR_ADDR is not set up yet. This
	 * can happen if the system panics early in the boot process. We
	 * don't want to cause a DBE here.
	 */
	if (!tbr_wr_addr_inited)
		return;
#endif sun4m

	sp = &scb.interrupts[level - 1];
	s = spl8();

	addr = (caddr_t) ((u_int) sp & PAGEMASK);

	rw_enter(&kas.a_lock, RW_READER);
	hat_chgprot(&kas, addr, PAGESIZE, PROT_READ | PROT_WRITE | PROT_EXEC);

	/* write out new vector code */
	*sp = *ip;

	hat_chgprot(&kas, addr, PAGESIZE, PROT_READ | PROT_EXEC);
	rw_exit(&kas.a_lock);

	(void) splx(s);
}

/*
 * This routine is used in place of srmmu_pteload to load a particular
 * PTE to map a particular kernel virtual address.
 * Since this routine doesn't depend upon the hat it can be used before
 * the hat layer is set up.
 * XXX - an implicit assumption here is that table walks are always
 * terminated at the level-3 page table.  Since this code is only to be
 * used by the message buffer code, it will go away soon.
 */
int
pteload(addr, pte)
	register caddr_t addr;
	u_int pte;
{
	u_int entry;
	pa_t pa;

	/*
	 * Get the ptpe that points to the context table.
	 * And then the corresponding physical address of the
	 * context table.
	 */
	pa = ptp_to_pa(srmmu_getctp());

	/*
	 * Assuming context 0, get the ptpe that points to the
	 * level 1 page table and then if this ptpe is valid, get
	 * the corresponding physical address of the level-1 page
	 * table.
	 */
	entry = ldphys36(pa);
	if (PTE_ETYPE(entry) == MMU_ET_INVALID) {
		return (-1);
	}
	pa = ptp_to_pa(entry);

	/*
	 * Offset this physical address by the level-1 index from
	 * the specified virtual address.
	 */
	pa += 4*getl1in(addr);

	/*
	 * Get the ptpe that points to the level-2 page table, and then
	 * if this ptpe is valid, get the corresponding physical address
	 * of the level-2 page table.
	 */
	entry = ldphys36(pa);
	if (PTE_ETYPE(entry) == MMU_ET_INVALID) {
		return (-1);
	}
	pa = ptp_to_pa(entry);

	/*
	 * Offset this physical address by the level-2 index from
	 * the specified virtual address.
	 */
	pa += 4*getl2in(addr);

	/*
	 * Get the ptpe that points to the level-3 page table, and then
	 * if this ptpe is valid, get the corresponding physical address
	 * of the levle-3 page table.
	 */
	entry = ldphys36(pa);
	if (PTE_ETYPE(entry) == MMU_ET_INVALID) {
		return (-1);
	}
	pa = ptp_to_pa(entry);

	/*
	 * Offset this physical address by the level-3 index from the
	 * specified virtual address.
	 */
	pa += 4*getl3in(addr);

	/*
	 * Store the specified pte to this physical address.
	 */
	stphys36(pa, pte);

	return (0);
}


/*
 * Determine if an address is in a memlist...
 */
static int
address_in_memlist(struct memlist *mp, caddr_t va, u_int len)
{
	register u_int x = (u_int)va;

	while (mp != 0)	 {
		if ((x >= mp->address) &&
		    (x + len - 1 <= (mp->address + mp->size - 1)))
			return (1);	 /* TRUE */
		mp = mp->next;
	}
	return (0);	/* FALSE */

}

/*
 * Kernel VM initialization.
 * Assumptions about kernel address space ordering:
 *	(1) gap (user space)
 *	(2) kernel text
 *	(3) kernel data/bss
 *	(4) gap
 *	(5) kernel data structures
 *	(6) gap
 *	(7) debugger (optional)
 *	(8) monitor
 *	(9) gap (possibly null)
 *	(10) dvma
 *	(11) devices
 */
static void
kvm_init()
{
	register caddr_t va;
	u_int range_size, range_base, range_end;
	u_int pfnum;
	struct memlist *cur, *prev;
	extern char _start[], etext[], end[];
	extern int segkmem_ready;

#ifndef KVM_DEBUG
#define	KVM_DEBUG 0	/* 0 = no debugging, 1 = debugging */
#endif

#if KVM_DEBUG > 0
#define	KVM_HERE \
	printf("kvm_init: checkpoint %d line %d\n", ++kvm_here, __LINE__);
#define	KVM_DONE	{ printf("kvm_init: all done\n"); kvm_here = 0; }
	int kvm_here = 0;
#else
#define	KVM_HERE
#define	KVM_DONE
#endif

KVM_HERE
	/*
	 * Put the kernel segments in kernel address space.  Make it a
	 * "kernel memory" segment objects.
	 */
	rw_enter(&kas.a_lock, RW_WRITER);

	(void) seg_attach(&kas, (caddr_t)KERNELBASE,
	    (u_int)(end - KERNELBASE), &ktextseg);
	(void) segkmem_create(&ktextseg, (caddr_t)NULL);

KVM_HERE
	(void) seg_attach(&kas, (caddr_t)valloc_base, (u_int)econtig -
		(u_int)valloc_base, &kvalloc);
	(void) segkmem_create(&kvalloc, (caddr_t)NULL);

KVM_HERE
	/*
	 * We're about to map out /boot.  This is the beginning of the
	 * system resource management transition. We can no longer
	 * call into /boot for I/O or memory allocations.
	 */
	(void) seg_attach(&kas, (caddr_t)SYSBASE,
	    (u_int)(Syslimit - SYSBASE), &kvseg);
	(void) segkmem_create(&kvseg, (caddr_t)Sysmap);

	rw_exit(&kas.a_lock);

KVM_HERE
	rw_enter(&kas.a_lock, RW_READER);

	/*
	 * Now we can ask segkmem for memory instead of boot.
	 */
	segkmem_ready = 1;

	/*
	 * All level 1 entries other than the kernel were set invalid
	 * when our prototype level 1 table was created.  Thus, we only need
	 * to deal with addresses above KERNELBASE here.  Also, all ptes
	 * for this region have been allocated and locked, or they are not
	 * used.  Thus, all we need to do is set protections.  Invalid until
	 * start except for msgbuf/scb page which is KW.
	 */
	for (va = (caddr_t)KERNELBASE; va < (caddr_t)_start; va += PAGESIZE) {
		if ((u_int)va >= (((u_int)&msgbuf) & PAGEMASK) &&
		    (u_int)va <= (((u_int)&msgbuf +
		    sizeof (struct msgbuf)) & PAGEMASK))
			(void) as_setprot(&kas, va, PAGESIZE,
			    PROT_READ | PROT_WRITE);
		else {
			/* user copy read zone */
			(void) as_setprot(&kas, va, PAGESIZE, 0);
		}
	}

KVM_HERE

	/*
	 * (Normally) Read-only until end of text.
	 */
	(void) as_setprot(&kas, va, (u_int)(etext - va), (u_int)
	    (PROT_READ | PROT_EXEC | ((kernprot == 0) ? PROT_WRITE : 0)));
	va = (caddr_t)roundup((u_int)etext, PAGESIZE);

KVM_HERE
	/*
	 * Writable until end.
	 */
	(void) as_setprot(&kas, va, (u_int)(end - va),
	    PROT_READ | PROT_WRITE | PROT_EXEC);
	va = (caddr_t)roundup((u_int)end, PAGESIZE);

KVM_HERE
	/*
	 * Validate the valloc'ed structures.
	 */
	(void) as_setprot(&kas, va, (u_int)(econtig - va),
	    PROT_READ | PROT_WRITE | PROT_EXEC);

KVM_HERE
	/*
	 * Validate to Syslimit.  There may be several fragments of
	 * 'used' virtual memory in this range, so we hunt 'em all down.
	 */
	for (cur = virt_avail; cur->next; cur = cur->next) {
		if ((range_base = cur->address + cur->size) < (u_int)Sysbase)
			continue;
		if (range_base > (u_int)Syslimit)
			break;
		range_size = cur->next->address - range_base;
		(void) as_setprot(&kas, (caddr_t)range_base, range_size,
			PROT_READ | PROT_WRITE | PROT_EXEC);
	}

	/*
	 * Invalidate unused portion of the region managed by kernelmap.
	 * (We know that the PROM never allocates any mappings here by
	 * itself without updating the 'virt-avail' list, so that we can
	 * simply render anything that is on the 'virt-avail' list invalid)
	 */
	for (va = (caddr_t)Sysbase; va < (caddr_t)Syslimit; va += PAGESIZE)
		if (address_in_memlist(virt_avail, va, PAGESIZE))
			(void) as_setprot(&kas, va, PAGESIZE, 0);

	rw_exit(&kas.a_lock);

KVM_HERE
	/*
	 * Now create a segment for the DVMA virtual
	 * addresses using the segkmem segment driver.
	 */
	rw_enter(&kas.a_lock, RW_WRITER);
	(void) seg_attach(&kas, DVMA, (u_int)ctob(dvmasize), &kdvmaseg);
	(void) segkmem_create(&kdvmaseg, (caddr_t)NULL);
	rw_exit(&kas.a_lock);

KVM_HERE
#ifdef sun4m
	/*
	 * This can't be necessary, otherwise the hat code
	 * called by as_setprot wouldn't be doing its job
	 */
	/*
	 * Flush the PDC of any old mappings.
	 */
	mmu_flushall();
#endif sun4m

	/*
	 * Find the begining page frames of the kernel data
	 * segment and the ending page frame (-1) for bss.
	 */
	if ((pfnum = va_to_pfn(roundup((u_int)etext, DATA_ALIGN))) != -1)
		kpfn_dataseg = pfnum;
	if ((pfnum = va_to_pfn((u_int)end)) != -1)
		kpfn_endbss = pfnum;

KVM_DONE
}


#ifdef	DEBUGGING_MEM

static int dset;

#define	STOP()			if (dset) prom_enter_mon()
#define	DPRINTF(str)		if (dset) prom_printf((str))
#define	DPRINTF1(str, a)	if (dset) prom_printf((str), (a))
#define	DPRINTF2(str, a, b)	if (dset) prom_printf((str), (a), (b))
#define	DPRINTF3(str, a, b, c)	if (dset) prom_printf((str), (a), (b), (c))
#else	DEBUGGING_MEM
#define	STOP()
#define	DPRINTF(str)
#define	DPRINTF1(str, a)
#define	DPRINTF2(str, a, b)
#define	DPRINTF3(str, a, b, c)
#endif	DEBUGGING_MEM

debug_info()
{
	struct memlist *pmem;
	u_int first_page, num_free_pages;

	for (pmem = bootops->boot_mem->physavail; pmem; pmem = pmem->next) {
		first_page = mmu_btop(pmem->address);
		num_free_pages = mmu_btopr(pmem->size);

		prom_printf("(DEBUG)Phys addr = %x, Phys size = %x\n",
		    pmem->address, pmem->size);
		prom_printf("(DEBUG)first_page: %x, last_page: %x\n",
		    first_page, first_page + num_free_pages);
	}
}

/*
 * kphysm_init() tackles the problem of initializing physical memory.
 * The old startup made some assumptions about the kernel living in
 * physically contiguous space which is no longer valid.
 */
static void
kphysm_init(page_t *pp, struct memseg *memsegp, u_int npages)
{
	int index;
	struct memlist *pmem;
	struct memseg *memsegp_tmp;
	struct memseg **pmemseg;
	u_int np, dopages;
	u_int first_page;
	u_int num_free_pages = 0;
	struct memseg *mssort;
	struct memseg **psort;
	int curmax;
	struct memseg *largest_memseg;
	struct memseg *oldmemseglist;

	oldmemseglist = memsegp;
	memsegp_tmp = memsegp;

	for (index = 0, pmem = phys_avail; pmem; index += num_free_pages,
	    pmem = pmem->next) {

		first_page = mmu_btop(pmem->address);
		num_free_pages = mmu_btopr(pmem->size);

		if (num_free_pages > npages - index)
			num_free_pages = npages - index;
/*
 * XXX
 * Delete the following after the hat_getpfnum error return changes from
 * 0 to -1.  As it is, physical page 0 is confused with the error return.
 */
		/*
		 * Don't put page 0 on the free page list.
		 */
		if (first_page == 0 && num_free_pages > 0) {
			first_page++;
			num_free_pages--;
		}
/* XXX */

		if (num_free_pages)
			page_init(&pp[index], num_free_pages, first_page,
			    memsegp_tmp++);
	}

	/*
	 * Initialize memory free list.
	 */
	np = 0;
	for (memsegp_tmp = memsegp; memsegp_tmp;
	    memsegp_tmp = memsegp_tmp->next) {
		first_page = memsegp_tmp->pages_base;
		dopages = memsegp_tmp->pages_end - first_page;
/*
 * XXX
 * Delete the following after the hat_getpfnum error return changes from
 * 0 to -1.  As it is, physical page 0 is confused with the error return.
 */
		/*
		 * Don't put page 0 on the free page list.
		 */
		if (first_page == 0 && dopages > 0) {
			first_page++;
			dopages--;
		}
/* XXX */
		if ((np + dopages) > npages)
			dopages = npages - np;
		np += dopages;
		if (dopages != 0)
			memialloc(first_page, first_page, first_page + dopages);
	}

	/*
	 * sort the memseg list so that searches that miss on the
	 * last_memseg hint will search the largest segments first.
	 */
	psort = &mssort;
	while (oldmemseglist != NULL) {
		curmax = 0;
		/* find the largest memseg */
		for (memsegp_tmp = oldmemseglist; memsegp_tmp;
		    memsegp_tmp = memsegp_tmp->next) {
			first_page = memsegp_tmp->pages_base;
			dopages = memsegp_tmp->pages_end - first_page;
			if  (dopages > curmax) {
				largest_memseg =  memsegp_tmp;
				curmax = dopages;
			}
		}
		/* remove it from the list */
		memsegp_tmp = oldmemseglist;
		pmemseg = &oldmemseglist;
		do {
			if (memsegp_tmp == largest_memseg)
				*pmemseg = memsegp_tmp->next;
			else
				pmemseg = &memsegp_tmp->next;
		} while ((memsegp_tmp = memsegp_tmp->next) != NULL);
		/* insert onto new list */
		largest_memseg->next = NULL;
		*psort = largest_memseg;
		psort = &largest_memseg->next;
	}
	memsegs = mssort;
}

/*
 * Zero the physical page from off to off + len given by `pp'
 * without changing the reference and modified bits of page.
 */
void
pagezero(pp, off, len)
	page_t *pp;
	u_int off, len;
{
	register caddr_t va;

	ASSERT((int)len > 0 && (int)off >= 0 && off + len <= PAGESIZE);
	ASSERT(se_assert(&pp->p_selock));

	if ((bcopy_if != NULL) && (off == 0) && (len == PAGESIZE)) {
		void (*fcn)(u_int pfn) = bcopy_if->bc_pagezero;
		u_int cacheable = (1 << (36 - MMU_STD_FIRSTSHIFT));
		u_int pfn = pp->p_pagenum | cacheable;

		fcn(pfn);
	} else {
		va = ppmapin(pp, PROT_READ | PROT_WRITE, (caddr_t)-1);
		bzero(va + off, len);
		ppmapout(va);
	}
}


#ifndef SAS
/*
 * Console put and get character routines.
 */
/*ARGSUSED2*/
void
cnputs(char *buf, u_int bufsize, int device_in_use)
{
	prom_writestr(buf, bufsize);
}

/*
 * XXX	What are the spl's for??
 */
/*ARGSUSED1*/
void
cnputc(register int c, int device_in_use)
{
	register int s;

	s = spl7();
	if (c == '\n')
		prom_putchar('\r');
	prom_putchar(c);
	(void) splx(s);
}

int
cngetc()
{
	extern u_char prom_getchar();

	return ((int)prom_getchar());
}

/*
 * Get a character from the console.
 */
char
getchar()
{
	register c;

	c = cngetc();
	if (c == '\r')
		c = '\n';
	cnputc(c, 0);
	return (c);
}

/*
 * Get a line from the console.
 */
void
gets(cp)
	char *cp;
{
	register char *lp;
	register c;

	lp = cp;
	for (;;) {
		c = getchar() & 0177;
		switch (c) {

		case '\n':
			*lp++ = '\0';
			return;

		case 0177:
			cnputc('\b', 0);
			/* FALLTHROUGH */
		case '\b':
			cnputc(' ', 0);
			cnputc('\b', 0);
			/* FALLTHROUGH */
		case '#':
			lp--;
			if (lp < cp)
				lp = cp;
			continue;

		case 'u'&037:
			lp = cp;
			cnputc('\n', 0);
			continue;

		case '@':	/* used in physical device names! */
		default:
			*lp++ = (char)c;
		}
	}
}

#endif !SAS

#if 0
#if defined(SAS) || defined(MPSAS)
/*
 * We don't want a kernel running under SAS to spend an inordinate
 * amount of time in the idle loop, so the idle loop calls
 * fake_clockticks() to bump up to the next event in the timeout queue.
 * This is only done when there is nothing to run (whichqs is zero).
 */
fake_clockticks()
{
	register caddr_t pc;
	register int ps;
	register int s;
	register int n;
	register int t;

	pc = (caddr_t) fake_clockticks;
	ps = PSR_PS | PSR_S;	/* attribute to the system */
	s = splclock();

	/*
	 * We only want to dispatch one event, so capture current c_time
	 */
	n = callout[0].c_time;
	while (n-- > 0)
		clock(pc, ps);
	(void) splx(s);

#ifdef	MP
	for (t = 0; t < NCPU; ++t) {
		struct cpu *cp;

		cp = cpu[t];
		if (cp != NULL && (cp->cpu_flags & CPU_EXISTS) &&
		    (curthread != cp->cpu_idle_thread))
			return;	/* someone not idle, don't bother ticking. */
#endif	MP
}
#endif SAS
#endif 0

/*
 * Called by assembler files that want to debug_enter
 */
call_debug_from_asm()
{
	int	s;

	s = splzs();		/* protect against re-entrancy */
	(void) setjmp(&curthread->t_pcb); /* for kadb */
	debug_enter((char *)NULL);
	(void) splx(s);
}

/*
 * Copy the data from the physical page represented by "frompp" to
 * that represented by "topp".
 */
void
ppcopy(page_t *frompp, page_t *topp)
{

	ASSERT(se_assert(&frompp->p_selock));
	ASSERT(se_assert(&topp->p_selock));

	if (bcopy_if != NULL) {
		void (*fcn)(u_int spfn, u_int dpfn) = bcopy_if->bc_pagecopy;
		u_int cacheable = (1 << (36 - MMU_STD_FIRSTSHIFT));
		u_int spfn = frompp->p_pagenum | cacheable;
		u_int dpfn = topp->p_pagenum | cacheable;

		ASSERT(spfn != (u_int)-1);
		ASSERT(dpfn != (u_int)-1);

		fcn(spfn, dpfn);
	} else {
		caddr_t from_va = ppmapin(frompp, PROT_READ, (caddr_t)-1);
		caddr_t to_va = ppmapin(topp, PROT_READ | PROT_WRITE,
				(caddr_t)-1);

		bcopy(from_va, to_va, PAGESIZE);
		ppmapout(from_va);
		ppmapout(to_va);
	}
}


/*
 * Kernel No-cache list allocations
 */

struct knclist {
	struct knclist	*knc_next;	/* next in a list */
	struct page	*knc_pp;	/* page list for us */
	u_long		knc_addr;	/* base kernel virtual */
	u_long		knc_size;	/* size of space (bytes) */
	int		knc_nmapent;	/* number of map entries in map */
	struct map	*knc_map;	/* map we're using */
	char 		knc_mname[8];	/* name of this map */
};

static int kncnbytes = 0;
static struct knclist *knclist;
static kmutex_t	knc_lock;		/* mutex protecting knclist data */
static int kcadebug = 0;
static int kcused, kctotasked, kctotused, kncused, knctotasked, knctotused;

static void
kncinit()
{
	mutex_init(&knc_lock, "knc_lock", MUTEX_DEFAULT, DEFAULT_WT);
}

caddr_t
kncalloc(u_int nbytes)
{
	u_long get_kncmap_pages(int, u_int, int);
	register struct page *pp;
	register struct knclist *kp;
	int nparts, npages;
	u_long addr;


	addr = 0;
	mutex_enter(&knc_lock);
	for (kp = knclist; kp != 0; kp = kp->knc_next) {
		if (addr = rmalloc(kp->knc_map, nbytes))
			break;
	}
	mutex_exit(&knc_lock);
	if (addr) {
		if (kcadebug) {
			printf("kncalloc: alloc addr 0x%x size %d\n",
			    addr, nbytes);
		}
		return ((caddr_t) addr);
	}

	/*
	 * Not enough space in any knc map segment. Make a
	 * new segment big enough to cover the request.
	 */

	/*
	 * Calculate how many pages we'll need...
	 */

	npages = mmu_btopr((int) nbytes);

	/*
	 * Get some non-cached kernel virtual addresses to cover this request.
	 */

	addr = get_kncmap_pages(npages, (u_int)-1, 1);

	/*
	 * ...and get them
	 */

	pp = page_create(&kvp, (u_int)addr, (u_int)mmu_ptob(npages),
		PG_EXCL | PG_WAIT);

	/*
	 * Figure out how big the resource should be.
	 *
	 * mapinit takes two entries, and the current
	 * allocation will take one entry. Given the
	 * space we'll have left after the first allocation,
	 * and assuming that each call to kncalloc is for an
	 * average of 32 bytes (which is a bit low), we can
	 * calculate the optimum number of pieces this map
	 * should be.
	 */

	nparts =  ((mmu_ptob(npages) - nbytes) >> 5);

	/*
	 * Allocate the knc structure and space for the
	 * associated resource map in one pop.
	 */

	kp = (struct knclist *)
	    kmem_zalloc(sizeof (*kp) + nparts * sizeof (struct map), KM_SLEEP);

	/*
	 * initialized returned structure
	 */

	kp->knc_map = rmallocmap((ulong_t) nparts);
	if (kp->knc_map == (struct map *) 0) {
		cmn_err(CE_PANIC, "Too bad- should have had rmallocmap sleep");
		/* NOTREACHED */
	}
	kp->knc_pp = pp;
	kp->knc_addr = addr;
	kp->knc_size = mmu_ptob(npages);

	if (kcadebug) {
		printf("kncalloc: new seg addr=%x npages %d\n", addr, npages);
	}

	/*
	 * Now establish the mappings to the addresses we've made...
	 */

	do {
		auto struct pte fpte;

		srmmu_mempte(pp, PROT_ALL & ~PROT_USER, &fpte,
		    (caddr_t)pp->p_offset);
		mmu_setpte((caddr_t)pp->p_offset, fpte);
		pp = pp->p_next;
	} while (pp != kp->knc_pp);

	/*
	 * free the allocated space into the map (initializes it)
	 */
	rmfree(kp->knc_map, (size_t) kp->knc_size, kp->knc_addr);

	/*
	 * link this map into the list
	 */

	mutex_enter(&knc_lock);
	kncnbytes += ptob(npages);
	kp->knc_next = knclist;
	knclist = kp;
	mutex_exit(&knc_lock);

	/*
	 * and recurse to get the allocation
	 */
	return (kncalloc(nbytes));
}

void
kncfree(caddr_t addr, u_int nbytes)
{
	register struct knclist *kp;
	u_long a;

	a = ((u_long) addr);
	mutex_enter(&knc_lock);
	for (kp = knclist; kp != 0; kp = kp->knc_next) {
		if (a >= kp->knc_addr && a < kp->knc_addr + kp->knc_size) {
			rmfree(kp->knc_map, (long) nbytes, a);
			mutex_exit(&knc_lock);
			if (kcadebug) {
				printf("kncfree: freeing addr 0x%x size %d\n",
				    addr, nbytes);
			}
			return;
		}
	}
	mutex_exit(&knc_lock);
	printf("kncfree: freeing addr 0x%x size %d?\n", addr, nbytes);
}

/*
 * Allocate from system, aligned on a specific boundary.
 *
 * It is assumed that align is either 0 or some power of two.
 *
 * It is also assumed that the power of two alignment is
 * less than or equal to some reasonable size (e.g., MMU_PAGESIZE).
 */


caddr_t
kalloca(u_int nbytes, int align, int nocache, int cansleep)
{
	u_long addr, raddr, alloc, *saddr;

	if (kcadebug) {
		printf("kalloca: request is %d%%%d nc=%d slp=%d\n", nbytes,
		    align, nocache, cansleep);
	}

	/*
	 * Validate and fiddle with alignment
	 */

	if (align < 8)
		align = 8;
	if (align & (align - 1))
		return ((caddr_t) 0);

	/*
	 * Round up the allocation to an alignment boundary,
	 * and add in padding for both alignment and storage
	 * of the 'real' address and length.
	 */

	alloc = roundup(nbytes, align) + 8 + align;

	/*
	 * Allocate the requested space from the desired space
	 */

	if (nocache) {
		raddr = addr = (u_long) kncalloc (alloc);
	} else {
		raddr = addr = (u_long)
		    kmem_alloc(alloc, (cansleep)? KM_SLEEP : KM_NOSLEEP);
	}

	if (addr) {
		mutex_enter(&knc_lock);
		if (nocache) {
			knctotasked += nbytes;
			knctotused += alloc;
			kncused += alloc;
		} else {
			kctotasked += nbytes;
			kctotused += alloc;
			kcused += alloc;
		}
		mutex_exit(&knc_lock);
		if (addr & (align - 1)) {
			addr = roundup(addr, align);
			if (addr - raddr < 8)
				addr = roundup(addr, align);
		} else
			addr += align;

		saddr = (u_long *) addr;
		saddr[-1] = raddr;
		saddr[-2] = alloc;
	}

	if (kcadebug) {
		printf("kalloca: %d%%%d from %s got %x.%x returns %x\n",
		    nbytes, align, (nocache)? "kncmap" : "heap", raddr,
		    raddr + alloc, addr);
	}

	return ((caddr_t) addr);
}

void
kfreea(caddr_t addr, int nocache)
{
	void kncfree(caddr_t, u_int n);
	u_long *saddr, raddr;
	u_int nbytes;

	saddr = (u_long *) (((u_long) addr) & ~0x3);
	raddr = saddr[-1];
	nbytes = (u_int) saddr[-2];
	if (kcadebug) {
		printf("kfreea: freeing %x (real %x.%x) from %s area\n",
		    addr, raddr, raddr + nbytes, (nocache)? "kncmap" : "heap");
	}
	if (nocache) {
		mutex_enter(&knc_lock);
		kncused -= nbytes;
		mutex_exit(&knc_lock);
		kncfree((caddr_t) raddr, nbytes);
	} else {
		mutex_enter(&knc_lock);
		kcused -= nbytes;
		mutex_exit(&knc_lock);
		kmem_free((caddr_t) raddr, nbytes);
	}
}

/*
 * We assume that the caller has verified that addrlo and addrhi
 * are correctly ordered and between DVMA[0..mmu_ptob(dvmasize)]
 * (actually, having an addrlo < DVMA is assumed to be == DVMA)
 */
/* #define	DEBUG_GETDVMA	*/
#ifdef	DEBUG_GETDVMA
static int debug_getdvma;
#define	GPRINTF	if (debug_getdvma) printf
#endif

static struct {
	u_int   runouts;
	u_int   sleeps;
	u_int   align;
	u_int   unalign;
} dvmastats;


#define	ALIGN_REQUIRED(align)	(align != (u_int) -1)

#define	WITHIN_DVMAMAP(page)	\
	((page >= SBUSMAP_BASE) && (page - SBUSMAP_BASE < SBUSMAP_SIZE))

u_long
getdvmapages(int npages, u_long addrlo, u_long addrhi, u_int align,
	int cansleep, struct map *dvmamap)
{
	u_int alignx = align;
	u_long alo = mmu_btop(addrlo);
	u_long ahi;
	u_long addr = 0;

	if (addrhi != (u_long) -1)
		/*
		 * -1 is our magic NOOP for no high limit. If it's not -1,
		 * make addrhi 1 bigger since ahi is a non-inclusive limit,
		 * but addrhi is an inclusive limit.
		 */
		addrhi++;

	ahi = mmu_btop(addrhi);

	/*
	 * NOTE: align here really means VAC aliasing. It's not doing
	 * what I thought it should be doing: sastify a special DVMA alignment
	 * from users. Now that ddi_dmareq does not support alignment from user
	 * land as I expected, we are going to punt on this since we have no
	 * VAC alias problem to begin with. (impala)
	 *
	 * the following align code is not for us anyway. (for example,
	 * shm_alignment means nothing for us). We need to differently when
	 * we really support alignment from user.
	 */
	ASSERT(align == (u_int) -1); /* isn't cast great? -1 is now a u_int! */

	/*
	 * Okay. Now try and allocate the space.
	 *
	 * we may have a 'constrained' allocation;
	 * if so, we have to search dvmamap for a piece
	 * that fits the constraints.
	 *
	 * Furthermore, if we have a specified favorite
	 * alignment, we also search for a piece to fit
	 * that favorite alignment.
	 */

	if (WITHIN_DVMAMAP(alo) || WITHIN_DVMAMAP(ahi) ||
	    ALIGN_REQUIRED(align)) {
		register struct map *mp;
		register u_int mask;

#ifdef VAC
		if (vac && (align != (u_int) -1)) {
			align = mmu_btop(align);
			mask = mmu_btop(shm_alignment) - 1;
		}
#endif VAC

		/*
		 * Search for a piece that will fit.
		 */
		mutex_enter(&maplock(dvmamap));
again:
		for (mp = mapstart(dvmamap); mp->m_size; mp++) {
			u_int ok, end;
			end = mp->m_addr + mp->m_size;
			if (alo < mp->m_addr) {
				if (ahi >= end)
					ok = (mp->m_size >= npages);
				else {
					end = ahi;
					ok = (mp->m_addr + npages <= ahi);
				}
				addr = mp->m_addr;
			} else {
				if (ahi >= end)
					ok = (alo + npages <= end);
				else {
					end = ahi;
					ok = (alo + npages <= ahi);
				}
				addr = alo;
			}
#ifdef	DEBUG_GETDVMA
			GPRINTF (" %x:%x alo %x ahi %x addr %x end %x",
			    mp->m_addr, mp->m_addr + mp->m_size, alo, ahi,
			    addr, end);
#endif
			if (ok) {
#ifdef VAC
				if (vac && (align != (u_int) -1)) {
					u_long oaddr = addr;
					addr = (addr & ~mask) + align;
					if (addr < oaddr)
						addr += mask + 1;
#ifdef	DEBUG_GETDVMA
					GPRINTF(" algn %x addr %x.%x->%x.%x",
					    mmu_ptob(align), oaddr,
					    mmu_ptob(oaddr-1),
					    addr, mmu_ptob(addr-1));
#endif
					if (addr + npages > end) {
#ifdef	DEBUG_GETDVMA
						GPRINTF("-no\n");
#endif
						continue;
					}
				}
#endif VAC
#ifdef	DEBUG_GETDVMA
				GPRINTF("-yes\n");
#endif
				break;
			}
#ifdef	DEBUG_GETDVMA
			GPRINTF("-no\n");
#endif
		}
		if (mp->m_size != 0) {
			u_long addrx = addr;
			/*
			 * Let rmget do the rest of the work.
			 */
			addr = rmget(dvmamap, (long)npages, addr);
#ifdef	DEBUG
			if (chk_map_addr(addr, "rmget")) {
				printf("addrx=0x%x, mp=0x%x, 0x%x\n",
					addrx, mp->m_addr, mp->m_size);
				printf("addrlo=0x%x, addrhi=0x%x, align=0x%x\n",
					addrlo, addrhi, alignx);
			}
#endif	/* DEBUG */
		} else {
			addr = 0;
		}
#ifdef VAC
		if (vac && (addr == 0) && (align != (u_int) -1)) {
			align = (u_int) -1;
			goto again;
		}
#endif VAC
		if (addr == 0 && cansleep) {
#ifdef	DEBUG_GETDVMA
			GPRINTF ("getdvmapages: sleep on constrained alloc\n");
#endif
			dvmastats.sleeps++;
			mapwant(dvmamap) = 1;
			cv_wait(&map_cv(dvmamap), &maplock(dvmamap));
			goto again;
		}
		mutex_exit(&maplock(dvmamap));
	} else {
		if (cansleep) {
			addr = rmalloc_wait(dvmamap, npages);
#ifdef	DEBUG
			if (chk_map_addr(addr, "rmget")) {
				printf("addrlo=0x%x, addrhi=0x%x\n",
					addrlo, addrhi);
			}
#endif	/* DEBUG */
		} else {
			addr = rmalloc(dvmamap, npages);
#ifdef	DEBUG
			if (chk_map_addr(addr, "rmget")) {
				printf("addrlo=0x%x, addrhi=0x%x\n",
					addrlo, addrhi);
			}
#endif	/* DEBUG */
		}
	}
	if (addr) {
		addr = mmu_ptob(addr);
		mutex_enter(&maplock(dvmamap));
		if (align != (u_int) -1) {
			dvmastats.align++;
		} else {
			dvmastats.unalign++;
		}
		mutex_exit(&maplock(dvmamap));
	} else {
		mutex_enter(&maplock(dvmamap));
		dvmastats.runouts++;
		mutex_exit(&maplock(dvmamap));
	}

	return (addr);
}

#ifdef	DEBUG
int
chk_map_addr(u_int addr, char * str)
{
	if ((addr != 0) && (addr < 0xfc000)) {
		printf("*** chk_map_addr(%s) failed: addr=0x%x\n", str, addr);
		return (1);
	}
	return (0);
}
#endif	/* DEBUG */

void
putdvmapages(u_long addr, int npages, struct map *dvmamap)
{
	addr = mmu_btop(addr);
	rmfree(dvmamap, (long) npages, addr);
}

static struct {
	u_int   runouts;
	u_int   sleeps;
	u_int   align;
	u_int   unalign;
} kncstats;

u_long
get_kncmap_pages(int npages, u_int align, int cansleep)
{
	u_long addr, mapaddr;

	if (cansleep)
		addr = rmalloc_wait(kncmap, npages);
	else
		addr = rmalloc(kncmap, npages);
	if (addr) {
		addr = mmu_ptob(addr);
		mutex_enter(&maplock(kncmap));
		if (align != (u_int) -1) {
			kncstats.align++;
		} else {
			kncstats.unalign++;
		}
		mutex_exit(&maplock(kncmap));
	} else {
		mutex_enter(&maplock(kncmap));
		kncstats.runouts++;
		mutex_exit(&maplock(kncmap));
	}
	return (addr);
}

int
locked_kaddr(caddr_t addr, u_int size, u_int addr_lo, u_int addr_hi)
{
	register struct knclist *kp;
	register u_long a;

	a = (u_long) addr;
	if (a >= (u_long) Sysbase && a <= (u_long) Syslimit &&
	    (addr_lo + size) < (u_int) Syslimit) {
		return (1);
	}

#ifdef	here_just_for_comment_different_from_sun4
	if ((cputype & CPU_ARCH) == SUN4_ARCH) {
		/*
		 * Onboard Ethernet page?
		 */
		if (a >= (u_long) (0-ptob(1))) {
			return (2);
		}
	}
#endif

	mutex_enter(&knc_lock);
	for (kp = knclist; kp != 0; kp = kp->knc_next) {
		if (a >= kp->knc_addr && a < kp->knc_addr + kp->knc_size) {
			break;
		}
	}
	mutex_exit(&knc_lock);
	/*
	 * The address is in the kncmap.
	 *
	 * Better make sure that the specified
	 * device can actually get at this address
	 */
	if (kp && addr_lo <= a && (a + size) < addr_hi)
		return (2);
	return (0);
}

/*
 * Allocate threads and stacks for interrupt handling.
 */
#define	NINTR_THREADS	(LOCK_LEVEL-1)	/* number of interrupt threads */
#ifdef REDCHECK
#	define	INTR_STACK_SIZE	(roundup(8192 + PAGESIZE, PAGESIZE))
#else
#	define	INTR_STACK_SIZE	(roundup(8192, PAGESIZE))
#endif /* REDCHECK */

void
init_intr_threads(cp)
	struct cpu *cp;
{
	int i;

	for (i = 0; i < NINTR_THREADS; i++)
		(void) thread_create_intr(cp);

	cp->cpu_intr_stack = (caddr_t)segkp_get(segkp, INTR_STACK_SIZE,
		KPD_HASREDZONE | KPD_NO_ANON | KPD_LOCKED) +
		INTR_STACK_SIZE - SA(MINFRAME);
}

void
init_clock_thread()
{
	kthread_id_t tp;
	struct cpu *cpu = CPU;

	/*
	 * Create clock interrupt thread.
	 * The state is initially TS_FREE.  Think of this thread on
	 * a private free list until it runs.
	 */
	tp = thread_create(NULL, INTR_STACK_SIZE, NULL, NULL, 0,
		&p0, TS_FREE, 0);
	tp->t_stk -= SA(MINFRAME);
	tp->t_flag |= T_INTR_THREAD;	/* for clock()'s tick checking */
	tp->t_cpu = cpu;
	tp->t_pri = v.v_nglobpris - 1 - LOCK_LEVEL + CLOCK_LEVEL;

	/*
	 * XXX - Set this is locore.s when ITR works.
	 */
	tp->t_affinity = CPUSET(cpu->cpu_id);
	tp->t_affinitycnt = 1;
	clock_thread = tp;
}

static void
setup_kvpm()
{
	struct pte *tpte;
	u_int va;
	int i = 0;
	u_int pages = 0;
	u_int lastpfnum = -1;

	for (va = KERNELBASE; va < (u_int)econtig; va += PAGESIZE) {
		mutex_enter(&hat_mutex);
		tpte = (struct pte *)srmmu_ptefind(&kas, (caddr_t)va);
		mutex_exit(&hat_mutex);
		if (pte_valid(tpte)) {
			if (lastpfnum == -1) {
				lastpfnum = tpte->PhysicalPageNumber;
				kvtopdata.kvtopmap[i].kvpm_vaddr = va;
				kvtopdata.kvtopmap[i].kvpm_pfnum = lastpfnum;
				pages = 1;
			} else if (lastpfnum+1 == tpte->PhysicalPageNumber) {
				lastpfnum = tpte->PhysicalPageNumber;
				pages++;
			} else {
				kvtopdata.kvtopmap[i].kvpm_len = pages;
				lastpfnum = tpte->PhysicalPageNumber;
				pages = 1;
				i++;
				if (i >= NKVTOPENTS) {
					cmn_err(CE_WARN, "out of kvtopents");
					break;
				}
				kvtopdata.kvtopmap[i].kvpm_vaddr = va;
				kvtopdata.kvtopmap[i].kvpm_pfnum = lastpfnum;
			}
		} else if (lastpfnum != -1) {
			lastpfnum = -1;
			kvtopdata.kvtopmap[i].kvpm_len = pages;
			pages = 0;
			i++;
			if (i >= NKVTOPENTS) {
				cmn_err(CE_WARN, "out of kvtopents");
				break;
			}
		}
	}

	if (pages)
		kvtopdata.kvtopmap[i].kvpm_len = pages;

	kvtopdata.pagesize = MMU_PAGESIZE;

	mutex_enter(&hat_mutex);
	tpte = (struct pte *)srmmu_ptefind(&kas, (caddr_t)&kvtopdata);
	mutex_exit(&hat_mutex);
	msgbuf.msg_map = (tpte->PhysicalPageNumber << MMU_PAGESHIFT) |
		((u_int)(&kvtopdata) & MMU_PAGEOFFSET);
}


/*
 * Called from dumpsys() to ensure the kvtopdata is in the dump.
 *
 * XXX  Not entirely convinced we need to do this specially ..
 */
void
dump_kvtopdata(void)
{
	caddr_t		i, j;
	struct pte	*tpte;

	i = (caddr_t)(((u_int)&kvtopdata) & MMU_PAGEMASK);
	for (j = (caddr_t)&kvtopdata + sizeof (kvtopdata); i < j;
	    i += MMU_PAGESIZE) {
		mutex_enter(&hat_mutex);
		tpte = (struct pte *)srmmu_ptefind(&kas, i);
		mutex_exit(&hat_mutex);
		dump_addpage(tpte->PhysicalPageNumber);
	}
}

/*
 * Architecures with a vac use this routine to quickly make
 * a vac-aligned mapping.  We don't have a vac, so we don't
 * care about that - just make this simple.
 */
caddr_t
ppmapin(pp, vprot, avoid)
	register struct page *pp;
	register u_int vprot;
	register caddr_t avoid;
{
	u_long a;
	caddr_t va;
#ifdef lint
	avoid = avoid;
#endif

	a = rmalloc_wait(kernelmap, (long)CLSIZE);
	va = kmxtob(a);

	hat_memload(kas.a_hat, &kas, va, pp, vprot, PTELD_LOCK | PTELD_NOSYNC);

	return (va);
}

void
ppmapout(va)
	register caddr_t va;
{
	hat_unload(&kas, va, PAGESIZE);
	rmfree(kernelmap, (size_t)CLSIZE, (ulong_t)btokmx(va));
}

#ifdef sun4m
/*
 * FIXME -- this asynchronous fault handling code will have
 * to be modified wherever necessary, so that it runs for 5.0MT.
 * It was originally implemented for 4.1PSMP.
 */
/*
 * a macro used by async() to
 * atomically set system_fatal and
 * log info about the fault,
 * to be printed later when we panic.
 */
#define	SYS_FATAL_FLT(TYPE) \
	if (!atomic_tas(&system_fatal)) { \
		sys_fatal_flt.aflt_type = TYPE; \
		sys_fatal_flt.aflt_subtype = subtype; \
		sys_fatal_flt.aflt_stat = afsr; \
		sys_fatal_flt.aflt_addr0 = afar0; \
		sys_fatal_flt.aflt_addr1 = afar1; \
	}

/*
 * FIXME -- any locking mods needed for asynchronous fault handling???
 *  At least, I can think of one right now.  We need to grab all locks
 * before panicing.
 */
/*
 * Asynchronous fault handler.
 * This routine is called to handle a hard level 15 interrupt,
 * which is broadcasted to all CPUs.
 * Since the highest level thread which can obtain the baton
 * lock is level 13, this routine does not have the baton lock.
 * All fatal failures are completely handled by this routine
 * (by panicing).  Since handling non-fatal failures would access
 * data structures which are not consistent at the time of this
 * interrupt, these non-fatal failures are handled later in a
 * soft interrupt at a lower level.
 */

sun4m_l15_async_fault()
{
	u_int sipr;	/* System Interrupt Pending Register */
	u_int afsr;	/* an Asynchronous Fault Status Register */
	u_int afar0;	/* first Asynchronous Fault Address Reg. */
			/* second Asynchronous Fault Address Reg. */
	u_int afar1 = 0;
	u_int aerr0 = 0;	/* MXCC error register <63:32> */
	u_int aerr1 = 0;	/* MXCC error register <31:0>  */
	int cpuid = 0;
	u_int mid;		/* MID field */
	u_int subtype = 0;	/* module error fault subtype */
	u_int aflt_regs[4];
	int is_watchdog;
	int parity_err;

	/* read the System Interrupt Pending Register */
	sipr = *(u_int *)v_sipr_addr;

#ifdef FIXME
	/*
	 * I think this is bogus. what if the other cpu comes after
	 * sipr has been cleared?
	 */

	/*
	 * If NONE of the interesting bits is set, then someone else
	 * took a watchdog and managed to clear his error. Dive back
	 * into the boot prom, permanently.
	 */
	if ((sipr & SIR_ASYNCFLT) == 0)
		prom_stopcpu(0);
#endif FIXME

#ifdef	MP
	/*
	 * Get the CPU ID.  Note that we can't simply pull this
	 * out of the PERCPU area because, at the time of this
	 * interrupt the wrong PERCPU area may be mapped in, due
	 * to the fact that the system cache consistency code
	 * will change the context temporarly without also updating
	 * the PERCPU mapping.
	 */
	cpuid = getprocessorid();
#endif	MP

	/*
	 * Handle ECC asynchronous faults first, because there is
	 * a minute possibility that this handler could cause
	 * further ECC faults (when storing non-fatal fault info
	 * in memory) before the first ECC fault is handled.
	 */

	/*
	 * Heisenberg's uncertainty principle as applied to
	 * mem I/F asynchronous faults:  Since the vac flush
	 * code that maintains consistency across various CPUs
	 * must be fast, it does not flush write buffers whenever
	 * it changes contexts temporarly.  A side effect is that
	 * it is not possible to tell which context is responsible
	 * for mem I/F faults.  Thus, if we ever wanted to do
	 * something other than panicing for timeout or bus errors,
	 * (for user accesses), we would still be forced to panic
	 * when the m-bus address does not have a page struct
	 * associated with it.
	 */
	if (sipr & SIR_ECCERROR) {
		/* read the ECC Memory Fault Address Register 0 */
		afsr = *(u_int *)EFSR_VADDR;
		afar0 = *(u_int *)EFAR0_VADDR;
		afar1 = *(u_int *)EFAR1_VADDR;

#ifdef MP
		/*
		 * The CPU running this code is responsible if
		 * the MID field is 0xF (the case when there is
		 * only one CPU in the system), or if the MID field
		 * corresponds to cpuid.
		 * If the MID field is 0x0, then DVMA was the master,
		 * and cpu 0 is arbitrarly assigned to be
		 * responsible.
		 */
		mid = (afar0 & EFAR0_MID) >> EFAR0_MID_SHFT;
		if ((mid == 15) || ((mid&3) == cpuid)) {
#endif	MP
			/* unlock these registers */
			*(u_int *)EFSR_VADDR = 0;

			/*
			 * Multiple errors, uncorrectable errors,
			 * and timeout errors are fatal to the system.
			 * One could argue that uncorrectable errors
			 * could simply be handled by killing off
			 * all processes which have mappings to the
			 * page affected, but this doesn't make
			 * much sence for ECC.  Besides, that
			 * approach might cause flakey behaviour
			 * when certain essential system daemons
			 * are killed off.
			 */
			if (curthread->t_nofault) {
				;
			} else if (afsr & EFSR_TO) {
				SYS_FATAL_FLT(AFLT_MEM_IF)
			} else if ((impl_mem == MC_EMC) &&
					(afsr & EFSR_SE)) {
				SYS_FATAL_FLT(AFLT_MEM_IF)
			} else if (afsr & EFSR_UE){
				if (afar0 & EFAR0_S) {
					SYS_FATAL_FLT(AFLT_MEM_IF)
				} else {
					handle_aflt(cpuid, AFLT_MEM_IF, afsr,
						    afar0, afar1);
				}
			} else if (afsr & EFSR_CE) {
				handle_aflt(cpuid, AFLT_MEM_IF, afsr,
					    afar0, afar1);
			} else {
				SYS_FATAL_FLT(AFLT_MEM_IF)
			}
#ifdef	MP
		}
#endif	MP
	}

	if (sipr & SIR_M2SWRITE) {

		/* gather MtoS error information */
		afsr = *(u_int *)MTS_AFSR_VADDR;
		afar0 = *(u_int *)MTS_AFAR_VADDR;
#ifdef	MP

		/*
		 * The CPU running this code is responsible if
		 * the MID field is 0xF (the case when there is
		 * only one CPU in the system), or if the MID field
		 * corresponds to cpuid.
		 */
		mid = (afsr & MTSAFSR_MID) >> MTSAFSR_MID_SHFT;
		if ((mid == 0xF) || ((mid & 0x3) == cpuid)) {
#endif	MP
			/* unlock these registers */
			*(u_int *)MTS_AFSR_VADDR = 0;

			if (pokefault == -1) {
				;
			} else if (afsr & MTSAFSR_S) {
				if (afsr & (MTSAFSR_TO | MTSAFSR_BERR))
					handle_aflt(cpuid, AFLT_M_TO_S,
					    afsr, afar0, 0);
				else
					SYS_FATAL_FLT(AFLT_M_TO_S)
			} else if (afsr & MTSAFSR_ME) {
				SYS_FATAL_FLT(AFLT_M_TO_S);
			} else {
				handle_aflt(cpuid, AFLT_M_TO_S, afsr, afar0, 0);
			}
#ifdef	MP
		}
#endif	MP
	}

	if (sipr & SIR_VMEERROR) {
		/* gather VME error information */
		afsr = *(u_int *)VFSR_VADDR;
		afar0 = *(u_int *)VFAR_VADDR;

#ifdef MP
		/*
		 * CPU 0 is arbitrarly chosen to be responsible for
		 * this fault, since we can't tell which module
		 * caused it.  It doesn't make sense to make whoever
		 * holds the baton responsible because the state of
		 * who holds the baton is unstable in this interrupt
		 * thread.
		 */
		if (cpuid == 0) {
#endif	MP

			/* unlock these registers */
			*(u_int *)VFSR_VADDR = 0;

			if (pokefault == -1) {
				;
			} else if (afsr & (VFSR_ME | VFSR_S | VFSR_WB)) {
				SYS_FATAL_FLT(AFLT_S_TO_VME)
			} else {
				handle_aflt(cpuid, AFLT_S_TO_VME, afsr,
					    afar0, afar1);
			}
#ifdef	MP
		}
#endif	MP
	}

	if (sipr & SIR_MODERROR) {

		/*
		 * If the mmu's "watchdog reset" bit is set,
		 * dive back into the prom.
		 */
		if (mmu_chk_wdreset() != 0)
			prom_stopcpu(0);

		/*
		 * read the asynchronous fault registers for all
		 * the MMU/cache modules of this cpu.  note that
		 * this code assumes there is a maximum of two
		 * such modules, because this is a hardware limit
		 * for galaxy.
		 */
		(void) mmu_getasyncflt((u_int *)aflt_regs);

		is_watchdog = 1;

		if (viking) {
			if (mxcc) {

		                /*
				 * a store buffer error (SB; bit 15 of MFSR)
				 * will cause both a trap 0x2b and a broadcast
				 * l15 (module error) interrupt.  The trap
				 * will be taken first, but afterwards there
				 * will be a pending l15 interrupt waiting for
				 * this module. We may have to do something for
				 * SB error here. But right now, we just assume
				 * that trap handler will take care of the SB
				 * error.  ignore SB error for now.
				 */

				/*
				 * We check the AFSR for this module to see
				 * if it has a valid asynchronous fault. The
				 * Async fault information is kept in MXCC
				 * error register
				 */
				if (((afsr = aflt_regs[2]) != -1) &&
					(afsr & MXCC_ERR_EV)) {
					afar0 = aflt_regs[3];
					parity_err = pac_parity_chk_dis(
							aflt_regs[0], afsr);
					if (curthread->t_nofault &&
						!parity_err) {
						;
					} else {
						SYS_FATAL_FLT(AFLT_MODULE)
					}
					is_watchdog = 0;
				}
			} else {

			/*
			 * If there is a viking only module, the async
			 * fault (l15) will occur in the case of watchdog
			 * reset (which has been taken care of) or SB error.
			 * In the case of viking only system, a l15 mod error
			 * will be broadcated for SB error after SB trap
			 * currently, we panic the system when trap occurs
			 * ignore SB case for now.
			 */
				is_watchdog = 0;
			}
		} else { /* ROSS case */

		/*
		 * Check the first (and possibly only) module for
		 * this CPU.  This module has the lowest MID
		 */

			if ((afsr = aflt_regs[0]) & AFSREG_AFV) {
				afar0 = aflt_regs[1];
				subtype = AFLT_LOMID;
				/*
				 * MODULE asynchronous faults are always
				 * fatal, unless we have nofault set,
				 * because we can't tell whether it was
				 * due to a supervisor access or not, and
				 * because even a user access might mean
				 * that the cache consistency/snooping
				 * could have been compromised.
				 */
				if (!curthread->t_nofault) {
					SYS_FATAL_FLT(AFLT_MODULE)
				}
				is_watchdog = 0;
			}

			/*
			 * If there is only one module for this CPU,
			 * mmu_getasyncflt will store a -1 in aflt_regs[2].
			 * If not -1 then we check the AFSR for this second
			 * module to see if it has a valid asynchronous
			 * fault.
			 */
			if (((afsr = aflt_regs[2]) != -1) &&
				(afsr & AFSREG_AFV)) {
				afar0 = aflt_regs[3];
				subtype = AFLT_HIMID;

				/*
				 * MODULE asynchronous faults are
				 * always fatal.
				 */
				if (!curthread->t_nofault) {
					SYS_FATAL_FLT(AFLT_MODULE)
				}
				is_watchdog = 0;
			}
		}

		/*
		 * If we had a "MODERR" bit set, and did not
		 * see our watchdog bit, and did not see any
		 * async fault valid stuff, then assume someone
		 * else got a watchdog. Bletch.
		 */
		if (is_watchdog)
			prom_stopcpu(0);
	}

#ifdef	MP
	/*
	 * Here is where all CPUs synchronize.
	 * The synchronization master is CPU 0.  CPU 0 waits for
	 * each CPU that responded to reset its entry in
	 * aflt_sync, before it sets aflt_sync_go.
	 */
	if (cpuid == 0) {
		register int ps = procset;
		register int i;
		for (i = 1; i < NCPU; i++)
			if (ps & (1<<i))
				while (aflt_sync[i] == 0)
					;
		for (i = 1; i < NCPU; i++) {
			if (ps & (1<<i))
				aflt_sync[i] = 0;
			flush_writebuffers();
		}
	} else {
		aflt_sync[cpuid] = 1;
		flush_writebuffers();
		while (aflt_sync[cpuid])
			;
	}
#endif	MP

	/*
	 * Handle the nofault case by setting aflt_ignored so
	 * that the probe routine knows that something went
	 * wrong.  It is the responsibility of the probe routine
	 * to reset this variable.
	 */
	if (pokefault == -1) {
		pokefault = 1;
		return;
	}

	/*
	 * If system_fatal is set, then CPU 0 takes care of
	 * panicing.  All other CPUs return to the boot prom
	 * for re-start recovery.
	 */
	if (system_fatal) {
#ifdef	MP
		if (cpuid != 0) {
			(void) prom_stopcpu(0);
		} else {
#endif	MP
			afsr = sys_fatal_flt.aflt_stat;
			afar0 = sys_fatal_flt.aflt_addr0;
			afar1 = sys_fatal_flt.aflt_addr1;
			aerr0 = sys_fatal_flt.aflt_err0;
			aerr1 = sys_fatal_flt.aflt_err1;

			cmn_err(CE_CONT, "fatal system fault: sipr=%x\n", sipr);

			switch (sys_fatal_flt.aflt_type) {
			case AFLT_MODULE:
				cmn_err(CE_CONT, "Async Fault from module: ");
				cmn_err(CE_CONT, "%x afar=%x\n", afsr, afar0);
				log_module_err(afsr, afar0);
				break;
			case AFLT_MEM_IF:
				cmn_err(CE_CONT, "Async Fault from memory: ");
				cmn_err(CE_CONT, "afsr=%x afar=%x %x\n",
					afsr, afar0, afar1);
				log_mem_err(afsr, afar0, afar1);
				break;
			case AFLT_M_TO_S:
				cmn_err(CE_CONT, "Async Fault from M-to-S: ");
				cmn_err(CE_CONT, "afsr=%x afar=%x\n",
					afsr, afar0);
				log_mtos_err(afsr, afar0);
				break;
			case AFLT_S_TO_VME:
				cmn_err(CE_CONT, "Async Fault from S-to-VME: ");
				cmn_err(CE_CONT, "afsr=%x afar=%x\n",
					afsr, afar0);
				log_stovme_err(afsr, afar0);
				break;

			default:
				cmn_err(CE_CONT, "Unknown Fault type %d; ");
				cmn_err(CE_CONT, "afsr=%x afar=%x %x\n",
					sys_fatal_flt.aflt_type, afsr,
					afar0, afar1);
				break;
			}
			cmn_err(CE_PANIC, "Fatal Asynchronous Fault\n");

			/* NOTREACHED */
#ifdef	MP
		}
#endif	MP
	}
}
#endif sun4m

#ifdef sun4m
/*
 * This routine is called by autovectoring a soft level 12
 * interrupt, which was sent by handle_aflt to process a
 * non-fatal asynchronous fault.
 */
/* XXX - clean this up for Sunergy */
process_aflt()
{
	u_int tail;
	register proc_t *pp = ttoproc(curthread);
	u_int afsr;
	u_int afar0;
	u_int afar1;
	u_int cpuid = curthread->t_cpu->cpu_id;
	int ce = 0;

	/*
	 * While there are asynchronous faults which have
	 * accumulated, process them.
	 * There shouldn't be a problem with the race condition
	 * where this loop has just encountered the exit
	 * condition where a_head == a_tail, but before process_aflt
	 * returns it is interrupted by a level 15 interrupt
	 * which stores another asynchronous fault to process.
	 * In this (rare) case, we will just take another level 13
	 * interrupt after returning from the current one.
	 */
	while (a_head[cpuid] != a_tail[cpuid]) {
		/*
		 * Point to the next asynchronous fault to process.
		 */
		tail = ++(a_tail[cpuid]) % MAX_AFLTS;
		a_tail[cpuid] = tail;

		afsr = a_flts[cpuid][tail].aflt_stat;
		afar0 = a_flts[cpuid][tail].aflt_addr0;
		afar1 = a_flts[cpuid][tail].aflt_addr1;

		/*
		 * Process according to the type of write buffer
		 * fault.
		 */
		switch (a_flts[cpuid][tail].aflt_type) {

		case	AFLT_MEM_IF:
			/* only correctable are non-fatal */
			if (afsr & EFSR_CE)
				ce = 1;		/* XXX Why do we need this?? */
			log_mem_err(afsr, afar0, afar1);
			if (afsr & EFSR_UE){
				if (fix_nc_ecc(afsr, afar0, afar1) == -1) {
					cmn_err(CE_CONT, "AFSR = 0x%x, ");
					cmn_err(CE_CONT, "AFAR0 = 0x%x, ");
					cmn_err(CE_CONT, "AFAR1 = 0x%x\n",
						afsr, afar0, afar1);
					cmn_err(CE_PANIC, "Asynchronous fault");
				}
			}
			/*
			 * XXX - A future enhancement may be to
			 * "retire" pages which have memory which
			 * is going bad.  This could be done by
			 * defining a new I/F in vm_page.c which
			 * puts a page on a "retired" list.
			 * Some design issues to ressolve:
			 * 1. How do pages remain retired across
			 * boots?
			 * 2. Can we do anything about pages which
			 * don't have a corresponding page struct?
			 * - probably too much work.
			 * 3. What criteria do we use to decide to
			 * retire a page?  Any page which gets a
			 * correctable ECC error?  Any page which
			 * results in another ECC error when tested?
			 * 4. What limit on number of pages that
			 * can be retired?  System configurable?
			 */
			break;
		case	AFLT_M_TO_S:
			cmn_err(CE_WARN, "M-to-S Asynchronous fault due to ");
			cmn_err(CE_CONT, "user write - non-fatal\n");
			log_mtos_err(afsr, afar0);
			/*
			 * We want to kill off the process that
			 * performed the write that caused this
			 * asynchronous fault.  Since all asynchronous
			 * faults are handled here before we switch
			 * processes, we know which process is
			 * responsible.  The case where the cache
			 * flush code causes write buffers to fill
			 * (and async. fault later occurrs in the
			 * orig. context) is not a problem, because
			 * only the AFLT_MEM_IF case is affected
			 * since only main memory is cached in sun4m
			 */
			psignal(pp, SIGBUS);
			break;
		case	AFLT_S_TO_VME:
			/*
			 * There's not much we can do in this case,
			 * since we can't even tell which CPU issued
			 * the write which caused the asynchronous
			 * fault.
			 */
			cmn_err(CE_WARN, "VME Asynchronous fault due to user ");
			cmn_err(CE_CONT, "write - non-fatal\n");
			log_stovme_err(afsr, afar0);
			break;

		default:
			/*
			 * Since these are supposed to be non-fatal
			 * asynchronous faults, just ignore any
			 * bogus ones.
			 */
			break;
		}
		/*
		 * Nitty-Gritty details can be obtained from the
		 * asynchronous faults registers, and may be useful
		 * by an "expert."
		 */
		cmn_err(CE_WARN, "AFSR = 0x%x, AFAR0 = 0x%x, AFAR1 = 0x%x\n",
			afsr, afar0, afar1);
		ce = 0;
	}
	return (1);
}
#endif sun4m

/*
 * This routine is called by autovectoring a soft level 12
 * interrupt, which was sent by handle_aflt to process a
 * non-fatal asynchronous fault.
 */

/*
 * async() calls this routine to store info. for a particular
 * non-fatal asynchronous fault in this CPU's queue of
 * asynchronous faults to be handled, and to invoke a level-12
 * interrupt thread to process this fault.
 */
handle_aflt(cpu_id, type, afsr, afar0, afar1)
	u_int cpu_id;	/* CPU responsible for this fault */
	u_int type;	/* type of asynchronous fault */
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register 0 */
	u_int afar1;	/* Asynchronous Fault Address Register 1 */
{
	u_int head;

	/*
	 * Increment the head of the circular queue of fault
	 * structures by 1 (modulo MAX_AFLTS).
	 */
	head = ++(a_head[cpu_id]) % MAX_AFLTS;
	a_head[cpu_id] = head;
	if (head == a_tail[cpu_id])
		cmn_err(CE_PANIC, "Overflow of asynchronous faults.");
		/* NOTREACHED */

	/*
	 * Store the asynchronous fault information supplied.
	 */
	a_flts[cpu_id][head].aflt_type = type;
	a_flts[cpu_id][head].aflt_stat = afsr;
	a_flts[cpu_id][head].aflt_addr0 = afar0;
	a_flts[cpu_id][head].aflt_addr1 = afar1;

	/*
	 * Send a soft directed interrupt at level AFLT_HANDLER_LEVEL
	 * to onesself to process this non-fatal asynchronous
	 * fault.
	 */
	send_dirint(cpu_id, AFLT_HANDLER_LEVEL);
}

log_module_err(afsr, afar0)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register */
{
	if (afsr & MMU_AFSR_BE)
		cmn_err(CE_WARN, "\tM-Bus Bus Error\n");
	if (afsr & MMU_AFSR_TO)
		cmn_err(CE_WARN, "\tM-Bus Timeout Error\n");
	if (afsr & MMU_AFSR_UC)
		cmn_err(CE_WARN, "\tM-Bus Uncorrectable Error\n");
	if (afsr & MMU_AFSR_AFV)
		cmn_err(CE_WARN, "\tPhysical Address = (space %x) %x\n",
		    (afsr&MMU_AFSR_AFA)>>MMU_AFSR_AFA_SHIFT, afar0);
}

char *nameof_siz[] = {
	"byte", "short", "word", "double", "quad", "line", "[siz=6?]",
	"[siz=7?]",
};

char *nameof_ssiz[] = {
	"word", "byte", "short", "[ssiz=3?]", "quad", "line", "[ssiz=6?]",
	"double",
};

log_mtos_err(afsr, afar0)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register */
{
	if (afsr & MTSAFSR_ME)
		cmn_err(CE_WARN, "\tMultiple Errors\n");
	if (afsr & MTSAFSR_S)
		cmn_err(CE_WARN, "\tError during Supv mode cycle\n");
	else
		cmn_err(CE_WARN, "\tError during User mode cycle\n");
	if (afsr & MTSAFSR_LE)
		cmn_err(CE_WARN, "\tLate Error\n");
	if (afsr & MTSAFSR_TO)
		cmn_err(CE_WARN, "\tTimeout Error\n");
	if (afsr & MTSAFSR_BERR)
		cmn_err(CE_WARN, "\tBus Error\n");
	cmn_err(CE_WARN, "\tRequested transaction: %s at (space %x) %x\n",
	    nameof_siz[(afsr & MTSAFSR_SIZ) >> MTSAFSR_SIZ_SHFT],
	    afsr & MTSAFSR_PA, afar0);
	cmn_err(CE_WARN, "\tSpecific cycle: %s xfer at %x:%x\n",
	    nameof_ssiz[(afsr & MTSAFSR_SSIZ) >> MTSAFSR_SSIZ_SHFT],
	    afsr & MTSAFSR_PA,
	    ((afar0 & ~0x1F) | ((afsr & MTSAFSR_SA) >> MTSAFSR_SA_SHFT)));
}

log_stovme_err(afsr, afar0)
	u_int afsr;	/* Asynchronous Fault Status Register */
	u_int afar0;	/* Asynchronous Fault Address Register */
{
	if (afsr & VFSR_TO) {
		cmn_err(CE_WARN, "\tVME address %x Timed Out\n", afar0);
	} else
	if (afsr & VFSR_BERR) {
		cmn_err(CE_WARN, "\tVME address %x received a BERR.\n", afar0);
	} else
	if (afsr & VFSR_WB) {
		cmn_err(CE_WARN, "\tIO Cache Write-Back Error at ");
		cmn_err(CE_CONT, "address %x\n", afar0);
	} else
		cmn_err(CE_WARN, "\tStrange S-to-VME error at %x\n", afar0);
}

/*
 * This table used to determine which bit(s) is(are) bad when an ECC
 * error occurrs.  The array is indexed by the 8-bit syndrome which
 * comes from the ECC Memory Fault Status Register.  The entries
 * of this array have the following semantics:
 *
 *	00-63	The number of the bad bit, when only one bit is bad.
 *	64	ECC bit C0 is bad.
 *	65	ECC bit C1 is bad.
 *	66	ECC bit C2 is bad.
 *	67	ECC bit C3 is bad.
 *	68	ECC bit C4 is bad.
 *	69	ECC bit C5 is bad.
 *	70	ECC bit C6 is bad.
 *	71	ECC bit C7 is bad.
 *	72	Two bits are bad.
 *	73	Three bits are bad.
 *	74	Four bits are bad.
 *	75	More than Four bits are bad.
 *	76	NO bits are bad.
 * Based on "Galaxy Memory Subsystem SPECIFICATION" rev 0.6, pg. 28.
 */
char ecc_syndrome_tab[] =
{
76, 64, 65, 72, 66, 72, 72, 73, 67, 72, 72, 73, 72, 73, 73, 74,
68, 72, 72, 32, 72, 57, 75, 72, 72, 37, 49, 72, 40, 72, 72, 44,
69, 72, 72, 33, 72, 61,	 4, 72, 72, 75, 53, 72, 45, 72, 72, 41,
72,  0,	 1, 72, 10, 72, 72, 75, 15, 72, 72, 75, 72, 73, 73, 72,
70, 72, 72, 42, 72, 59, 39, 72, 72, 75, 51, 72, 34, 72, 72, 46,
72, 25, 29, 72, 27, 74, 72, 75, 31, 72, 74, 75, 72, 75, 75, 72,
72, 75, 36, 72,	 7, 72, 72, 54, 75, 72, 72, 62, 72, 48, 56, 72,
73, 72, 72, 75, 72, 75, 22, 72, 72, 18, 75, 72, 73, 72, 72, 75,
71, 72, 72, 47, 72, 63, 75, 72, 72,  6, 55, 72, 35, 72, 72, 43,
72,  5, 75, 72, 75, 72, 72, 50, 38, 72, 72, 58, 72, 52, 60, 72,
72, 17, 21, 72, 19, 74, 72, 75, 23, 72, 74, 75, 72, 75, 75, 72,
73, 72, 72, 75, 72, 75, 30, 72, 72, 26, 75, 72, 73, 72, 72, 75,
72,  8, 13, 72,	 2, 72, 72, 73,	 3, 72, 72, 73, 72, 75, 75, 72,
73, 72, 72, 73, 72, 75, 16, 72, 72, 20, 75, 72, 75, 72, 72, 75,
73, 72, 72, 73, 72, 75, 24, 72, 72, 28, 75, 72, 75, 72, 72, 75,
74, 12,	 9, 72, 14, 72, 72, 75, 11, 72, 72, 75, 72, 75, 75, 74,
};

log_async_err(afsr, afar)
	u_int afsr;
	u_int afar;
{
	/* XXX - change defines */
	if (afsr & MTSAFSR_LE)
		cmn_err(CE_WARN, "\tLate Error\n");
	if (afsr & MTSAFSR_BERR)
		cmn_err(CE_WARN, "\tBus Error\n");
	if (afsr & MTSAFSR_TO)
		cmn_err(CE_WARN, "\tTimeout\n");
	if (afsr & AFSREG_PERR)
		cmn_err(CE_WARN, "\tParity Error=%x\n", afsr & AFSREG_PERR);

	cmn_err(CE_WARN, "\tpa=%x\n", afar);
}

#ifdef sun4m

/*
 * Send a directed interrupt of specified level to a cpu.
 */

send_dirint(cpuix, int_level)
int	cpuix;			/* cpu to be interrupted */
int	int_level;		/* interrupt level */
{

	/*
	 * This is here to force the module write buffer to be flushed
	 * when the read access is done to the non-cacheable data
	 * Workwround for Ross hardware bug. Check for ross_hw_workaround2
	 * determines that this workaround is needed for Ross modules only.
	 */

	if (ross_hw_workaround2) {
		v_interrupt_addr[cpuix]->set_pend =
			1 << (int_level + IR_SOFT_SHIFT);
		ross_hd_bug = v_interrupt_addr[cpuix]->pend;
	} else {
		v_interrupt_addr[cpuix]->set_pend =
			1 << (int_level + IR_SOFT_SHIFT);
	}
}

/*
 * Clear a directed interrupt of specified level on a cpu.
 */

clr_dirint(cpuix, int_level)
int	cpuix;			/* cpu to be interrupted */
int	int_level;		/* interrupt level */
{
	v_interrupt_addr[cpuix]->clr_pend = 1 << (int_level + IR_SOFT_SHIFT);
}

#endif sun4m

#define	isspace(c)	((c) == ' ' || (c) == '\t' || (c) == '\n' || \
			    (c) == '\r' || (c) == '\f' || (c) == '\013')

static void
parse_str(str, args)
	register char *str;
	register char *args[];
{
	register int i = 0;

	while (*str && isspace(*str))
		str++;
	while ((i < 8) && (*str)) {
		args[i++] = str;
		while (*str && (!isspace(*str)))
			str++;
		if (*str)
			*str++ = '\0';
		while (*str && isspace(*str))
			str++;
	}
}

/*
 * Handler for monitor vector cmd -
 * For now we just implement the old "g0" and "g4"
 * commands and a printf hack.
 */
void
vx_handler(str)
	char *str;
{
	char *sargv[8];
	struct cmd_info {
		char	*cmd;
		int	func;
	};
#define	ENDADDR(a)	&a[sizeof (a) / sizeof (a[0])]
	static struct cmd_info vx_cmd[] = {
		"sync", 0,
	};
#define	vx_cmd_end	ENDADDR(vx_cmd)

	extern void	reestablish_curthread(void);
	extern int	set_tbr();
#ifdef sun4m
	extern u_int	cpu_nodeid[];
#endif sun4m
	register struct cmd_info *cp;
	register int    func;
	extern set_tbr();
	int oldtbr;
	int s;

	u_int psr;

	reestablish_curthread();
	s = splhigh();
	oldtbr = set_tbr(&scb);
	(void) splx(s);

#ifdef sun4m
	/*
	 * Set tbr to the appropriate value.
	 * See AGETCPU macro in srmmu/sys/mmu.h for more info.
	 * set_tbr performs splhi/splx equivalent, so we don't have to.
	 */
	switch (CPU->cpu_id) {
	case 0:
		oldtbr = set_tbr(&scb);
		break;
	default:
		oldtbr = set_tbr(V_TBR_ADDR_BASE + (CPU->cpu_id*MMU_PAGESIZE));
		break;
	}
#endif sun4m

	parse_str(str, sargv);
	func = -1;
	for (cp = (struct cmd_info *)vx_cmd;
	    cp < (struct cmd_info*)vx_cmd_end; cp++) {
		if (strcmp(sargv[0], cp->cmd) == 0) {
			func = cp->func;
			break;
		}
	}

	switch (func) {
	case 0:		/* sync */
		/*
		 * this prevents do_panic to go back to OBP
		 * again. OBP does not like us to go back
		 * from callbacks.
		 */
		nopanicdebug = 1;
		if (((psr = getpsr()) & 0xf00) >= 0xc00) {
			start_mon_clock();
		}

		cmn_err(CE_PANIC, "zero");
		/*NOTREACHED*/

	default:
		prom_printf("Don't understand '%s'\n", str);
	}
	s = splhigh();
	set_tbr(oldtbr);
	(void) splx(s);
}

/* XXX - Move to some other file (like hat_srmmu.c?) */

/*
 * If L1PT is within the mapping range of the level3 page table
 * ptr refered to by pte, set L1_pte to the appropriate entry
 * in the pte array.
 */
set_L1PT_pte(curr_l3_addr, pte)
	u_int curr_l3_addr;
	struct pte *pte;
{
	if ((u_int) L1PT >= curr_l3_addr &&
	    (u_int) L1PT < (curr_l3_addr + L3PTSIZE)) {
		L1PT_pte = pte + ((u_int) L1PT % L3PTSIZE) / MMU_PAGESIZE;
	}
}

static u_int
calc_memsize(void)
{
	struct memlist *memp;
	register u_int found = 0;

	for (memp = phys_install; memp; memp = memp->next)
		found += memp->size;
	return (found);
}

#ifdef VAC
/*
 * This only gets called when we crash.
 * No point in pushing it down into
 * assembly code.
 */
void
vac_flushall()
{
	XCALL_PROLOG
	vac_ctxflush(0);	/* supv and ctx 0 */
	vac_usrflush();		/* user */
	XCALL_EPILOG
}
#endif VAC

/*
 * This routine has now been implemented in assembly, but keep it
 * around anyway for a while for debugging purposes.
 */
#ifdef	MP
#ifdef	XXX
void
new_interrupt_target()
{
	u_int cur_cpu, new_target;
	u_int saved_cpu, idle_cpu;
	struct cpu *cpup;

	if (ncpus == 1)
		return;

	/*
	 * Note that save_cpu indicates the current CPU which
	 * the ITR is set to, since this routine is run when
	 * an interrupt occurrs.
	 */
	saved_cpu = cur_cpu = getprocessorid();
	idle_cpu = last_idle_cpu;

	/*
	 * The strategy is to try to make the most recently
	 * idle CPU be the target of interrupts, with the
	 * exception that the current CPU is not to be chosen
	 * as a target because this could result in race
	 * conditions.  In that case, we start searching for
	 * the next CPU that exists, and let it be the new
	 * target.
	 */
	if (idle_cpu != cur_cpu)
		new_target = idle_cpu;
	else {
		while ((new_target = (cur_cpu++) % NCPU) != cur_cpu) {
			cpup = cpu[new_target];
			if (cpup != NULL && (cpup->cpu_flags & CPU_EXISTS))
				break;
		}
	}

	/*
	 * Only need to set the ITR when it will be set to a
	 * different target.
	 */
	if (new_target != saved_cpu)
		set_interrupt_target(new_target);
}
#endif	XXX
#endif MP
#ifdef sun4m
/*
 * set_last_idle_cpu is merely a wrapper that gets called from
 * idle(). In other than sun4m/MP land, it is an empty routine.
 */
void
set_last_idle_cpu()
{
#ifdef  MP
	last_idle_cpu = getprocessorid();
#endif
}
#endif sun4m

/*
 * XXX These probably ought to live somewhere else - how about vm_machdep.c?
 * XXX They are called from mem.c
 */

/*
 * Convert page frame number to an OBMEM page frame number
 * (i.e. put in the type bits -- zero for this implementation)
 */
int
impl_obmem_pfnum(int pf)
{
	return (pf);
}

/* XXX */
void
sun4d_stub_nopanic()
{
	prom_printf("sun4d_stub_nopanic: called at pc 0x%x\n", caller());
}

/*
 * A run-time interface to the MAKE_PFNUM macro.
 */
impl_make_pfnum(struct pte *pte)
{
	return (MAKE_PFNUM(pte));
}

#ifdef sun4m
/*
 * Given a pte, return an address and a type based
 * on the pte. The address takes on a set of units
 * based on the type of the pte.
 */

int
pte2atype(void *p, u_long offset, u_long *addrp, u_int *type)
{
	struct pte *pte = (struct pte *) p;
	u_long endpfnum = MAKE_PFNUM(pte) + mmu_btop(offset);

	switch (impl_bustype(endpfnum)) {
	case BT_OBMEM:
		/*
		 * The address is the physical page frame number
		 */
		*addrp = endpfnum;
		*type = SP_OBMEM;
		break;

	case BT_OBIO:
		/*
		 * The address is the physical page frame number
		 */
		*addrp = endpfnum;
		*type = SP_OBIO;
		break;

	case BT_VME:
	{
		u_long vme_bustype = PTE_BUSTYPE(endpfnum);
		u_long vme_pa = mmu_ptob(endpfnum);
		int wide = ((vme_bustype == VME_D32_USR) ||
			(vme_bustype == VME_D32_SUPV));

		/*
		 * VMEA16 space is stolen from the top 64k of VMEA24 space,
		 * and VMEA24 space is stolen from the top 16mb of VMEA32
		 * space.
		 */
		if (vme_pa >= (u_int)VME16_BASE) {
			*type = (wide)? SP_VME16D32 : SP_VME16D16;
			vme_pa &= (u_int)VME16_MASK;
		} else if (vme_pa >= VME24_BASE) {
			*type = (wide)? SP_VME24D32 : SP_VME24D16;
			vme_pa &= VME24_MASK;
		} else {
			*type = (wide)? SP_VME32D32 : SP_VME32D16;
		}
		*addrp = vme_pa;
		break;
	}

	default:
		return (DDI_FAILURE);
		/*NOTREACHED*/
	}
	return (DDI_SUCCESS);
}

/* #define	DEBUG_FIXIMP	1 */
#ifdef	DEBUG_FIXIMP
static int debug_fiximp = 0;
#define	PROM_PRINTF	if (debug_fiximp) prom_printf
#else
#define	PROM_PRINTF
#endif	/* DEBUG_FIXIMP */

static int
getintprop(dnode_t node, char *name, int deflt)
{
	int	value;

	switch (prom_getproplen(node, name)) {
	case 0:
		value = 1;	/* boolean properties */
		break;

	case sizeof (int):
		(void) prom_getprop(node, name, (caddr_t)&value);
		break;

	default:
		value = deflt;
		break;
	}

	return (value);
}

/*
 * Set the magic constants of the implementation
 */
static void
fiximp_obp(void)
{
	static struct {
		char	*name;
		int	*var;
	} prop[] = {
#ifdef	BCOPY_BUF
		"bcopy?",		&bcopy_buf,
#endif
		"cache-line-size",	&vac_linesize,
		"cache-nlines",		&vac_nlines,
	};
	register dnode_t rootnode, cpunode, vmenode, iommunode;
	auto dnode_t sp[OBP_STACKDEPTH];
	register int i, a;
	pstack_t *stk;

	rootnode = prom_rootnode();
	/*
	 * Find the first 'cpu' node - assume that all the
	 * modules are the same type - at least when we're
	 * determining magic constants.
	 */
	stk = prom_stack_init(sp, OBP_STACKDEPTH);
	cpunode = prom_findnode_bydevtype(rootnode, "cpu", stk);
	prom_stack_fini(stk);

	for (i = 0; i < sizeof (prop) / sizeof (prop[0]); i++) {
		PROM_PRINTF("property '%s' default 0x%x",
			prop[i].name, *prop[i].var);
		if ((a = getintprop(cpunode, prop[i].name, -1)) != -1) {
			*prop[i].var = a;
			PROM_PRINTF(" now set to 0x%x", a);
		}
		PROM_PRINTF("\n");
	}

	/* 'cache' is set early in the module setup code */
	if (cache & CACHE_VAC)
		vac = 1;

	/*
	 * Does this implementation possess an iommu?
	 */
	iom = 0;
	iommunode = prom_childnode(rootnode);
	do {
		if (prom_getnode_byname(iommunode, "iommu"))
			break;
		iommunode = prom_nextnode(iommunode);
	} while (iommunode > (dnode_t)0);

	if (iommunode > (dnode_t)0) {

		iom = 1;
#ifdef	IOC
		/*
		 * Ok, we found an iommu, now do we have a 'vme' node
		 * with a working iocache on it?
		 */
		vme = 0;
		ioc = 0;
		vmenode = prom_childnode(iommunode);
		do {
			if (prom_getnode_byname(vmenode, "vme")) {
				vme = 1;
				break;
			}
			vmenode = prom_nextnode(vmenode);
		} while (vmenode > (dnode_t)0);

		if (vmenode > (dnode_t)0 &&
		    getintprop(vmenode, "iocache?", 0) != 0)
			ioc = 1;
#endif	/* IOC */
	}

	if (vac) {
		vac_pglines = PAGESIZE / vac_linesize;
		vac_size = vac_nlines * vac_linesize;
		vac_mask = MMU_PAGEMASK & (vac_size - 1);
	}

#ifdef	DEBUG_FIXIMP
	/*
	 * For debugging the property lookup stuff
	 */
	for (i = 0; i < sizeof (prop) / sizeof (prop[0]); i++)
		PROM_PRINTF("%s %x ", prop[i].name, *prop[i].var);
	PROM_PRINTF("vac %x vac_pglines %x vac_size %x vac_mask %x\n",
		vac, vac_pglines, vac_size, vac_mask);
	PROM_PRINTF("iommu %x iocache %x bcopy_buf %x\n",
		iom, ioc, bcopy_buf);
#endif	/* DEBUG_FIXIMP */
}
#endif sun4m

/*
 * MXCC Control knobs (pg 38)
 * SuperSPARC MCNTL knobs (pg 96)
 * SuperSPARC breakpoint ACTION knobs (pg 129)
 * BusWatcher Prescaler (pg 61)
 * BootBus Semaphore 0 (pg 17)
 */
static int option_print = 1;
char *mxcc_cntrl_bits = "\20\12RC\7WI\6PF\5MC\4PE\3CE\2CS\1HC";
char *vik_mcntl_bits = "\20\23PF\21TC\20AC\17SE\16BT\15PE\14MB\13SB"
	"\12IE\11DE\10PSO\2NF\1EN";
char *vik_action_bits = "\20\15MIX"
	"\10STEN_CBK\7STEN_ZIC\6STEN_DBK\5STEN_ZCC"
	"\4IEN_CBK\3IEN_ZIC\2IEN_DBK\1IEN_ZCC";

#include <sys/cpuvar.h>		/* CPU */
extern u_int intr_mxcc_cntrl_get(void);
extern void intr_mxcc_cntrl_set(u_int value);
extern u_int intr_vik_mcntl_get(void);
extern void intr_vik_mcntl_set(u_int value);
extern u_int intr_bb_sema_status(void);

void
check_options(int master)
{
	struct cpu *cp = CPU;
	u_int cpu_id = cp->cpu_id;
	u_int mxcc_cntl = intr_mxcc_cntrl_get();
	u_int mcntl = intr_vik_mcntl_get();
	u_int action = intr_vik_action_get();
	u_int prescaler = intr_prescaler_get();
	u_int freq = 256 - ((prescaler >> 8) & 0xff);
	u_int sema = intr_bb_sema_status();
	u_int id_sb = sema & 0x3;
	u_int held = (id_sb & 1) ? ((id_sb >> 1) == (cpu_id & 1)) : 0;

	if (option_print == 0) {
		return;	/* don't print anything */
	}

	mutex_enter(&long_print_lock);
	cmn_err(CE_CONT, "?cpu%d:"
		"\tBW Prescaler/XDBus Frequency=%dMHz\n"
		"\tBootbus Semaphore %sheld (0x%x)\n"
		"\tMXCC control register=0x%b\n"
		"\tSuperSPARC MCNTL register=0x%b\n"
		"\tSuperSPARC ACTION register=0x%b\n",
		cpu_id, freq, held ? "" : "NOT ", sema,
		mxcc_cntl, mxcc_cntrl_bits,
		mcntl, vik_mcntl_bits,
		action, vik_action_bits);
	mutex_exit(&long_print_lock);

	/*
	 * I know this is gross, but it's only temporary....
	 */
	if (master)
#if defined(VIKING_BUG_12) || defined(VIKING_BUG_16) || defined(VIKING_BUG_18)
		cmn_err(CE_CONT, "?kernel contains workarounds for "
		    "SuperSPARC bugs: "
#ifdef VIKING_BUG_12
		    "12 "
#endif
#ifdef VIKING_BUG_16
		    "16 "
#endif
#ifdef VIKING_BUG_18
		    "18 "
#endif
		    "\n");
#else
		cmn_err(CE_CONT, "?kernel has no SuperSPARC bug workarounds\n");
#endif

	/* printf("	BCIPL=%x\n",	bitfield(action, 8, (12-8))); */
	/* printf("	DBC=%x\n",	bitfield(mxcc_cntl, 7, (9 - 7))); */
	/* printf("	Impl=%x\n",	bitfield(mcntl, 28, (32-28))); */
	/* printf("	Ver=%x\n",	bitfield(mcntl, 24, (28-24))); */
	/* printf("	rsvd17=%x\n",	bitfield(mcntl, 17, (18 - 17))); */
	/* printf("	rsvd19=%x\n",	bitfield(mcntl, 23, (24 - 19))); */
	/* printf("	rsvd2=%x\n",	bitfield(mcntl,  2, ( 7 -  2))); */
}

#define	ECSR_PFN(device_id)	((0xf << 20) + (device_id << 12))
#define	CPU_DEVICEID(cpu_id)	(cpu_id << 3)

static caddr_t
mapin_tod(u_int cpu_id)
{
	u_int device_id = CPU_DEVICEID(cpu_id);
	u_int tod_pfn = ECSR_PFN(device_id) + 0x000280;
	u_int tod_offset = 0x1ff8;
	u_int tod_bytes = 2 * MMU_PAGESIZE;
	u_int vpage = rmalloc(kernelmap, 2);
	caddr_t vaddr = (caddr_t) kmxtob(vpage);

	if (vpage == 0) {
		cmn_err(CE_PANIC, "mapin_tod: out of virtual memory?\n");
	}

	segkmem_mapin(&kvseg, vaddr, tod_bytes,
		(PROT_READ | PROT_WRITE), tod_pfn, 0);

	return (vaddr + tod_offset);
}

#if defined(VIKING_BUG_12) || defined(VIKING_BUG_16) || defined(VIKING_BUG_18)

/*
 * If SuperSPARC bug workaround code is compiled in we determine the
 * version of SuperSPARC and set variables so the workarounds can
 * be dynamic.  In the event of mixed SuperSPARC versions on an MP
 * system we set the variables for a union of the bugs present.
 * Booleans for individual bugs will be set and "cpu_revision" will
 * have a code representing the lowest revision of cpu in the system.
 */

#define	SSPARC_REV_1DOT2	1
#define	SSPARC_REV_2DOTX	2
#define	SSPARC_REV_3DOT0	3

int cpu_revision = 0;

/*
 * We keep track of the revisions per cpu for debug or so we
 * can check with adb on a running kernel.
 */
static char cpu_revs[NCPU];

int stuck_tlb_bits = 0;		/* SuperSPARC bug 12 */
int jmpl_rett_bug = 0;		/* SuperSPARC bug 16 */
int tlb_ro_mbit_bug = 0;	/* SuperSPARC bug 18 */
int mfar2_bug = 0;		/* SuperSPARC bug ? */

/*
 * set_cpu_version is called for each cpu in the system.
 * We check the psr.ver and mcntl.ver fields to determine
 * the rev of SuperSPARC according to this table:
 *
 *	SuperSPARC Rev	psr.ver		mcntl.ver
 *	--------------	-------		---------
 *	1.2		0		0
 *	2.x		1		0
 *	3.0		0		1
 */
set_cpu_revision()
{
	u_int psr_version, mcntl_version, version;

	psr_version = (getpsr() >> 24) & 0xf;
	mcntl_version = (intr_vik_mcntl_get() >> 24) & 0xf;
	if (psr_version)
		version = SSPARC_REV_2DOTX;
	else if (mcntl_version)
		version = SSPARC_REV_3DOT0;
	else
		version = SSPARC_REV_1DOT2;

	switch (version) {
	default:
	case SSPARC_REV_1DOT2:
		stuck_tlb_bits = 1;
		jmpl_rett_bug = 1;
		tlb_ro_mbit_bug = 1;
		mfar2_bug = 1;
		break;
	case SSPARC_REV_2DOTX:
		mfar2_bug = 1;
		break;
	case SSPARC_REV_3DOT0:
		break;
	}

	cpu_revs[CPU->cpu_id] = version;

	if (cpu_revision == 0 || version < cpu_revision)
		cpu_revision = version;
}

#endif /* VIKING_BUG_12 || VIKING_BUG_16 || VIKING_BUG_18 */

static void
bc_init(void)
{
	/*
	 * Load in the hardware bcopy module.  Strictly speaking this
	 * could have been done much earlier, but it's placed within
	 * 'post_startup' for simplicity sake.
	 */
	if (bcopy_software_only == 0) {
		if (modload(NULL, bcopy_module) == -1) {
			cmn_err(CE_NOTE, "can't load %s, hardware bcopy "
			    "disabled", bcopy_module);
			bcopy_software_only = 1;
		}
	}
}
