/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)hwbcopy.c	1.14	92/10/01 SMI"

#include <sys/types.h>
#include <sys/bcopy_if.h>
#include <sys/cmn_err.h>
#include <sys/psw.h>

#define	BLOCK_SIZE	64
#define	BLOCKS_PER_PAGE	((1 << MMU_STD_FIRSTSHIFT) / BLOCK_SIZE)

extern longlong_t	xdb_cc_ssar_get(void);
extern void		xdb_cc_ssar_set(longlong_t src);
extern longlong_t	xdb_cc_sdar_get(void);
extern void		xdb_cc_sdar_set(longlong_t src);
extern void		xdb_cc_sdr_set(longlong_t *data);
extern u_short		xdb_cc_ipr_get(void);
extern u_int		disable_traps(void);
extern void		enable_traps(u_int psr_value);

#define	psr2pil(psr)	spltoipl(psr)
#define	pil2mask(psr)	((1 << pil) - 1)

#define	SIGN_CHECK(card64)	((u_int)(card64 >> 32) & (1U << 31))

#define	OPTIMIZER_BUG
#ifdef	OPTIMIZER_BUG
/*
 * An optimizer bug forces us to hand translate these routines,
 * they can be found in sun4d/ml/bcopy_inner.s
 */
extern void hwbc_scan(u_int blks, paddr64_t src);
extern void hwbc_fill(u_int blks, paddr64_t dest, paddr64_t pattern);
extern void hwbc_copy(u_int blks, paddr64_t src, paddr64_t dest);
#else	/* OPTIMIZER_BUG */

/*
 * (physical) block scan, fill, & copy primitives
 * these are a bit sensitive because they operate with traps disabled
 */
static void
hwbc_scan(u_int blks, paddr64_t src)
{
	while (blks != 0) {
		u_int psr = disable_traps();
		u_int pil = psr2pil(psr);
		u_int mask = pil2mask(pil);

		while (blks != 0) {
			xdb_cc_ssar_set(src);
			src += BLOCK_SIZE;
			blks--;
			if  ((xdb_cc_ipr_get() & mask) != 0) {
				break;
			}
		}

		while (SIGN_CHECK(xdb_cc_ssar_get()) == 0) { }
		enable_traps(psr);
	}
}

static void
hwbc_fill(u_int blks, paddr64_t dest, paddr64_t pattern)
{
	while (blks != 0) {
		u_int psr = disable_traps();
		u_int pil = psr2pil(psr);
		u_int mask = pil2mask(pil);

		xdb_cc_ssar_set(pattern);	/* stateful */

		while (blks != 0) {
			xdb_cc_sdar_set(dest);
			dest += BLOCK_SIZE;
			blks--;
			if  ((xdb_cc_ipr_get() & mask) != 0) {
				break;
			}
		}

		while (SIGN_CHECK(xdb_cc_sdar_get()) == 0) { }
		enable_traps(psr);
	}
}

static void
hwbc_copy(u_int blks, paddr64_t src, paddr64_t dest)
{
	while (blks != 0) {
		u_int psr = disable_traps();
		u_int pil = psr2pil(psr);
		u_int mask = pil2mask(pil);

		while (blks != 0) {
			xdb_cc_ssar_set(src);
			xdb_cc_sdar_set(dest);
			src += BLOCK_SIZE;
			dest += BLOCK_SIZE;
			blks--;

			if  ((xdb_cc_ipr_get() & mask) != 0) {
				break;
			}
		}

		while (SIGN_CHECK(xdb_cc_ssar_get()) == 0) { }
		while (SIGN_CHECK(xdb_cc_sdar_get()) == 0) { }
		enable_traps(psr);
	}
}
#endif	/* OPTIMIZER_BUG */

#include <sys/pte.h>
#include <vm/hat.h>

#define	PFN_ENLARGE(pfn) \
	((u_longlong_t) pfn << MMU_STD_FIRSTSHIFT)

static char hwbc_zero_buf[2*BLOCK_SIZE] = { 0, };
static paddr64_t hwbc_zeroes = 0;


/*
 * physical page/block - scan, fill, zero, & copy primitives
 */
static void
page_scan(u_int pfn)
{
	u_int blks = BLOCKS_PER_PAGE;
	paddr64_t src = PFN_ENLARGE(pfn);

	hwbc_scan(blks, src);
}

static void
page_zero(u_int pfn)
{
	u_int blks = BLOCKS_PER_PAGE;
	paddr64_t dest = PFN_ENLARGE(pfn);
	paddr64_t pattern = hwbc_zeroes;

	hwbc_fill(blks, dest, pattern);
}

static void
page_fill(u_int pfn, paddr64_t pattern)
{
	u_int blks = BLOCKS_PER_PAGE;
	paddr64_t dest = PFN_ENLARGE(pfn);

	hwbc_fill(blks, dest, pattern);
}

static void
page_copy(u_int spfn, u_int dpfn)
{
	u_int blks = BLOCKS_PER_PAGE;
	paddr64_t src = PFN_ENLARGE(spfn);
	paddr64_t dest = PFN_ENLARGE(dpfn);

	hwbc_copy(blks, src, dest);
}

static void
blk_scan(u_int blks, paddr64_t src)
{
}

