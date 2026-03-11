/*
 * Copyright (c) 1989-1992, Sun Microsystems, Inc.
 */

#ident	"@(#)cgsix.c	1.45	92/10/14 SMI"	/* SunOS-4.1 1.25	*/
#pragma	weak	setintrenable

#ifndef	NWIN
#define	NWIN	1		/* Without this there's no SunView or OW */
#endif				/* NWIN */

#ifndef	NCG6
#define	NCG6	10		/* $@!# SVr4 no longer lets you count devs. */
#endif

/*
 * TODO:
 *
 *	allow unlimited fb's (probably by re-allocating cg6_softc[])
 *	change mutex's to rw-locks, be more thorough.
 */


/*
 * Cgsix theory of operation:
 *
 * Most cg6 operations are done by mapping the cg6 components into
 * user process memory.  User processes that share mappings (typically
 * pixrect programs) must cooperate among themselves to prevent damaging
 * the state of the cg6.  User processes may also acquire private
 * mappings (MAP_PRIVATE flag to mmap(2)), in which case the cg6 segment
 * driver will preserve device state for each mapping.
 *
 * Note that the segment driver may go away in the future.
 *
 * cg6_mmap interprets the device offset as follows:
 *
 *	CG6_VBASE	0x70000000
 *	CG6_VADDR_FBC	0x70000000	fbc mapping
 *	CG6_VADDR_TEC	0x70001000	tec mapping
 *	CG6_VADDR_CMAP	0x70002000	colormap dacs
 *	CG6_VADDR_FHC	0x70004000	fhc mapping
 *	CG6_VADDR_THC	0x70005000	thc mapping
 *	CG6_VADDR_ROM	0x70006000	eprom mapping
 *	CG6_VADDR_COLOR	0x70016000	framebuffer mapping
 *	CG6_VADDR_DHC	0x78000000	dac hardware
 *	CG6_VADDR_ALT	0x78002000	alternate registers (?)
 *	CG6_VADDR_UART	0x78004000	uart, if any
 *	CG6_VADDR_VRT	0x78006000	vertical retrace counter page
 *
 * The lengths of these mappings should be:
 *
 *	CG6_CMAP_SZ	0x2000
 *	CG6_FBCTEC_SZ	0x2000
 *	CG6_FHCTHC_SZ	0x2000
 *	CG6_ROM_SZ	0x10000
 *	CG6_FB_SZ	0x100000
 *	CG6_DHC_SZ	0x2000
 *	CG6_ALT_SZ	0x2000
 *
 * Mappings to the fbc and tec registers may be MAP_PRIVATE, in which case
 * the segment driver keeps a per-context copy of the fbc and tec
 * registers in local memory.  Only one context at a time may have valid
 * mappings.  If a process tries to access the registers through an
 * invalid mapping, the segment driver in invoked to swap register state
 * and validate the mappings.
 *
 * In the case of the buggy LSC revision 2. chip, the framebuffer mapping
 * is also considered part of a context.  This is to ensure that the
 * registers are idle before the framebuffer is touched.
 *
 * Mappings to FBC, TEC and framebuffer may be made seperately, in which
 * case the driver uses heuristics to bind seperate mappings into a single
 * context.  These heuristics may break down if mappings are done in a
 * funny order or in a multi-threaded environment, so seperate mappings
 * are not recommended.
 *
 *
 * The cg6 driver also provides a "lockpage" mechanism.  A requesting
 * process uses the GRABPAGEALLOC ioctl to create a lock page.  The ioctl
 * returns a device offset unique to that lock page.  Any process may then
 * map that offset twice in order to get lock and unlock mappings.  When a
 * process writes a '1' to its lock mapping, it acquires a lock and no
 * other process may access the lock page -- if they try they will get a
 * page fault and go to sleep.  When the locking process writes a '0' to
 * the unlock mapping, the segment driver wakes up any sleeping
 * process(es).
 *
 *
 * Finally, processes have the option of mapping the "vertical retrace
 * page".  This is a page in shared memory containing a 32-bit integer
 * that is incremented each time a vertical retrace interrupt occurs.  It
 * is used so that programs may synchronize themselves with vertical
 * retrace.
 */

/*
 * SBus accelerated 8 bit color frame buffer driver
 */


#include <sys/debug.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/buf.h>
#include <sys/errno.h>
#include <sys/systm.h>
#include <sys/conf.h>

#ifdef	COMMENT
#include <sys/autoconf.h>
#endif	/* COMMENT */

#include <sys/file.h>
#include <sys/uio.h>
#include <sys/ioctl.h>
#include <sys/map.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/vmmac.h>
#include <sys/mman.h>
#include <sys/cred.h>
#include <sys/open.h>
#include <sys/stat.h>

#include <sys/fbio.h>

#include <sys/cg6reg.h>
#include <sys/p4reg.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>
#include <sys/vnode.h>
#include <vm/as.h>
#include <vm/hat.h>

#include <sys/pixrect.h>
#include <sys/pr_impl_util.h>
#include <sys/pr_planegroups.h>
#include <sys/pr_util.h>
#include <sys/memvar.h>
#include <sys/cg3var.h>		/* for CG3_MMAP_OFFSET */
#include <sys/cg6var.h>

#include <vm/as.h>
#include <vm/seg.h>
#include <vm/devpage.h>

#include <sys/kmem.h>
#include <sys/conf.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impldefs.h>
#include <sys/fs/snode.h>

#include <sys/seg_drv.h>

/* configuration options */

#ifndef OLDDEVSW
#define	OLDDEVSW 0
#endif	/* OLDDEVSW */

#ifndef NOHWINIT
#define	NOHWINIT 0
#endif	/* NOHWINIT */

#ifndef LOCKPAGES
#define	LOCKPAGES 1
#endif	/* LOCKPAGES */

#if NOHWINIT
int	cg6_hwinit = 1;

#endif	/* NOHWINIT */

