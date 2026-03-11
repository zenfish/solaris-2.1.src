/*
 * Copyright (c) 1990-1992, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)machdep.c	1.109	92/10/19 SMI"

/* From 4.1.1 sun4/machdep.c 1.129 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/thread.h>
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
#include <sys/session.h>
#include <sys/ucontext.h>
#include <sys/procfs.h>
#include <sys/acct.h>
#include <sys/time.h>
#include <sys/bitmap.h>

#include <sys/vfs.h>
#include <sys/dnlc.h>
#include <sys/var.h>
#include <sys/cmn_err.h>
#include <sys/utsname.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>

#include <sys/dumphdr.h>
#include <sys/bootconf.h>
#include <sys/promif.h>
#include <sys/varargs.h>
#include <sys/modctl.h>
#include <sys/kvtopdata.h>

#include <sys/consdev.h>
#include <sys/frame.h>

#define	SUNDDI_IMPL		/* so sunddi.h will not redefine splx() et al */
#include <sys/sunddi.h>
#include <sys/psw.h>
#include <sys/reg.h>
#include <sys/clock.h>
#include <sys/pte.h>
#include <sys/scb.h>
#include <sys/mmu.h>
#include <sys/cpu.h>
#include <sys/stack.h>
#include <sys/eeprom.h>
#include <sys/intreg.h>
#include <sys/memerr.h>
#ifdef	sun4
#include <sys/eccreg.h>
#endif	/* sun4 */
#include <sys/buserr.h>
#include <sys/enable.h>
#ifndef	sun4
#include <sys/auxio.h>
#endif	/* !sun4 */
#include <sys/trap.h>

#include <sys/iocache.h>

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

#include <vm/hat_sunm.h>

#include <sys/vtrace.h>
#include <sys/instance.h>

void debug_enter(char *);
static void kncinit(void);
extern void param_calc(int);
extern void param_init();

#define	MINBUF		8		/* min # of buffers - was 16 */
#define	BUFPERCENT	(100 / 7)	/* % mem for bufs - was 10%, now 7% */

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
int nrnode = 0;		/* maximum number of NFS rnodes */
int nopanicdebug = 0;	/* 0 = call debugger (if any) on panic, 1 = reboot */
u_int dfldsiz;		/* default data size limit */
u_int dflssiz;		/* default stack size limit */
u_int maxdsiz;		/* max data size limit */
u_int maxssiz;		/* max stack size limit */

#ifdef	VAC
#ifndef MPSAS		/* no cache in mpsas */
int use_vac = 1;	/* variable to patch to have the kernel use the cache */
#else
int use_vac = 0;
#endif
#else	!VAC
#define	use_vac 0
#endif	!VAC

int use_ioc = 1;	/* patch to 0 to have the kernel not use IOC */

#ifdef	BCOPY_BUF
int bcopy_res = -1;	/* block copy buffer reserved (in use) */
int use_bcopy = 0;	/* variable to patch to have kernel use bcopy buffer */
int bcopy_cnt = 0;	/* number of bcopys that used the buffer */
int bzero_cnt = 0;	/* number of bzeros that used the buffer */
#endif	BCOPY_BUF

/*
 * Configuration parameters set at boot time.
 */

int do_pg_coloring = 0;		/* will be set for non-VAC Sun-4/110 only */
int use_page_coloring = 1;	/* patch to 0 to disable above */

/*
 * SUN4POC: this should be somewhere else and retrieved via a proplist
 * value a la fiximp_obp().
 */
static struct cpuinfo {
	u_int cpui_mmutype : 1; 	/* mmu type, 0=2 level, 1=3 level */
	u_int cpui_vac : 2;		/* has virtually addressed cache */
	u_int cpui_ioctype : 2;		/* I/O cache type, 0 = none */
	u_int cpui_iom : 1;		/* has I/O MMU */
	u_int cpui_clocktype : 2;	/* clock type */
	u_int cpui_bcopy_buf : 1;	/* has bcopy buffer */
	u_int cpui_sscrub : 1;		/* requires software ECC scrub */
	u_int cpui_linesize : 8;	/* cache line size (if any) */
	u_short cpui_nlines;		/* number of cache lines */
	u_short cpui_dvmasize;		/* size of DMA area (in MMU pages) */
	u_short cpui_cpudelay;		/* cpu delay factor (cache on) */
	u_short cpui_ncdelay;		/* cpu delay factor (cache off) */
	u_short cpui_nctx;		/* number of contexts */
	u_int cpui_nsme;		/* number of segment map entries */
	u_int cpui_npme;		/* number of page map entries */
	u_int cpui_mips_on;		/* approx mips with cache on */
	u_int cpui_mips_off;		/* approx mips with cache off */
} cpuinfo[] = {
#define	VW	VAC_WRITEBACK
#define	VX	VAC_WRITETHRU
#define	VN	NO_VAC
/*
 * XXX	Once the unused and duplicate stuff is eliminated, each
 *	table entry will fit onto a single line.
 *
 * mmu vac  ioc    iom    clk bcp scr lsz   nln  dsz
 * cdly ndly nctx  nsme  npme mion mioff
 */
{   0,  VW,   0,    00,    00,  0,  0, 16, 8192, 127,
    7,   2,  16, 65536, 16384, 10,  1
},							/* 4_260 */
{   0,  VN,   0,    00,    00,  0,  0,  0,    0, 127,
    7,   7,   8, 32768,  8192,  8,  8
},							/* 4_110 */
{   0,  VX,   0,    00,    01,  0,  0, 16, 8192, 127,
    11,  4,  16, 65536,  8192, 16,  1
},							/* 4_330 */
{   1,  VW,   1,    00,    01,  1,  0, 32, 4096, 127,
    16,  3,  64, 16384, 32768, 20,  1
}							/* 4_470 */
};
static struct cpuinfo *cpuinfop;	/* misc machine info */

u_int nctxs;			/* no. of implemented contexts */
u_int npmgrps;			/* number of pmgrps in page map */
u_int nsmgrps;			/* number of smgrps in segment map */

int Cpudelay;			/* delay loop count/usec */
int cpudelay;			/* XXX: for compatibility with old macros */
int offdelay;			/* XXX: approx mips with cache off */
int ondelay;			/* XXX: approx mips with cache on */

u_int segmask;			/* mask for segment numbers */
caddr_t hole_start;		/* addr of start of MMU "hole" */
caddr_t hole_end;		/* addr of end of MMU "hole" */
int hole_shift;			/* "hole" check shift to get high addr bits */
caddr_t econtig;		/* End of first block of contiguous kernel */

int vac;			/* vac write policy */
int vac_size;			/* cache size in bytes */
int vac_linesize;		/* size of a cache line */
int vac_hwflush;		/* cache has HW flush */
int vac_nlines;			/* number of lines in the cache */
int vac_pglines;		/* number of cache lines in a page */

int dvmasize = 0;		/* usable dvma space- initialized in mlsetup */
static struct map *dvmamap;	/* map to manage usable dvma space */
extern int maxusers;
extern kcondvar_t rm_cv;
extern char DVMA[];
extern int kmacctboot;
extern int kmacctflag;

/*
 * On Sun4 machines klustsize and maxphys can be this size..
 */
int maxphys = 63 << 10;
int klustsize = 56 << 10;

u_int shm_alignment;		/* VAC address consistency modulus */

struct memlist *phys_install;	/* Total installed physical memory */
struct memlist *phys_avail;	/* Available (unreserved) physical memory */
struct memlist *virt_avail;	/* Available (unmapped?) virtual memory */

static caddr_t va;		/* used to be in startup */

struct bootops *bootops = 0;	/* passed in from boot in %o2 */

#if defined(SAS) || defined(MPSAS)
extern int _availmem;		/* physical memory available in SAS */
#endif	SAS

/*
 * Most of these variables are set to indicate whether or not a particular
 * architectural feature is implemented.  If the kernel is not configured
 * for these features they are #defined as zero. This allows the unused
 * code to be eliminated by dead code detection without messy ifdefs all
 * over the place.
 */
int mmu_3level = 0;		/* if non-zero, three level MMU present */

int ioc = 0;			/* I/O cache type (none == 0) */

#ifdef	BCOPY_BUF
int bcopy_buf = 0;		/* block copy buffer present */
#endif	BCOPY_BUF

#ifdef	CLK2
int clk2 = 0;			/* clock type, default to clock type 1 */
#endif	CLK2

extern int	npmgrpssw;
extern int	npmghash;

int	vac_mask;		/* vac alignment consistency mask */
int	vac_hashwusrflush;	/* set to 1 if cache has HW user flush */

/*
 * Dynamically allocated MMU structures
 */
extern struct	hatops	*sys_hatops;
extern struct	ctx	*ctxs,	*ctxsNCTXS;
extern struct	pmgrp	*pmgrps, *pmgrpsNPMGRPS;
extern struct	hwpmg	*hwpmgs, *hwpmgsNHWPMGS;
extern struct 	pmgrp	**pmghash, **pmghashNPMGHASH;

#ifdef	MMU_3LEVEL
extern struct	smgrp	*smgrps, *smgrpsNSMGRPS;
extern struct	sment	*sments, *smentsNSMENTS;
#endif	MMU_3LEVEL

/*
 * VM data structures
 */
int	page_hashsz;		/* Size of page hash table (power of two) */
struct	page *pp_base;		/* Base of system page struct array */
u_int	pp_sz;
u_int	pp_giveback;
struct	page **page_hash;	/* Page hash table */
struct	seg *segkmap;		/* Kernel generic mapping segment */
struct	seg ktextseg;		/* Segment used for kernel executable image */
struct	seg kvalloc;		/* Segment used for "valloc" mapping */
struct	seg *segkp;		/* Segment for pageable kernel virt. memory */
struct	memseg *memseg_base;	/* Used to translate a va to page */
u_int	memseg_sz;
struct	vnode unused_pages_vp;

/*
 * VM data structures allocated early during boot
 */
caddr_t	valloc_base;		/* base of "valloc" data */
u_int	pagehash_sz;
caddr_t startup_alloc_vaddr = (caddr_t)SYSBASE + MMU_PAGESIZE;
caddr_t startup_alloc_size;
struct	memlist *memlist;
u_int	memlist_sz;
u_int	kernelmap_sz;
u_int	ekernelmap_sz;
u_int	hwpmgs_sz;
u_int	ctxs_sz;

#ifdef MMU_3LEVEL
u_int	smgrps_sz;
u_int	sments_sz;
#endif MMU_3LEVEL

/*
 * SUN4POC: This should be fixed for sun4 as well (locore should set these)
 */
/*
 * FORTH monitor gives us romp as a variable
 */
#if !defined(SAS) && !defined(MPSAS)
struct debugvec *dvec;
#endif
union sunromvec *romp = (union sunromvec *)0;

struct	memseg *memseg;		/* phys mem segment struct for most memory */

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
 * For implementations that have fewer than the default number of page
 * frame bits (19), startup() patch back this variable as appropriate.
 */

u_long pfnumbits = PG_PFNUM & ~PG_TYPE;

#define	TESTVAL	0xA55A		/* memory test value */

/*
 * Note the lack of information about physical memory layout;
 * you cannot depend on anything more.  What is assumed
 * and required from the memory allocation support of boot/prom
 * is that the memory used for the kernel segments allocated in
 * one request will be returned as one large contiguous chunk.
 * Thus the kernel text, data, bss, and the valloc data
 * need not be contiguous to one another but will be contiguous
 * within.
 *
 * XXX - the "quick page map region" hasn't been implemented yet,
 * but will be an extension/replacement for the va_cache used by
 * pagecopy and will also be used by ppcopy and the mem driver
 *
 *		  Physical memory layout
 *
 *		|-----------------------|
 *	page 1	|	 msgbuf		|
 *		|-----------------------|
 *	page 0	| used for onboard ie	|
 *		|_______________________|
 *
 *
 *		  Virtual memory layout.
 *
 *	The Intel 82586 ethernet chip needs to access 0xFFFFFFF4
 *	for initialization so we burn a page at the top just for it
 *	(see if_ie.c)
 *		 _______________________
 *		|	ie init page	|
 * 0xFFFFE000  -|-----------------------|
 *		|  ethernet descriptors |
 * 0xFFFFC000  -|-----------------------|
 *		|    Kernel Virtual	|
 *		| mappings for DVMA and	|
 *		| noncached iopb memory	|
 * 0xFFF00000  -|-----------------------|- DVMA
 *		|	monitor		|
 * 0xFFD00000  -|-----------------------|- MONSTART
 *		|	segkmap		|	SEGMAPSIZE	(4 M)
 * 0xFF900000  -|-----------------------|- E_Syslimit
 *		|	E_Sysmap	|			(9 M)
 *		| primary kmem_alloc	|
 *		| pool area (kernelmap) |
 * 0xFF000000  -|-----------------------|- E_Sysbase
 *		|	unused		|			(39 M)
 * 0xFC900000  -|-----------------------|- Syslimit
 *		|    	Sysmap 		|			(9 M)
 *		| secondary kmem_alloc	|
 *		| pool area (kernelmap)	|
 * 0xFC000000  -|-----------------------|- Sysbase
 *		|    exec args area	|			(1 M)
 * 0xFBF00000  -|-----------------------|- ARGSBASE
 *		|	SEGTEMP2	|			(256 K)
 *		|-----------------------|
 *		|	SEGTEMP		|			(256 K)
 * 0xFBE80000  -|-----------------------|-
 *		|	unused		|
 * 0xFBE52000  -|-----------------------|
 *		|	iocache tags	|
 * 0xFBE51000  -|-----------------------|
 *		|	iocache data	|
 * 0xFBE50000  -|-----------------------|
 *		|	iocache flush	|
 * 0xFBE4C000  -|-----------------------|
 *		|    counter - timer 	|
 * 0xFBE4A000  -|-----------------------|
 *		|    interrupt reg	|
 * 0xFBE48000  -|-----------------------|
 *		|   memory error reg	|
 * 0xFBE46000  -|-----------------------|
 *		|    memory ecc reg	|
 * 0xFBE44000  -|-----------------------|
 *		|	eeprom		|
 * 0xFBE42000  -|-----------------------|
 *		|	 clock		|			(256 K)
 * 0xFBE40000  -|-----------------------|- MDEVBASE
 *		| quick page map region |			(256 K)
 * 0xFBE00000	|-----------------------|- PPMAPBASE
 *		|	debugger	|			(1 M)
 * 0xFBD00000  -|-----------------------|- DEBUGSTART
 *		|    kobj workspace	|
 * 0xF1000000  -|-----------------------|
 *		|	 unused		|
 *		|-----------------------|
 *		|	 segkp		|
 *		|-----------------------|- econtig
 *		|  page structures	|
 *		|-----------------------|- end
 *		|	kernel		|
 *		|-----------------------|
 *		|   trap table (4k)	|
 * 0xF0004000  -|-----------------------|- start
 *		|	 msgbuf		|
 * 0xF0002000  -|-----------------------|- msgbuf
 *		|  user copy red zone	|
 *		|	(invalid)	|
 * 0xF0000000  -|-----------------------|- KERNELBASE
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

extern char t0stack[];
extern struct _kthread t0;
struct _klwp lwp0;
struct proc p0;

#ifndef NCPU
#define	NCPU	1			/* this is a uniprocessor arch */
#endif  /* NCPU */