static void
blk_zero(u_int blks, paddr64_t dest)
{
}

static void
blk_fill(u_int blks, paddr64_t dest, paddr64_t pattern)
{
}

static void
blk_copy(u_int blks, paddr64_t src, paddr64_t dest)
{
}

bcopy_if_t hwbc_object = {
	/* version */	BCOPY_IF_VERSION,
	/* blksize */	BLOCK_SIZE,
	/* pagescan */	page_scan,
	/* pagezero */	page_zero,
	/* pagefill */	page_fill,
	/* pagecopy */	page_copy,
	/* blkscan */	blk_scan,
	/* blkzero */	blk_zero,
	/* blkfill */	blk_fill,
	/* blkcopy */	blk_copy
};

/*
 * For now turn on bcopy debugging if the kernel was built with
 * DEBUG defined, but later we won't turn on HWBCOPY_DEBUG at all
 * but will leave the code here (and #ifdef'd) for reference.
 */
#ifdef DEBUG
#define	HWBCOPY_DEBUG
#endif

/*
 * initialize 'hwbc_zeroes' to a hardware block address for 'hwbc_zero_buf',
 * has to deal with alignment issues; also one-time check some invariants.
 */
static void
hwbc_init(void)
{
	u_int mask = ~(BLOCK_SIZE - 1);	/* mask for blk alignment */
	char *base = (char *)((int) &hwbc_zero_buf[BLOCK_SIZE] & mask);
	u_int residue = (u_int) base & MMU_STD_FIRSTMASK;
	u_int hwbc_page = hat_getkpfnum(base);

	ASSERT(MMU_STD_FIRSTSHIFT == 12);
	ASSERT(MMU_STD_FIRSTMASK == ((1 << MMU_STD_FIRSTSHIFT) - 1));

	hwbc_zeroes = (1ULL << 36);	/* ssar&sdar Cacheable bit */
	hwbc_zeroes |= residue;
	hwbc_zeroes |= PFN_ENLARGE(hwbc_page);

#ifdef	HWBCOPY_DEBUG
	{
		static void hwbc_selftest(void);
		hwbc_selftest();
	}
#endif	/* HWBCOPY_DEBUG */

	/*
	 * All set, let 'er rip.
	 */
	if (hwbc_object.bc_version == bcopy_version) {
		cmn_err(CE_CONT, "?hardware block copy enabled\n");
		bcopy_if = &hwbc_object;
	} else
		cmn_err(CE_NOTE, "bcopy module version mismatch, "
		    "hardware block copy disabled");
}

#ifdef	HWBCOPY_DEBUG
#include <sys/kmem.h>
#include <sys/promif.h>

extern void debug_enter(char *msg);

static u_int
hwbc_mem_pfn(caddr_t p)
{
	u_int cacheable = (1 << (36 - MMU_STD_FIRSTSHIFT));
	u_int pfn = cacheable | hat_getkpfnum(p);
	/* assume the page is locked down! */
	return (pfn);
}

static void
hwbc_selftest(void)
{
	u_int one_page = BLOCKS_PER_PAGE * BLOCK_SIZE;
	caddr_t chunk = kmem_alloc(3 * one_page, KM_NOSLEEP);
	caddr_t from_buf = (caddr_t)
		(((u_int) chunk + one_page) & ~MMU_STD_FIRSTMASK);
	caddr_t to_buf = from_buf + one_page;
	u_int spfn = hwbc_mem_pfn(from_buf);
	u_int dpfn = hwbc_mem_pfn(to_buf);

	int i;

	for (i = 0; i < one_page; i++) {
		from_buf[i] = (i & 0xff);
	}

	cmn_err(CE_CONT, "?page_copy self-test: ");
	page_copy(spfn, dpfn);
	cmn_err(CE_CONT, "?verifying... ");

	for (i = 0; i < one_page; i++) {
		u_char byte = to_buf[i];
		if (byte != (i & 0xff)) {
			debug_enter("page_copy bug?");
		}
	}

	cmn_err(CE_CONT, "?done\n");

	cmn_err(CE_CONT, "?page_zero self-test: ");
	page_zero(dpfn);
	cmn_err(CE_CONT, "?verifying... ");

	for (i = 0; i < one_page; i++) {
		u_char byte = to_buf[i];
		if (byte != 0) {
			debug_enter("page_zero bug?");
		}
	}

	cmn_err(CE_CONT, "?done\n");

	cmn_err(CE_CONT, "?page_scan self-test: ");
	page_scan(spfn);
	cmn_err(CE_CONT, "?done\n");

	kmem_free(chunk, 3 * one_page);
}
#endif	/* HWBCOPY_DEBUG */


/*
 * loadable module wrapper
 */
#include <sys/errno.h>
#include <sys/modctl.h>

extern struct mod_ops mod_miscops;

static struct modlmisc modlmisc = {
	&mod_miscops, "TMS390Z55 XBus Block Copy support"
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlmisc, NULL
};

static int
_init(void)
{
	hwbc_init();
	return (mod_install(&modlinkage));
}

static int never_unload = 1;

static int
_fini(void)
{
	if (never_unload != 0)		/* Beat the reaper */
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

static int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}