#define CG6DEBUG 0
#if CG6DEBUG >= 1
#define	ASSERT2(e) \
	{\
	    if (!(e)) \
		cmn_err(CE_NOTE, \
		"cgsix: assertion failed \"%s\", line %d\n", #e, __LINE__); }
#else
#define	ASSERT2(e)		/* nothing */
#endif

#if CG6DEBUG >= 2
int	cg6_debug = 0;

#define	DEBUGF(level, args) \
		{ if (cg6_debug >= (level)) cmn_err args; }
#define	DUMP_SEGS(level, s, c) \
		{ if (cg6_debug >= (level)) dump_segs(s, c); }
#else
#define	DEBUGF(level, args)	/* nothing */
#define	DUMP_SEGS(level, s, c)	/* nothing */
#endif

#if OLDDEVSW
#define	cg6_open	cgsixopen
#define	cg6_close	cgsixclose
#define	cg6_mmap	cgsixmmap
#define	cg6_ioctl	cgsixioctl
#endif	/* OLDDEVSW */

/* memory-leak testing */

#if CG6DEBUG
STATIC int total_memory = 0;



/* mutex testing */


STATIC int last_enter;
STATIC int last_exit;

my_mutex_enter(mp, line)
	kmutex_t *mp;
	int    line;
{
	DEBUGF(5, (CE_CONT, "entering mutex %x at %d\n", mp, line));

	if (MUTEX_HELD(mp) && mutex_owned(mp))
	cmn_err(CE_WARN,
		"cgsix: mutex %x already held at %d, last entered at %d\n",
		mp, line, last_enter);
	else
	mutex_enter(mp);
	last_enter = line;
}

my_mutex_exit(mp, line)
	kmutex_t *mp;
	int    line;
{
	DEBUGF(5, (CE_CONT, "exiting mutex %x at %d\n", mp, line));
	if (MUTEX_HELD(mp))
	    mutex_exit(mp);
	else
	    cmn_err(CE_WARN,
		"cgsix: mutex %x not held at %d, last exited at %d\n",
		mp, line, last_exit);
	last_exit = line;
}

#define	mutex_enter(mp)	my_mutex_enter(mp, __LINE__)
#define	mutex_exit(mp)	my_mutex_exit(mp, __LINE__)
#endif	/* CG6DEBUG */


#define	getprop(devi, name, def)	\
		ddi_getprop(DDI_DEV_T_ANY, (devi), \
		DDI_PROP_DONTPASS, (name), (def))

/* config info */

static int	cg6_open(dev_t *, int, int, cred_t *);
static int	cg6_close(dev_t, int, int, cred_t *);
static int	cg6_ioctl(dev_t, int, int, int, cred_t *, int *);
static int	cg6_mmap(dev_t, off_t, int);
static int	cg6_segmap(dev_t, off_t,
			struct as *, caddr_t *, off_t, u_int,
			u_int, u_int, cred_t *);


STATIC struct cb_ops cg6_cb_ops = {
	cg6_open,		/* open */
	cg6_close,		/* close */
	nodev,			/* strategy */
	nodev,			/* print */
	nodev,			/* dump */
	nodev,			/* read */
	nodev,			/* write */
	cg6_ioctl,		/* ioctl */
	nodev,			/* devmap */
	cg6_mmap,		/* mmap */
	cg6_segmap,		/* segmap */
	nochpoll,		/* poll */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
	D_NEW | D_MTSAFE	/* Driver compatibility flag */
};

static int
cg6_info(dev_info_t * dip, ddi_info_cmd_t infocmd, void *arg, void **result);
static int cg6_identify(dev_info_t *);
static int cg6_attach(dev_info_t *, ddi_attach_cmd_t);
static int cg6_detach(dev_info_t *);
static int cg6_probe(dev_info_t *);

struct dev_ops cgsix_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	cg6_info,		/* info */
	cg6_identify,		/* identify */
	cg6_probe,		/* probe */
	cg6_attach,		/* attach */
	nodev,			/* detach */
	nodev,			/* reset */
	&cg6_cb_ops,		/* driver operations */
	(struct bus_ops *) 0	/* bus operations */
};

/* how much to map */
#define	CG6MAPSIZE	MMAPSIZE(0)

/* maximum the prom can map */
#define	MAX_PROM_MAP	0x180000

/* vertical retrace counter page */

#ifndef	CG6_VRT_SZ
#define	CG6_VRT_SZ	8192
#endif

/*
 * Per-context info:
 *	many registers in the tec and fbc do
 *	not need to be saved/restored.
 */
struct cg6_cntxt {
	struct cg6_cntxt *link;	/* must be first */
	struct segcg6_data *seg_list;	/* segments in this context */
	int    pid;
	int    flag;
	struct {
	    u_int   mv;
	    u_int   clip;
	    u_int   vdc;
	    u_int   data[64][2];
	}    tec;
	struct {
	    u_int   status;
	    u_int   clipcheck;
	    struct l_fbc_misc misc;
	    u_int   x0, y0, x1, y1, x2, y2, x3, y3;
	    u_int   rasteroffx, rasteroffy;
	    u_int   autoincx, autoincy;
	    u_int   clipminx, clipminy, clipmaxx, clipmaxy;
	    u_int   fcolor, bcolor;
	    struct l_fbc_rasterop rasterop;
	    u_int   planemask, pixelmask;
	    union l_fbc_pattalign pattalign;
	    u_int   pattern0, pattern1, pattern2, pattern3, pattern4, pattern5,
		pattern6, pattern7;
	}    fbc;
};

/* per-unit data */
struct cg6_softc {

#if NWIN > 0
	Pixrect pr;			/* kernel pixrect */
	struct mprp_data prd;	/* pixrect private data */
#define	_w		pr.pr_size.x
#define	_h		pr.pr_size.y
#define	_fb		prd.mpr.md_image
#define	_linebytes	prd.mpr.md_linebytes
#else	/* NWIN > 0 */
	int    _w, _h;		/* resolution */
	MPR_T  *_fb;		/* frame buffer address */
#endif	/* NWIN > 0 */
	int    size;		/* total size of frame buffer */
	int    dummysize;	/* total size of overlay plane */
	u_long *p4reg;		/* we're a P4 */
	kmutex_t interlock;	/* interrupt locking */
	off_t   addr_rom;	/* varies between p4 & sbus */
	caddr_t fbctec;		/* fbc&tec kernel map addr. */
	caddr_t cmap;		/* colormap kernel map addr. */
	caddr_t fhcthc;		/* fhc&thc kernel map addr. */
	caddr_t rom;		/* rom kernel map addr. */
	caddr_t dhc;		/* dac hardware */
	caddr_t alt;		/* alt registers */
	caddr_t uart;		/* uart registers */
	u_int   fbpfnum;	/* pfn of fb for mmap() */

	struct softcur {
	    short   enable;		/* cursor enable */
	    short   pad1;
	    struct fbcurpos pos;	/* cursor position */
	    struct fbcurpos hot;	/* cursor hot spot */
	    struct fbcurpos size;	/* cursor bitmap size */
	    u_long  image[32];	/* cursor image bitmap */
	    u_long  mask[32];	/* cursor mask bitmap */
	}    cur;

	union {			/* shadow overlay color map */
	    u_long  omap_long[2];	/* cheating here to save space */
	    u_char  omap_char[3][2];
	}    omap_image;
#define	omap_rgb	omap_image.omap_char[0]
	u_short omap_update;	/* overlay colormap update flag */

	u_short cmap_index;	/* colormap update index */
	u_short cmap_count;	/* colormap update count */
	union {			/* shadow color map */
	    u_long  cmap_long[CG6_CMAP_ENTRIES * 3 / sizeof (u_long)];
	    u_char  cmap_char[3][CG6_CMAP_ENTRIES];
	}    cmap_image;
#define	cmap_rgb	cmap_image.cmap_char[0]

#define	CG6VRTIOCTL	1	/* FBIOVERTICAL in effect */
#define	CG6VRTCTR	2	/* OWGX vertical retrace counter */
	unsigned long fbmappable;	/* bytes mappable */
	int    *vrtpage;	/* pointer to VRT page */
	int    vrtmaps;		/* number of VRT page maps */
	int    vrtflag;		/* vrt interrupt flag */
	struct cg6_info cg6info;	/* info about this cg6 */
	struct mon_info moninfo;	/* info about this monitor */
	struct cg6_cntxt *curcntxt;	/* context switching */
	struct cg6_cntxt shared_ctx;	/* shared context */
	int    chiprev;			/* fbc chip revision # */
	int    emulation;		/* emulation type, normally cgsix */
	dev_info_t *devi;		/* back pointer */
	ddi_iblock_cookie_t iblock_cookie;	/* block interrupts */
	int    busy;		/* unit is open */
	kmutex_t mutex;		/* mutex locking */
	kcondvar_t vrtsleep;	/* for sleeping */
	int    mapped_by_prom;	/* $#!@ SVr4 */
	int    mapped_by_driver;
};

/* boardrev bits */
#define	BRDRV_SETRES	0x01	/* board supports set resolution */
#define	BRDRV_TYPE	0x78	/* board type: */
#define	BRDRV_GX	0x00
#define	BRDRV_LSC	0x08
#define	BRDRV_DUPLO	0x10
#define	BRDRV_LEGOHR	0x18
#define	BRDRV_QAUDRO	0x20
#define	BRDRV_HIRES	0x80	/* hires dacs (junior vs. senior) */

STATIC int ncg6 = 0;		/* maximum instance no. of any attached cgsix */

#ifdef	COMMENT
STATIC int unit = 0;

#endif				/* COMMENT */
STATIC struct cg6_softc *cg6_softc[NCG6];
STATIC kmutex_t *cg6_mutex = NULL;	/* driver-wide mutex */
STATIC u_int pagesize, pagemask, pageoffset;
STATIC caddr_t trashpage = NULL;	/* for trashing unwanted writes */

/* default structure for FBIOGATTR ioctl */
STATIC struct fbgattr cg6_attr = {
/*	real_type	 owner */
	FBTYPE_SUNFAST_COLOR, 0,
/* fbtype: type		 h  w  depth    cms  size */
	{FBTYPE_SUNFAST_COLOR, 0, 0, CG6_DEPTH, CG6_CMAP_ENTRIES, 0},
/* fbsattr: flags emu_type    dev_specific */
	{0, FBTYPE_SUN4COLOR, {0}},
/*	emu_types */
	{FBTYPE_SUNFAST_COLOR, FBTYPE_SUN3COLOR, FBTYPE_SUN4COLOR, -1}
};


/*
 * handy macros
 */

#define	getsoftc(unit)	(cg6_softc[unit])

#define	btob(n)			ctob(btoc(n))	/* TODO, change this? */

#define	BZERO(d, c)		bzero((caddr_t) (d), (u_int) (c))
#define	CG6BCOPY(s, d, c)	COPY(bcopy, (s), (d), (c))

#if NWIN > 0
#define	COPY(f, s, d, c)	(f((caddr_t) (s), (caddr_t) (d), (u_int) (c)))
#define	COPYIN(s, d, c)		COPY(copyinfun, (s), (d), (c))
#define	COPYOUT(s, d, c)	COPY(copyoutfun, (s), (d), (c))
#else
#define	COPYIN		copyin
#define	COPYOUT		copyout
#endif

#define	CG6_FBC_WAIT	500000	/* .5 seconds */


/* enable/disable interrupt */
#define	TEC_EN_VBLANK_IRQ	0x20
#define	TEC_HCMISC_IRQBIT	0x10

/* convert softc to data pointers */

#define	S_FBC(softc)	((struct fbc *)(softc)->fbctec)
#define	S_TEC(softc)	((struct tec *)((softc)->fbctec + CG6_TEC_POFF))
#define	S_FHC(softc)	((u_int *)(softc)->fhcthc)
#define	S_THC(softc)	((struct thc *)((softc)->fhcthc + CG6_TEC_POFF))
#define	S_CMAP(softc)	((struct cg6_cmap *)(softc)->cmap)


/* position value to use to disable HW cursor */
#define	CG6_CURSOR_OFFPOS	(0xffe0ffe0)

#define	cg6_set_video(softc, on)	thc_set_video(S_THC(softc), (on))
#define	cg6_get_video(softc)		thc_get_video(S_THC(softc))

#define	cg6_int_enable(softc) \
	{\
	    thc_int_enable(S_THC(softc)); \
	    if ((softc)->p4reg) \
		setintrenable(1); }

#define	cg6_int_disable_intr(softc) \
	{\
	    if ((softc)->p4reg) \
		setintrenable(0); \
	    thc_int_disable(S_THC(softc)); }

#define	cg6_int_disable(softc) \
	{\
	    mutex_enter(&(softc)->interlock); \
	    cg6_int_disable_intr(softc);    \
	    mutex_exit(&(softc)->interlock); }

#define	cg6_int_pending(softc)		thc_int_pending(S_THC(softc))

/* check if color map update is pending */
#define	cg6_update_pending(softc) \
	((softc)->cmap_count || (softc)->omap_update)

/*
 * forward references
 */
static u_int cg6_poll(caddr_t intr_arg);
static u_int cg6_intr(caddr_t intr_arg);
static void cg6_reset_cmap();
static void cg6_update_cmap();
static void cg6_cmap_bcopy();
static caddr_t cg6_getpages(int n, int flag);
static void cg6_freepages(void *ptr, int size);
static int segcg6_create();
static struct segcg6_data *cg6_sdp_alloc();

#if NWIN > 0
/*
 * SunWindows specific stuff
 */
static  cg6_rop(), cg6_putcolormap();

/* kernel pixrect ops vector */
STATIC struct pixrectops cg6_pr_ops = {
	cg6_rop,
	cg6_putcolormap,
	mem_putattributes
};

/* Loadable Driver stuff */

#ifndef BUILD_STATIC
#include <sys/modctl.h>

extern struct mod_ops mod_driverops;

static char _depends_on[] = "misc/seg_drv";

STATIC struct modldrv modldrv = {
	&mod_driverops,		/* Type of module.  This one is a driver */
	"cgsix driver v1.32",	/* Name of the module. */
	&cgsix_ops,		/* driver ops */
};

STATIC struct modlinkage modlinkage = {
	MODREV_1, (void *) &modldrv, NULL
};


int
_init(void)
{
	register int e;

	/*
	* TODO: move data initialization to first attach.
	*/

	DEBUGF(1, (CE_CONT, "cgsix: compiled %s, %s\n", __TIME__, __DATE__));

	if (cg6_mutex == NULL) {
	    cg6_mutex = (kmutex_t *) kmem_alloc(sizeof (kmutex_t), KM_SLEEP);
	    mutex_init(cg6_mutex, "cgsix_drv", MUTEX_DEFAULT, NULL);
	} else
	    DEBUGF(0, (CE_CONT,
			"cgsix: that's odd, cg6_mutex is already set\n"));

	e = mod_install(&modlinkage);

	if (e) {
	    DEBUGF(1, (CE_CONT, "destroy cg6_mutex\n"));
	    mutex_destroy(cg6_mutex);
	    kmem_free((caddr_t) cg6_mutex, sizeof (kmutex_t));
	    DEBUGF(1, (CE_CONT, "done\n"));
	}
	DEBUGF(1, (CE_CONT, "cgsix: _init done rtn=%d\n", e));
	return (e);
}

int
_fini(void)
{

#ifdef	notdef
	register int unit;
	register struct cg6_softc **softcp;

#else	/* notdef */
	register int e;

#endif	/* notdef */

	DEBUGF(1, (CE_CONT, "cgsix: _fini, mem used=%d\n", total_memory));

	ASSERT2(cg6_mutex != NULL);

#ifdef	notdef

	/*
	* TODO: Coordination to be provided by system framework.
	*/
	mutex_enter(cg6_mutex);

	/* veto if any unit is open or mmap'ed */
	for (unit = 0, softcp = cg6_softc; unit < ncg6; unit++, softcp++)
	if (*softcp != NULL) {
	    DEBUGF(3, (CE_CONT, "unload: test unit %d, softc=%x, busy=%d\n",
		    unit, (*softcp), (*softcp)->busy));
	    DEBUGF(3, (CE_CONT, "  link=%x, seg_list=%x, #vrt maps=%d\n",
		    (*softcp)->shared_ctx.link,
		    (*softcp)->shared_ctx.seg_list, (*softcp)->vrtmaps));
	    if ((*softcp)->busy ||
		(*softcp)->shared_ctx.link != NULL ||
		(*softcp)->shared_ctx.seg_list != NULL ||
		(*softcp)->vrtmaps != 0) {
		cmn_err(CE_NOTE, "cgsix: cannot detach, unit %d busy\n", unit);
		mutex_exit(cg6_mutex);
		return (EBUSY);
	    }
	}

	/*
	* ok, unload everything.  Note: can't become un-busy without calling
	* cg6_open, which is locked out
	*/

	for (unit = 0, softcp = cg6_softc; unit < ncg6; ++unit, ++softcp)
	if (*softcp != NULL)
	    cg6_detach((*softcp)->devi);

#if LOCKPAGES
	free_all_lockpages();
#endif				/* LOCKPAGES */

	mutex_exit(cg6_mutex);

#else	/* notdef */
	if ((e = mod_remove(&modlinkage)) != 0)
	    return (e);

	/*
	* TODO: Move the rest of this to last detach
	*/
#endif	/* notdef */

	mutex_destroy(cg6_mutex);
	kmem_free(cg6_mutex, sizeof (*cg6_mutex));
	DEBUGF(1, (CE_CONT, "  _fini done, mem used=%d\n", total_memory));
	return (0);
}

int
_info(struct modinfo * modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

#endif				/* BUILD_STATIC */

/* TODO cursor turd avoidance -- there must be a better way to do this */

STATIC  cg6_rop_wait = 50;	/* milliseconds */

static
cg6_rop(dpr, dx, dy, dw, dh, op, spr, sx, sy)
	Pixrect *dpr;
	int    dx, dy, dw, dh, op;
	Pixrect *spr;
	int    sx, sy;
{
	Pixrect mpr;
	int    unit;

	if (spr && spr->pr_ops == &cg6_pr_ops) {
	    unit = mpr_d(spr)->md_primary;
	    mpr = *spr;
	    mpr.pr_ops = &mem_ops;
	    spr = &mpr;
	} else
	    unit = mpr_d(dpr)->md_primary;

	if (cg6_rop_wait) {
	    register u_int *statp = &S_FBC(getsoftc(unit))->l_fbc_status;
	    CDELAY(!(*statp & L_FBC_BUSY), cg6_rop_wait << 10);
	}
	return (mem_rop(dpr, dx, dy, dw, dh, op, spr, sx, sy));
}

/* TODO can I share code with ioctl? */
/* TODO vestigial overlay stuff */
static
cg6_putcolormap(pr, index, count, red, green, blue)
	Pixrect *pr;
	int    index, count;
	unsigned char *red, *green, *blue;
{
	register struct cg6_softc *softc = getsoftc(mpr_d(pr)->md_primary);
	register u_int rindex = (u_int) index;
	register u_int rcount = (u_int) count;
	register u_char *map;
	register u_int entries;

	DEBUGF(5, (CE_CONT, "cg6_putcolormap unit=%d index=%d count=%d\n",
	    mpr_d(pr)->md_primary, index, count));

	map = softc->cmap_rgb;
	entries = CG6_CMAP_ENTRIES;

	/* check arguments */
	if (rindex >= entries || rindex + rcount > entries)
	    return (PIX_ERR);

	if (rcount == 0)
	    return (0);

	mutex_enter(&softc->mutex);

	/* lock out updates of the hardware colormap */
	if (cg6_update_pending(softc))
	    cg6_int_disable(softc);

	map += rindex * 3;
	cg6_cmap_bcopy(red, map, rcount);
	cg6_cmap_bcopy(green, map + 1, rcount);
	cg6_cmap_bcopy(blue, map + 2, rcount);

	cg6_update_cmap(softc, rindex, rcount);

	/* enable interrupt so we can load the hardware colormap */
	cg6_int_enable(softc);
	mutex_exit(&softc->mutex);

	return (0);
}

#endif	/* NWIN > 0 */

static
cg6_identify(devi)
	dev_info_t *devi;
{
	char   *name = ddi_get_name(devi);

	if (strncmp(name, "cgsix", 5) == 0 ||
		strncmp(name, "SUNW,cgsix", 10) == 0)
	    return (DDI_IDENTIFIED);
	else
	    return (DDI_NOT_IDENTIFIED);
}

/* This function identifies p4 legos.  We really ought to comment this code
 * out on s-bus machines, but the powers-that-be want a single binary to
 * execute on all three architectures (five if they port this to sun3)
 */

static int
cg6_probe(devi)
	dev_info_t *devi;
{
	long	*fbc;
	int	error = DDI_SUCCESS;
	long	id;

	DEBUGF(1, (CE_CONT, "cg6_probe (%s) ncg6=%d unit=%d\n",
	    ddi_get_name(devi), ncg6, ddi_get_instance(devi)));

	if (ddi_dev_is_sid(devi) == DDI_SUCCESS)
	    return (DDI_PROBE_DONTCARE);

	/*
		after this, fbc will point to the first address in
		the fbc address space - the p4 register
	*/
	if (ddi_map_regs(devi, 0, (caddr_t *) & fbc, CG6_ADDR_P4REG,
		    (off_t) sizeof (long)) != 0) {
	    DEBUGF(2, (CE_CONT, "  map_regs failed, returning failure\n"));
	    return (DDI_FAILURE);
	}
	if (ddi_peekl(devi, fbc, &id) == DDI_FAILURE) {
		DEBUGF(2, (CE_CONT, "  peek failed, returning failure\n"));
		error = DDI_FAILURE;
	}
	else
	{
		DEBUGF(2, (CE_CONT, "  P4 register is %x\n", *fbc));
		if((((u_long) id >> 24) & P4_ID_MASK) == P4_ID_FASTCOLOR) {
			DEBUGF(2, (CE_CONT, "  returning success\n"));
			error = DDI_SUCCESS;
		}
		else {
			DEBUGF(2, (CE_CONT, " not a cgsix - returning failure\n"));
			error = DDI_FAILURE;
		}
	}
		
	ddi_unmap_regs(devi, 0, (caddr_t *) & fbc, CG6_ADDR_P4REG,
		(off_t) sizeof (long));
	return (error);
}

static int
cg6_attach(devi, cmd)
	dev_info_t *devi;
	ddi_attach_cmd_t cmd;
{
	register struct cg6_softc *softc;
	caddr_t reg;
	int    w, h, bytes, basepage;
	char   *tmp;
	struct mapping *mp;
	extern struct dev_info_t *top_devinfo;	/* in autoconf.c */
	char    name[16];
	int    unit = ddi_get_instance(devi);
	int    proplen;

	DEBUGF(1, (CE_CONT, "cg6_attach ncg6=%d unit=%d cmd=%d\n",
	    ncg6, unit, (int) cmd));

	if (cmd != DDI_ATTACH)
	    return (DDI_FAILURE);

	ASSERT2(cg6_mutex != NULL);
	mutex_enter(cg6_mutex);

	DEBUGF(1, (CE_CONT, "cg6_attach ncg6=%d unit=%d\n", ncg6, unit));
	if (++ncg6 > NCG6) {
	/* TODO: handle this case better by re-allocating cg6_softc */
	    cmn_err(CE_NOTE, "cgsix: too many fb's (max %d)\n", NCG6);
	    mutex_exit(cg6_mutex);
	    return (DDI_FAILURE);
	}
	pagesize = ddi_ptob(devi, 1);
	pageoffset = pagesize - 1;
	pagemask = ~pageoffset;

	/* Allocate softc struct */
	cg6_softc[unit] = softc = (struct cg6_softc *)
	kmem_zalloc((u_int) sizeof (struct cg6_softc), KM_SLEEP);

	/* link it in */
	softc->devi = devi;
	DEBUGF(1, (CE_CONT, "cg6_attach devi=0x%x unit=%d\n", devi, unit));
	ddi_set_driver_private(devi, (caddr_t) softc);

	softc->p4reg = 0;
	if (ddi_dev_is_sid(devi) != DDI_SUCCESS) {
	    if (ddi_map_regs(devi, 0, (caddr_t *) & softc->p4reg,
			(off_t) CG6_ADDR_P4REG, sizeof (*softc->p4reg)) != 0) {
		DEBUGF(2, (CE_CONT, "cg6_probe: ddi_map_regs (p4reg) FAILED\n"));
		mutex_exit(cg6_mutex);
		return (DDI_FAILURE);
	    }
	}

	/*
	* for P4, we might determine the resolution from the FBC
	* config register, but since we only built 1152x900 for that
	* board, the defaults work as well as anything else. Still, I'm
	* going to separately map in the FBC config (P4) register just
	* to make it easy for somebody to enhance this. JMP
	*/

	/* Grab properties from PROM */
	/* TODO don't really want default w, h */
	if (ddi_prop_op(DDI_DEV_T_ANY, devi, PROP_LEN_AND_VAL_ALLOC,
		DDI_PROP_DONTPASS, "emulation", (caddr_t) & tmp, &proplen) ==
		    DDI_PROP_SUCCESS) {
	    if (strcmp(tmp, "cgthree+") == 0)
		softc->emulation = FBTYPE_SUN3COLOR;
	    else if (strcmp(tmp, "cgfour+") == 0)
		softc->emulation = FBTYPE_SUN4COLOR;
	    else if (strcmp(tmp, "bwtwo+") == 0)
		softc->emulation = FBTYPE_SUN2BW;
	    else
		softc->emulation = FBTYPE_SUNFAST_COLOR;
	    kmem_free(tmp, proplen);
	} else
	    softc->emulation = FBTYPE_SUNFAST_COLOR;

	softc->_w = w = getprop(devi, "width", 1152);
	softc->_h = h = getprop(devi, "height", 900);
	bytes = getprop(devi, "linebytes", mpr_linebytes(w, 8));

#if NWIN > 0
	softc->_linebytes = bytes;
#endif	/* NWIN > 0 */

	/* Compute size of color frame buffer */
	bytes = btob(bytes * h);
	softc->size = ddi_ptob(devi, ddi_btopr(devi, bytes));

	softc->cg6info.vmsize = getprop(devi, "vmsize", 1);
	if (softc->cg6info.vmsize > 1) {
	    softc->size = ddi_ptob(devi, ddi_btopr(devi, 8 * 1024 * 1024));
	    softc->fbmappable = 8 * 1024 * 1024;
	} else
	    softc->fbmappable = 1024 * 1024;

	/* Compute size of dummy overlay/enable planes */
	softc->dummysize = btob(mpr_linebytes(w, 1) * h) * 2;

#if NWIN > 0

	/*
	* only use address property if we are console fb NOTE: if the prom has
	* already mapped the fb *and* it has mapped all of fbmappable, then we
	* don't need a new mapping
	*/
	if (reg = (caddr_t) getprop(devi, "address", 0)) {
	    softc->_fb = (MPR_T *) reg;
	    softc->mapped_by_prom = 1;
	    if (ddi_ptob(devi, ddi_btopr(devi, w * h)) <=
		getprop(devi, "fbmapped", w * h))
		    bytes = 0;
	    DEBUGF(2, (CE_CONT, "cg6 mapped by PROM\n"));
	}
#else	/* NWIN > 0 */
	bytes = 0;
#endif	/* NWIN > 0 */

	softc->cg6info.line_bytes = softc->_linebytes;
	softc->cg6info.accessible_width = getprop(devi, "awidth", 1152);
	softc->cg6info.accessible_height = (u_int)
	(softc->cg6info.vmsize * 1024 * 1024) / softc->cg6info.accessible_width;
	softc->cg6info.hdb_capable = getprop(devi, "dblbuf", 0);
	softc->cg6info.boardrev = getprop(devi, "boardrev", 0);
	softc->vrtpage = NULL;
	softc->vrtmaps = 0;
	softc->vrtflag = 0;

#ifdef DEBUG
	softc->cg6info.pad1 = CG6_VADDR_COLOR + CG6_FB_SZ;
#endif

#ifdef	COMMENT
	softc->cg6info.slot =
	((int) devi->devi_reg[0].reg_addr - SBUS_BASE) / SBUS_SIZE;
#endif	/* COMMENT */

	/*
	* get monitor attributes
	*/
	softc->moninfo.mon_type = getprop(devi, "montype", 0);
	softc->moninfo.pixfreq = getprop(devi, "pixfreq", 929405);
	softc->moninfo.hfreq = getprop(devi, "hfreq", 61795);
	softc->moninfo.vfreq = getprop(devi, "vfreq", 66);
	softc->moninfo.hfporch = getprop(devi, "hfporch", 32);
	softc->moninfo.vfporch = getprop(devi, "vfporch", 2);
	softc->moninfo.hbporch = getprop(devi, "hbporch", 192);
	softc->moninfo.vbporch = getprop(devi, "vbporch", 31);
	softc->moninfo.hsync = getprop(devi, "hsync", 128);
	softc->moninfo.vsync = getprop(devi, "vsync", 4);


	/*
	* map in the registers.  Map fbc&tec together.  Likewise for fhc&thc.
	*/
	softc->addr_rom = ddi_dev_is_sid(devi) == DDI_SUCCESS ?
	CG6_ADDR_ROM_SBUS : CG6_ADDR_ROM_P4;

	if (ddi_map_regs(devi, 0, &softc->fbctec, CG6_ADDR_FBC,
		    (off_t) CG6_FBCTEC_SZ) != 0) {
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	if (ddi_map_regs(devi, 0, &softc->cmap, CG6_ADDR_CMAP,
		    (off_t) CG6_CMAP_SZ) != 0) {
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	if (ddi_map_regs(devi, 0, &softc->fhcthc, CG6_ADDR_FHC,
		    (off_t) CG6_FHCTHC_SZ) != 0) {
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	if (ddi_map_regs(devi, 0, &softc->rom, softc->addr_rom,
		    (off_t) CG6_ROM_SZ) != 0) {
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	if (ddi_map_regs(devi, 0, &softc->dhc, CG6_ADDR_DHC,
		    (off_t) CG6_DHC_SZ) != 0) {
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	if (ddi_map_regs(devi, 0, &softc->alt, CG6_ADDR_ALT,
		    (off_t) CG6_ALT_SZ) != 0) {
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	/* TODO: uart (future) */


#if NWIN > 0
	/* map frame buffer if necessary */
	if (bytes) {
	    if (ddi_map_regs(devi, 0, (caddr_t *) & softc->_fb, CG6_ADDR_COLOR,
		    (off_t) ddi_ptob(devi, ddi_btopr(devi, w * h))) == -1) {
		mutex_exit(cg6_mutex);
		cg6_detach(devi);
		return (DDI_FAILURE);
	    }
	    softc->mapped_by_driver = 1;
	}
#endif	/* NWIN > 0 */

	softc->fbpfnum = hat_getkpfnum((caddr_t) softc->_fb);

	softc->chiprev =
	*S_FHC(softc) >> FHC_CONFIG_REV_SHIFT & FHC_CONFIG_REV_MASK;

#if NOHWINIT
	if (cg6_hwinit)
	    cg6_init(softc);
#endif	/* NOHWINIT */

	cg6_reset(softc);

	/* attach interrupt */
	if (ddi_add_intr(devi, 0, &softc->iblock_cookie, 0,
		    cg6_intr, (caddr_t) softc) != DDI_SUCCESS) {
	    DEBUGF(2, (CE_CONT,
		"cg6_attach%d add_intr failed\n", unit));
	    mutex_exit(cg6_mutex);
	    cg6_detach(devi);
	    return (DDI_FAILURE);
	}
	mutex_init(&softc->interlock, "cgsix_interlock", MUTEX_DRIVER,
	    softc->iblock_cookie);
	mutex_init(&softc->mutex, "cgsix", MUTEX_DRIVER, softc->iblock_cookie);
	cv_init(&softc->vrtsleep, "cgsix", CV_DRIVER, softc->iblock_cookie);

	/*
	* Initialize hardware colormap and software colormap images. It might
	* make sense to read the hardware colormap here.
	*/
	cg6_reset_cmap(softc->cmap_rgb, CG6_CMAP_ENTRIES);
	cg6_reset_cmap(softc->omap_rgb, 2);
	cg6_update_cmap(softc, (u_int) _ZERO_, CG6_CMAP_ENTRIES);
	cg6_update_cmap(softc, (u_int) _ZERO_, (u_int) _ZERO_);

	softc->shared_ctx.link = NULL;
	softc->shared_ctx.seg_list = NULL;

	DEBUGF(2, (CE_CONT,
	    "cg6_attach%d just before create_minor node\n", unit));
	sprintf(name, "cgsix%d", unit);
	if (ddi_create_minor_node(devi, name, S_IFCHR,
			    unit, DDI_NT_DISPLAY, NULL) == DDI_FAILURE) {
	    ddi_remove_minor_node(devi, NULL);
	    mutex_exit(cg6_mutex);
	    DEBUGF(2, (CE_CONT,
		"cg6_attach%d create_minor node failed\n", unit));
	    return (DDI_FAILURE);
	}
	ddi_report_dev(devi);

	if (softc->chiprev == 0)
	cmn_err(CE_CONT, "?Revision 0 FBC\n");

	cmn_err(CE_CONT,
	    "?cgsix%d: screen %dx%d, %s buffered, %dM mappable, rev %d\n",
	    unit, w, h, softc->cg6info.hdb_capable ? "double" : "single",
	    softc->cg6info.vmsize, softc->chiprev);

	mutex_exit(cg6_mutex);
	return (DDI_SUCCESS);
}

static int
cg6_detach(devi)
	dev_info_t *devi;
{
	register struct cg6_softc *softc;

	softc = (struct cg6_softc *) ddi_get_driver_private(devi);

	DEBUGF(1, (CE_CONT, "cg6_detach softc=%x, devi=0x%x\n", softc, devi));

	/* shut off video if not console */

	if (!softc->mapped_by_prom)
	    cg6_set_video(softc, 0);

	mutex_enter(&softc->mutex);
	cg6_int_disable(softc);
	mutex_exit(&softc->mutex);

	ddi_remove_intr(devi, 0, softc->iblock_cookie);

	if (softc->fbctec)
	    ddi_unmap_regs(devi, 0,
		&softc->fbctec, CG6_ADDR_FBC, CG6_FBCTEC_SZ);
	if (softc->cmap)
	    ddi_unmap_regs(devi, 0, &softc->cmap, CG6_ADDR_CMAP, CG6_CMAP_SZ);
	if (softc->fhcthc)
	    ddi_unmap_regs(devi, 0,
		&softc->fhcthc, CG6_ADDR_FHC, CG6_FHCTHC_SZ);
	if (softc->rom)
	    ddi_unmap_regs(devi, 0, &softc->rom, softc->addr_rom, CG6_ROM_SZ);
	if (softc->dhc)
	    ddi_unmap_regs(devi, 0, &softc->dhc, CG6_ADDR_DHC, CG6_DHC_SZ);
	if (softc->alt)
	    ddi_unmap_regs(devi, 0, &softc->alt, CG6_ADDR_ALT, CG6_ALT_SZ);
	/* TODO: uart (future) */
	if (softc->_fb && softc->mapped_by_driver)
	    ddi_unmap_regs(devi, 0, (caddr_t *) & softc->_fb, CG6_ADDR_COLOR,
		    softc->fbmappable);

	if (softc->vrtpage != NULL)
	    cg6_freepages(softc->vrtpage, 1);

	mutex_destroy(&softc->mutex);

#ifdef	COMMENT
	cv_destroy(&softc->vrtsleep);
#endif				/* COMMENT */

	ASSERT2(softc->shared_ctx.link == NULL);
	ASSERT2(softc->shared_ctx.seg_list == NULL);

	/* free softc struct */
	kmem_free((caddr_t) softc, (u_int) sizeof (struct cg6_softc));

	cg6_softc[ddi_get_instance(devi)] = NULL;

	return (0);
}

/* ARGSUSED */
static int
cg6_info(dev_info_t * dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	register dev_t dev = (dev_t) arg;
	register int instance, error;
	register struct cg6_softc *softc;

	if ((instance = getminor(dev)) > ncg6)
	    return (DDI_FAILURE);

	switch (infocmd) {
	case DDI_INFO_DEVT2DEVINFO:
	    if ((softc = getsoftc(instance)) == NULL) {
		error = DDI_FAILURE;
	    } else {
		*result = (void *) softc->devi;
		error = DDI_SUCCESS;
	    }
	    break;
	case DDI_INFO_DEVT2INSTANCE:
	    *result = (void *) instance;
	    error = DDI_SUCCESS;
	    break;
	default:
	    error = DDI_FAILURE;
	}
	return (error);
}

/*ARGSUSED*/
STATIC
cg6_open(devp, flag, otyp, cred)
	dev_t  *devp;
	int    flag;
	int    otyp;
	cred_t *cred;
{
	struct cg6_softc *softc;
	int    unit = getminor(*devp);

	DEBUGF(2, (CE_CONT, "cg6_open(%d), mem used=%d\n", unit, total_memory));

	/* make sure we don't get called during _fini */
	mutex_enter(cg6_mutex);

	if (unit > ncg6 || (softc = getsoftc(unit)) == NULL) {
	    mutex_exit(cg6_mutex);
	    return (ENXIO);
	}
	mutex_enter(&softc->mutex);
	++softc->busy;
	mutex_exit(&softc->mutex);
	mutex_exit(cg6_mutex);

	return (0);
}


/*ARGSUSED*/
STATIC
cg6_close(dev, flag, otyp, cred)
	dev_t   dev;
	int    flag;
	int    otyp;
	cred_t *cred;
{
	int    unit = getminor(dev);
	struct cg6_softc *softc;

	DEBUGF(2, (CE_CONT, "cg6_close(%d, %d, %d), mem used=%d\n",
	    unit, flag, otyp, total_memory));

	if (unit > ncg6 || (softc = getsoftc(unit)) == NULL)
	    return (ENXIO);

	mutex_enter(&softc->mutex);
	softc->cur.enable = 0;
	softc->curcntxt = NULL;
	softc->busy = 0;
	cg6_reset(softc);

#if LOCKPAGES
	free_all_lockpages();
#endif				/* LOCKPAGES */

	mutex_exit(&softc->mutex);

	return (0);
}

/*ARGSUSED*/
STATIC
cg6_mmap(dev, off, prot)
	dev_t   dev;
	register off_t off;
	int    prot;
{
	register struct cg6_softc *softc = getsoftc(getminor(dev));
	register int diff;
	register caddr_t page;
	register int rval = 0;
	register struct seglock *lp;

	DEBUGF(off ? 5 : 1, (CE_CONT, "cg6_mmap(%d, 0x%x)\n",
	    getminor(dev), (u_int) off));

	if ((diff = off - CG6_VADDR_COLOR) >= 0 && diff < softc->fbmappable)
	    rval = softc->fbpfnum + diff / pagesize;
	else if ((diff = off - CG6_VADDR_FBC) >= 0 && diff < CG6_FBCTEC_SZ)
	    page = softc->fbctec + diff;
	else if ((diff = off - CG6_VADDR_CMAP) >= 0 && diff < CG6_CMAP_SZ)
	    page = softc->cmap + diff;
	else if ((diff = off - CG6_VADDR_FHC) >= 0 && diff < CG6_FHCTHC_SZ)
	    page = softc->fhcthc + diff;
	else if ((diff = off - CG6_VADDR_ROM) >= 0 && diff < CG6_ROM_SZ)
	    page = softc->rom + diff;
	else if ((diff = off - CG6_VADDR_DHC) >= 0 && diff < CG6_DHC_SZ)
	    page = softc->dhc + diff;
	else if ((diff = off - CG6_VADDR_ALT) >= 0 && diff < CG6_ALT_SZ)
	    page = softc->alt + diff;
	else if ((diff = off - CG6_VADDR_VRT) >= 0 && diff < CG6_VRT_SZ)
	    page = softc->vrtpage ? (caddr_t) softc->vrtpage + diff :
	    (caddr_t) - 1;
	else if ((diff = off - CG3_MMAP_OFFSET) >= 0 &&
		diff < softc->fbmappable)
	    rval = softc->fbpfnum + diff / pagesize;
	else if (off < CG6_VBASE) {

	/*
	 * getting more and more complicated; what we return depends on what
	 * we're emulating
	 */

	    if (softc->emulation == FBTYPE_SUN3COLOR) {
		if (off >= 0 && off < softc->fbmappable)
		    rval = softc->fbpfnum + diff / pagesize;
		else
		    page = (caddr_t) - 1;
	    } else {		/* softc->emulation == FBTYPE_SUN4COLOR */
		if (off >= 0 && off < softc->dummysize)
		    page = softc->rom;
		else if ((diff = off - softc->dummysize) < softc->fbmappable)
		    rval = softc->fbpfnum + diff / pagesize;
	    }
	    /* TODO: bw2? */
	} else
	    page = (caddr_t) - 1;

	if (rval == 0)
	    if (page != (caddr_t) - 1)
		rval = hat_getkpfnum(page);
	    else
		rval = -1;

	DEBUGF(5, (CE_CONT, "cg6_mmap returning 0x%x\n", rval));

	return (rval);
}

/*ARGSUSED*/
STATIC
cg6_ioctl(dev, cmd, data, mode, cred, rval)
	dev_t   dev;
	int    cmd;
	int    data;
	int    mode;
	cred_t *cred;
	int    *rval;
{
	register struct cg6_softc *softc = getsoftc(getminor(dev));
	int    cursor_cmap;
	int    i;
	static union {
	    u_char  cmap[CG6_CMAP_ENTRIES];
	    u_long  cur[32];
	} iobuf;

#if NWIN > 0
	extern int kcopy();
	int    (*copyinfun) (caddr_t, caddr_t, size_t);
	int    (*copyoutfun) (caddr_t, caddr_t, size_t);
#endif

	DEBUGF(3, (CE_CONT, "cg6_ioctl(%d, 0x%x)\n", getminor(dev), cmd));

	/* default to updating normal colormap */
	cursor_cmap = 0;

#if NWIN > 0
	/* figure out if kernel or user mode call */
	if ((mode & FKIOCTL) == FKIOCTL)
	    copyinfun = copyoutfun = kcopy;
	else {
	    copyinfun = copyin;
	    copyoutfun = copyout;
	}
#else
	if ((mode & FKIOCTL) == FKIOCTL) {
	    return (ENOTTY);
	}
#endif

	switch (cmd) {

	case FBIOPUTCMAP:
	case FBIOGETCMAP:{
	    struct fbcmap *cmap, cma;
	    u_int   index;
	    u_int   count;
	    u_char *map;
	    u_int   entries;

	cmap_ioctl:
	    mutex_enter(&softc->mutex);

	    if (COPY(copyinfun, data, &cma, sizeof (struct fbcmap)) != 0) {
		mutex_exit(&softc->mutex);
		return (EFAULT);
	    }
	    cmap = &cma;
	    index = (u_int) cmap->index;
	    count = (u_int) cmap->count;

	    if (cursor_cmap == 0) {
		switch (PIX_ATTRGROUP(index)) {
		case 0:
		case PIXPG_8BIT_COLOR:
		    map = softc->cmap_rgb;
		    entries = CG6_CMAP_ENTRIES;
		    break;
		default:
		    mutex_exit(&softc->mutex);
		    return (EINVAL);
		}
	    } else {
		map = softc->omap_rgb;
		entries = 2;
	    }

	    if ((index &= PIX_ALL_PLANES) >= entries ||
		index + count > entries) {
		mutex_exit(&softc->mutex);
		return (EINVAL);
	    }
	    if (count == 0) {
		mutex_exit(&softc->mutex);
		return (0);
	    }
	    if (cmd == FBIOPUTCMAP) {
		register int error;

		DEBUGF(3, (CE_CONT, "FBIOPUTCMAP\n"));
		if (cg6_update_pending(softc))
		    cg6_int_disable(softc);

		map += index * 3;

		/* sorry */
		do {
		    if (error = COPYIN(cmap->red,
				    iobuf.cmap, count))
			break;
		    cg6_cmap_bcopy(iobuf.cmap, map++, count);

		    if (error = COPYIN(cmap->green,
				    iobuf.cmap, count))
			break;
		    cg6_cmap_bcopy(iobuf.cmap, map++, count);

		    if (error = COPYIN(cmap->blue,
				    iobuf.cmap, count))
			break;
		    cg6_cmap_bcopy(iobuf.cmap, map, count);
		} while (_ZERO_);

		if (error) {
		    if (cg6_update_pending(softc))
			cg6_int_enable(softc);
		    mutex_exit(&softc->mutex);
		    return (EFAULT);
		}
		/* cursor colormap update */
		if (entries < CG6_CMAP_ENTRIES)
		    count = 0;

		cg6_update_cmap(softc, index, count);
		cg6_int_enable(softc);
	    } else {
		/* FBIOGETCMAP */
		DEBUGF(3, (CE_CONT, "FBIOGETCMAP\n"));
		map += index * 3;

		cg6_cmap_bcopy(iobuf.cmap, map++, -count);
		if (COPYOUT(iobuf.cmap, cmap->red, count)) {
		    mutex_exit(&softc->mutex);
		    return (EFAULT);
		}
		cg6_cmap_bcopy(iobuf.cmap, map++, -count);
		if (COPYOUT(iobuf.cmap, cmap->green, count)) {
		    mutex_exit(&softc->mutex);
		    return (EFAULT);
		}
		cg6_cmap_bcopy(iobuf.cmap, map, -count);
		if (COPYOUT(iobuf.cmap, cmap->blue, count)) {
		    mutex_exit(&softc->mutex);
		    return (EFAULT);
		}
	    }
	}
	mutex_exit(&softc->mutex);
	break;


	case FBIOSATTR:{
	    struct fbsattr attr;

	    if (COPYIN(data, &attr, sizeof (attr)))
		return (EFAULT);
	    DEBUGF(3, (CE_CONT, "FBIOSATTR, type=%d\n", attr.emu_type));
	    if (attr.emu_type != -1)
		switch (attr.emu_type) {
		case FBTYPE_SUN3COLOR:
		case FBTYPE_SUN4COLOR:
		case FBTYPE_SUN2BW:
		case FBTYPE_SUNFAST_COLOR:
		    softc->emulation = attr.emu_type;
		    break;
		default:
		    return (EINVAL);
		}
	    /* ignore device-dependent stuff */
	}
	break;


	case FBIOGATTR:{
	    struct fbgattr attr;

	    DEBUGF(3, (CE_CONT, "FBIOGATTR, emu_type=%d\n", softc->emulation));
	    CG6BCOPY(&cg6_attr, &attr, sizeof (attr));
	    attr.fbtype.fb_type = softc->emulation;
	    attr.fbtype.fb_width = softc->_w;
	    attr.fbtype.fb_height = softc->_h;
	    /* XXX not quite like a cg4 */
	    attr.fbtype.fb_size = softc->size;
	    attr.sattr.emu_type = softc->emulation;
	    if (COPYOUT(&attr, data, sizeof (struct fbgattr)))
		return (EFAULT);
	}
	break;

	/*
	 * always claim to be a cg4 if they call this ioctl.  This is to
	 * support older software which was staticly-linked before cg6 was
	 * invented, and to support newer software which has come to expect
	 * this behavior.
	 */
	case FBIOGTYPE:{
	    struct fbtype fb;

	    CG6BCOPY(&cg6_attr.fbtype, &fb, sizeof (struct fbtype));
	    DEBUGF(3, (CE_CONT, "FBIOGTYPE\n"));
	    fb.fb_type = FBTYPE_SUN4COLOR;
	    fb.fb_width = softc->_w;
	    fb.fb_height = softc->_h;
	    /* XXX not quite like a cg4 */
	    fb.fb_size = softc->size;

	    if (COPYOUT(&fb, data, sizeof (struct fbtype)))
		return (EFAULT);
	}
	break;

#if NWIN > 0
	case FBIOGPIXRECT:{
	    struct fbpixrect result;

	    DEBUGF(3, (CE_CONT, "FBIOGPIXRECT\n"));
	    mutex_enter(&softc->mutex);
	    result.fbpr_pixrect = &softc->pr;
	    /* initialize pixrect and private data */
	    softc->pr.pr_ops = &cg6_pr_ops;
	    /* pr_size set in attach */
	    softc->pr.pr_depth = 8;
	    softc->pr.pr_data = (caddr_t) & softc->prd;

	    /* md_linebytes, md_image set in attach */
	    /* md_offset already zero */
	    softc->prd.mpr.md_primary = getminor(dev);
	    softc->prd.mpr.md_flags = MP_DISPLAY | MP_PLANEMASK;
	    softc->prd.planes = 255;

	    /* enable video */
	    cg6_set_video(softc, _ONE_);

	    if (COPYOUT(&result, data, sizeof (struct fbpixrect))) {
		mutex_exit(&softc->mutex);
		return (EFAULT);
	    }
	    mutex_exit(&softc->mutex);
	    break;
	}
#endif	/* NWIN > 0 */

	case FBIOSVIDEO:
	    DEBUGF(3, (CE_CONT, "FBIOSVIDEO\n"));
	    if (COPYIN(data, &i, sizeof (int)))
		return (EFAULT);
	    cg6_set_video(softc, i & FBVIDEO_ON);
	    break;

	case FBIOGVIDEO:
	    DEBUGF(3, (CE_CONT, "FBIOGVIDEO\n"));
	    i = cg6_get_video(softc) ? FBVIDEO_ON : FBVIDEO_OFF;

	    if (COPYOUT(&i, data, sizeof (int)))
		return (EFAULT);
	    break;

#ifdef	FBIOSRESOLUTION
	case FBIOSRESOLUTION:{
	    char    buf[256];
	    int    (*forthptr) (), slot, s;
	    extern struct dev_info *top_devinfo;	/* in autoconf.c */

	    DEBUGF(3, (CE_CONT, "FBIOSRESOLUTION\n"));
	    slot = softc->cg6info.slot;
	    s = spl1();
	    forthptr = (int (*) ()) romp->v_interpret;

	    sprintf(buf, "\" /sbus/cgsix@%d\" find-device \" %s\" \
update-string 2drop monitor-string set-resolution-ext",
		slot, (int *) data);
	    (*romp->v_interpret) (buf);

	    /*
	    * Can't use props, props allocate memory, and the boot prom does
	    * not own any memory to give props while unix is up!
	    */

	    softc->_w = (int) (*forthptr) ("display-width");

	    softc->_h = (int) (*forthptr) ("display-height");

	    softc->_linebytes = mpr_linebytes(softc->_w, 8);

	    if (getprop(top_devinfo->devi_nodeid, "fb", 0) ==
		softc->devi->devi_nodeid) {
		(*romp->v_interpret) ("reinstall-console");
	    }
	    (*romp->v_interpret) ("device-end");

	    splx(s);
	}
	break;
#endif

#if	LOCKPAGES
	case GRABPAGEALLOC:	/* Window Grabber */
	    return (segcg6_graballoc(data));
	case GRABPAGEFREE:		/* Window Grabber */
	    return (segcg6_grabfree(data));
	case GRABLOCKINFO:		/* Window Grabber */
	    return (segcg6_grabinfo(data));
#endif				/* LOCKPAGES */

	/* informational ioctls */

	case FBIOGXINFO:
	    if (COPYOUT(&softc->cg6info, data, sizeof (struct cg6_info)))
		return (EFAULT);
	    return (0);

	case FBIOMONINFO:
	    if (COPYOUT(&softc->moninfo, data, sizeof (struct mon_info)))
		return (EFAULT);
	    return (0);

	/* vertical retrace interrupt */

	case FBIOVERTICAL:

	/*
	 * Oh man, here it comes.  Replace sleep() with a condition variable.
	 * I really hate this shit. Also, remove ddi_block_intr() because it
	 * no longer means anything.  How am I supposed to keep the interrupt
	 * from handling between the int_enable and the cv_wait? Does the
	 * mutex do this or does the system hang?
	 */

	    mutex_enter(&softc->mutex);
	    softc->vrtflag |= CG6VRTIOCTL;
	    cg6_int_enable(softc);
	    /* look, ma! a critical section! right here! */
	    cv_wait(&softc->vrtsleep, &softc->mutex);
	    mutex_exit(&softc->mutex);

	    return (0);

	case FBIOVRTOFFSET:
	    i = CG6_VADDR_VRT;

	    if (COPYOUT(&i, data, sizeof (int)))
		return (EFAULT);
	    return (0);

	/* HW cursor control */
	case FBIOSCURSOR:{
	    struct fbcursor cp;
	    int    set;
	    int    cbytes;

	    if (COPYIN(data, &cp, sizeof (struct fbcursor)))
		return (EFAULT);

	    mutex_enter(&softc->mutex);
	    set = cp.set;
	    if (set & FB_CUR_SETCUR)
		softc->cur.enable = cp.enable;

	    if (set & FB_CUR_SETPOS)
		softc->cur.pos = cp.pos;

	    if (set & FB_CUR_SETHOT)
		softc->cur.hot = cp.hot;

	    /* update hardware */
	    cg6_setcurpos(softc);

	    if (set & FB_CUR_SETSHAPE) {
		if ((u_int) cp.size.x > 32 || (u_int) cp.size.y > 32) {
		    mutex_exit(&softc->mutex);
		    return (EINVAL);
		}

		softc->cur.size = cp.size;

		/* compute cursor bitmap bytes */
		cbytes = softc->cur.size.y * sizeof (softc->cur.image[0]);

		/* copy cursor image into softc */
		if (cp.image != NULL) {
		    BZERO(softc->cur.image, sizeof (softc->cur.image));
		    if (COPY(copyinfun, cp.image, softc->cur.image, cbytes)) {
			mutex_exit(&softc->mutex);
			return (EFAULT);
		    }
		}
		if (cp.mask != NULL) {
		    BZERO(softc->cur.mask, sizeof (softc->cur.mask));
		    if (COPY(copyinfun, cp.mask, softc->cur.mask, cbytes)) {
			mutex_exit(&softc->mutex);
			return (EFAULT);
		    }
		}
		/* load into hardware */
		cg6_setcurshape(softc);
	    }
	    mutex_exit(&softc->mutex);

	    /* load colormap */
	    if (set & FB_CUR_SETCMAP) {
		cursor_cmap = 1;
		cmd = FBIOPUTCMAP;
		data = (int) &cp.cmap;
		goto cmap_ioctl;
	    }
	    break;
	}

	case FBIOGCURSOR:{
	    struct fbcursor cp;
	    int    cbytes;

	    if (COPYIN(data, &cp, sizeof (struct fbcursor)))
		return (EFAULT);

	    cp.set = 0;
	    cp.enable = softc->cur.enable;
	    cp.pos = softc->cur.pos;
	    cp.hot = softc->cur.hot;
	    cp.size = softc->cur.size;
	    cp.cmap.index = 0;
	    cp.cmap.count = 2;

	    if (COPYOUT(&cp, data, sizeof (struct fbcursor)))
		return (EFAULT);

	    /* compute cursor bitmap bytes */
	    cbytes = softc->cur.size.y * sizeof (softc->cur.image[0]);

	    /* if image pointer is non-null copy both bitmaps */
	    if (cp.image &&
		    (COPYOUT(softc->cur.image, cp.image, cbytes) ||
		    COPYOUT(softc->cur.mask, cp.mask, cbytes)))
		return (EFAULT);

	    /* if red pointer is non-null copy colormap */
	    if (cp.cmap.red) {
		cursor_cmap = 1;
		cmd = FBIOGETCMAP;
		data = (int) &cp.cmap;
		goto cmap_ioctl;
	    }
	    break;
	}

	case FBIOSCURPOS:
	    if (COPYIN(data, &softc->cur.pos, sizeof (struct fbcurpos))) {
		mutex_exit(&softc->mutex);
		return (EFAULT);
	    }
	    cg6_setcurpos(softc);
	    break;

	case FBIOGCURPOS:
	    if (COPYOUT(&softc->cur.pos, data, sizeof (struct fbcurpos))) {
		mutex_exit(&softc->mutex);
		return (EFAULT);
	    }
	    break;

	case FBIOGCURMAX:{
	    static struct fbcurpos curmax = {32, 32};

	    if (COPYOUT(&curmax, data, sizeof (struct fbcurpos)))
		return (EFAULT);
	    break;
	}

#if	CG6DEBUG >= 2
	case 253:
	    cmn_err(CE_CONT, "memory used = %d\n", total_memory);
	    break;

	case 254:
	{
	    int    i;
	    struct cg6_softc **softc = cg6_softc;

	    for (i = 0; i < NCG6; ++i, ++softc)
		if (*softc != NULL) {
		    cmn_err(CE_CONT, "unit %d:\n", i);
		    dump_segs(*softc, NULL);
		}
	}
	break;

	case 255:
	    cg6_debug = (int) data;
	    if (cg6_debug == -1)
		cg6_debug = CG6DEBUG;
	    cmn_err(CE_CONT, "cg6_debug is now %d\n", cg6_debug);
	    break;
#endif

	default:
	    return (ENOTTY);
	}				/* switch(cmd) */

	return (0);
}


static  u_int
cg6_intr(caddr_t arg)
{
	register struct cg6_softc *softc = (struct cg6_softc *) arg;
	u_long *in;
	u_long *out;
	u_long  tmp;

	DEBUGF(7, (CE_CONT,
		"cg6_intr: softc=%x, vrtflag=%x\n", softc, softc->vrtflag));

	if (!cg6_int_pending(softc)) {
	    return (0);		/* nope, not mine */
	}
	mutex_enter(&softc->mutex);
	mutex_enter(&softc->interlock);

	if (!(cg6_update_pending(softc) || (softc)->vrtflag)) {
	/* TODO catch stray interrupts? */
	    cg6_int_disable_intr(softc);
	    mutex_exit(&softc->interlock);
	    mutex_exit(&softc->mutex);
	    return (1);
	}
	if (softc->vrtflag & CG6VRTCTR) {
	    if (softc->vrtmaps == 0) {
		softc->vrtflag &= ~CG6VRTCTR;
	    } else
		*softc->vrtpage += 1;
	    }
	if (softc->vrtflag & CG6VRTIOCTL) {
	    softc->vrtflag &= ~CG6VRTIOCTL;
	    cv_broadcast(&softc->vrtsleep);
	}
	if (cg6_update_pending(softc)) {
	    struct cg6_cmap *cmap = S_CMAP(softc);
	    LOOP_T  count = softc->cmap_count;

	    /* load cursor color map */
	    if (softc->omap_update) {
		in = &softc->omap_image.omap_long[0];
		out = (u_long *) & cmap->omap;

		/* background color */
		cmap->addr = 1 << 24;
		tmp = in[0];
		*out = tmp;
		*out = tmp <<= 8;
		*out = tmp <<= 8;

		/* foreground color */
		cmap->addr = 3 << 24;
		*out = tmp <<= 8;
		tmp = in[1];
		*out = tmp;
		*out = tmp <<= 8;
	    }
	    /* load main color map */
	    if (count) {
		LOOP_T  index = softc->cmap_index;

		in = &softc->cmap_image.cmap_long[0];
		out = (u_long *) & cmap->cmap;

		/* count multiples of 4 RGB entries */
		count = (count + (index & 3) + 3) >> 2;

		/* round index to 4 entry boundary */
		index &= ~3;

		cmap->addr = index << 24;
		PTR_INCR(u_long *, in, index * 3);

		/* copy 4 bytes (4/3 RGB entries) per loop iteration */
		count *= 3;
		PR_LOOPV(count,
			tmp = *in++;
		*out = tmp;
		*out = tmp <<= 8;
		*out = tmp <<= 8;
		*out = tmp <<= 8);

		softc->cmap_count = 0;
	    }
	    softc->omap_update = 0;
	}
	cg6_int_disable_intr(softc);
	if (softc->vrtflag)
	    cg6_int_enable(softc);

#ifdef	COMMENT
	if (!softc->vrtflag)
	    cg6_int_disable_intr(softc);
#endif				/* COMMENT */

	mutex_exit(&softc->interlock);
	mutex_exit(&softc->mutex);
	return (DDI_INTR_CLAIMED);
}

/*
 * Initialize a colormap: background = white, all others = black
 */
static void
cg6_reset_cmap(cmap, entries)
	register u_char *cmap;
	register u_int entries;
{
	bzero((char *) cmap, entries * 3);
	cmap[0] = 255;
	cmap[1] = 255;
	cmap[2] = 255;
}

/*
 * Compute color map update parameters: starting index and count.
 * If count is already nonzero, adjust values as necessary.
 * Zero count argument indicates cursor color map update desired.
 */
static void
cg6_update_cmap(softc, index, count)
	struct cg6_softc *softc;
	u_int   index, count;
{
	u_int   high, low;

	if (count == 0) {
	    softc->omap_update = 1;
	    return;
	}
	if (high = softc->cmap_count) {
	    high += (low = softc->cmap_index);

	    if (index < low)
		softc->cmap_index = low = index;

	    if (index + count > high)
		high = index + count;

	    softc->cmap_count = high - low;
	} else {
	    softc->cmap_index = index;
	    softc->cmap_count = count;
	}
}

/*
 * Copy colormap entries between red, green, or blue array and
 * interspersed rgb array.
 *
 * count > 0 : copy count bytes from buf to rgb
 * count < 0 : copy -count bytes from rgb to buf
 */
static void
cg6_cmap_bcopy(bufp, rgb, count)
	register u_char *bufp, *rgb;
	u_int   count;
{
	register LOOP_T rcount = count;

	if (--rcount >= 0)
	    PR_LOOPVP(rcount,
			*rgb = *bufp++;
			rgb += 3);
	else {
	    rcount = -rcount - 2;
	    PR_LOOPVP(rcount,
			*bufp++ = *rgb;
			rgb += 3);
	}
}

/*
 * enable/disable/update HW cursor
 */
static
cg6_setcurpos(softc)
	struct cg6_softc *softc;
{
	S_THC(softc)->l_thc_cursor =
	softc->cur.enable ?
	((softc->cur.pos.x - softc->cur.hot.x) << 16) |
	((softc->cur.pos.y - softc->cur.hot.y) & 0xffff) :
	CG6_CURSOR_OFFPOS;
}

/*
 * load HW cursor bitmaps
 */
static
cg6_setcurshape(softc)
	struct cg6_softc *softc;
{
	u_long  tmp, edge = 0;
	u_long *image, *mask, *hw;
	int    i;

	/* compute right edge mask */
	if (softc->cur.size.x)
	    edge = (u_long) ~ 0 << (32 - softc->cur.size.x);

	image = softc->cur.image;
	mask = softc->cur.mask;
	hw = (u_long *) & S_THC(softc)->l_thc_cursora00;

	for (i = 0; i < 32; i++) {
	    hw[i] = (tmp = mask[i] & edge);
	    hw[i + 32] = tmp & image[i];
	}
}

static
cg6_reset(softc)
	struct cg6_softc *softc;
{
	/* disable HW cursor */
	S_THC(softc)->l_thc_cursor = CG6_CURSOR_OFFPOS;

	/* reinitialize TEC */
	{
	    struct tec *tec = S_TEC(softc);

	    tec->l_tec_mv = 0;
	    tec->l_tec_clip = 0;
	    tec->l_tec_vdc = 0;
	}

	/* reinitialize FBC config register */
	{
	u_int  *fhc = S_FHC(softc), rev, conf;

	rev = *fhc >> FHC_CONFIG_REV_SHIFT & FHC_CONFIG_REV_MASK;
	if (rev <= 4) {

	    /* PROM knows how to deal with LSC and above */
	    /* rev == 0 : FBC 0 (not available to customers) */
	    /* rev == 1 : FBC 1 */
	    /* rev == 2 : FBC 2 */
	    /* rev == 3 : Toshiba (never built) */
	    /* rev == 4 : Standard Cell (not built yet) */
	    /* rev == 5 : LSC rev 2 (buggy) */
	    /* rev == 6 : LSC rev 3 */
	    conf = *fhc & FHC_CONFIG_RES_MASK |
		FHC_CONFIG_CPU_68020;

#if FBC_REV0
	    /* FBC0: test window = 0, disable fast rops */
	    if (rev == 0)
		conf |= FHC_CONFIG_TEST |
		    FHC_CONFIG_FROP_DISABLE;
	    else
#endif	/* FBC_REV0 */

		/* test window = 1K x 1K */
		conf |= FHC_CONFIG_TEST |
		    (10 + 1) << FHC_CONFIG_TESTX_SHIFT |
		    (10 + 1) << FHC_CONFIG_TESTY_SHIFT;

	    /* FBC[01]: disable destination cache */
	    if (rev <= 1)
		conf |= FHC_CONFIG_DST_DISABLE;

	    *fhc = conf;
	}
	}

	/* reprogram DAC to enable HW cursor use */
	{
	struct cg6_cmap *cmap = S_CMAP(softc);

	/* command register */
	cmap->addr = 6 << 24;

	/* turn on CR1:0, overlay enable */
	cmap->ctrl = cmap->ctrl | (0x3 << 24);
	}
}

#if NOHWINIT
cg6_init(softc)
	struct cg6_softc *softc;
{
	/* Initialize DAC */
	{
	register struct cg6_cmap *cmap = S_CMAP(softc);
	register char *p;

	static char dacval[] = {
	    4, 0xff,
	    5, 0,
	    6, 0x73,
	    7, 0,
	    0
	};

	    /* initialize DAC */
	    for (p = dacval; *p; p += 2) {
		cmap->addr = p[0] << 24;
		cmap->ctrl = p[1] << 24;
	    }
	}

	/* Initialize THC */
	{
	register struct thc *thc = S_THC(softc);
	int    vidon;

	vidon = thc_get_video(thc);
	thc->l_thc_hcmisc = THC_HCMISC_RESET | THC_HCMISC_INIT;
	thc->l_thc_hcmisc = THC_HCMISC_INIT;

	thc->l_thc_hchs = 0x010009;
	thc->l_thc_hchsdvs = 0x570000;
	thc->l_thc_hchd = 0x15005d;
	thc->l_thc_hcvs = 0x010005;
	thc->l_thc_hcvd = 0x2403a8;
	thc->l_thc_hcr = 0x00016b;

	thc->l_thc_hcmisc = THC_HCMISC_RESET | THC_HCMISC_INIT;
	thc->l_thc_hcmisc = THC_HCMISC_INIT;

	if (vidon)
	    thc_set_video(thc, _ONE_);

	DEBUGF(1, (CE_CONT, "TEC rev %d\n",
		    thc->l_thc_hcmisc >> THC_HCMISC_REV_SHIFT &
		    THC_HCMISC_REV_MASK));
	}

	/*
	* Initialize FHC for 1152 X 900 screen
	*/
	{
	register u_int *fhc = S_FHC(softc), rev;

	rev = *fhc >> FHC_CONFIG_REV_SHIFT & FHC_CONFIG_REV_MASK;
	DEBUGF(1, (CE_CONT, "cg6_init: FBC rev %d\n", rev));

	/*
	 * FBC0: disable fast rops FBC[01]: disable destination cache
	 */
	*fhc = FHC_CONFIG_1152 |
	    FHC_CONFIG_CPU_68020 |
	    FHC_CONFIG_TEST |

#if FBC_REV0
	    (rev == 0 ? FHC_CONFIG_FROP_DISABLE : 0) |
#endif	/* FBC_REV0 */

	    (rev <= 1 ? FHC_CONFIG_DST_DISABLE : 0);
	}
}

#endif	/* NOHWINIT */

/*
 * from here on down, is the lego segment driver.  this virtualizes the
 * lego register file by associating a register save area with each
 * mapping of the lego device (each lego segment).  only one of these
 * mappings is valid at any time; a page fault on one of the invalid
 * mappings saves off the current lego context, invalidates the current
 * valid mapping, restores the former register contents appropriate to
 * the faulting mapping, and then validates it.
 *
 * this implements a graphical context switch that is transparent to the user.
 *
 * the TEC and FBC contain the interesting context registers.
 *
 * See /usr/src/uts/common/vm/seg_dev.c and
 * /usr/src/uts/common/fs/specfs/specvnops.c (jupiter) for more info.
 */

/* Per-segment info:
 *	Some, but not all, segments are part of a context.
 *	Any segment that is a MAP_PRIVATE mapping to the TEC or FBC
 *	will be part of a unique context.  MAP_SHARED mappings are part
 *	of the shared context and all such programs must arbitrate among
 *	themselves to keep from stepping on each other's register settings.
 *	Mappings to the framebuffer may or may not be part of a context,
 *	depending on exact hardware type.
 */
typedef struct segcg6_data {
	struct seg *seg;		/* pointer back to segment */
	u_int   flag;		/* see below */
	struct cg6_cntxt *cntxtp;	/* pointer to context */
	struct segcg6_data *link;	/* next segment in this context */
	dev_t   dev;		/* device */
}    Segcg6_Data;

#define	SEG_CTXINIT	(0x01)	/* part of a context */
#define	SEG_SHARED	(0x02)	/* shared context */
#define	SEG_LOCK	(0x04)	/* lock page */
#define	SEG_VRT		(0x08)	/* vrt page */
#define	SEG_FBCTEC	(0X10)	/* segment includes fbc and/or tec */
#define	SEG_FB		(0X40)	/* segment includes framebuffer */

/*
 *    Window Grabber lock management
 */

#if	LOCKPAGES
#define	LOCK_PAGESIZE	(8*1024)

#define	NLOCKS  	16
#define	LOCKTIME	3	/* seconds */
#define	LOCK_OFFBASE	CG6_VADDR_VRT-(LOCK_PAGESIZE*NLOCKS)

/* flag bits */
#define	LOCKMAP		0x01
#define	UNLOCKMAP	0x02
#define	ATTACH		0x04
#define	TRASHPAGE	0x08
#define	UNGRAB		0x10	/* ungrab called */

struct segproc {
	int		flag;
	struct proc	*procp;
	caddr_t		lockaddr;
	struct seg	*locksegp;
	caddr_t		unlockaddr;
	struct seg	*unlocksegp;
	struct seglock	*lp;
};

struct seglock {
	short   sleepf;		/* sleep flag */
	short   allocf;		/* allocated flag */
	off_t   offset;		/* offset into device */
	int    toutid;		/* timout id for untimeout() */
	int    *page;		/* virtual address of lock page */
	struct segproc cr;	/* creator */
	struct segproc cl;	/* client */
	struct segproc *owner;	/* current owner of lock */
	struct segproc *other;	/* not owner of lock */
	kmutex_t mutex;		/* mutex locking */
	kcondvar_t cv;		/* for sleeping */
};

static struct seglock lock_list[NLOCKS];
static kmutex_t *lock_mutex = NULL;	/* lockpage mutex */
struct seglock *segcg6_findlock();

#endif				/* LOCKPAGES */


static int segcg6_dup(struct seg *, struct seg *);
static int segcg6_unmap(struct seg *, caddr_t, u_int);
static void segcg6_free(struct seg *);
static faultcode_t
segcg6_fault(struct hat *, struct seg *, caddr_t, u_int,
	    enum fault_type, enum seg_rw);
static int segcg6_gettype(struct seg *, caddr_t);

/*
 * TODO	The comments in seg_dev.c say that segdev_ops is used by
 *	rootnex_map_fault and thus needs to be public.  This implies
 *	that there is some danger involved in using segcg6_ops.
 *
 *	More: this is true.  ddi_map_fault compares the seg_ops structure
 *	with segdev_ops to determine if this is a device.  This breaks
 *	the segment driver.  The segment driver uses hat_devload() instead
 *	of ddi_map_fault().  This does not effect cgsix.
 */


STATIC struct seg_ops segcg6_ops = {
	segcg6_dup,
	segcg6_unmap,
	segcg6_free,
	segcg6_fault,
	NULL,			/* faulta */
	NULL,			/* setprot */
	NULL,			/* checkprot */
	NULL,			/* kluster */
	NULL,			/* swapout */
	NULL,			/* sync */
	NULL,			/* incore */
	NULL,			/* lockop */
	NULL,			/* getprot */
	NULL,			/* getoffset */
	segcg6_gettype,		/* gettype */
	NULL,			/* getvp */
	NULL,			/* advise */
	NULL,			/* dump */
};


/*
 * This routine is called through the cdevsw[] table to handle
 * the creation of lego (cg6) segments.
 */
/*ARGSUSED*/
int
cg6_segmap(dev, off, as, addrp, len, prot, maxprot, flags, cred)
	dev_t   dev;
	register u_int off;
	struct as *as;
	caddr_t *addrp;
	register u_int len;
	u_int   prot, maxprot;
	u_int   flags;
	struct cred *cred;
{
	register struct cg6_softc *softc = getsoftc(getminor(dev));
	register Segcg6_Data *sdp;
	int    segcg6_create();
	register int i;
	caddr_t seglock = 0;

	DEBUGF(3, (CE_CONT, "segmap: off=%x, len=%x\n", off, len));
	mutex_enter(&softc->mutex);

	/*
	* we now support MAP_SHARED and MAP_PRIVATE:
	*
	* MAP_SHARED means you get the shared context which is the traditional
	* mapping method.
	*
	* MAP_PRIVATE means you get your very own LEGO context.
	*
	* Note that you can't get to here without asking for one or the other,
	* but not both.
	*/

	/*
	* record device number; mapping function doesn't do anything smart with
	* it, but it takes it as an argument.  The offset is needed for mapping
	* objects beginning some ways into them.
	*/

	sdp = cg6_sdp_alloc();

	sdp->seg = NULL;		/* filled in later */
	sdp->flag = 0;
	sdp->cntxtp = NULL;
	sdp->link = NULL;
	sdp->dev = dev;

	/*
	* check to see if this is a VRT page
	*/

	if (off == CG6_VADDR_VRT) {

	if (len != pagesize) {
	    mutex_exit(&softc->mutex);
	    DEBUGF(3, (CE_CONT, "rejecting because off=vrt and len=%x\n", len));
	    return (EINVAL);
	}
	sdp->flag = SEG_VRT;
	if (softc->vrtmaps++ == 0) {
	    if (softc->vrtpage == NULL)
		softc->vrtpage = (int *) cg6_getpages(1, KM_SLEEP);
	    *softc->vrtpage = 0;
	    softc->vrtflag |= CG6VRTCTR;
	    cg6_int_enable(softc);
	}
	}

#if	LOCKPAGES

	/*
	* Check to see if this is an allocated lock page.
	*/

	else if ((seglock = (caddr_t) segcg6_findlock((off_t) off)) != NULL) {
	if (len != LOCK_PAGESIZE) {
	    mutex_exit(&softc->mutex);
	    DEBUGF(3, (CE_CONT, "rejecting because off=lock and len=%x\n",
		    len));
	    return (EINVAL);
	}
	sdp->flag = SEG_LOCK;
	}
#endif				/* LOCKPAGES */

	else {

	/*
	 * Check to insure that the entire range is legal and we are not
	 * trying to map in more than the device will let us.
	 */
	for (i = 0; i < len; i += pagesize) {
	    if (cg6_mmap(dev, (off_t) off + i, (int) maxprot) == -1) {
		mutex_exit(&softc->mutex);
		DEBUGF(3, (CE_CONT,
				"rejecting because mmap returns -1, off=%x\n",
				off + i));
		return (ENXIO);
	    }
	}
	/* classify it */
	if (off + len > CG6_VADDR_FBC &&
	    off < CG6_VADDR_FBC + CG6_FBCTEC_SZ)
	    sdp->flag |= SEG_FBCTEC;
	if (off + len > CG6_VADDR_COLOR &&
	    off < CG6_VADDR_COLOR + CG6_FB_SZ)
	    sdp->flag |= SEG_FB;
	}

	/*
	* LSC DFB BUG KLUDGE:  DFB must always be mapped private on the buggy
	* (chip rev. 5) LSC chip.  This is done to ensure that nobody ever
	* touches the framebuffer without the segment driver getting involved to
	* make sure the registers are idle.  This involves taking a page fault,
	* invalidating all other process's mappings to the fb, (and performing a
	* context switch?)
	*
	* Under pixrects, which maps the chips and the FB all at once, the
	* entire mapping becomes a context. This won't hurt pixrects but entails
	* unnecessary context switching.  Under other libraries such as XGL,
	* which maps the chips private and the FB shared, the FB becomes part of
	* the context.  Programs which only map the FB will also become
	* contexts, but since they don't map the chips, there's no context to
	* switch.
	*/
	if (softc->chiprev == 5 && (sdp->flag & SEG_FB))
	    flags = (flags & ~MAP_TYPE) | MAP_PRIVATE;

	/* decide if this segment is part of a context. */

	if (sdp->flag & (softc->chiprev == 5 ? (SEG_FBCTEC | SEG_FB) :
		    SEG_FBCTEC))
	sdp->flag |= SEG_CTXINIT;


	/*
	* determine whether this is a shared mapping, or a private one. if
	* shared, link it onto the shared list, if private, create a private
	* LEGO context.
	*/
	if (flags & MAP_SHARED) {	/* shared mapping */
	sdp->flag |= SEG_SHARED;
	}
	mutex_exit(&softc->mutex);
	return (segdrv_segmap(dev, off, as, addrp, len, prot, maxprot,
		    flags, cred, (caddr_t) sdp, &segcg6_ops, segcg6_create));
}


#if	LOCKPAGES
/*
 * Window Grabber Page Management
 */

static
init_lock_mutex()
{
	lock_mutex = (kmutex_t *) kmem_alloc(sizeof (kmutex_t), KM_SLEEP);
	mutex_init(lock_mutex, "cgsix_lock", MUTEX_DRIVER, NULL);
}


static
free_all_lockpages()
{
	register struct seglock *lp;
	register int i;

	if (trashpage != NULL) {
	cg6_freepages(trashpage, 1);
	trashpage = NULL;
	}
	for (i = 0, lp = lock_list; i < NLOCKS; i++, lp++) {
	lp->allocf = 0;
	if (lp->page != NULL) {
	    cg6_freepages(lp->page, 1);
	    lp->page = NULL;
	    mutex_destroy(&lp->mutex);

#ifdef	COMMENT
	    cv_destory(&lp->cv);
#endif				/* COMMENT */
	}
	}

	if (lock_mutex != NULL) {
	mutex_destroy(lock_mutex);
	kmem_free((void *) lock_mutex, sizeof (*lock_mutex));
	lock_mutex = NULL;
	}
}



/*
 * search the lock_list list for the specified offset
 *
 */

/*ARGSUSED*/
static
struct seglock *
segcg6_findlock(off)
	off_t   off;
{
	register int i;

	if (lock_mutex == NULL)
	init_lock_mutex();
	mutex_enter(lock_mutex);

	if ((unsigned long) off < LOCK_OFFBASE) {
	mutex_exit(lock_mutex);
	return ((struct seglock *) NULL);
	}
	for (i = 0; i < NLOCKS; i++)
	if (off == lock_list[i].offset) {
	    mutex_exit(lock_mutex);
	    return (lock_list + i);
	}
	mutex_exit(lock_mutex);
	return ((struct seglock *) NULL);
}

#endif				/* LOCKPAGES */


STATIC  caddr_t
cg6_getpages(npages, flag)
	int    npages, flag;
{
	register caddr_t p1;

	p1 = kmem_zalloc(ptob(npages), flag);
	ASSERT(p1 != NULL && !((u_int) p1 & pageoffset));
	return (p1);
}


static void
cg6_freepages(ptr, size)
	void   *ptr;
	int    size;
{
	ASSERT2(ptr != NULL && !((u_int) ptr & pageoffset));
	kmem_free(ptr, ptob(size));
}

#if	LOCKPAGES
/*ARGSUSED*/
static int
segcg6_grabinfo(pp)		/* IOCTL */
	int    pp;
{
	int    zero = 0;

	return (copyout((caddr_t) & zero, (caddr_t) pp, (size_t) sizeof (int))
		? EFAULT : 0);
}

/*ARGSUSED*/
static int
segcg6_graballoc(pp)		/* IOCTL */
	caddr_t pp;
{
	register int i;
	register struct seglock *lp = lock_list;

	if (lock_mutex == NULL)
	init_lock_mutex();
	mutex_enter(lock_mutex);

	if (trashpage == NULL) {	/* for trashing unwanted writes */
	trashpage = cg6_getpages(1, KM_SLEEP);
	for (i = 0; i < NLOCKS; i++)	/* initialize offsets */
	    lock_list[i].offset = (off_t) (LOCK_OFFBASE + LOCK_PAGESIZE * i);
	}
	for (i = 0; i < NLOCKS; i++, lp++)
	if (lp->allocf == 0) {
	    lp->allocf = 1;
	    if (lp->page == (int *) NULL) {
		lp->page = (int *) cg6_getpages(1, KM_SLEEP);
		mutex_init(&lp->mutex, "cgsix_lp", MUTEX_DEFAULT, NULL);
		cv_init(&lp->cv, "cgsix_lp", CV_DEFAULT, NULL);
	    }
	    lp->cr.flag = 0;
	    lp->cl.flag = 0;
	    lp->cr.procp = curproc;
	    lp->cl.procp = NULL;
	    lp->cr.locksegp = NULL;
	    lp->cl.locksegp = NULL;
	    lp->cr.unlocksegp = NULL;
	    lp->cl.unlocksegp = NULL;
	    lp->owner = NULL;
	    lp->other = NULL;
	    lp->sleepf = 0;
	    *lp->page = 0;
	    i = (copyout((caddr_t) & lp->offset, (caddr_t) pp,
		(size_t) sizeof (int))) ? EFAULT : 0;
	    mutex_exit(lock_mutex);
	    return (i);
	}
	mutex_exit(lock_mutex);
	return (ENOMEM);
}

/*ARGSUSED*/
static int
segcg6_grabfree(pp)		/* IOCTL */
	caddr_t pp;
{
	register struct seglock *lp;
	int    lockoff;

	if (copyin(pp, (caddr_t) & lockoff, (size_t) sizeof (int)))
	return (EFAULT);

	if ((lp = segcg6_findlock((off_t) lockoff)) == NULL)
	return (EINVAL);

	mutex_enter(&lp->mutex);

	lp->cr.flag |= UNGRAB;
	lp->allocf = 0;
	if (lp->sleepf) { /* client will acquire the lock in this case */
	/* TODO */
	untimeout(lp->toutid);
	cv_broadcast(&lp->cv);
	}
	mutex_exit(&lp->mutex);
	return (0);
}

#endif				/* LOCKPAGES */


#if	CG6DEBUG
static
dump_segs(softc, cur)
	register struct cg6_softc *softc;
	register struct cg6_cntxt *cur;
{
	register struct seg *segp;
	register Segdrv_Data *segdat;
	register Segcg6_Data *sdp;
	register struct cg6_cntxt *ctx = &softc->shared_ctx;

	for (; ctx; ctx = ctx->link) {
	cmn_err(CE_CONT,
		"  ctx %x%s%s: link=%x, seg_list=%x, pid=%d, flag=%x\n",
		ctx, ctx == &softc->shared_ctx ? " (shared)" : "",
		ctx == cur ? "(!)" : "", ctx->link, ctx->seg_list,
		ctx->pid, ctx->flag);
	for (sdp = ctx->seg_list; sdp; sdp = sdp->link) {
	    segp = sdp->seg;
	    segdat = (Segdrv_Data *) segp->s_data;
	    cmn_err(CE_CONT, "   seg %x: sd=%x, link=%x, flag=%x, cntxtp=%x\n",
		    segp, sdp, sdp->link, sdp->flag, sdp->cntxtp);
	    cmn_err(CE_CONT, "    base=%x, size=%x, ofs=%x\n",
		    segp->s_base, segp->s_size, segdat->offset);
	}
	}
}

#endif	/* CG6DEBUG */

/*
 * Insert a segment into the segment list of a context:
 *
 * 1) find out which context this belongs in:
 *    search all contexts for a context that matches the current PID
 *    and for which no segments of this type (fbc/tec/fb) have yet
 *    been assigned.  If no such context is found, create one.
 * 2) insert into list
 */
static
ctx_seg_insert(seg)
	struct seg *seg;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;
	register struct cg6_cntxt *ctx;
	register struct cg6_cntxt *shared_ctx =
	&(getsoftc(minor(sdp->dev))->shared_ctx);

	if (sdp->flag & SEG_SHARED)
	ctx = shared_ctx;
	else {
	for (ctx = shared_ctx->link; ctx != NULL; ctx = ctx->link)
	    if (ctx->pid == curproc->p_pid &&
		(ctx->flag & sdp->flag & (SEG_FBCTEC | SEG_FB)) == 0) {
		break;		/* use this context */
	    }
	if (ctx == NULL) {	/* no match, create a new one */
	    ctx = (struct cg6_cntxt *)
		kmem_zalloc(sizeof (struct cg6_cntxt), KM_SLEEP);
	    ctx->link = shared_ctx->link;
	    shared_ctx->link = ctx;
	    ctx->pid = curproc->p_pid;
	    ctx->flag = 0;
	}
	}
	sdp->cntxtp = ctx;
	DEBUGF(4, (CE_CONT,
	    "ctx_seg_insert: seg=%x, sdp=%x, ctx=%x\n", seg, sdp, ctx));

	/* now that we have the context, link this segment into it */

	sdp->link = ctx->seg_list;
	ctx->seg_list = sdp;
	ctx->flag |= sdp->flag;
}

static Segcg6_Data *
cg6_sdp_alloc()
{
	register struct segcg6_data *sdp;

	sdp = (struct segcg6_data *)
	kmem_zalloc(sizeof (struct segcg6_data), KM_SLEEP);
	return (sdp);
}

/*
 * Create a device segment.  the lego context is initialized by the create args.
 * This code modified from /usr/src/uts/common/vm/seg_dev.c, segdev_create()
 * Only called from within a mutex.
 */
static int
segcg6_create(seg, argsp)
	struct seg *seg;		/* segment */
	void   *argsp;		/* old private data if this is a unmap() */
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;

	DEBUGF(3, (CE_CONT, "segcg6_create: seg=%x\n", seg));

	if (argsp != NULL) {	/* called from unmap */
	register Segcg6_Data *osdp = (Segcg6_Data *) argsp;

	sdp = cg6_sdp_alloc();
	sdp->flag = osdp->flag;
	sdp->cntxtp = osdp->cntxtp;
	sdp->dev = osdp->dev;
	segdat->client = (caddr_t) sdp;
	}
	sdp->seg = seg;		/* lego-specific */

	/* if this segment is part of a context, link it into that context */
	if (sdp->flag & SEG_CTXINIT)
	ctx_seg_insert(seg);

	DEBUGF(4, (CE_CONT, "segcg6_create returning 0\n"));
	DUMP_SEGS(4, getsoftc(minor(sdp->dev)), sdp->cntxtp);
	return (SEGDRV_CONTINUE);
}

/*
 * Duplicate seg and return new segment in newsegp. copy original lego context.
 * Derived from /usr/src/uts/common/vm/seg_dev.c, segdev_dup()
 */
static int
segcg6_dup(seg, newseg)
	struct seg *seg, *newseg;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;
	register Segcg6_Data *newsdp;
	register struct cg6_softc *softc = getsoftc(getminor(sdp->dev));

	DEBUGF(2, (CE_CONT, "segcg6_dup: seg=%x, newseg=%x\n", seg, newseg));

	newsdp = cg6_sdp_alloc();

	*newsdp = *sdp;
	segdat = (Segdrv_Data *) newseg->s_data;
	segdat->client = (caddr_t) newsdp;

	DEBUGF(4, (CE_CONT, "segcg6_dup done\n"));
	DUMP_SEGS(4, getsoftc(minor(sdp->dev)), sdp->cntxtp);
	return (SEGDRV_CONTINUE);
}

/*
 * Split a segment at addr for length len.
 */
/*ARGSUSED*/
static int
segcg6_unmap(seg, addr, len)
	register struct seg *seg;
	register caddr_t addr;
	u_int   len;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;
	static  segcg6_lockfree();

	DEBUGF(3, (CE_CONT,
		"segcg6_unmap seg=%x, addr=%x, len=%x\n", seg, addr, len));

/* JMP... do we need to do this? segcg6_free gets called after unmap */

#if	LOCKPAGES
	if (sdp->flag & SEG_LOCK)
	segcg6_lockfree(seg);
#endif				/* LOCKPAGES */


	DEBUGF(4, (CE_CONT, "segcg6_unmap done\n"));
	return (SEGDRV_CONTINUE);
}

/*
 * free a lego segment and clean up its context.
 */
static void
segcg6_free(seg)
	struct seg *seg;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;
	register struct cg6_softc *softc = getsoftc(getminor(sdp->dev));

	DEBUGF(4, (CE_CONT, "segcg6_free: seg %x: base=%x, size=%x\n",
	    seg, seg->s_base, seg->s_size));

	/*
	* if this segment was part of a context, remove it from the context's
	* segment list.  If the segment list becomes empty and the context is
	* not the shared context, remove that context from the context list.
	*/
	if (sdp->flag & SEG_CTXINIT) {
	register struct cg6_cntxt *ctx = sdp->cntxtp;
	register Segcg6_Data *ptr;

	if (ctx->seg_list != sdp) {
	    for (ptr = ctx->seg_list; ptr != NULL; ptr = ptr->link)
		if (ptr->link == sdp) {
		    ptr->link = sdp->link;
		    break;
		}
	} else {
	    ctx->seg_list = sdp->link;

	    /*
	    * segment was first item in list.  See if it was the last item
	    * too (i.e. list is now empty)
	    */
	    if (ctx != &softc->shared_ctx && ctx->seg_list == NULL) {
		register struct cg6_cntxt *ctxptr;

		if (softc->curcntxt == ctx)
		    softc->curcntxt = NULL;
		for (ctxptr = &softc->shared_ctx;
		    ctxptr != NULL;
		    ctxptr = ctxptr->link)
		    if (ctxptr->link == ctx) {
			ctxptr->link = ctx->link;
			kmem_free(ctx, sizeof (*ctx));
			break;
		    }
		ASSERT2(ctxptr != NULL);
	    }
	}
	}
	if (sdp->flag & SEG_VRT) {
	if (--softc->vrtmaps == 0)
	    softc->vrtflag &= ~CG6VRTCTR;
	}

#if	LOCKPAGES
	if (sdp->flag & SEG_LOCK)
	segcg6_lockfree(seg);
#endif				/* LOCKPAGES */

	kmem_free(sdp, sizeof (*sdp));

	DUMP_SEGS(4, softc, sdp->cntxtp);
}


/*
 * TODO hat_devload takes a devpage, but I don't know what it should be,
 * TODO so I'll use NULL for now.
 */
#define	CG6MAP(seg, addr, page)		\
	hat_devload((seg)->s_as->a_hat,	\
		    (seg)->s_as,	\
		    (addr),		\
		    NULL,		\
		    hat_getkpfnum((caddr_t)(page)),	\
		    PROT_READ|PROT_WRITE|PROT_USER, HAT_LOAD)

#ifdef	COMMENT
#define	CG6MAP(seg, addr, page)	segdrv_loadpages(seg, addr, (caddr_t)page, 1)
#endif				/* COMMENT */

#define	CG6UNMAP(segp)			\
	hat_unload((segp)->s_as,	\
		(segp)->s_base,	\
		(segp)->s_size);


#if	LOCKPAGES
/*ARGSUSED*/
static
segcg6_lockfree(seg)
	struct seg *seg;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;
	struct seglock *lp;
	struct segproc *np;

	if ((lp = segcg6_findlock((off_t) segdat->offset)) == NULL)
	return;
	mutex_enter(&lp->mutex);
	lp->cr.flag |= UNGRAB;

	/*
	* JMP null the pointers so that the timeout routine can detect that
	* they're no longer there
	*/

	np = &lp->cr;		/* JMP */

	if (seg == np->locksegp)	/* JMP */
	np->locksegp = NULL;	/* JMP */

	if (seg == np->unlocksegp)	/* JMP */
	np->unlocksegp = NULL;	/* JMP */

	np = &lp->cl;		/* JMP */

	if (seg == np->locksegp)	/* JMP */
	np->locksegp = NULL;	/* JMP */

	if (seg == np->unlocksegp)	/* JMP */
	np->unlocksegp = NULL;	/* JMP */

	if (lp->sleepf) {
	/* TODO */
	untimeout(lp->toutid);
	cv_broadcast(&lp->cv);
	}
	mutex_exit(&lp->mutex);
}

static void
segcg6_timeout(lp)
	struct seglock *lp;
{
	struct segproc *np;
	void    hat_devload();

	DEBUGF(4, (CE_CONT, "segcg6_timeout, lp=%x\n", lp));
	mutex_enter(&lp->mutex);
	np = &lp->cr;
	if (np->locksegp)		/* JMP */
	if (np->flag & LOCKMAP) {
	    CG6UNMAP(np->locksegp);
	    np->flag &= ~LOCKMAP;
	}
	if (np->unlocksegp) {	/* JMP */
	if (np->flag & UNLOCKMAP)
	    CG6UNMAP(np->unlocksegp);
	CG6MAP(np->unlocksegp, np->unlockaddr, lp->page);
	np->flag |= UNLOCKMAP;
	np->flag &= ~TRASHPAGE;
	}				/* JMP */
	np = &lp->cl;
	if (np->locksegp)		/* JMP */
	if (np->flag & LOCKMAP) {
	    CG6UNMAP(np->locksegp);
	    np->flag &= ~LOCKMAP;
	}
	if (np->unlocksegp) {
	if (np->flag & UNLOCKMAP)
	    CG6UNMAP(np->unlocksegp);
	CG6MAP(np->unlocksegp, np->unlockaddr, trashpage);
	np->flag |= (UNLOCKMAP | TRASHPAGE);
	}
	cv_broadcast(&lp->cv);
	mutex_exit(&lp->mutex);
}


/*
 * Handle lock segment faults here...
 *
 */

static int
segcg6_lockfault(seg, addr)
	register struct seg *seg;
	caddr_t addr;
{
	register struct seglock *lp;
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *current = (Segcg6_Data *) segdat->client;
	struct segproc *sp;
	void    hat_devload();
	void    hat_unload();
	extern int hz;
	int    s;

#if CG6DEBUG
	int    pid = curproc->p_pid;

#endif

	/*
	* here if someone faulted on a lock or unlock page.  There are several
	* cases:
	*
	* 1. no current lock
	*	a. current owner faulted validated mapping.
	*	b. non-owner faulted. make this process the owner
	*	    and continue as above.
	*
	* 2. there is a current lock.
	*	a. lock page
	*	    i. current owner faulted same as 1.a.
	*	    ii. non-owner faulted. invalidate owner's unlock
	*		mapping, bump sleep count, sleep.
	*	b. unlock page
	*	    i. current owner faulted, if there
	*		are sleepers, wake one, give owner trashpage mapping.
	*		if there are no sleepers, same as 1.b.i.
	*	    ii. non-owner faulted. shouldn't happen
	*/

	DEBUGF(5, (CE_CONT, "segcg6_lockfault: seg=%x, addr=%x, pid=%d\n",
	    seg, addr, curproc->p_pid));

	/* look up the segment in the lock_list */

	lp = segcg6_findlock((off_t) segdat->offset);
	if (lp == NULL)
	return (FC_MAKE_ERR(EFAULT));

	mutex_enter(&lp->mutex);

	/* has an ungrab occurred? */
	if (lp->cr.flag & UNGRAB) {
	CG6MAP(seg, addr, trashpage);
	mutex_exit(&lp->mutex);
	return (SEGDRV_HANDLED);
	}
	/* initialization necessary? */

	if (lp->cr.procp == curproc && lp->cr.locksegp == NULL) {
	lp->cr.locksegp = seg;
	lp->cr.lockaddr = addr;
	} else if (lp->cr.procp != curproc && lp->cl.locksegp == NULL) {
	lp->cl.procp = curproc;
	lp->cl.locksegp = seg;
	lp->cl.lockaddr = addr;
	} else if (lp->cr.procp == curproc && lp->cr.locksegp != seg) {
	lp->cr.unlocksegp = seg;
	lp->cr.unlockaddr = addr;
	} else if (lp->cl.procp == curproc && lp->cl.locksegp != seg) {
	lp->cl.unlocksegp = seg;
	lp->cl.unlockaddr = addr;
	}
	if (lp->owner == NULL) {
	if (lp->cr.procp == curproc) {	/* init */
	    lp->owner = &lp->cr;
	    lp->other = &lp->cl;
	} else {
	    lp->owner = &lp->cl;
	    lp->other = &lp->cr;
	}
	}
	if (*(int *) lp->page == 0) {	/* not locked */
	    ASSERT2(lp->sleepf == 0);
	    if (lp->owner->procp != curproc) {	/* make this the new owner */
		if (lp->owner->flag & LOCKMAP) {
		    CG6UNMAP(lp->owner->locksegp);
		}
		if (lp->owner->unlocksegp != NULL &&
		    lp->owner->flag & UNLOCKMAP) {
		    CG6UNMAP(lp->owner->unlocksegp);
		}
		lp->owner->flag &= ~(TRASHPAGE | UNLOCKMAP | LOCKMAP);
		sp = lp->owner;
		lp->owner = lp->other;
		lp->other = sp;
	    }
	    /* validate mapping */
	    if (seg == lp->owner->locksegp) {
		CG6MAP(seg, addr, lp->page);
		ASSERT2(lp->owner->lockaddr == addr);
		lp->owner->flag |= LOCKMAP;
	    } else {
		ASSERT2(seg == lp->owner->unlocksegp);
		CG6MAP(seg, addr, lp->page);
		ASSERT2(lp->owner->unlockaddr == addr);
		lp->owner->flag &= ~TRASHPAGE;
		lp->owner->flag |= UNLOCKMAP;
	    }

	    mutex_exit(&lp->mutex);
	    return (SEGDRV_HANDLED);
	}
	ASSERT2(*(int *) lp->page != 0);

	if (seg == lp->owner->locksegp) {	/* owner faulted on lock */
	    CG6MAP(seg, addr, lp->page);
	    ASSERT2(lp->owner->lockaddr == addr);
	    lp->owner->flag |= LOCKMAP;
	} else if (seg == lp->owner->unlocksegp) {
						/* owner faulted on unlock */
	    if (lp->sleepf <= 0) {
		ASSERT2(lp->sleepf == 0);
		CG6MAP(seg, addr, lp->page);
		ASSERT2(lp->owner->unlockaddr == addr);
		lp->owner->flag &= ~TRASHPAGE;
		lp->owner->flag |= UNLOCKMAP;
	    } else {
		CG6MAP(seg, addr, trashpage);
		ASSERT2(lp->owner->unlockaddr == addr);
		lp->owner->flag |= TRASHPAGE | UNLOCKMAP;
		untimeout(lp->toutid);
		cv_signal(&lp->cv);
	    }
	} else if (seg == lp->other->locksegp) {
						/* other faulted on lock */
	/* owner loses unlock mapping so we'll wake up later */
	    if (lp->owner->flag & UNLOCKMAP) {
		CG6UNMAP(lp->owner->unlocksegp);
		lp->owner->flag &= ~(TRASHPAGE | UNLOCKMAP);
	    }
	    ++lp->sleepf;

	    if (lp->cr.procp == curproc)	/* creator about to sleep */
		lp->toutid =
			timeout(segcg6_timeout, (caddr_t) lp, LOCKTIME * hz);

	    cv_wait(&lp->cv, &lp->mutex);	/* goodnight, gracie */
	    /* we wake up */
	    --lp->sleepf;

	    ASSERT2(lp->owner->procp != curproc);
	    if (lp->owner->flag & LOCKMAP) {
		CG6UNMAP(lp->owner->locksegp);
		lp->owner->flag &= ~LOCKMAP;
	    }
	    ASSERT2(lp->owner->unlocksegp != NULL);
	    if (lp->owner->unlocksegp != NULL &&
		(lp->owner->flag & (TRASHPAGE | UNLOCKMAP)) == UNLOCKMAP) {
		CG6UNMAP(lp->owner->unlocksegp);
		CG6MAP(lp->owner->unlocksegp, lp->owner->unlockaddr, trashpage);
		lp->owner->flag |= TRASHPAGE | UNLOCKMAP;
	    }
	    sp = lp->owner;
	    lp->owner = lp->other;
	    lp->other = sp;

	    /* validate mapping */
	    if (seg == lp->owner->locksegp) {
		CG6MAP(seg, addr, lp->page);
		ASSERT2(lp->owner->lockaddr == addr);
		lp->owner->flag |= LOCKMAP;
	    } else {
		ASSERT2(seg == lp->owner->unlocksegp);
		CG6MAP(seg, addr, lp->page);
		ASSERT2(lp->owner->unlockaddr == addr);
		lp->owner->flag &= ~TRASHPAGE;
		lp->owner->flag |= UNLOCKMAP;
	    }
	} else {			/* other faulted on unlock */
	    ASSERT2(seg == lp->other->unlocksegp);
	    CG6MAP(lp->other->unlocksegp, lp->other->unlockaddr, trashpage);
	    lp->other->flag |= TRASHPAGE | UNLOCKMAP;
	}

	mutex_exit(&lp->mutex);
	return (SEGDRV_HANDLED);
}

#endif				/* LOCKPAGES */


/*
 * Handle a fault on a lego segment.  The only tricky part is that only
 * one valid mapping at a time is allowed.  Whenever a new mapping is
 * called for, the current values of the TEC and FBC registers in the old
 * context are saved away, and the old values in the new context are
 * restored.
 */

/*ARGSUSED*/
static  faultcode_t
segcg6_fault(hat, seg, addr, len, type, rw)
	register struct hat *hat;
	register struct seg *seg;
	caddr_t addr;
	u_int   len;
	enum fault_type type;
	enum seg_rw rw;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;
	register Segcg6_Data *old;
	register struct cg6_softc *softc;
	register struct fbc *fbc;

	DEBUGF(4, (CE_CONT, "segcg6_fault: hat=%x, seg=%x, addr=%x, len=%x\n",
	    hat, seg, addr, len));

	if (type == F_PROT)		/* segdrv handles protection */
	return (SEGDRV_CONTINUE);

	if (type == F_SOFTLOCK)	/* segdrv handles locks */
	return (SEGDRV_CONTINUE);

	if (type == F_SOFTUNLOCK)	/* segdrv handles unlocks */
	return (SEGDRV_CONTINUE);

	/* protections will be handled by segdrv */

	ASSERT2(type == F_INVAL);

	if (sdp->flag & SEG_VRT)	/* just ordinary memory */
	return (SEGDRV_CONTINUE);

#if	LOCKPAGES
	if (sdp->flag & SEG_LOCK)
	return (segcg6_lockfault(seg, addr));
#endif				/* LOCKPAGES */

	softc = getsoftc(getminor(sdp->dev));

	/*
	* is this segment part of a context, and is that a different context
	* than the current one?
	*/
	mutex_enter(&softc->mutex);
	if (sdp->cntxtp && softc->curcntxt != sdp->cntxtp) {

	/*
	 * time to switch lego contexts.
	 */
	fbc = S_FBC(softc);

	/* first, blow away any current mappings */

	if (softc->curcntxt != NULL) {
	    register struct seg *segp;

	    DEBUGF(4, (CE_CONT, "unloading context %x, pid=%d\n",
		    softc->curcntxt, softc->curcntxt->pid));

	    for (old = softc->curcntxt->seg_list;
		old != NULL;
		old = old->link) {

		/*
		 * wipe out old valid mapping.
		 */
		segp = old->seg;
		hat_unload(segp->s_as, segp->s_base, segp->s_size);
	    }

	    /*
	    * switch hardware contexts: if and only if there is a legitimate
	    * context to restore.
	    */

	    if (softc->curcntxt->flag & SEG_FBCTEC)
		if (!cg6_cntxsave(fbc, S_TEC(softc), softc->curcntxt)) {
		    DEBUGF(1, (CE_CONT, "cgsix: context save failed\n"));
		    mutex_exit(&softc->mutex);
		    return (FC_HWERR);
		}
	}
	/* second, idle the chips */

	CDELAY(!(fbc->l_fbc_status & L_FBC_BUSY), CG6_FBC_WAIT);
	if (fbc->l_fbc_status & L_FBC_BUSY) {
	    DEBUGF(1, (CE_CONT, "cgsix: idle_cg6: status = %x\n",
		    fbc->l_fbc_status));

	    mutex_exit(&softc->mutex);
	    return (FC_HWERR);
	}
	DEBUGF(4, (CE_CONT, "loading context %x, pid=%d\n",
		    sdp->cntxtp, sdp->cntxtp->pid));

	if (sdp->cntxtp->flag & SEG_FBCTEC)
	    if (!cg6_cntxrestore(fbc, S_TEC(softc), sdp->cntxtp)) {
		DEBUGF(1, (CE_CONT, "cgsix: context restore failed\n"));
		mutex_exit(&softc->mutex);
		return (FC_HWERR);
	    }

	/*
	 * switch software "context"
	 */
	    softc->curcntxt = sdp->cntxtp;
	    {
		int	fcode;
		caddr_t	a;

		for (a = addr; a < addr + len; a += pagesize) {
		    fcode = segdrv_faultpage(hat, seg, a, NULL, type, rw, CRED());
		    if (fcode)
			break;
		}
		if (fcode == 0)
			fcode = SEGDRV_HANDLED;
		mutex_exit(&softc->mutex);
		return (fcode);
	    }
	}

	mutex_exit(&softc->mutex);
	return (SEGDRV_CONTINUE);
}

/* TODO: nuke this? */
/*ARGSUSED*/
STATIC int
segcg6_gettype(seg, addr)
	register struct seg *seg;
	caddr_t addr;
{
	register Segdrv_Data *segdat = (Segdrv_Data *) seg->s_data;
	register Segcg6_Data *sdp = (Segcg6_Data *) segdat->client;

	ASSERT(seg->s_as && RW_READ_HELD(&seg->s_as->a_lock));

	return ((sdp->flag == SEG_SHARED) ? MAP_SHARED : MAP_PRIVATE);
}




#undef	L_TEC_VDC_INTRNL0
#define	L_TEC_VDC_INTRNL0	0x8000
#undef	L_TEC_VDC_INTRNL1
#define	L_TEC_VDC_INTRNL1	0xa000


static
cg6_cntxsave(fbc, tec, saved)
	struct fbc *fbc;
	struct tec *tec;
	struct cg6_cntxt *saved;
{
	int    dreg;		/* counts through the data registers */
	u_int  *dp;			/* points to a tec data register */

	DEBUGF(5, (CE_CONT, "saving registers for %d\n", saved->pid));

	CDELAY(!(fbc->l_fbc_status & L_FBC_BUSY), CG6_FBC_WAIT);
	if (fbc->l_fbc_status & L_FBC_BUSY) {
	DEBUGF(1, (CE_CONT, "cgsix: idle_cg6: status = %x\n",
		    fbc->l_fbc_status));
	return (0);
	}

	/*
	* start dumping stuff out.
	*/
	saved->fbc.status = fbc->l_fbc_status;
	saved->fbc.clipcheck = fbc->l_fbc_clipcheck;
	saved->fbc.misc = fbc->l_fbc_misc;
	saved->fbc.x0 = fbc->l_fbc_x0;
	saved->fbc.y0 = fbc->l_fbc_y0;
	saved->fbc.x1 = fbc->l_fbc_x1;
	saved->fbc.y1 = fbc->l_fbc_y1;
	saved->fbc.x2 = fbc->l_fbc_x2;
	saved->fbc.y2 = fbc->l_fbc_y2;
	saved->fbc.x3 = fbc->l_fbc_x3;
	saved->fbc.y3 = fbc->l_fbc_y3;
	saved->fbc.rasteroffx = fbc->l_fbc_rasteroffx;
	saved->fbc.rasteroffy = fbc->l_fbc_rasteroffy;
	saved->fbc.autoincx = fbc->l_fbc_autoincx;
	saved->fbc.autoincy = fbc->l_fbc_autoincy;
	saved->fbc.clipminx = fbc->l_fbc_clipminx;
	saved->fbc.clipminy = fbc->l_fbc_clipminy;
	saved->fbc.clipmaxx = fbc->l_fbc_clipmaxx;
	saved->fbc.clipmaxy = fbc->l_fbc_clipmaxy;
	saved->fbc.fcolor = fbc->l_fbc_fcolor;
	saved->fbc.bcolor = fbc->l_fbc_bcolor;
	saved->fbc.rasterop = fbc->l_fbc_rasterop;
	saved->fbc.planemask = fbc->l_fbc_planemask;
	saved->fbc.pixelmask = fbc->l_fbc_pixelmask;
	saved->fbc.pattalign = fbc->l_fbc_pattalign;
	saved->fbc.pattern0 = fbc->l_fbc_pattern0;
	saved->fbc.pattern1 = fbc->l_fbc_pattern1;
	saved->fbc.pattern2 = fbc->l_fbc_pattern2;
	saved->fbc.pattern3 = fbc->l_fbc_pattern3;
	saved->fbc.pattern4 = fbc->l_fbc_pattern4;
	saved->fbc.pattern5 = fbc->l_fbc_pattern5;
	saved->fbc.pattern6 = fbc->l_fbc_pattern6;
	saved->fbc.pattern7 = fbc->l_fbc_pattern7;

/*
* the tec matrix and clipping registers are easy.
*/
	saved->tec.mv = tec->l_tec_mv;
	saved->tec.clip = tec->l_tec_clip;
	saved->tec.vdc = tec->l_tec_vdc;

	/*
	* the tec data registers are a little more non-obvious. internally, they
	* are 36 bits.  what we see in the register file is a 32-bit window onto
	* the underlying data register.  changing the data-type in the VDC gets
	* us either of two parts of the data register. the internal format is
	* opaque to us.
	*/
	tec->l_tec_vdc = (u_int) L_TEC_VDC_INTRNL0;
	for (dreg = 0, dp = &tec->l_tec_data00; dreg < 64; dreg++, dp++) {
	saved->tec.data[dreg][0] = *dp;
	}
	tec->l_tec_vdc = (u_int) L_TEC_VDC_INTRNL1;
	for (dreg = 0, dp = &tec->l_tec_data00; dreg < 64; dreg++, dp++) {
	saved->tec.data[dreg][1] = *dp;
	}
	return (1);
}

static
cg6_cntxrestore(fbc, tec, saved)
	struct fbc *fbc;
	struct tec *tec;
	struct cg6_cntxt *saved;
{
	int    dreg;
	u_int  *dp;

	DEBUGF(5, (CE_CONT, "restoring registers for %d\n", saved->pid));

	/*
	* reload the tec data registers.  see above for "how do they get 36 bits
	* in that itty-bitty int"
	*/
	tec->l_tec_vdc = (u_int) L_TEC_VDC_INTRNL0;
	for (dreg = 0, dp = &tec->l_tec_data00; dreg < 64; dreg++, dp++) {
	*dp = saved->tec.data[dreg][0];
	}
	tec->l_tec_vdc = (u_int) L_TEC_VDC_INTRNL1;
	for (dreg = 0, dp = &tec->l_tec_data00; dreg < 64; dreg++, dp++) {
	*dp = saved->tec.data[dreg][1];
	}

	/*
	* the tec matrix and clipping registers are next.
	*/
	tec->l_tec_mv = saved->tec.mv;
	tec->l_tec_clip = saved->tec.clip;
	tec->l_tec_vdc = saved->tec.vdc;

	/*
	* now the FBC vertex and address registers
	*/
	fbc->l_fbc_x0 = saved->fbc.x0;
	fbc->l_fbc_y0 = saved->fbc.y0;
	fbc->l_fbc_x1 = saved->fbc.x1;
	fbc->l_fbc_y1 = saved->fbc.y1;
	fbc->l_fbc_x2 = saved->fbc.x2;
	fbc->l_fbc_y2 = saved->fbc.y2;
	fbc->l_fbc_x3 = saved->fbc.x3;
	fbc->l_fbc_y3 = saved->fbc.y3;
	fbc->l_fbc_rasteroffx = saved->fbc.rasteroffx;
	fbc->l_fbc_rasteroffy = saved->fbc.rasteroffy;
	fbc->l_fbc_autoincx = saved->fbc.autoincx;
	fbc->l_fbc_autoincy = saved->fbc.autoincy;
	fbc->l_fbc_clipminx = saved->fbc.clipminx;
	fbc->l_fbc_clipminy = saved->fbc.clipminy;
	fbc->l_fbc_clipmaxx = saved->fbc.clipmaxx;
	fbc->l_fbc_clipmaxy = saved->fbc.clipmaxy;

	/*
	* restoring the attribute registers
	*/
	fbc->l_fbc_fcolor = saved->fbc.fcolor;
	fbc->l_fbc_bcolor = saved->fbc.bcolor;
	fbc->l_fbc_rasterop = saved->fbc.rasterop;
	fbc->l_fbc_planemask = saved->fbc.planemask;
	fbc->l_fbc_pixelmask = saved->fbc.pixelmask;
	fbc->l_fbc_pattalign = saved->fbc.pattalign;
	fbc->l_fbc_pattern0 = saved->fbc.pattern0;
	fbc->l_fbc_pattern1 = saved->fbc.pattern1;
	fbc->l_fbc_pattern2 = saved->fbc.pattern2;
	fbc->l_fbc_pattern3 = saved->fbc.pattern3;
	fbc->l_fbc_pattern4 = saved->fbc.pattern4;
	fbc->l_fbc_pattern5 = saved->fbc.pattern5;
	fbc->l_fbc_pattern6 = saved->fbc.pattern6;
	fbc->l_fbc_pattern7 = saved->fbc.pattern7;

	fbc->l_fbc_clipcheck = saved->fbc.clipcheck;
	fbc->l_fbc_misc = saved->fbc.misc;

	/*
	* lastly, let's restore the status
	*/
	fbc->l_fbc_status = saved->fbc.status;
	return (1);
}