struct cpu	cpu0;			/* first CPU's data */
struct cpu	*cpu[NCPU] = {&cpu0};	/* pointers to all CPUs */
kthread_id_t	clock_thread;		/* clock interrupt thread pointer */

static void kvm_init();
static void setup_kvpm();
static void kphysm_init(struct page *, struct memseg *, u_int);
static int address_in_memlist(struct memlist *, caddr_t, u_int);

void cnputc(int, int);
void halt(char *);
void dump_allpages_machdep();
void start_mon_clock();
void stop_mon_clock();
void mdboot(int, int, int);
void bp_mapout(struct buf *);
void write_scb_int(int, struct trapvec *);
void ioc_init();
void init_intr_threads();
void kvm_dup();

static void ppmapinit();
caddr_t ppmapin(struct page *, u_int, caddr_t);
void ppmapout(caddr_t);

extern int ffs(long);
extern memialloc(uint, uint, uint);

#ifdef	DEBUGGING_MEM

/*
 * XXX	Most of this stuff should go..
 */

static int machdep_dset; /* patch to 1 for debug, 2 for line numbers too */

static void
print_state(int lineno)
{
	if (machdep_dset > 1)
		printf("machdep.c line %d: ", lineno);

	printf("hats %x nhats %x hatsNHATS %x\n", hats, nhats, hatsNHATS);
	printf("ctxs %x nctxs %x ctxsNCTXS %x\n", ctxs, nctxs, ctxsNCTXS);
	printf("pmgrps %x npmgrpssw %x pmgrpsNPMGRPS %x\n", pmgrps,
	    npmgrpssw, pmgrpsNPMGRPS);
	printf("hwpmgs %x npmgrps %x hwpmgsNHWPMGS %x\n", hwpmgs,
	    npmgrps, hwpmgsNHWPMGS);
	printf("pmghash %x npmghash %x pmghashNPMGHASH %x\n", pmghash,
	    npmghash, pmghashNPMGHASH);
	printf("*pmghash %x\n", *(int *)pmghash);

	if (mmu_3level)
		printf("3-level mmu\n");

	printf("kernelmap %x dvmamap %x ncache %x\n", kernelmap, dvmamap,
	    ncache);

	printf("memseg %x\n", memseg);
	printf("page_hashsz %x page_hash %x\n", page_hashsz, page_hash);
}

static void
print_mem_list(struct memlist *listp)
{
	struct memlist *list;

	if (!listp)
		return;

	list = listp;
	do {
		printf("vaddr %x size %x next %x prev %x nextavail %x\n",
		    list->address, list->size, list->next, list->prev,
		    list->address + list->size);
		list = list->next;
	} while (list && list != listp);
}

static void
dump_mmu_entry(caddr_t addr)
{
	struct pte	pte;
	u_int		map_getsgmap();

	printf("vaddr = %x pmgrp = %x\n", addr, map_getsgmap(addr));

	mmu_getpte(addr, &pte);
	printf("v %x prot %x nc %x type %x r %x m %x pfnum %x pte %x\n",
	    pte.pg_v, pte.pg_prot, pte.pg_nc, pte.pg_type, pte.pg_r,
	    pte.pg_m, pte.pg_pfnum, *(u_int *)&pte);
}

static void
dump_mmu_range(caddr_t startaddr, caddr_t endaddr)
{
	for (; startaddr < endaddr; startaddr += MMU_PAGESIZE)
		dump_mmu_entry(startaddr);
}

#define	DPRINTF(args)			\
	if (machdep_dset) {		\
		if (machdep_dset > 1)	\
			printf("machdep.c line %d: ", __LINE__);	\
		printf args;		\
	}
#define	PRINT_MEM_LIST(arg)	if (machdep_dset) print_mem_list((arg))
#define	DUMP_MMU_RANGE(a1, a2)	if (machdep_dset) dump_mmu_range((a1), (a2))
#define	DUMP_MMU_ENTRY(addr)	if (machdep_dset) dump_mmu_entry((addr))
#define	PRINT_STATE()		if (machdep_dset) print_state(__LINE__)

#else   /* DEBUGGING_MEM */

#define	DPRINTF(args)
#define	PRINT_MEM_LIST(arg)
#define	DUMP_MMU_RANGE(a1, a2)
#define	DUMP_MMU_ENTRY(addr)
#define	PRINT_STATE()

#endif  /* DEBUGGING_MEM */

/*
 * Setup routine called right before main(). Interposing this function
 * before main() allows us to call it in a machine-independent fashion.
 */

void
mlsetup(rp)
	struct regs *rp;
{
	register caddr_t addr;
	extern struct classfuncs sys_classfuncs;
	extern trapvec kclock14_vec;
	extern int clock_type;
	extern pri_t maxclsyspri;
	extern void setcputype();
	extern void bootflags(void);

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
	t0.t_cpu = &cpu0;
	t0.t_affinity = 1;		/* set affinity for cpu 0 */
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
	p0.p_stksize = 0x2000;	/* use an absolute value not related to NBPG */
	sigorset(&p0.p_ignore, &ignoredefault);

	cpu0.cpu_thread = &t0;
	cpu0.cpu_dispthread = &t0;
	cpu0.cpu_idle_thread = &t0;
	cpu0.cpu_flags = CPU_READY | CPU_RUNNING | CPU_EXISTS | CPU_ENABLE;
#ifdef	TRACE
	cpu0.cpu_trace.event_map = null_event_map;
#endif	/* TRACE */

	prom_init("kernel");	/* Set romp to constant value on sun4 */

	setcputype();

	/*
	 * Set some system parameters now based upon machine type.
	 *
	 * XXX	This should probably be done a little bit more
	 *	intelligently.  And do we really need all the info?
	 */
	cpuinfop = &cpuinfo[(cputype & CPU_MACH) - 1];

	clock_type = cpuinfop->cpui_clocktype;
	dvmasize = cpuinfop->cpui_dvmasize;
	mmu_3level = cpuinfop->cpui_mmutype;

	/*
	 * XXX	Do we really need two different constants?
	 */
	Cpudelay = cpuinfop->cpui_cpudelay;
	ondelay = cpuinfop->cpui_mips_on;
	offdelay = cpuinfop->cpui_mips_off;

	nctxs = cpuinfop->cpui_nctx;
	npmgrps = cpuinfop->cpui_npme / NPMENTPERPMGRP;

	if (cpuinfop->cpui_nlines > 0) {
		vac_size = cpuinfop->cpui_linesize * cpuinfop->cpui_nlines;
		vac = cpuinfop->cpui_vac;
		vac_linesize = cpuinfop->cpui_linesize;
	} else {
		vac_size = 0;
		vac = NO_VAC;
		vac_linesize = 0;

		if (use_page_coloring)
			do_pg_coloring = 1;
	}

	segmask = PMGRP_INVALID;

	if (mmu_3level) {
		/* no hole in a 3 level mmu, just set it halfway */
		nsmgrps = cpuinfop->cpui_nsme / NSMENTPERSMGRP;
		hole_shift = 31;
		hole_start = (caddr_t)(1 << hole_shift);
	} else {
		register u_int npmgrpperctx;
		/* compute hole size in 2 level MMU */
		npmgrpperctx = cpuinfop->cpui_nsme / nctxs;
		hole_start = (caddr_t)((npmgrpperctx / 2) * PMGRPSIZE);
		hole_shift = ffs((long)hole_start) - 1;
	}
	hole_end = (caddr_t)(-(long)hole_start);

#ifdef	VA_HOLE
	if (!mmu_3level)
		ASSERT(hole_shift < 31);
#endif	/* VA_HOLE */

	if (cpuinfop->cpui_vac) {
		vac_nlines = cpuinfop->cpui_nlines;
		vac_pglines = PAGESIZE / vac_linesize;
		if (mmu_3level)
			vac_hashwusrflush = 1;
	}

	/*
	 * Map in devices.
	 *
	 * For 3 level MMU we use the middle smeg in the segment map
	 * We always use the middle pmeg in the page map.
	 *
	 * Since kadb lies in the same region as MDEVBASE we check
	 * the region map entry first and only set it if it doesn't
	 * already point to a valid segment map group.
	 */
	if (mmu_3level)
		if (map_getrgnmap((caddr_t)MDEVBASE) == SMGRP_INVALID)
			map_setrgnmap((caddr_t)MDEVBASE, nsmgrps / 2);

	map_setsgmap((caddr_t)MDEVBASE, npmgrps / 2);
	/* init pmeg */
	for (addr = (caddr_t)MDEVBASE; addr < (caddr_t)MDEVBASE + PMGRPSIZE;
	    addr += MMU_PAGESIZE)
		map_setpgmap(addr, 0);

	map_setpgmap((caddr_t)EEPROM_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_EEPROM_ADDR));

	map_setpgmap((caddr_t)CLOCK0_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_CLOCK_ADDR));

	map_setpgmap((caddr_t)MEMERR_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_MEMERR_ADDR));

	map_setpgmap((caddr_t)INTREG_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_INTREG_ADDR));

	map_setpgmap((caddr_t)ECCREG_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_ECCREG0_ADDR));

	if (cputype == CPU_SUN4_330 || cputype == CPU_SUN4_470)
	    map_setpgmap((caddr_t)COUNTER_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_COUNTER_ADDR));

	if (cputype == CPU_SUN4_470)
	    /* remap eccreg for Sunray */
	    map_setpgmap((caddr_t)ECCREG_ADDR,
		PG_V | PG_KW | PGT_OBIO | PG_NC | btop(OBIO_ECCREG1_ADDR));

	/*
	 * Need to map in the msgbuf.  We'll use the region, and segment
	 * that is used for KERNELBASE.  The grody thing here is that
	 * we'll fix the msgbuf to physical page 1.  I hate
	 * wiring this stuff down, but we must preserve the msgbuf across
	 * reboots.
	 */
	map_setpgmap((caddr_t)&msgbuf, PG_V | PG_KW | PGT_OBMEM | 0x1);

	/*
	 * Save the kernel's level 14 interrupt vector code and install
	 * the monitor's. This lets the monitor run the console until we
	 * take it over.
	 */
	kclock14_vec = scb.interrupts[14 - 1];
	start_mon_clock();
	/*
	 * Death for printfs until later..
	 */
	(void) splzs();			/* allow hi clock ints but not zs */
	bootflags();
}

/*
 * Machine-dependent startup code
 */
void
startup()
{
	register int unixsize;
	register unsigned i, j;
	u_int npages;
	struct segmap_crargs a;
	int tltv;			/* temp storage of locktrace value */
	u_int bytes;
	struct memlist *pmem;
	int  memblocks;
	struct bsys_mem *boot_memp;
	struct memlist *bootlistp, *previous, *current;
	caddr_t memspace;
	caddr_t tmp_mapaddr;
	u_int memspace_sz;
	u_int nppstr;
	u_int segkp_limit = 0;


#if !defined(SAS) && !defined(MPSAS)
	extern void v_handler();
#endif /* !SAS */
	extern void setup_kvpm();
	extern char end[];
	extern struct scb scb;
	extern u_char get_enablereg();
	extern void mt_lock_init();
	extern void mt_trace_init();
	extern void mt_rpcclnt_init();
	extern void mt_rpcsvc_init();
	extern int nsegkp;
	extern caddr_t mm_map;
	extern void impl_create_root_class(void);
	extern int ksyms_image_size;
	extern int kobj_map_space_len;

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
	mt_lock_init();
	mt_rpcclnt_init();
	mt_rpcsvc_init();

	/*
	 * Initialize the turnstile allocation mechanism.
	 */
	tstile_init();
	kncinit();

	if (cputype == CPU_SUN4_110) {
		/*
		 * 4/110s have only 15 bits worth of valid page frame number.
		 */
		pfnumbits &= 0x7fff;
	}

	ppmapinit();

#ifdef	VAC
	if (cpuinfop->cpui_vac) {
		extern int nopagereclaim;
		int cache_already;

		/*
		 * The Sun-4/260's have a hardware bug which causes
		 * non-ready floating point numbers to not be waited
		 * for before they are stored to non-cached pages.
		 * The most common way user's get non-cached pages is
		 * when they "reclaim" a page which already mapped
		 * into DVMA space.  As a kludge effort to reduce the
		 * likelyhood of this happening, we turn off page
		 * reclaims on Sun-4/260's.  Yuck...
		 */
		if (cputype == CPU_SUN4_260)
			nopagereclaim = 1;

		cache_already = get_enablereg() & ENA_CACHE;
		if (use_vac) {
			/*
			 * If /boot has brought us up with the cache
			 * on, don't perform the vac_init().
			 */
			if (!cache_already)
				vac_init();
			/*
			 * All sun4 VACs are coherent wrt I/O
			 */
			vac = cpuinfop->cpui_vac | VAC_IOCOHERENT;
			shm_alignment = vac_size;
			vac_mask = MMU_PAGEMASK & (shm_alignment - 1);
			if (!cache_already)
				on_enablereg(ENA_CACHE);
		} else  {
			/*
			 * XXX	If we really want to support this we
			 *	should flush the cache and turn if off.
			 */
			if (cache_already) {
				printf("CPU CACHE ALREADY ON!\n");
				vac = cpuinfop->cpui_vac | VAC_IOCOHERENT;
				shm_alignment = vac_size;
			} else {
				printf("CPU CACHE IS OFF!\n");
				vac = 0;
				shm_alignment = PAGESIZE;
			}
		}
	}
#endif	VAC

#ifdef	IOC
	ioc = cpuinfop->cpui_ioctype;
#endif	IOC

	if (ioc) {
		ioc_init();
		if (use_ioc)
			on_enablereg(ENA_IOCACHE);
		else
			printf("IO CACHE IS OFF!\n");
	}
	if (!(ioc && use_ioc)) {
		ioc = 0;
	}

#ifdef	BCOPY_BUF
	bcopy_buf = 0;
	if (bcopy_buf) {
		if (use_bcopy) {
			bcopy_res = 0;		/* allow use of hardware */
		} else {
			printf("bcopy buffer disabled\n");
			bcopy_res = -1;		/* reserve now, hold forever */
		}
	}
#endif	/* BCOPY_BUF */

	if (maxdsiz == 0)
		maxdsiz = (int)hole_start - USRTEXT;
	if (maxssiz == 0)
		maxssiz = (int)hole_start - KERNELSIZE;
	if (dfldsiz == 0)
		dfldsiz = maxdsiz;

	/*
	 * The default stack size of 8M allows an optimization of mmu mapping
	 * resources so that in normal use a single mmu region map entry (smeg)
	 * can be used to map both the stack and shared libraries.
	 */
	if (dflssiz == 0)
		dflssiz = (8*1024*1024);
#ifndef	sun4
	/*
	 * initialize handling of memory errors
	 */
	memerr_init();
#endif

	/*
	 * allow interrupts now,
	 * after memory error handling has been initialized (sun4c only)
	 */

	*INTREG |= IR_ENA_INT;

#if defined(SAS) || defined(MPSAS)
	/* SAS has contigouous memory */
	physmem = btop(_availmem);
	physmax = physmem - 1;
#else
	/*
	 * v_vector_cmd is the handler for the monitor vector command .
	 * We install v_handler() there for Unix.
	 */
	(void) prom_sethandler(v_handler, 0);

	/*
	 * Add up how much physical memory /boot has passed us.
	 */
	phys_install = (struct memlist *)
		bootops->boot_mem->physinstalled;

	phys_avail = (struct memlist *)
		bootops->boot_mem->physavail;

	virt_avail =  (struct memlist *)
		bootops->boot_mem->virtavail;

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
	 * the number of pages structures needed.
	 */
	for (current = phys_avail, memblocks = 0, npages = 0;
	    current; current = current->next, memblocks++) {
		npages += btopr(current->size);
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
	 * The fixed size mmu data structures are allocated now.
	 * The dynamic data is allocated after we have enough
	 * of the system initialized to use kmem_alloc().
	 * The number of hwpmgs and ctxs are constants for any
	 * machine and are initialized in setcputype().
	 */
	hwpmgs_sz = sizeof (struct hwpmg) * npmgrps;
	ctxs_sz = sizeof (struct ctx) * nctxs;
	if (mmu_3level) {
		smgrps_sz = sizeof (struct smgrp) * NSMGRPS;
		sments_sz = sizeof (struct sment) * NSMGRPS * NSMENTPERSMGRP;
	}

	/*
	 * The memseg list is for the chunks of physical memory that
	 * will be managed by the vm system.  The number calculated is
	 * a guess as boot may fragment it more when memory allocations
	 * are made before kvm_init(), twice as many are allocated
	 * than are currently needed.
	 */
	memseg_sz = sizeof (struct memseg) * memblocks * 2;
	pp_sz = sizeof (struct page) * npages;
	memspace_sz = pagehash_sz + hwpmgs_sz + ctxs_sz + memseg_sz + pp_sz;
	if (mmu_3level)
		memspace_sz += (smgrps_sz + sments_sz);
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

	if (mmu_3level) {
		smgrps = (struct smgrp *)memspace;
		smgrpsNSMGRPS = smgrps + NSMGRPS;
		sments = (struct sment *)smgrpsNSMGRPS;
		smentsNSMENTS = sments + NSMGRPS * NSMENTPERSMGRP;
		page_hash = (struct page **)smentsNSMENTS;
	} else
		page_hash = (struct page **)memspace;

	hwpmgs = (struct hwpmg *)((u_int)page_hash + pagehash_sz);
	hwpmgsNHWPMGS = hwpmgs + npmgrps;
	ctxs = (struct ctx *)hwpmgsNHWPMGS;
	ctxsNCTXS = ctxs + nctxs;
	memseg_base = (struct memseg *)((u_int)ctxs + ctxs_sz);
	pp_base = (struct page *)((u_int)memseg_base + memseg_sz);
	econtig = (caddr_t)roundup((u_int)pp_base + pp_sz, MMU_PAGESIZE);

	/*
	 * the memory lists from boot, and early versions of kernelmap
	 * and ekernelmap are allocated now from the virtual address
	 * region managed by kernel map so that later they can be
	 * freed and/or reallocated.
	 */
	boot_memp = bootops->boot_mem;
	memlist_sz = roundup(boot_memp->extent, MMU_PAGESIZE);
	bytes = boot_memp->extent % MMU_PAGESIZE;
	if (bytes + sizeof (struct memlist) > MMU_PAGESIZE)
		memlist_sz += MMU_PAGESIZE;
	kernelmap_sz = MMU_PAGESIZE;
	ekernelmap_sz = MMU_PAGESIZE;
	memspace_sz =  memlist_sz + ekernelmap_sz + kernelmap_sz;
	memspace = (caddr_t)BOP_ALLOC(bootops, startup_alloc_vaddr,
	    memspace_sz, BO_NO_ALIGN);
	startup_alloc_vaddr += memspace_sz;
	startup_alloc_size += memspace_sz;
	if (memspace == NULL)
		halt("Boot allocation failed.");
	bzero(memspace, memspace_sz);

	memlist = (struct memlist *)((u_int)memspace);
	kernelmap = (struct map *)((u_int)memlist + memlist_sz);
	ekernelmap = (struct map *) ((u_int)kernelmap + kernelmap_sz);

	mapinit(ekernelmap, (long)(E_SYSPTSIZE - 1), (u_long)1,
	    "ethernet addressable kernel map",
	    ekernelmap_sz / sizeof (struct map));
	mapinit(kernelmap, (long)(SYSPTSIZE - 1), (u_long)1,
	    "kernel map", kernelmap_sz / sizeof (struct map));

	mutex_enter(&maplock(kernelmap));
	if (rmget(kernelmap, btop(startup_alloc_size), 1) == 0)
		panic("can't make initial kernelmap allocation");
	mutex_exit(&maplock(kernelmap));

	/*
	 * We need to start copying /boots memlists into kernel memory
	 * space since all of /boots memory will be reclaimed by the kernel.
	 * We only copy the phys_avail list at this time because we want the
	 * kernel to know how much physical memory is available to it now
	 * so it can size it's memsegs, page lists, and page hash arrays.
	 * The only physical memory not seen by the kernel at this time is
	 * /unix text, data, and bss, PROM memory, and memory used by the
	 * debugger if it's resident.  The virt_avail and phys_installed list
	 * will be copied later, once /boot has completed memory allocations
	 * on behalf of the kernel.
	 *
	 * We need to break up boots physical available memlists to deduct
	 * the physical pages which are used for the msgbuf.  Yes we are
	 * wiring down the msgbuf to physical page(s) 0x2000..0x4000, and yes,
	 * this can probably be made more generic, maybe with /boot, but our
	 * reconcile window beckons.
	 */

	/* take the most current snapshot we can by calling mem-update */
	if (BOP_GETPROPLEN(bootops, "memory-update") == 0)
		BOP_GETPROP(bootops, "memory-update", NULL);

	bootlistp = bootops->boot_mem->physavail;
	phys_avail = current = previous = memlist;
	current->next = (struct memlist *)0;
	current->prev = (struct memlist *)0;

	/*
	 * This assumes that physavail is sorted in ascending order.
	 */

	if ((cputype & CPU_ARCH) == SUN4_ARCH && cputype != CPU_SUN4_330) {
		if (!address_in_memlist(bootlistp, 0, 0x4000)) {
			halt("cannot find phys pages for IE SCB and msgbuf");
			/*NOTREACHED*/
		}
		npages -= mmu_btop(0x4000);
		current->address = 0x4000;
		current->size = bootlistp->size - 0x4000;
		current->next = (struct memlist *) 0;
		current++;
		current->next = (struct memlist *) 0;
		bootlistp = bootlistp->next;
	} else {
		u_int psize;
		if (!address_in_memlist(bootlistp, (caddr_t)0x2000, 0x2000)) {
			halt("cannot find phys pages for msgbuf");
			/*NOTREACHED*/
		}

		if (bootlistp->address < 0x2000) {
			/*
			 * Add an element for physical
			 * page(s) living below the msgbuf.
			 */
			psize = current->size = 0x2000 - bootlistp->address;
			current->address = bootlistp->address;
			current->next = (struct memlist *)0;
			current++;
		} else {
			psize = 0;
		}

		npages -= mmu_btop(0x2000);

		current->address = 0x4000;
		current->size = bootlistp->size - psize - 0x2000;
		current->next = (struct memlist *) 0;
		if (previous == current) {
			current->prev = (struct memlist *) 0;
			current++;
		} else {
			current->prev = previous;
			previous->next = current;
			current++; previous++;
		}
		current->next = (struct memlist *) 0;
		bootlistp = bootlistp->next;
	}

	/* Lets get the rest of what's available */
	for (; bootlistp; bootlistp = bootlistp->next) {
		current->address = bootlistp->address;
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

#if defined(SAS) || defined(MPSAS)
	/* for SAS, memory is contiguous */
	page_init(&pp[0], npages, pp_base, memseg_base);

	first_page = memsegs->pages_base;
	if (first_page < mapaddr + btoc(econtig - end))
		first_page = mapaddr + btoc(econtig - end);
	memialloc(first_page, mapaddr + btoc(econtig - end),
		memsegs->pages_end);
#else   SAS
	/*
	 * Initialize the page structures from the memory list
	 * that we just constructed out of the prom (less any
	 * physical pages we deducted).
	 */
	kphysm_init(pp_base, memseg_base, npages);
#endif  SAS

	availsmem = freemem;
	availrmem = freemem;

	/*
	 * Initialize kernel memory allocator.
	 */
	kmem_init();

	/*
	 * Remember what the physically available highest page is
	 * so that dumpsys works properly.
	 */
	for (physmax = 0, pmem = phys_install; pmem; pmem = pmem->next)
		if (physmax < mmu_btop(pmem->size + pmem->address))
			physmax = mmu_btop(pmem->size + pmem->address);

#endif /* SAS */

	/*
	 * Lets display the banner early so the user has some idea that
	 * Unix is taking over the system.
	 *
	 * Good {morning, afternoon, evening, night}.
	 */
	cmn_err(CE_CONT,
	    "\rSunOS Release %s Version %s [UNIX(R) System V Release 4.0]\n",
	    utsname.release, utsname.version);
	cmn_err(CE_CONT, "Copyright (c) 1983-1992, Sun Microsystems, Inc.\n");

	/*
	 * Read system file, (to set maxusers, nprmgrps, physmem....)
	 *
	 * Variables that can be set by the system file shouldn't be
	 * used until after the following initialization!
	 */
	mod_read_system_file(boothowto & RB_ASKNAME);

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
	 * maxmem is the amount of physical memory we're playing with.
	 */
	maxmem = physmem;

	/*
	 * Initialize the hat layer.
	 */
	hat_init();

	/* Load kmem acct'ing if requested */
	if (kmacctboot) {
		kmacctboot = 0;
		kmacctflag = 0;
		if (modload("drv", "kmac") != -1)
			kmacctflag = 1;
	}
	/*
	 * Load some key modules.
	 */
	if (modloadonly("fs", "specfs") == -1)
		halt("Can't load specfs");

	if (modload("misc", "swapgeneric") == -1)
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
	 * Call back into boot and inform it we're done with I/O
	 */
	BOP_QUIESCE_IO(bootops);

	/*
	 * Copy the remaining memory lists into kernel space.
	 *
	 * Physical installed first
	 */
	for (bootlistp = bootops->boot_mem->physinstalled,
			previous = current,
			phys_install = current;
			bootlistp;
			bootlistp = (struct memlist *)
				bootlistp->next) {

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
	 * Virtual available next
	 */
	for (bootlistp = bootops->boot_mem->virtavail,
		previous = current,
		virt_avail = current;
		bootlistp;
		bootlistp = (struct memlist *)
					bootlistp->next) {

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
	 * flush any stale data left in the cache from booting.
	 */
	vac_usrflush();

	/*
	 * Initialize VM system, and map kernel address space.
	 */
	kvm_init();

	/*
	 * Setup a map for translating kernel vitual addresses;
	 * used by dump and libkvm.
	 */
	setup_kvpm();

#if 0
	/*
	 * allocate the remaining kernel data structures.
	 * copy tempory kernelmap into an appriately sized new one
	 * and free the old one.
	 * XXX - RAZ - fix me later
	 */
	if ((kernelmap = (struct map *) kmem_zalloc(
	    sizeof (struct map) * (4 * v.v_proc), 0)) == NULL)
		panic("Cannot allocate system memory");
#endif


	/*
	 * if defined(SUN4_330) || defined(SUN4_470)...
	 * fix for bug in SUNRAY IU version 1, bit 0 of ASI 1 cycle late
	 */
	if ((getpsr()>>24) == 0x10)
		hat_chgprot(&kas, (caddr_t) &scb, PAGESIZE, PROT_USER);
	/* Sun-4/330  dislikes cache hits on 1st cycle of a trap */
	if (cputype == CPU_SUN4_330)
		vac_dontcache ((caddr_t)&scb);

	/*
	 * Determine if anything on the VME bus lives in the range of
	 * VME addresses (low 1 Mb) that correspond with system DVMA.
	 * We go through both the 16 bit and 32 bit device types.
	 */
#if !defined(SAS) && !defined(MPSAS)
	disable_dvma();
	j = rmalloc(kernelmap, 1);
	tmp_mapaddr = (caddr_t)kmxtob(j);

	for (i = 0; i < dvmasize; i++) {
		segkmem_mapin(&kvseg, tmp_mapaddr, MMU_PAGESIZE,
		    PROT_READ | PROT_WRITE, (u_int)(i | PGT_VME_D16), 0);
		if (ddi_pokes((dev_info_t *)0,
		    (short *)tmp_mapaddr, TESTVAL) == DDI_SUCCESS)
			break;
		segkmem_mapin(&kvseg, tmp_mapaddr, MMU_PAGESIZE,
		    PROT_READ | PROT_WRITE, (u_int)(i | PGT_VME_D32), 0);
		if (ddi_pokes((dev_info_t *)0,
		    (short *)tmp_mapaddr, TESTVAL) == DDI_SUCCESS)
			break;
	}
	if (i < dvmasize) {
		printf("CAN'T HAVE PERIPHERALS IN RANGE 0 - %dKB\n",
		    mmu_ptob(dvmasize) / 1024);
		halt("dvma collision");
	}

	rmfree(kernelmap, (size_t)1, j);
	enable_dvma();
#endif

	/*
	 * Allocate a vm slot for the dev mem driver.
	 * XXX - this should be done differently, see pagecopy.
	 */
	i = rmalloc(kernelmap, 1);
	mm_map = (caddr_t)kmxtob(i);

	/*
	 * When printing memory, show the total as physmem less
	 * that stolen by a debugger.
	 */
#if defined(SAS) || defined(MPSAS)
	cmn_err(CE_CONT, "?mem = %dK (0x%x)\n", _availmem / 1024, _availmem);
#else
	cmn_err(CE_CONT, "?mem = %dK (0x%x)\n", ctob(physmem) / 1024,
	    ctob(physmem));
#endif SAS

	/*
	 * unixsize doesn't include any loaded modules,
	 * it is everything that is not backed by page structures.
	 */
	unixsize = btoc(econtig - KERNELBASE);

	/*
	 * Clear allocated space, and make r/w entries
	 * for the space in the kernel map.
	 */
	if (unixsize >= physmem - 8*UPAGES) {
		printf("unixsize = 0x%x physmem = 0x%x\n", unixsize, physmem);
		halt("no memory");
	}

	/*
	 * This might be too large, but that's too bad.
	 */
	if ((dvmamap = (struct map *) kmem_zalloc(
		sizeof (struct map) * dvmasize, 0)) == NULL)
			panic("Cannot allocate dvmamap");
	/*
	 * The dvmamap manages the space DVMA[0..mmu_ptob(dvmasize)].
	 * We manage it in the range [ 1..dvmasize + 1 ]. The users
	 * of dvmamap can't use it directly- instead they call
	 * getdvmapages() to return a base virtual address for the
	 * requested number of pages.
	 */
	mapinit(dvmamap, (long) dvmasize, (u_long) 1,
	    "DVMA map space", dvmasize);

	/*
	 * Why is this here?
	 */
	if (nrnode == 0)
		nrnode = ncsize << 1;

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

	cmn_err(CE_CONT, "?avail mem = %d\n", ctob(freemem));

	/*
	 * Initialize the u-area segment type.  We position it
	 * after the configured tables and buffers (whose end
	 * is given by econtig) and before MDEVBASE.
	 */
	va = (caddr_t)roundup((u_int)econtig, PMGRPSIZE);
	i = (nsegkp * (DEFAULTSTKSZ + ptob(1))) + kobj_map_space_len +
	    ksyms_image_size;
	if (segkp_limit == 0)
		segkp_limit = (u_int)PPMAPBASE - DEBUGSIZE;
	if ((va + i) > (caddr_t)segkp_limit)
	    cmn_err(CE_PANIC,
		"startup: insufficient virtual address space for segkp");

	rw_enter(&kas.a_lock, RW_WRITER);
	segkp = seg_alloc(&kas, va, i);
	if (segkp == NULL)
		panic("startup: cannot allocate segkp");
	if (segkp_create(segkp, nsegkp) != 0)
		panic("startup: segkp_create failed");
	rw_exit(&kas.a_lock);

	/*
	 * Now create generic mapping segment.  This mapping
	 * goes NCARGS beyond Syslimit up to the SEGTEMP area.
	 * But if the total virtual address is greater than the
	 * amount of free memory that is available, then we trim
	 * back the segment size to that amount.
	 */
	va = E_Syslimit;
	i = SEGMAPSIZE;
	rw_enter(&kas.a_lock, RW_WRITER);
	segkmap = seg_alloc(&kas, va, i);
	if (segkmap == NULL)
		panic("cannot allocate segkmap");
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
	configure();	/* set up devices */

	init_intr_threads();
}

void
post_startup()
{
	/*
	 * initialize handling of memory errors
	 * IMPORTANT: memerr_init() initializes ecc regs and turns on ecc
	 * reporting. If an ecc error recieved at this time, a timeout
	 * will be set up. Timeout expects callouts be initialized.
	 * Hence, memerr_init should be done AFTER callouts are initialized.
	 * Or else, an ecc error will cause a panic 'timeout table overflow'.
	 */
	memerr_init();

	{ extern int gdbon; if (gdbon) _db_install(); }

	/*
	 * Forceload some drivers here because interrupts are on
	 * and the handler needs to be there. We know that the
	 * prom isn't resetting the device's interrupts.
	 */
	mod_sysctl(SYS_FORCELOAD, NULL);

	/*
	 * ON4.0: Force /proc module in until clock interrupt handle fixed
	 * ON4.0: This must be fixed or restated in /etc/systems.
	 */
	(void) modload("fs", "procfs");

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


void    do_panic();

#define	PANIC_TIMEOUT 2000	/* 20 sec. limit on panic sync and dump */
int panic_timeout = 0;

/*
 * In case console is off, panicstr contains argument
 * to last call to panic.
 */
char	*panicstr = 0;
int panic_opt = RB_DUMP | RB_AUTOBOOT;
static va_list  panicargs;


/*
 * This is the state of the world before the file system are sync'd
 * and system state is dumped. Should be put in panic data structure.
 */
label_t	panic_regs;	/* adb looks at these */
kthread_id_t panic_thread;
kthread_id_t panic_clock_thread;
struct cpu panic_cpu;
kmutex_t panic_lock;

void
panic(char *fmt, ...)
{
	void do_panic();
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
		complete_panic();

#ifdef	DEBUGGING_KERNEL
	prom_enter_mon();
#endif	DEBUGGING_KERNEL
	mdboot(A_REBOOT, AD_BOOT, NULL);
}

int
setup_panic(char *fmt, va_list adx)
{
#ifndef LOCKNEST	/* No telling what locks we hold when we call panic */

	extern int conslogging;
	extern int locktrace;
	int s;
	kthread_id_t tp;

	s = splzs();
	mutex_enter(&panic_lock);
	if (panicstr) {
		panicstr = fmt;
		panicargs = adx;
		(void) splx(s);
		return (0);
	}

	conslogging = 0;
	start_mon_clock();
	locktrace = 0;

	panicstr = fmt;
	panicargs = adx;
	panic_thread = curthread;
	panic_cpu = *curthread->t_cpu;

	/*
	 *  Panic code depends on clock running. If clock thread
	 * is blocked, then allocate new clock thread if possible.
	 */
	if (clock_thread && (clock_thread->t_state == TS_SLEEP)) {
		if (CPU->cpu_intr_thread) {
			tp = CPU->cpu_intr_thread;
			CPU->cpu_intr_thread = tp->t_link;
			tp->t_stk -= SA(MINFRAME);
			tp->t_pri = clock_thread->t_pri;
			tp->t_flag |= T_INTR_THREAD;
			panic_clock_thread = clock_thread;
			clock_thread = tp;
		} else {
			(void) splx(s);
			return (-1);
		}
	}

	/*
	 * If on interrupt stack, allocate new interrupt thread
	 * stack
	 */
	if ((CPU->cpu_on_intr)) {
		if (CPU->cpu_intr_thread) {
			tp = CPU->cpu_intr_thread;
			CPU->cpu_intr_thread = tp->t_link;
			CPU->cpu_intr_stack = tp->t_stk -= SA(MINFRAME);
			CPU->cpu_on_intr = 0;
		} else {
			(void) splx(s);
			return (-1);
		}
	}
	(void) splx(s);
	return (0);
#endif
}


void
complete_panic()
{
	extern void prf(char *, va_list, vnode_t*, int);
	int s;
	static int in_sync = 0;
	static int in_dumpsys = 0;

	s = splzs();

	noprintf = 0;   /* turn printfs on */

	if (curthread->t_cred == NULL)
		curthread->t_cred = kcred;

	printf("panic: ");
	prf(panicstr, panicargs, (vnode_t *)NULL, PRW_CONS | PRW_BUF);
	printf("\n");

	if ((boothowto & RB_DEBUG) && (nopanicdebug == 0))
		debug_enter((char *)NULL);

	if (bfreelist.b_forw && !in_sync) {
		extern void vfs_syncall();

		in_sync = 1;
		panic_timeout = PANIC_TIMEOUT;
		vfs_syncall();
	}

	setjmp(&curthread->t_pcb);	/* save stack ptr for dump */
	panic_regs = curthread->t_pcb;

	if (!in_dumpsys) {
		extern void dumpsys();

		in_dumpsys = 1;
		panic_timeout = PANIC_TIMEOUT;
		dumpsys();
	}
	(void) splx(s);
}


/*
 * allow interrupt threads to run only don't allow them to nest
 * save the current interrupt count
 */
void
panic_hook()
{
	int s;

	if (panic_thread != curthread ||
	    CPU->cpu_on_intr > panic_cpu.cpu_on_intr)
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
void
mdboot(int cmd, int fcn, int mdep)
{
	int s;
	char bootstrbuf[128 + 1];	/* size depends on prom version */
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
	start_mon_clock();
	*INTREG &= ~IR_ENA_CLK10;	/* disable level10 clock interrupts */

#if defined(SAS) || defined(MPSAS)
	asm("t 255");
#else
	/* extreme priority; allow clock interrupts to monitor at level 14 */
	s = spl6();
	reset_leaves();			/* try and reset leaf devices */
	if (fcn == AD_HALT) {
		halt((char *)NULL);
		fcn &= ~RB_HALT;
		/* MAYBE REACHED */
	} else {
		if ((caddr_t)mdep != NULL) {
			if (copyinstr((caddr_t)mdep, bootstrbuf, 128,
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
		printf("rebooting...\n");
		*INTREG &= ~IR_ENA_INT;		/* disable all interrupts */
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
void
timepoke()
{
	extern int rt_timein();

	softcall(rt_timein, (caddr_t)0);
}

#if !defined(SAS) && !defined(MPSAS)
/*
 * Machine-dependent portion of dump-checking;
 * verify that a physical address is valid.
 */
int
dump_checksetbit_machdep(addr)
	u_int	addr;
{
#if	defined(SAS) || defined(MPSAS)
	return (addr < _availmem);
#else
	struct memlist  *pmem;

	for (pmem = phys_install; pmem; pmem = pmem->next) {
		if (pmem->address <= addr &&
			addr < (pmem->address + pmem->size))
			return (1);
	}
	return (0);
#endif
}

/*
 * Machine-dependent portion of dump-checking;
 * mark all pages for dumping.
 */
void
dump_allpages_machdep()
{
	u_int   i, j;
	struct memlist  *pmem;

	for (pmem = phys_install; pmem; pmem = pmem->next) {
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

	addr = &DVMA[mmu_ptob(dvmasize) - MMU_PAGESIZE];
	pte = mmu_pteinvalid;
	pte.pg_v = 1;
	pte.pg_prot = KW;
	pte.pg_pfnum = pg;
	mmu_setpte(addr, pte);
	err = VOP_DUMP(vp, addr, bn, ctod(1));
	vac_pageflush(addr);

	return (err);
}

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
	struct pte pte[2], tpte;
	register int offset;

	offset = (u_int)kaddr & MMU_PAGEOFFSET;
	addr = &DVMA[mmu_ptob(dvmasize) - 2 * MMU_PAGESIZE];
	pte[0] = mmu_pteinvalid;
	pte[1] = mmu_pteinvalid;
	pte[1].pg_v = 1;
	pte[1].pg_prot = KW;
	mmu_getpte(kaddr, &tpte);
	pte[1].pg_pfnum = tpte.pg_pfnum;

	while (count > 0 && !err) {
		pte[0] = pte[1];
		mmu_setpte(addr, pte[0]);
		mmu_getpte(kaddr + MMU_PAGESIZE, &tpte);
		pte[1].pg_pfnum = (tpte.pg_v && tpte.pg_type == OBMEM) ?
					tpte.pg_pfnum : 0;
		mmu_setpte(addr + MMU_PAGESIZE, pte[1]);
		err = VOP_DUMP(vp, addr + offset, bn, ctod(1));
		bn += ctod(1);
		count -= ctod(1);
		vac_pageflush(addr);
		vac_pageflush(addr + MMU_PAGESIZE);
		kaddr += MMU_PAGESIZE;
	}

	return (err);
}

#else /* SAS */
dump_page() {}
dump_checksetbit_machdep() { return (1); }
dump_kaddr() {}
dump_allpages_machdep() {}

#endif /* !SAS */


/*
 * Halt the machine and return to the monitor
 */
void
halt(s)
	char *s;
{
#if defined(SAS) || defined(MPSAS)
	if (s)
		printf("(%s) ", s);
	printf("Halted\n\n");
	asm("t 255");
#else
	start_mon_clock();
	*INTREG &= ~IR_ENA_CLK10;	/* disable level10 clock interrupts */
	if (s)
		prom_printf("(%s) ", s);
	prom_printf("Halted\n\n");
	prom_exit_to_mon();
	/*NOTREACHED*/
#endif SAS
}

/* XXX This should get moved to a sun/common file */
/*
 * Enter debugger.  Called when the user types L1-A or break or whenever
 * code wants to enter the debugger and possibly resume later.
 * If the debugger isn't present, enter the PROM monitor.
 */
void
debug_enter(char *msg)
{
	int s;
	label_t debug_save;

	if (msg)
		prom_printf("%s\n", msg);
	s = splzs();
	if (boothowto & RB_DEBUG) {
		/* We're at splzs already */
		debug_save = curthread->t_pcb;
		(void) setjmp(&curthread->t_pcb);
		{ func_t callit = (func_t)dvec; (*callit)(); }
		curthread->t_pcb = debug_save;
	} else {
		prom_enter_mon();
	}
	(void) splx(s);
}

/*
 * Common routine for bp_map and rootnex_dma_map which will read in the
 * pte's from the hardware mapping registers into the pte array given.
 * If asked, we also enforce some rules on non-obmem ptes.
 */
int
impl_read_hwmap(as, addr, npf, pte, cknonobmem)
	struct as *as;
	caddr_t addr;
	int npf;
	register struct pte *pte;
	int cknonobmem;
{
	register caddr_t saddr;
	struct pmgrp *pmgrp;
	int r = 0;
	int bustype = -1;
	struct sunm *sunm;

	pmgrp = (struct pmgrp *) NULL;

	if (as == &kas) {
		saddr = addr;
	}

	/*
	 * We block around use of SEGTEMP2 virtual address mapping
	 * since this routine can be called at interrupt level.
	 */

	mutex_enter(&hat_mutex);
	while (npf-- > 0) {

		u_int lastpfnum;

		/*
		 * If we're at the beginning of a pmgrp's address range, or
		 * we're not the kernel address space and we haven't gotten
		 * the pmgrp, use SEGTEMP2 to snag a temporary address
		 * range for the purpose of being able to get the pte's
		 */

		if (as != &kas && (pmgrp == (struct pmgrp *)NULL ||
		    ((int)addr & (PMGRPSIZE - 1)) < MMU_PAGESIZE)) {
			/*
			 * Find the pmgrp in the address space.
			 * It should already be locked down,
			 * panic if we cannot actually find it.
			 */
			saddr = (caddr_t)((int)addr & ~(PMGRPSIZE - 1));
			sunm = (struct sunm *)as->a_hat->hat_data;
			for (pmgrp = sunm->sunm_pmgrps; pmgrp &&
			    pmgrp->pmg_base != saddr; pmgrp = pmgrp->pmg_next)
				;
			if (pmgrp == (struct pmgrp *) NULL) {
				r = -1;
				break;
			}

			mmu_settpmg(SEGTEMP2, pmgrp);
			saddr = SEGTEMP2 + ((int)addr & (PMGRPSIZE - 1));
		}

		mmu_getpte(saddr, pte);
		addr += MMU_PAGESIZE;
		saddr += MMU_PAGESIZE;
		if (pte->pg_v == 0) {
			r = -1;
			break;
		}
		if (cknonobmem && bustype == -1) {
			bustype = pte->pg_type;

			if (bustype != OBMEM) {
				if (bustype == VME_D16 || bustype == VME_D32) {
					/*
					 * If the bus address is in the
					 * Sun VME space DVMA area, bounce
					 * the request.
					 */
					if (pte->pg_pfnum < mmu_btop(1<<20)) {
						r = -1;
						break;
					}
				}
				lastpfnum = pte->pg_pfnum & pfnumbits;
			}

		} else if (cknonobmem) {
			if (bustype != pte->pg_type) {
				/*
				 * Our type shifted....
				 */
				r = -1;
				break;
			}

			if (bustype != OBMEM) {
				pte->pg_pfnum &= pfnumbits;
				if (pte->pg_pfnum != lastpfnum + 1) {
					r = -1;
					break;
				}
			}

		}
		pte++;
	}
	mmu_settpmg(SEGTEMP2, pmgrp_invalid);
	mutex_exit(&hat_mutex);
	if (cknonobmem && r == 0 && bustype != OBMEM)
		r = 1;
	return (r);
}

/*
 * Given a pte, return an address and a type based
 * on the pte. The address takes on a set of units
 * based on the type of the pte.
 */

int
pte2atype(void *p, u_long offset, u_long *addrp, u_int *type)
{
	u_long endpfnum;
	register struct pte *pte = (struct pte *) p;

	endpfnum = (u_long) pte->pg_pfnum + mmu_btop(offset);
	/*
	 * XXX: should check for page frame overflow for OBMEM/OBIO?
	 */
	if (pte->pg_type == OBMEM) {
		/*
		 * The address is the physical page frame number
		 */
		*addrp = endpfnum;
		*type = SP_OBMEM;
	} else if (pte->pg_type == OBIO) {
		/*
		 * The address is the physical page frame number
		 */
		*addrp = endpfnum;
		*type = SP_OBIO;

	} else if (pte->pg_type == VME_D16 || pte->pg_type == VME_D32) {
		int wide = pte->pg_type == VME_D32;
		/*
		 * VMEA16 space is stolen from the top 64k of VMEA24 space,
		 * and VMEA24 space is stolen from the top 24mb of VMEA32
		 * space.
		 */
		endpfnum = mmu_ptob(endpfnum & pfnumbits);
		if (endpfnum >= (u_int)VME16_BASE) {
			*type = (wide)? SP_VME16D32 : SP_VME16D16;
			endpfnum &= ((1<<16) - 1);
		} else if (endpfnum >= (u_int)VME24_BASE) {
			*type = (wide)? SP_VME24D32 : SP_VME24D16;
			endpfnum &= ((1<<24) - 1);
		} else {
			*type = (wide)? SP_VME32D32 : SP_VME32D16;
		}
		*addrp = endpfnum;
	} else {
		return (DDI_FAILURE);
	}
	return (DDI_SUCCESS);
}

/*
 * Map the data referred to by the buffer bp into the kernel
 * at kernel virtual address kaddr. It used to map in data for
 * DVMA, among other things. Now it isn't clear that this
 * is called for anything but mapping data into the kernel's
 * address space.
 */
#define	PTECHUNKSIZE	16

void
bp_map(bp, kaddr)
	register struct buf *bp;
	caddr_t kaddr;
{
	auto struct pte pc[PTECHUNKSIZE];
	register struct pte *ptep = &pc[0];
	register struct pte *spte = (struct pte *) NULL;
	register struct page *pp = (struct page *) NULL;
	int npf, flags, cidx;
	struct seg *seg;
	struct as *as;
	caddr_t addr;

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

		if (vaddr > (u_int)E_SYSBASE && vaddr < (u_int)E_Syslimit)
			spte = &E_Sysmap[btop(vaddr - E_SYSBASE)];
		else if (vaddr > (u_int)SYSBASE && vaddr < (u_int)Syslimit)
			spte = &Sysmap[btop(vaddr - SYSBASE)];
	}

	/*
	 * If the pte's aren't in Sysmap, or can't be gotten from page
	 * structures, then we have to read them from the hardware.
	 * We look at stuff in the bp to try and find the right
	 * address space for which bp->b_un.b_addr is meaningful.
	 */

	if ((spte == (struct pte *) NULL) && (pp == (struct page *) NULL)) {
		if (bp->b_proc == (struct proc *)NULL ||
		    (bp->b_flags & B_REMAPPED) != 0 ||
		    (as = bp->b_proc->p_as) == (struct as *)NULL) {
			as = &kas;
		}
		addr = (caddr_t) bp->b_un.b_addr;
		cidx = PTECHUNKSIZE;
	}


	/*
	 * If kaddr is in the kernelmap space, we use kvseg so the
	 * software ptes will get updated. Otherwise we use kdvmaseg.
	 * We should probably check to make sure it is really in
	 * one of those two segments, but it's not worth the effort.
	 */
	flags = PTELD_NOSYNC;
	if (kaddr < Syslimit) {
		seg = &kvseg;
	} else {
		flags |= PTELD_INTREP;
		seg = &kdvmaseg;
	}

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
			ptep = spte++;
		} else if (pp) {
			sunm_mempte(pp, PROT_WRITE | PROT_READ, ptep);
			pp = pp->p_next;
		} else {
			if (cidx == PTECHUNKSIZE) {
				int np = MIN(npf, PTECHUNKSIZE);
				if (impl_read_hwmap(as, addr, np, pc, 0) < 0) {
					panic("bp_map: read_hwmap failed");
					/*NOTREACHED*/
				}
				addr = (caddr_t)((u_long) addr + mmu_ptob(np));
				cidx = 0;
			}
			ptep = &pc[cidx++];
		}

		/*
		 * Now map it in
		 */
		segkmem_mapin(seg, kaddr, MMU_PAGESIZE,
		    PROT_READ | PROT_WRITE, MAKE_PFNUM(ptep), flags);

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

	ASSERT(MUTEX_HELD(&maplock(map)));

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
			struct page *pp = bp->b_pages;

			if (pp->p_mapping != NULL) {
				struct hment *hme;

				hme = (struct hment *)pp->p_mapping;
				align = hme->hme_impl &
					vac_mask >> MMU_PAGESHIFT;
			}
		} else if (bp->b_un.b_addr != NULL) {
			align = mmu_btop((int)bp->b_un.b_addr &
			    (shm_alignment - 1));
		}
	}

	if (align == -1)
		return (rmalloc_locked(map, (long)size));

	/*
	 * Look for a map segment containing a request that works.
	 * If none found, return failure.
	 */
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

	addr = rmget(map, (size_t)size, (ulong_t)addr);
	return (addr);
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
		panic("bp_mapin");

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
		rmfree(kernelmap, (size_t)npf, a);
		bp->b_flags &= ~B_REMAPPED;
	}
}

char mon_clock_on = 0;			/* disables profiling */
u_int mon_memerr = 0;			/* monitor memory register setting */

void
start_mon_clock()
{
	extern trapvec mon_clock14_vec;

#if !defined(SAS) && !defined(MPSAS)
	if (!mon_clock_on) {
		mon_clock_on = 1;		/* disable profiling */
		write_scb_int(14, &mon_clock14_vec);	/* install mon vector */
		set_clk_mode(IR_ENA_CLK14, 0);	/* enable level 14 clk intr */
		if ((cputype == CPU_SUN4_260 ||
		    cputype == CPU_SUN4_470 ||
		    cputype == CPU_SUN4_330) && mon_memerr)
			MEMERR->me_err = mon_memerr;
	}
#endif /* !SAS */
}

void
stop_mon_clock()
{
	extern trapvec kclock14_vec;

#if !defined(SAS) && !defined(MPSAS)
	if (mon_clock_on) {
		mon_clock_on = 0;		/* enable profiling */
		set_clk_mode(0, IR_ENA_CLK14);	/* disable level 14 clk intr */
		write_scb_int(14, &kclock14_vec); /* install kernel vector */
		if (cputype == CPU_SUN4_260 || cputype == CPU_SUN4_470) {
			mon_memerr = MEMERR->me_err;
			MEMERR->me_err = EER_INTENA | EER_CE_ENA;
		}
	}
#endif /* !SAS */
}

/*
 * Write the scb, which is the first page of the kernel.
 * Normally it is write protected, we provide a function
 * to fiddle with the mapping temporarily.
 *	1) lock out interrupts
 *	2) save the old pte value of the scb page
 *	3) set the pte so it is writable
 *	4) write the desired vector into the scb
 *	5) restore the pte to its old value
 *	6) restore interrupts to their previous state
 */
void
write_scb_int(level, ip)
	register int level;
	struct trapvec *ip;
{
	register int s;
	register u_int savepte;
	register trapvec *sp;
	extern u_int map_getpgmap();
	extern map_setpgmap();

	sp = &scb.interrupts[level - 1];
	s = spl8();

	/* save old mapping */
	savepte = map_getpgmap((caddr_t)sp);

	/* allow writes */
	map_setpgmap((caddr_t)sp, (u_int)(PG_V | PG_KW | savepte & PG_PFNUM));

	/* write out new vector code */
	*sp = *ip;

	/* flush out the write since we are changing mappings */
	vac_flush((caddr_t) sp, sizeof (struct trapvec));

	/* restore old mapping */
	(void) map_setpgmap((caddr_t)sp, savepte);

	(void) splx(s);
}

#if !defined(SAS) && !defined(MPSAS)
/*
 * Handler for monitor vector cmd -
 * For now we just implement the old "g0" and "g4"
 * commands and a printf hack.
 */
int v_handler_sync = 0;
void
v_handler(addr, str)
	int addr;
	char *str;
{
	extern set_tbr();
	int oldtbr;
	int s;

	curthread_setup(&cpu0);
	s = splhigh();
	oldtbr = set_tbr(&scb);
	(void) splx(s);

	switch (*str) {
	case '\0':
		/*
		 * No (non-hex) letter was specified on
		 * command line, use only the number given
		 */
		switch (addr) {
		case 0:		/* old g0 */
		case 0xd:	/* 'd'ump short hand */
			panic("zero");
			/*NOTREACHED*/
		case 4:		/* old g4 */
			tracedump();
			break;

		default:
			goto err;
		}
		break;

	case 'p':		/* 'p'rint string command */
	case 'P':
		prom_printf("%s\n", (char *)addr);
		break;

	case '%':		/* p'%'int anything a la printf */
		prom_printf(str, addr);
		prom_printf("\n");
		break;

	case 't':		/* 't'race kernel stack */
	case 'T':
		tracedump();
		break;

	case 'u':		/* d'u'mp hack ('d' look like hex) */
	case 'U':
		if (addr == 0xd) {
			panic("zero");
		} else
			goto err;
		break;

	default:
	err:
		prom_printf("Don't understand 0x%x '%s'\n", addr, str);
	}
	s = splhigh();
	set_tbr(oldtbr);
	(void) splx(s);
}
#endif !SAS

/*
 * Determine if an address is in a memlist...
 */
static int
address_in_memlist(struct memlist *mp, caddr_t va, u_int len)
{
	register u_int x = (u_int)va;

	while (mp != 0) {
		if ((x >= mp->address) &&
		    (x + len - 1 <= (mp->address + mp->size - 1)))
			return (1);	/* TRUE */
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
 *	(4) page structures
 *	(5) gap
 *	(6) devices at MDEVBASE
 *	(7) kmem_pool
 *	(8) gap (possibly null)
 *	(9) debugger (optional)
 *	(10) monitor
 *	(11) gap (possibly null)
 *	(12) dvma
 */
void
kvm_init()
{
	int i;
	register caddr_t va, tv;
	struct pte pte;
	struct memlist *cur;
	u_int range_base, range_size, range_end;
	struct hat *hat;
	struct sunm *sunm;
	extern char etext[];
	extern char end[];
	extern struct ctx *kctx;
	extern int segkmem_ready;

/* #define	KVM_DEBUG 1 */

/* XXXX kvm_int debugging stuff; for debugging strange cache & mmu bugs */
#ifndef KVM_DEBUG
#define	KVM_DEBUG 0		/* 0 = no debugging, 1 = debugging */
#endif

#if KVM_DEBUG > 0
#define	KVM_HERE \
	printf("kvm_init: checkpoint %d line %d\n", ++kvm_here, __LINE__);
#define	KVM_DONE { printf("kvm_init: all done\n"); kvm_here = 0; }
	int kvm_here = 0;
#else
#define	KVM_HERE
#define	KVM_DONE
#endif


KVM_HERE
	/*
	 * Put kernel segment in kernel address space.  Make it a
	 * "kernel memory" segment object.
	 */
	rw_enter(&kas.a_lock, RW_WRITER);

	hat = kas.a_hat;		/* initialized in hat_init */
	sunm = (struct sunm *)hat->hat_data;
	sunm->sunm_ctx = kctx;

	(void) seg_attach(&kas, (caddr_t)KERNELBASE,
		(u_int)(end - KERNELBASE), &ktextseg);
	(void) segkmem_create(&ktextseg, (caddr_t)NULL);

KVM_HERE
	(void) seg_attach(&kas, (caddr_t)valloc_base, (u_int)econtig -
		(u_int)valloc_base, &kvalloc);
	(void) segkmem_create(&kvalloc, (caddr_t)NULL);

KVM_HERE
	(void) seg_attach(&kas, (caddr_t)SYSBASE,
		(u_int)(Syslimit - SYSBASE), &kvseg);
	(void) segkmem_create(&kvseg, (caddr_t)Sysmap);

KVM_HERE
	(void) seg_attach(&kas, (caddr_t)E_SYSBASE,
		(u_int)(E_Syslimit - E_SYSBASE), &E_kvseg);
	(void) segkmem_create(&E_kvseg, (caddr_t)E_Sysmap);
	rw_exit(&kas.a_lock);

KVM_HERE
	rw_enter(&kas.a_lock, RW_READER);

	/*
	 * NOW we can ask segkem for memory instead of boot.
	 */
	segkmem_ready = 1;

	/*
	 * Make sure the invalid pmeg and smeg have no valid entries
	 */
	map_setsgmap(SEGTEMP, PMGRP_INVALID);
	for (i = 0; i < PMGRPSIZE; i += PAGESIZE) {
		mmu_getpte(SEGTEMP + i, &pte);
		if (pte.pg_v) {
			pte.pg_v = 0;
			map_setpgmap(SEGTEMP + i, *(u_int *)&pte);
		}
	}

KVM_HERE
	if (mmu_3level) {
		/*
		 * Make sure the invalid smeg is completely invalid
		 */
		map_setrgnmap(REGTEMP, SMGRP_INVALID);
		for (i = 0; i < SMGRPSIZE; i += PMGRPSIZE) {
			struct pmgrp *pmgrp;
			pmgrp = mmu_getpmg((caddr_t)(REGTEMP + i));
			if (pmgrp->pmg_num != PMGRP_INVALID)
				mmu_pmginval((caddr_t)(REGTEMP + i));
		}
	}

	/*
	 * Invalidate segments before kernel.
	 */
	if (mmu_3level) {

		for (va = (caddr_t)0; va < (caddr_t)KERNELBASE;
		    va += SMGRPSIZE) {
			/*
			 * Is this entire *region* "available"?
			 */
			if (address_in_memlist(virt_avail, va, SMGRPSIZE)) {
				DPRINTF(("smeg at %x invalid\n", va));
				for (tv = va; tv < va + SMGRPSIZE;
						tv += PMGRPSIZE)
					mmu_pmginval(tv);

				mmu_smginval(va);

			} else {
				/*
				 * Nope: so reserve those pmegs which are not
				 * invalid, and remove user access to those
				 * addresses.
				 */
				for (tv = va; tv < va + SMGRPSIZE;
				    tv += PMGRPSIZE) {
					if (mmu_getpmg(tv) != pmgrp_invalid) {
						DPRINTF(("va %x reserved\n",
						    tv));
						sunm_pmgreserve(&kas, tv);
						hat_chgprot(&kas, tv,
						PMGRPSIZE, ~PROT_USER);
					} else {
						mmu_pmginval(tv);
						DPRINTF(("%x address not \
in memlist and pmgrp is set to invalid\n", va));
					}
				}
			}
		}
	} else {
		/*
		 * For 2 level MMUs there is a hole in the middle of the
		 * virtual address space.
		 */
		for (va = (caddr_t)0; va < hole_start; va += PMGRPSIZE) {
			/*
			 * Is this entire pmeg "available"?
			 */
			if (address_in_memlist(virt_avail, va, PMGRPSIZE)) {
				DPRINTF(("pmeg at %x invalid\n", va));
				mmu_pmginval(va);
			} else {
				/*
				 * No: so reserve those pmegs which are not
				 * invalid, and remove user access to those
				 * addresses.
				 */
				if (mmu_getpmg(va) != pmgrp_invalid) {
					DPRINTF(("va %x reserved\n", va));
					sunm_pmgreserve(&kas, va);
					hat_chgprot(&kas, va, PMGRPSIZE,
					    ~PROT_USER);
				}
			}
		}
		for (va = hole_end; va < (caddr_t)KERNELBASE;
		    va += PMGRPSIZE) {
			/*
			 * Is this entire pmeg "available"?
			 */
			if (address_in_memlist(virt_avail, va, PMGRPSIZE)) {
				DPRINTF(("pmeg at %x invalid\n", va));
				mmu_pmginval(va);
			} else {
				/*
				 * No: so reserve those pmegs which are not
				 * invalid, and remove user access to those
				 * addresses.
				 */
				if (mmu_getpmg(va) != pmgrp_invalid) {
					DPRINTF(("va %x reserved\n", va));
					sunm_pmgreserve(&kas, va);
					hat_chgprot(&kas, va, PMGRPSIZE,
					    ~PROT_USER);
				}
			}
		}
	}

KVM_HERE
	kvm_dup();

KVM_HERE

	/*
	 * Initialize the kernel page maps.
	 */
	va = (caddr_t)KERNELBASE;

	/* user copy red zone */
	(void) as_fault(hat, &kas, va, PAGESIZE, F_SOFTLOCK, S_OTHER);
	(void) as_setprot(&kas, va, PAGESIZE, 0);
	va += PAGESIZE;

KVM_HERE
	/*
	 * msgbuf
	 */
	(void) as_fault(hat, &kas, va, PAGESIZE, F_SOFTLOCK, S_OTHER);
	(void) as_setprot(&kas, va, PAGESIZE, PROT_READ | PROT_WRITE);
	va += PAGESIZE;

KVM_HERE
	/*
	 * (Normally) Read-only until end of text.
	 */
	(void) as_fault(hat, &kas, va, (u_int)(etext - va),
	    F_SOFTLOCK, S_OTHER);
	(void) as_setprot(&kas, va, (u_int)(etext - va), (u_int)
	    (PROT_READ | PROT_EXEC | ((kernprot == 0)? PROT_WRITE : 0)));
	va = (caddr_t)roundup((u_int)etext, PAGESIZE);

KVM_HERE
	/*
	 * Writable until end.
	 */
	(void) as_fault(hat, &kas, va, (u_int)(end - va), F_SOFTLOCK, S_OTHER);
	(void) as_setprot(&kas, va, (u_int)(end - va),
	    PROT_READ | PROT_WRITE | PROT_EXEC);
	va = (caddr_t)roundup((u_int)end, PAGESIZE);

KVM_HERE
	/*
	 * Validate the valloc'ed structures
	 */
	(void) as_fault(hat, &kas, va, (u_int)(econtig - va),
			F_SOFTLOCK, S_OTHER);
	(void) as_setprot(&kas, va, (u_int)(econtig - va),
	    PROT_READ | PROT_WRITE | PROT_EXEC);
	va = (caddr_t)roundup((u_int)econtig, PAGESIZE);

	/*
	 * Invalidate the rest of the pmeg containing econtig.
	 */
	(void) as_fault(hat, &kas, va,
		roundup((u_int)econtig, PMGRPSIZE) - (u_int)econtig,
		F_SOFTLOCK, S_OTHER);
	(void) as_setprot(&kas, va,
		roundup((u_int)econtig, PMGRPSIZE) - (u_int)econtig, 0);
	va = (caddr_t)roundup((u_int)va, PMGRPSIZE);

KVM_HERE
	/*
	 * Invalidate to MDEVBASE
	 * segkp will reclaim some of this space when it is created.
	 */
	va = (caddr_t)roundup((u_int)econtig, PMGRPSIZE);
	for (; va < (caddr_t)MDEVBASE; va += PMGRPSIZE) {
		if (address_in_memlist(virt_avail, va, PMGRPSIZE)) {
			DPRINTF(("pmeg at %x invalid\n", va));
			mmu_pmginval(va);
		} else {
			if (mmu_getpmg(va) != pmgrp_invalid) {
				DPRINTF(("va %x reserved\n", va));
				sunm_pmgreserve(&kas, va);
				hat_chgprot(&kas, va, PMGRPSIZE, ~PROT_USER);
			}
		}
	}

KVM_HERE

	/*
	 * Reserve device mapping segment
	 */
	sunm_pmgreserve(&kas, (caddr_t) MDEVBASE);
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

		DPRINTF(("as_fault for kernelmap: base %x size %x\n",
			range_base, range_size));

		(void) as_fault(hat, &kas, (caddr_t)range_base, range_size,
			F_SOFTLOCK, S_OTHER);
		(void) as_setprot(&kas, (caddr_t)range_base, range_size,
			PROT_READ | PROT_WRITE | PROT_EXEC);

		range_end = range_base + range_size;
		(void) as_fault(hat, &kas, (caddr_t)range_end,
			roundup(range_end, PMGRPSIZE) - range_end,
			F_SOFTLOCK, S_OTHER);
		(void) as_setprot(&kas, (caddr_t)range_end,
			roundup(range_end, PMGRPSIZE) - range_end, 0);
	}

	/*
	 * Invalidate the unused portion of the region managed by kernelmap.
	 * (We "know" that the PROM never allocates any mappings here by
	 * itself, so that we can simply render anything that isn't on
	 * the memory list invalid rather than reserving it)
	 *
	 * XXX	This assumption needs to be checked!
	 */
	for (va = (caddr_t)Sysbase; va < (caddr_t)Syslimit; va += PMGRPSIZE)
		if (address_in_memlist(virt_avail, va, PMGRPSIZE)) {
			DPRINTF(("pmeg at %x invalid\n", va));
			mmu_pmginval(va);
		}


	/*
	 * XXX	Might there be something mapped in between the end of Syslimit
	 *	and E_Sysbase?  Like a framebuffer?
	 */

KVM_HERE
	/*
	 * Validate to E_Syslimit.  There may be several fragments of
	 * 'used' virtual memory in this range, so we hunt 'em all down.
	 */
	for (cur = virt_avail; cur->next; cur = cur->next) {
		if ((range_base = cur->address + cur->size) < (u_int)E_Sysbase)
			continue;
		if (range_base > (u_int)E_Syslimit)
			break;
		range_size = cur->next->address - range_base;

		DPRINTF(("as_fault for ekernelmap: base %x size %x\n",
			range_base, range_size));

		(void) as_fault(hat, &kas, (caddr_t)range_base, range_size,
			F_SOFTLOCK, S_OTHER);
		(void) as_setprot(&kas, (caddr_t)range_base, range_size,
			PROT_READ | PROT_WRITE | PROT_EXEC);

		range_end = range_base + range_size;
		(void) as_fault(hat, &kas, (caddr_t)range_end,
			roundup(range_end, PMGRPSIZE) - range_end,
			F_SOFTLOCK, S_OTHER);
		(void) as_setprot(&kas, (caddr_t)range_end,
			roundup(range_end, PMGRPSIZE) - range_end, 0);
	}

	/*
	 * Invalidate unused portions of the region managed by ekernelmap
	 * (We "know" that the PROM never allocates any mappings here by
	 * itself, so that we can simply render anything that isn't on
	 * the memory list invalid)
	 *
	 * XXX	This assumption needs to be checked!
	 */
	for (va = (caddr_t)E_Sysbase; va < (caddr_t)E_Syslimit;
	    va += PMGRPSIZE)
		if (address_in_memlist(virt_avail, va, PMGRPSIZE)) {
			DPRINTF(("pmeg at %x invalid\n", va));
			mmu_pmginval(va);
		}

KVM_HERE
	/*
	 * Continue scanning the kernel up to the final pmeg.
	 * Grab whatever is not in use.
	 */
	for (; va < (caddr_t)-PMGRPSIZE; va += PMGRPSIZE) {
		if (address_in_memlist(virt_avail, va, PMGRPSIZE)) {
			DPRINTF(("pmeg at %x invalid\n", va));
			mmu_pmginval(va);
		} else {
			if (mmu_getpmg(va) != pmgrp_invalid) {
				DPRINTF(("va %x reserved\n", va));
				sunm_pmgreserve(&kas, va);
				hat_chgprot(&kas, va, PMGRPSIZE, ~PROT_USER);
			}
		}
	}

KVM_HERE
	/*
	 * Loop through the last segment and set page protections
	 * without messing with things that lie past dvma.
	 * We get the interrupt redzone for free when the kernel is
	 * write protected as the interrupt stack is the first thing
	 * in the data area.
	 */
	sunm_pmgreserve(&kas, va);

#if 0
	DPRINTF(("Dumping DVMA area\n"));
	DUMP_MMU_RANGE((caddr_t)0xfff00000, (caddr_t) &DVMA[ptob(dvmasize)]);
	DPRINTF(("Dumping sysmem_list area\n"));
	DUMP_MMU_RANGE((caddr_t)0xf81f0000, (caddr_t)0xf8266000);
	tv = (caddr_t) &DVMA[ptob(dvmasize)];
	for (; va < tv; va += PAGESIZE) {
		DPRINTF(("pte at %x invalid\n", va));
		mmu_setpte(va, mmu_pteinvalid);
	}
#endif

KVM_HERE
	/*
	 * Invalidate all the unlocked pmegs
	 * and smegs (if they exist).
	 */
	sunm_pmginit();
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
	/*
	 * Allocate pmegs for DVMA space.
	 */
	sunm_reserve(&kas, (caddr_t)DVMA, (u_int)ctob(dvmasize));

KVM_HERE
	/*
	 * Ugliness for the onboard ethernet.
	 * Map in the topmost page to the first physical page
	 * (which we used to reclaim to the free list).
	 *
	 * But don't use the hat layer-
	 * I tried to do this the right way (just by extending kdvmaseg
	 * up to the end of memory) and found out how much the segment stuff
	 * and the hat layer depends on no integer overflow occurring).
	 */

	*((u_int *) &pte) = 0;
	if (cputype != CPU_SUN4_330) {
		pte.pg_prot = KW;
		pte.pg_v = 1;
		pte.pg_nc = 1;
	}
	mmu_setpte((caddr_t) -PAGESIZE, pte);

KVM_HERE

	/*
	 * Reserve a pmeg for pagecopy, pagezero, pagesum mappings.
	 */
	sunm_reserve(&kas, (caddr_t)PPMAPBASE, PMGRPSIZE);

	/*
	 * Find the beginning page frames of the kernel data
	 * segment and the ending pageframe (-1) for bss.
	 */
	mmu_getpte((caddr_t) (roundup ((u_int)etext, DATA_ALIGN)), &pte);
	kpfn_dataseg = pte.pg_pfnum;
	mmu_getpte((caddr_t)end, &pte);
	kpfn_endbss = pte.pg_pfnum;

KVM_DONE
}

/*
 * Duplicate kernel into every context.  From this point on,
 * adjustments to the mmu will automatically copy kernel changes.
 * Use the ROM to do this copy to avoid switching to unmapped
 * context.
 */
void
kvm_dup()
{
	register int c;
	register caddr_t va;

#if defined(SAS) && !defined(SIMUL) || defined(MPSAS)
	simdupctxt0();		/* make all segments the same as this one */
#else
	if (mmu_3level) {
		for (c = 1; c < NCTXS; c++) {
			register int i;
			va = (caddr_t) 0;
			for (i = 0; i < NSMGRPPERCTX; i++) {
				prom_setcxsegmap(c, va,
				    (mmu_getsmg(va))->smg_num);
				va += SMGRPSIZE;
			}
		}
	} else {
		for (c = 1; c < NCTXS; c++) {
			for (va = (caddr_t)0; va < hole_start; va += PMGRPSIZE)
				prom_setcxsegmap(c, va,
				    (mmu_getpmg(va))->pmg_num);
			for (va = hole_end; va != NULL;  va += PMGRPSIZE)
				prom_setcxsegmap(c, va,
				    (mmu_getpmg(va))->pmg_num);
		}
	}
#endif SAS
}

/*
 * kphysm_init() tackles the problem of initializing
 * physical memory.  The old startup made some assumptions about the
 * kernel living in physically contiguous space which is no longer valid.
 */
static void
kphysm_init(struct page *pp, struct memseg *memsegp, u_int npages)
{
	int index;
	struct memlist *pmem;
	struct memseg *memsegp_tmp;
	struct memseg **pmemseg;
	u_int np, dopages;
	u_int first_page, num_free_pages;
	struct memseg *mssort;
	struct memseg **psort;
	int curmax;
	struct memseg *largest_memseg;
	struct memseg *oldmemseglist;

	oldmemseglist = memsegp;
	memsegp_tmp = memsegp;

	index = 0;
	for (pmem = phys_avail; pmem; pmem = pmem->next) {

		first_page = mmu_btop(pmem->address);
		num_free_pages = mmu_btopr(pmem->size);

		if (num_free_pages > npages - index)
			num_free_pages = npages - index;

		if (num_free_pages)
			page_init(&pp[index], num_free_pages, first_page,
			    memsegp_tmp++);

		index += num_free_pages;
	}

	np = 0;
	for (memsegp_tmp = memsegp; memsegp_tmp;
	    memsegp_tmp = memsegp_tmp->next) {
		first_page = memsegp_tmp->pages_base;
		dopages = memsegp_tmp->pages_end - first_page;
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

	va = ppmapin(pp, PROT_READ | PROT_WRITE, (caddr_t)-1);
	bzero(va + off, len);
	ppmapout(va);
}

#if !defined(SAS) && !defined(MPSAS)
/*
 * Calculate the checksum for the physical page given by `pp'
 * without changing the reference and modified bits of page.
 */
int
pagesum(pp)
	struct page *pp;
{
	register caddr_t va;
	register int checksum = 0;
	register int *last, *ip;

	va = ppmapin(pp, PROT_READ, (caddr_t)-1);

	last = (int *)(va + PAGESIZE);
	for (ip = (int *)va; ip < last; ip++)
		checksum += *ip;

	ppmapout(va);

	return (checksum);
}
#endif VMEMDEBUG

#ifdef	VAC
void
vac_init()
{
	vac_tagsinit();
}
#endif

#if !defined(SAS) && !defined(MPSAS)

/*
 * Console put and get character routines.
 */
/*ARGSUSED2*/
void
cnputs(char *buf, u_int bufsize, int device_in_use)
{
	prom_writestr(buf, bufsize);
}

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
	register int c;

	while ((c = prom_mayget()) == -1)
		;
	return (c);
}

/*
 * Get a character from the console.
 */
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

		case '@':	/* used in physical device names */
		default:
			*lp++ = (char)c;
		}
	}
}

#endif !SAS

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

	pc = (caddr_t) fake_clockticks;
	ps = PSR_PS | PSR_S;	/* attribute to the system */
	s = splclock();

	/*
	 * We only want to dispatch one event, so capture current c_time
	 */
	n = callout[0].c_time;
	while (n-- > 0)
		clock(pc, ps);
	s = splx(s);
}
#endif SAS

#ifdef	IOC
/*
 * ioc_init()
 * Initialize the iocache tags to be invalid and zero data.
 * Extra ram in the iocache is used as fast memory to hold
 * the ethernet descriptors so that cache misses (which tend
 * to cause over/underruns) never occur when the ethernet is
 * reading or writing control informaion.  Map second half of
 * i/o cache data ram into a fixed address (0xFFFF8000).  The
 * tags for the descriptors should be marked valid, modified,
 * and the tag address must match the virtual address where it
 * is mapped (so the ethernet descriptor cache always hits)
 */
void
ioc_init()
{
	register u_long  *p;

	/*
	 * map in tags and initialize them
	 * we use the flush virtual address temporarily
	 * since we normally don't touch the tags or data
	 * once the i/o cache is initialized
	 */
	map_setpgmap((caddr_t)IOC_FLUSH_ADDR,
	    PG_V | PG_KW | PGT_OBIO | btop(OBIO_IOCDATA_ADDR));

	/* zero both data and tag */
	p = (u_long *) IOC_FLUSH_ADDR;
	while (p != ((u_long *) (IOC_FLUSH_ADDR+0x2000)))
		*p++ = 0;

	/* map in flush page for i/o cache */
	map_setpgmap((caddr_t)IOC_FLUSH_ADDR,
		PG_V | PG_KW | PGT_OBIO | btop(OBIO_IOCFLUSH_ADDR));

	/* XXX - for debugging only,  remove later */
	map_setpgmap((caddr_t)IOC_DATA_ADDR,
		PG_V | PG_KW | PGT_OBIO | btop(OBIO_IOCDATA_ADDR));
}

void
check_ioctag(addr)
	caddr_t addr;
{
	unsigned int ioc_tag;
	ioc_tag = get_ioctag((u_int)addr);
	if (ioc_tag & MODIFIED_IOC_LINE) {
		cmn_err(CE_PANIC,
		    "IOCACHE TAG IS MODIFIED? address 0x%x ioc tag 0x%x",
		    addr, ioc_tag);
		/* NOTREACHED */
	}
}

get_ioctag(addr)
unsigned int addr;
{
	return (*(unsigned long *)(IOC_TAGS_ADDR + get_pagenum(addr)*32));
}


int
get_pagenum(addr)
unsigned int addr;
{

	return ((addr&0xFE000) >> 13);
}
#endif	IOC

/*
 * Flush all user lines in VAC.
 */
void
vac_flushallctx()
{
	register int i;
	u_int map_getctx();

	ASSERT(MUTEX_HELD(&hat_mutex));

	if (ctxs[map_getctx()].c_clean)
		return;

	/*
	 * We mark them clean first, we have the hat mutex at
	 * this point so no one can allocate a context before
	 * we finish flushing them below. We can swtch to a new
	 * process which has a context and resume will mark the
	 * context of process as dirty by zeroing the clean flag.
	 */
	for (i = 1; i < NCTXS; i++)	/* skip kernel context */
		ctxs[i].c_clean = 1;

	vac_usrflush();
}

/*
 * Copy the data from the physical page represented by "frompp" to
 * that represented by "topp".
 */
void
ppcopy(frompp, topp)
	page_t *frompp;
	page_t *topp;
{
	register caddr_t from_va, to_va;
	extern void pgcopy(caddr_t, caddr_t, int);

	ASSERT(se_assert(&frompp->p_selock));
	ASSERT(se_assert(&topp->p_selock));

	from_va = ppmapin(frompp, PROT_READ, (caddr_t)-1);
	to_va   = ppmapin(topp, PROT_READ | PROT_WRITE, from_va);
	pgcopy(from_va, to_va, PAGESIZE);
	ppmapout(from_va);
	ppmapout(to_va);
}

/*
 * Kernel No-cache list allocations
 */

struct knclist {
	struct knclist	*knc_next;	/* next in a list */
	struct page	*knc_pp;	/* page list for us */
	u_long		knc_addr;	/* base kernel virtual */
	u_long		knc_size;	/* size of space (bytes) */
	struct map	*knc_map;	/* map we're using */
};

static int kncdebug = 0;
static int kncnbytes = 0;
static struct knclist *knclist;
static kmutex_t knc_lock;		/* mutex protecting knclist data */

static void
kncinit()
{
	mutex_init(&knc_lock, "knc_lock", MUTEX_DEFAULT, DEFAULT_WT);
}


caddr_t
kncalloc(u_int nbytes)
{
	extern u_long getdvmapages(int, u_long, u_long, u_int, int);
	extern void putdvmapages(u_long, int);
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
		if (kncdebug) {
			printf("kncalloc: alloc addr 0x%x size %d\n",
			    addr, nbytes);
		}
		return ((caddr_t) addr);
	}

	/*
	 * Not enough space in any knc map segment. Make a
	 * new segment big enough to cover the request, but
	 * limit our total usage of dvma space to not more
	 * than 75% of dvmasize.
	 */

	mutex_enter (&knc_lock);
	if (kncnbytes+nbytes >= mmu_ptob((dvmasize * 3) / 4)) {
		mutex_exit (&knc_lock);
		cmn_err(CE_WARN, "knalloc: iopb limit reached");
		return ((caddr_t) 0);
	}
	mutex_exit (&knc_lock);

	/*
	 * Calculate how many pages we'll need...
	 */

	npages = btopr((int) nbytes);

	/*
	 * Get some non-cached kernel virtual addresses to cover this request.
	 * *sigh* - the addrhi, addrlo are specific to this particular
	 * implementation.
	 */

	addr = getdvmapages(npages, (u_long) DVMA,
	    (u_long) &DVMA[mmu_ptob(dvmasize)], (u_int) -1, 0);
	if (addr == 0) {
		cmn_err(CE_WARN, "kncalloc: out of dvma pages");
		return ((caddr_t) 0);
	}

	/*
	 * ..and get the actual pages.
	 */

	pp = page_create(&kvp, (u_int)addr, (u_int)mmu_ptob(npages),
	    PG_WAIT | PG_EXCL);
	if (pp == NULL) {
		cmn_err(CE_WARN, "kncalloc: no pages");
		putdvmapages(addr, npages);
		return ((caddr_t) 0);
	}

	/*
	 * Figure out how big the resource should be.
	 *
	 * The current allocation will take one entry. Given the
	 * space we'll have left after the first allocation,
	 * and assuming that each call to kncalloc is for an
	 * average of 32 bytes (which is a bit low), we can
	 * calculate the optimum number of pieces this map
	 * should be.
	 */

	nparts =  ((mmu_ptob(npages) - nbytes) >> 5);

	/*
	 * Allocate the knc structure
	 */

	kp = (struct knclist *) kmem_zalloc(sizeof (*kp), KM_SLEEP);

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

	if (kncdebug) {
		printf("kncalloc: new seg addr=%x npages %d\n", addr, npages);
	}


	/*
	 * Now establish the mappings to the addresses we've made...
	 */

	do {
		auto struct pte fpte;

		mutex_enter(&hat_mutex);
		sunm_mempte(pp, PROT_ALL & ~PROT_USER, &fpte);
		fpte.pg_nc = 1;
		mmu_setpte((caddr_t)pp->p_offset, fpte);
		mutex_exit(&hat_mutex);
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
			if (kncdebug) {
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
 * Allocate from the system, aligned on a specific boundary.
 *
 * It is assumed that alignment, if non-zero, is a simple power of two.
 *
 * It is also assumed that the power of two alignment is
 * less than or equal to the system's pagesize.
 */

static int kcadebug = 0;
static int kcused, kctotasked, kctotused, kncused, knctotasked, knctotused;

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
 * DVMA pages are stored in a resource map as page numbers in the range
 * 1..dvmasize (inclusive).
 *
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
	u_int	runouts;
	u_int	sleeps;
	u_int	align;
	u_int	unalign;
} dvmastats;

u_long
getdvmapages(int npages, u_long addrlo, u_long addrhi, u_int align,
	int cansleep)
{
	u_long addr, ahi, alo;

	/*
	 * Convert lo && hi addresses into 1-based page offsets suitable
	 * for comparisons to entries managed by dvmamap. Note that the
	 * ahi will be the non-inclusive upper limit while the passed
	 * addrhi was the inclusive upper limit.
	 */

	if (addrlo < (u_long) DVMA)
		alo = 1;
	else
		alo = mmu_btop(addrlo - (u_long) DVMA) + 1;

	ahi = mmu_btop((addrhi - (u_long) DVMA) + (u_long) 1) + 1;

	/*
	 * Okay. Now try and allocate the space.
	 *
	 * If we have alo > 1 or ahi <= dvmasize,
	 * then we have a 'constrained' allocation
	 * and we have to search dvmamap for a piece
	 * that fits our constraints.
	 *
	 * Furthermore, if we have a specified favorite
	 * alignment, we also search for a piece to fit
	 * that favorite alignment.
	 */

	if (alo > 1 || ahi <= dvmasize || align != (u_int) -1) {
		register struct map *mp;
		register u_int mask;

		if (align != (u_int) -1) {
			align = mmu_btop(align);
			mask = mmu_btop(shm_alignment) - 1;
		}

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
				if (align != (u_int) -1) {
					u_long oaddr = addr;
					addr -= 1;
					addr = (addr & ~mask) + align;
					if (addr < oaddr - 1)
						addr += mask + 1;
					addr += 1;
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
			/*
			 * Let rmget do the rest of the work.
			 */
			addr = rmget(dvmamap, (long)npages, addr);
		} else {
			addr = 0;
		}
		if (addr == 0 && align != (u_int) -1) {
			align = (u_int) -1;
			goto again;
		}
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
		} else {
			addr = rmalloc(dvmamap, npages);
		}
	}
	if (addr) {
		addr -= 1;
		addr = mmu_ptob(addr) + (u_long) DVMA;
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

void
putdvmapages(u_long addr, int npages)
{
	addr = mmu_btop(addr - (u_long) DVMA) + 1;
	rmfree(dvmamap, (long) npages, addr);
}

int
locked_kaddr(caddr_t addr, u_int size, u_int addr_lo, u_int addr_hi)
{
	register struct knclist *kp;
	register u_long a;

	a = (u_long) addr;
	if ((a >= (u_long) E_Sysbase && a <= (u_long) E_Syslimit &&
	    (addr_lo + size) < (u_int) E_Syslimit) ||
	    (a >= (u_long) Sysbase && a <= (u_long) Syslimit &&
	    (addr_lo + size) < (u_int) Syslimit)) {
		return (1);
	}

	if ((cputype & CPU_ARCH) == SUN4_ARCH) {
		/*
		 * Onboard Ethernet page?
		 */
		if (a >= (u_long) (0-ptob(1))) {
			return (2);
		}
	}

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
#	define	INTR_STACK_SIZE	(roundup(8192+PAGESIZE, PAGESIZE))
#else
#	define	INTR_STACK_SIZE	(roundup(8192, PAGESIZE))
#endif /* REDCHECK */

void
init_intr_threads()
{
	int i;
	kthread_id_t tp;

	for (i = 0; i < NINTR_THREADS; i++)
		(void) thread_create_intr(CPU);

	/*
	 * Create clock interrupt thread.
	 * The state is initially TS_FREE.  Think of this thread on
	 * a private free list until it runs.
	 */
	tp = thread_create(NULL, INTR_STACK_SIZE, NULL, NULL, 0,
		&p0, TS_FREE, 0);
	tp->t_stk -= SA(MINFRAME);
	tp->t_flag |= T_INTR_THREAD;	/* for clock()'s tick checking */
	tp->t_cpu = CPU;
	tp->t_pri = (pri_t)(v.v_nglobpris - 1 - LOCK_LEVEL + CLOCK_LEVEL);
	tp->t_preempt = 1;
	clock_thread = tp;

	CPU->cpu_intr_stack = (caddr_t)segkp_get(segkp, INTR_STACK_SIZE,
		KPD_HASREDZONE | KPD_NO_ANON | KPD_LOCKED) +
		INTR_STACK_SIZE - SA(MINFRAME);
}

void
init_clock_thread()
{
	kthread_id_t tp;

	/*
	 * Create clock interrupt thread.
	 * The state is initially TS_FREE.  Think of this thread on
	 * a private free list until it runs.
	 */
	tp = thread_create(NULL, INTR_STACK_SIZE, NULL, NULL, 0,
		&p0, TS_FREE, 0);
	tp->t_stk -= SA(MINFRAME);
	tp->t_flag |= T_INTR_THREAD;	/* for clock()'s tick checking */
	tp->t_cpu = CPU;
	tp->t_pri = v.v_nglobpris - 1 - LOCK_LEVEL + CLOCK_LEVEL;
	clock_thread = tp;
}

static void
setup_kvpm()
{
	struct pte tpte;
	u_int va;
	int i = 0;
	u_int pages = 0;
	int lastpfnum = -1;

	for (va = KERNELBASE; va < (u_int)econtig; va += PAGESIZE) {
		mmu_getpte((caddr_t)va, &tpte);
		if (tpte.pg_v) {
			if (lastpfnum == -1) {
				lastpfnum = tpte.pg_pfnum;
				kvtopdata.kvtopmap[i].kvpm_vaddr = va;
				kvtopdata.kvtopmap[i].kvpm_pfnum = lastpfnum;
				pages = 1;
			} else if (lastpfnum+1 == tpte.pg_pfnum) {
				lastpfnum = tpte.pg_pfnum;
				pages++;
			} else {
				kvtopdata.kvtopmap[i].kvpm_len = pages;
				lastpfnum = tpte.pg_pfnum;
				pages = 1;
				i++;
				if (i > NKVTOPENTS) {
					cmn_err(CE_WARN, "out of kvtopents\n");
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
			if (i > NKVTOPENTS) {
				cmn_err(CE_WARN, "out of kvtopents\n");
				break;
			}
		}
	}

	if (pages)
		kvtopdata.kvtopmap[i].kvpm_len = pages;

	kvtopdata.pagesize = MMU_PAGESIZE;

	mmu_getpte((caddr_t)&kvtopdata, &tpte);
	msgbuf.msg_map = (tpte.pg_pfnum << MMU_PAGESHIFT) |
		((u_int)(&kvtopdata) & MMU_PAGEOFFSET);
}

/*
 * Called from dumpsys() to ensure the kvtopdata is in the dump
 *
 * XXX	Not entirely convinced we need to do this specially ..
 */
void
dump_kvtopdata(void)
{
	caddr_t		i, j;
	struct pte	tpte;

	i = (caddr_t)(((u_int)&kvtopdata) & MMU_PAGEMASK);
	for (j = (caddr_t)&kvtopdata + sizeof (kvtopdata); i < j;
	    i += MMU_PAGESIZE) {
		mmu_getpte(i, &tpte);
		dump_addpage(tpte.pg_pfnum);
	}
}

/*
 * A quick way to generate a cache consistent address
 * to map in a page for sun4 type machines.
 *
 * The 4/110  uses this even though it doesn't need to pick
 * vac consistent addresses.  Thus the constants for this piece
 * of code instead of using vac_size and vac_mask which
 * have a mainingful values for all sun4s except the 4/110.
 *
 * users: ppcopy, pagecopy, pagezero, /proc, dev/mem
 *
 * VACSZBY	- size of vac in bytes
 * VACSZPG	- size of vac in pages
 * VACMASK	- page offset in cache
 * NSETS 	- number of multiple pages that are can be mapped
 *			consistently, must be a power of two
 * The PPMAP area is 256 k in size so it allows two sets.
 */
#define	VACSZBY		0x20000
#define	VACSZPG		(VACSZBY/PAGESIZE)
#define	VACMASK		((VACSZBY-1) & MMU_PAGEMASK)
#define	VACSHIFT	17
#define	NSETS		2

static caddr_t	ppmap_vaddrs[VACSZPG][NSETS];
static int	ppmap_last = 0;

static void
ppmapinit()
{
	register int align, nset;
	register caddr_t va;

	va = (caddr_t)PPMAPBASE;
	for (align = 0; align < VACSZPG; align++) {
		for (nset = 0; nset < NSETS; nset++) {
			ppmap_vaddrs[align][nset] =
				va + nset * VACSZBY;
		}
		va += MMU_PAGESIZE;
	}
}

/*
 * Allocate a cache consistent virtual address to map a page, pp,
 * with protection, vprot; and map it in the MMU, using the most
 * efficient means possible. The argument avoid is a virtual address
 * hint which when masked yields an offset into a virtual cache
 * that should be avoided when allocating an address to map in a
 * page.  An avoid arg of -1 means you don't care, for instance pagezero.
 *
 * machine dependent, depends on virtual address space layout,
 * understands that all kernel addresses have bit 31 set.
 */
caddr_t
ppmapin(pp, vprot, avoid)
	register struct page *pp;
	register u_int vprot;
	register caddr_t avoid;
{
	register int align, av_align, nset;
	register caddr_t va = NULL;
	union {
		struct pte u_pte;
		int u_ipte;
	} pte;
	u_long a;

	mutex_enter(&hat_mutex);
	if (pp->p_mapping && vac) {
		/*
		 * Find an unused cache consistent slot to map the page in.
		 */
		align = pp->p_mapping->hme_impl & vac_mask >> MMU_PAGESHIFT;
		for (nset = 0; nset < NSETS; nset++) {
			if ((int)ppmap_vaddrs[align][nset] < 0) {
				va = ppmap_vaddrs[align][nset];
				break;
			}
		}
	} else {
		/*
		 * The page has no mappings, common COW case.
		 * Avoid using a mapping that collides with
		 * the avoid address parameter in the cache.
		 * We can pick any alignment except the one we are
		 * supposed to avoid, if the first pick isn't
		 * avaliable we try others.
		 */
		align = ppmap_last++;
		if (ppmap_last >= VACSZPG)
			ppmap_last = 0;

		if (avoid != (caddr_t)-1) {
			av_align = ((u_int)avoid & vac_mask) >> MMU_PAGESHIFT;
			if (align == av_align) {
				if (++align >= VACSZPG)
					align = 0;
			}
		}

		do {
			for (nset = 0; nset < NSETS; nset++) {
				if ((int)ppmap_vaddrs[align][nset] < 0) {
					va = ppmap_vaddrs[align][nset];
					break;
				}
			}
			if (va)
				break;
			/*
			 * first pick didn't succeed, try another
			 */
			if (++align >= VACSZPG)
				align = 0;
		} while (align != ppmap_last);
	}

	if (va == NULL) {
		/*
		 * No free slots; get a random one from kernelmap.
		 */
		mutex_exit(&hat_mutex);

		a = rmalloc_wait(kernelmap, (long)CLSIZE);
		va = kmxtob(a);

		mutex_enter(&hat_mutex);
		sunm_mempte(pp, vprot, &pte.u_pte);
		sunm_pteload(&kas, va, pp, pte.u_pte,
			PTELD_LOCK | PTELD_NOSYNC);
	} else if (!pp->p_mapping) {
		/*
		 * page had no mappings, short circuit everything.
		 */
		ppmap_vaddrs[align][nset] = (caddr_t)1;
		pte.u_ipte = 0;
		pte.u_pte.pg_prot = sunm_vtop_prot(vprot);
		pte.u_ipte |= (PG_V | PGT_OBMEM | page_pptonum(pp));
		mmu_setpte(va, pte.u_pte);
	} else {
		/*
		 * Page had mappings, use the hat layer.
		 */
		ppmap_vaddrs[align][nset] = (caddr_t)2;
		sunm_mempte(pp, vprot, &pte.u_pte);
		sunm_pteload(&kas, va, pp, pte.u_pte,
			PTELD_LOCK | PTELD_NOSYNC);
	}
	mutex_exit(&hat_mutex);
	return ((caddr_t)va);
}

void
ppmapout(va)
	register caddr_t va;
{
	register int align, nset;

	if (va > Sysbase) {
		/*
		 * Space came from kernelmap, flush the page and
		 * return the space.
		 */
		mutex_enter(&hat_mutex);
		sunm_unload(&kas, va, PAGESIZE);
		mutex_exit(&hat_mutex);
		rmfree(kernelmap, (size_t)CLSIZE, (ulong_t)btokmx(va));
	} else {
		/*
		 * Space came from ppmap_vaddrs[], give it back.
		 */
		align = ((u_int)va & VACMASK) >> MMU_PAGESHIFT;

		nset = ((int)va & ((NSETS - 1) << VACSHIFT)) >> VACSHIFT;

		mutex_enter(&hat_mutex);
		if (ppmap_vaddrs[align][nset] == (caddr_t)1) {
			vac_pageflush(va);
			mmu_setpte(va, mmu_pteinvalid);
		} else if (ppmap_vaddrs[align][nset] == (caddr_t)2) {
			sunm_unload(&kas, va, PAGESIZE);
		} else
			panic("ppmapout");

		ppmap_vaddrs[align][nset] = va;
		mutex_exit(&hat_mutex);
	}
}

/*
 * set_last_idle_cpu is non-empty only for sun4m/MP
 */
void
set_last_idle_cpu()
{
}

/*
 * XXX These probably ought to live somewhere else
 * XXX They are called from mem.c
 */

/*
 * Convert page frame number to an OBMEM page frame number
 * (i.e. put in the type bits)
 */
int
impl_obmem_pfnum(int pf)
{
	return (PGT_OBMEM | pf);
}

/*
 * A run-time interface to the MAKE_PFNUM macro.
 */
impl_make_pfnum(struct pte *pte)
{
	return (MAKE_PFNUM(pte));
}
