/*
 * Copyright (c) 1990 - 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)module_vik.c	1.23	92/10/15 SMI"

#include <sys/types.h>
#include <sys/machparam.h>
#include <sys/module.h>
#include <sys/mmu.h>
#include <sys/pte.h>
#include <vm/hat_srmmu.h>
#include <sys/async.h>
#include <sys/cpu.h>
#include <sys/reg.h>
#include <sys/cmn_err.h>

/*
 * Support for modules based on the
 * TI VIKING memory management unit
 *
 * To enable this module, declare this near the top of module_conf.c:
 *
 *	extern void	vik_module_setup();
 *
 * and add this line to the module_info table in module_conf.c:
 *
 *	{ 0xF0000000, 0x00000000, vik_module_setup },
 */

#ifndef	lint
extern void	vik_mmu_getasyncflt();
extern void	vik_mmu_chk_wdreset();
extern void	vik_pac_init();
extern int	mxcc_pac_parity_chk_dis();
extern void	vik_turn_cache_on();
extern u_int	probe_pte_0();
extern void	vik_mmu_log_module_err();
extern void	mxcc_mmu_log_module_err();
extern void	vik_mmu_flushctx();
extern void	vik_mmu_flushrgn();
extern void	vik_mmu_flushseg();
extern void	vik_mmu_flushpage();
extern void	vik_mmu_flushpagectx();
extern int	vik_mmu_writepte();
extern int	vik_mp_mmu_writepte();
extern void	vik_mmu_writeptp();
#else
void	vik_mmu_getasyncflt(){}
void	vik_mmu_chk_wdreset(){}
void	vik_pac_init(){}
int	mxcc_pac_parity_chk_dis(){}
void	vik_turn_cache_on(){}
u_int	probe_pte_0(){}
void	vik_mmu_log_module_err(){}
void	mxcc_mmu_log_module_err(){}
void	vik_mmu_flushctx(){}
void	vik_mmu_flushrgn(){}
void	vik_mmu_flushseg(){}
void	vik_mmu_flushpage(){}
void	vik_mmu_flushpagectx(){}
int	vik_mmu_writepte(){}
int	vik_mp_mmu_writepte(){}
void	vik_mmu_writeptp(){}
#endif

extern int vac;
extern int cache;
extern int use_cache;
extern int use_ec;
extern int use_mxcc_prefetch;
extern int use_multiple_cmds;
extern int use_mp;
extern int use_rdref_only;
extern int use_ic;
extern int use_dc;
extern int use_ec;
extern int use_store_buffer;
extern int use_table_walk;
extern int use_vik_prefetch;
extern int do_pg_coloring;
extern int use_page_coloring;

#define	MAX_NCTXS	(1 << 16)

#define	VIK_REV_1DOT2	1
#define	VIK_REV_2DOTX	2
#define	VIK_REV_3DOT0	3

int viking = 0;
int mxcc = 0;
u_int viking_setbits, viking_clrbits;
u_int mxcc_setbits, mxcc_clrbits;
int vik_rev_level = 0;

caddr_t vb63_fix_addr(struct regs *rp);
void vb18_save_mbit(u_int pte, struct pte *pteaddr);
u_int vb18_read_pte(struct pte *pteaddr, u_int new);
int viking_ropte_bug;

void
vik_pac_init()
{
	int revision;

	if (mxcc)
		vik_mxcc_init_asm(mxcc_clrbits, mxcc_setbits);
	vik_pac_init_asm(viking_clrbits, viking_setbits);

	/*
	 * Check revision level, and make vik_rev_level the lowest
	 * common denominator.  If we're a 1.2, also enable the
	 * ropte bug workaround.
	 */
	revision = get_vik_rev_level();
	if (revision < vik_rev_level) {
		vik_rev_level = revision;
		if (revision == VIK_REV_1DOT2)
			viking_ropte_bug = 1;
	}
}

void
vik_cache_on()
{
	/* caches were turned on in vik_pac_init() */
}

static int
vik_mmu_ltic(svaddr, evaddr)
	register char  *svaddr;
	register char  *evaddr;
{
	return (-1);
}

void		/*ARGSUSED*/
vik_module_setup(mcr)
	int	mcr;
{
	extern char *cache_mode;

	viking = 1;
	cache |= (CACHE_PAC | CACHE_PTAG | CACHE_WRITEBACK | CACHE_IOCOHERENT);
	if (mcr & CPU_VIK_MB) {
		v_mmu_writepte = vik_mmu_writepte;
		v_mmu_log_module_err = vik_mmu_log_module_err;
	} else {
		mxcc = 1;
		v_mmu_writepte = vik_mmu_writepte;
		v_mp_mmu_writepte = vik_mp_mmu_writepte;
		v_mmu_log_module_err = mxcc_mmu_log_module_err;
		v_pac_parity_chk_dis = mxcc_pac_parity_chk_dis;
	}
	v_mmu_writeptp = vik_mmu_writeptp;
	v_mmu_getasyncflt = vik_mmu_getasyncflt;
	v_mmu_chk_wdreset = vik_mmu_chk_wdreset;
	v_mmu_ltic = vik_mmu_ltic;
	v_pac_init = vik_pac_init;
	v_turn_cache_on = vik_cache_on;

	/*
	 * Indicate if we want page coloring.
	 * Setup the cache initialization bits.
	 */
	if (mxcc) {
		if (use_page_coloring)
			do_pg_coloring = 1;

		if (use_cache && use_ec)
			mxcc_setbits |= MXCC_CE;
		if (use_mxcc_prefetch)
			mxcc_setbits |= MXCC_PF;
		else
			mxcc_clrbits |= MXCC_PF;
		if (use_multiple_cmds)
			mxcc_setbits |= MXCC_MC;
		else
			mxcc_clrbits |= MXCC_MC;
		if (use_rdref_only)
			mxcc_setbits |= MXCC_RC;
		else
			mxcc_clrbits |= MXCC_RC;
		cache_mode = "SuperSPARC/SuperCache";
	} else
		cache_mode = "SuperSPARC";

	viking_setbits = CPU_VIK_SE;
	if (use_cache) {
		if (use_ic)
			viking_setbits |= CPU_VIK_IE;
		if (use_dc)
			viking_setbits |= CPU_VIK_DE;
	}
	if (use_vik_prefetch)
		viking_setbits |= CPU_VIK_PF;
	else
		viking_clrbits |= CPU_VIK_PF;
	if (use_table_walk && use_ec && mxcc)
		viking_setbits |= CPU_VIK_TC;
	else
		viking_clrbits |= CPU_VIK_TC;
	if (use_store_buffer)
		viking_setbits |= CPU_VIK_SB;
	else
		viking_clrbits |= CPU_VIK_SB;

	/*
	 * Use the maximum number of contexts available for Viking.
	 */
	nctxs = MAX_NCTXS;

	/*
	 * Check the viking version, and enable any workarounds.
	 */
	vik_rev_level = get_vik_rev_level();
	if (vik_rev_level == VIK_REV_1DOT2) {
		viking_ropte_bug = 1;
		nctxs = (1 << 12);
	}
	if (!mxcc)
		msi_sync_mode();
}

char    *mod_err_type[] = {
	"[err=0] ",
	"Uncorrectable Error ",
	"Timeout Error ",
	"Bus Error ",
	"Undefined Error ",
	"[err=5] ",
	"[err=6] ",
	"[err=7] ",
};


void
vik_mmu_log_module_err(afsr, afar0)
	u_int afsr;	/* MFSR */
	u_int afar0;	/* MFAR */
{
	if (afsr & MMU_SFSR_SB)
		cmn_err(CE_CONT, "?Store Buffer Error");
	cmn_err(CE_CONT, "?mfsr 0x%x\n", afsr);
	if (afsr & MMU_SFSR_FAV)
		cmn_err(CE_CONT, "?\tFault Virtual Address = 0x%x\n", afar0);
}

void
mxcc_mmu_log_module_err(afsr, afar0, aerr0, aerr1)
	u_int afsr;	/* MFSR */
	u_int afar0;	/* MFAR */
	u_int aerr0;	/* MXCC error register <63:32> */
	u_int aerr1;	/* MXCC error register <31:0> */
{
	void vik_mmu_print_sfsr();

	(void) vik_mmu_print_sfsr(afsr);
	if (afsr & MMU_SFSR_FAV)
		cmn_err(CE_CONT, "?\tFault Virtual Address = 0x%x\n", afar0);

	cmn_err(CE_CONT, "?MXCC Error Register:\n");
	if (aerr0 & MXCC_ERR_ME)
		cmn_err(CE_CONT, "?\tMultiple Errors\n");
	if (aerr0 & MXCC_ERR_AE)
		cmn_err(CE_CONT, "?\tAsynchronous Error\n");
	if (aerr0 & MXCC_ERR_CC)
		cmn_err(CE_CONT, "?\tCache Consistency Error\n");
	/*
	 * XXXXXX: deal with pairty error later, just log it now
	 *	   ignore ERROR<7:0> on parity error
	 */
	if (aerr0 & MXCC_ERR_CP)
		cmn_err(CE_CONT, "?\tE$ Parity Error\n");

	if (aerr0 & MXCC_ERR_EV) {

#ifdef notdef
	cmn_err(CE_CONT, "?\tRequested transaction: %s%s at %x:%x\n",
		aerr0&MXCC_ERR_S ? "supv " : "user ",
		ccop_trans_type[(aerr0&MXCC_ERR_CCOP) >> MXCC_ERR_CCOP_SHFT],
			aerr0 & MXCC_ERR_PA, aerr1);
#endif notdef
		cmn_err(CE_CONT,
			"?\tRequested transaction: %s CCOP %x at %x:%x\n",
			aerr0&MXCC_ERR_S ? "supv " : "user ",
			aerr0&MXCC_ERR_CCOP, aerr0 & MXCC_ERR_PA, aerr1);
		cmn_err(CE_CONT, "?\tError type: %s\n",
		    mod_err_type[(aerr0 & MXCC_ERR_ERR) >> MXCC_ERR_ERR_SHFT]);
	}
}

void
vik_mmu_print_sfsr(sfsr)
u_int	sfsr;
{
	cmn_err(CE_CONT, "?MMU sfsr=%x:", sfsr);
	switch (sfsr & MMU_SFSR_FT_MASK) {
	case MMU_SFSR_FT_NO: cmn_err(CE_CONT, "? No Error"); break;
	case MMU_SFSR_FT_INV: cmn_err(CE_CONT, "? Invalid Address"); break;
	case MMU_SFSR_FT_PROT: cmn_err(CE_CONT, "? Protection Error"); break;
	case MMU_SFSR_FT_PRIV: cmn_err(CE_CONT, "? Privilege Violation"); break;
	case MMU_SFSR_FT_TRAN: cmn_err(CE_CONT, "? Translation Error"); break;
	case MMU_SFSR_FT_BUS: cmn_err(CE_CONT, "? Bus Access Error"); break;
	case MMU_SFSR_FT_INT: cmn_err(CE_CONT, "? Internal Error"); break;
	case MMU_SFSR_FT_RESV: cmn_err(CE_CONT, "? Reserved Error"); break;
	default: cmn_err(CE_CONT, "? Unknown Error"); break;
	}
	if (sfsr) {
		cmn_err(CE_CONT, "? on %s %s %s at level %d",
			    sfsr & MMU_SFSR_AT_SUPV ? "supv" : "user",
			    sfsr & MMU_SFSR_AT_INSTR ? "instr" : "data",
			    sfsr & MMU_SFSR_AT_STORE ? "store" : "fetch",
			    (sfsr & MMU_SFSR_LEVEL) >> MMU_SFSR_LEVEL_SHIFT);
		if (sfsr & MMU_SFSR_BE)
			cmn_err(CE_CONT, "?\n\tM-Bus Bus Error");
		if (sfsr & MMU_SFSR_TO)
			cmn_err(CE_CONT, "?\n\tM-Bus Timeout Error");
		if (sfsr & MMU_SFSR_UC)
			cmn_err(CE_CONT, "?\n\tM-Bus Uncorrectable Error");
		if (sfsr & MMU_SFSR_UD)
			cmn_err(CE_CONT, "?\n\tM-Bus Undefined Error");
		if (sfsr & MMU_SFSR_P)
			cmn_err(CE_CONT, "?\n\tParity Error");
		if (sfsr & MMU_SFSR_CS)
			cmn_err(CE_CONT, "?\n\tControl Space Sccess Error");
		if (sfsr & MMU_SFSR_SB)
			cmn_err(CE_CONT, "?\n\tStore Buffer Error");
	}
	cmn_err(CE_CONT, "?\n");
}

/*
 * Fix some chip bugs that happen on faults.
 */
vik_fixfault(rp, addrp, fsr)
	struct regs *rp;
	caddr_t *addrp;
	u_int fsr;
{
	u_int fault_type;

	/*
	 * Viking sometimes gets confused and latches the wrong mfar (fault
	 * address) register under certain circumstances.  There are three
	 * known cases.
	 *
	 *	mfar1 and mfar3 occur with the following code sequence:
	 *
	 *	{call}{ba}{jmpl}	dest
	 *	{st}{ld}{swap}{ldstub}	addr
	 *
	 *	In mfar1 this sequence is near the end of a page and occurs
	 *	in conjuction with the prefetcher doing a table-walk on the
	 *	next page.
	 *	In mfar3 this sequence is preceded by a st instruction that
	 *	also does a table-walk.
	 *	mfar2 only occurs on system with demaps, so 4m is not affected.
	 *
	 * What happens is the call to dest causes a table walk and
	 * the store to addr gets a protection or privilege violation
	 * with a TLB hit.
	 *
	 * Under these conditions, the MFAR (fault address register) could
	 * latch the address of dest instead of addr.  This could fool the
	 * kernel into thinking that the user was trying to write his own
	 * text and cause a core dump.
	 *
	 * Since the 4m cases all occur with MFAR equal to NPC, we recompute
	 * the address when this happens on protection and privilege
	 * violations.
	 * See bugids 1096030 for more details.
	 */
	fault_type = X_FAULT_TYPE(fsr);
	if (rp->r_npc == (int)*addrp &&
	    (fault_type == FT_PROT_ERROR || fault_type == FT_PRIV_ERROR)) {
		caddr_t tmp = vb63_fix_addr(rp);

		if (tmp != (caddr_t)-1)
			*addrp = tmp;
	}
}

/*
 * Disassemble instruction at r_pc and return the effective address if
 * it's a memory access instruction, or -1 if it isn't.  Used to correct
 * MFAR when viking hits bug 63.
 */
caddr_t
vb63_fix_addr(rp)
	struct regs *rp;
{
	register u_int inst;
	u_int rs1, rs2;
	register u_int *rgs;		/* pointer to struct regs */
	register u_int *rw;		/* pointer to frame */
	u_int addr;
	int kpc;

	kpc = rp->r_pc > KERNELBASE;
	if (kpc) {
		inst = *(u_int *)rp->r_pc;
		flush_windows();
	} else {
		if ((inst = fuword((caddr_t)rp->r_pc)) == -1)
			return ((caddr_t)-1);
		flush_user_windows_to_stack();
	}

	/*
	 * Implement workaround only for memory operations (format == 3),
	 * since viking doesn't support coprocessor instructions.
	 */
	if (((inst >> 30) != 0x3) || (((inst >> 23) & 0x3) == 3))
		return ((caddr_t)-1);

	rgs = (u_int *)&rp->r_y;	/* globals and outs */
	rw = (u_int *)rp->r_sp;		/* ins and locals */

	/* generate first operand rs1 */
	if (getkureg(rgs, rw, (inst >> 14) & 0x1f, &rs1, kpc) != 0)
		return ((caddr_t)-1);
	/* check immediate bit and use immediate field or reg (rs2) */
	if ((inst >> 13) & 1) {
		register int imm;
		imm = inst & 0x1fff;	/* mask out immediate field */
		imm <<= 19;		/* sign extend it */
		imm >>= 19;
		addr = rs1 + imm;
	} else {
		if (getkureg(rgs, rw, inst & 0x1f, &rs2, kpc) != 0)
			return ((caddr_t)-1);
		addr = rs1 + rs2;
	}
	return ((caddr_t)addr);
}

/*
 * Register read support for vb63_fix_addr().
 */
static int
getkureg(rgs, rw, reg, val, kernelregs)
	u_int *rgs, *rw, reg, *val;
	int kernelregs;
{
	if (reg == 0)
		*val = 0;
	else if (reg < 16)
		*val = rgs[reg];
	else {
		if (kernelregs)
			*val = rw[reg - 16];
		else if ((*val = fuword((caddr_t)&rw[reg - 16])) == -1 &&
		    fubyte((caddr_t)&rw[reg - 16]) == -1)
			return (-1);
	}
	return (0);
}

/*
 * get viking revision level
 *
 * implements the following table:
 *
 *	Viking Rev	PSR version	MCR version	JTAG
 *	----------	-----------	-----------	----
 *
 *	1.2		0x40		0x00		0
 *	2.x		0x41		0x00		0
 *	3.0		0x40		0x01		>0
 */
get_vik_rev_level()
{
	u_int psr_version, mcr_version, version;

	psr_version = (getpsr() >> 24) & 0xf;
	mcr_version = (mmu_getcr() >> 24) & 0xf;
	if (psr_version)
		version = VIK_REV_2DOTX;
	else if (mcr_version)
		version = VIK_REV_3DOT0;
	else
		version = VIK_REV_1DOT2;
	return (version);
}

/*
 * The UP version of the viking writepte function.
 *
 * This routine must workaround the following bug which occurs on mbus
 * mode vikings.
 *
 *  1.  Viking is executing a 2-instruction group and one of the
 *	instructions is a ld from non-cacheable memory.
 *
 *  2.  An interrupt arrives which causes the 2-instruction group
 *	to be broken and holds the pipe.
 *
 *  3.  Between 1-5 cycles after Viking receives the data from the
 *	non-cached load, an IO device issues a read request to main
 *	memory which hits in the Viking data cache. This forces Viking
 *	to supply the data to the IO and this is where the trouble
 *	starts.
 *
 *  4.  The Viking pipeline is first held because of the interrupt and
 *	because the non-cached load is in progress. The pipe should
 *	be allowed to advance when the data is returned but it can't
 *	because of the IO device read which hits in the Viking data
 *	cache. This confuses Viking and results in two errors:
 *
 *	- Viking supplies the non-cached data as the first
 *		doubleword of the IO data. This is wrong.
 *
 *	- Viking supplies the wrong half of the MBus doubleword
 *		as the non-cached data.
 *
 * The workaround employed here is to use mmu_readpte() to ld the ptes.
 * This function has been specially coded in assembly to force the
 * ld instruction into its own instruction group.
 */
vik_mmu_writepte(pte, value, addr, level, cxn, rmkeep)
	struct pte *pte;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
	u_int rmkeep;
{
	u_int old;

	ASSERT((rmkeep & ~PTE_RM_MASK) == 0);
	if (viking_ropte_bug)
		old = vb18_read_pte(pte, value);
	else
		mmu_readpte(pte, &old);
	value |= old & rmkeep;
	swapl(value, pte);
	if (PTE_ETYPE(old) == MMU_ET_PTE && cxn != -1)
		srmmu_tlbflush(level, addr, cxn);
	if (viking_ropte_bug)
		vb18_save_mbit(value, pte);
	return (old & PTE_RM_MASK);
}

/*
 * The MP version of the viking writepte function.
 *
 * In order to avoid race conditions with other processors that might
 * be accessing the same pte, we first invalidate the pte in memory
 * before writing the new one.  An assumption here is that there will
 * be no problems caused if another processor table walks the invalid pte.
 *
 * Another assumption here is that vikings with the non-cached ld bug
 * will never be seen in mbus mode on mp systems.
 */
vik_mp_mmu_writepte(pte, value, addr, level, cxn, rmkeep)
	struct pte *pte;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
	u_int rmkeep;
{
	u_int *ipte, old;
	int nvalid, local, operms, nperms;
	extern u_int srmmu_perms[];

	ASSERT((rmkeep & ~PTE_RM_MASK) == 0);
	ipte = (u_int *)pte;
	if (viking_ropte_bug)
		old = vb18_read_pte(pte, value);
	else
		old = *ipte;
	/*
	 * If the old pte is valid and it's in a valid context, we need to
	 * flush some tlbs in order to make it disappear.  If both the
	 * new and the old pte are valid, and the new pte's permissions are
	 * a superset of the old pte's permissions, we only need to flush
	 * the local processor's tlb since other processors will update
	 * their tlbs if they fault on the old pte's entry.  Otherwise,
	 * we must flush every processors's tlb.
	 */
	if (PTE_ETYPE(old) == MMU_ET_PTE && cxn != -1) {
		nvalid = PTE_ETYPE(value) == MMU_ET_PTE;
		operms = srmmu_perms[(old & PTE_PERMMASK) >> PTE_PERMSHIFT];
		nperms = srmmu_perms[(value & PTE_PERMMASK) >> PTE_PERMSHIFT];
		local = nvalid && (operms & nperms) == operms &&
			rmkeep == PTE_RM_MASK;
		do {
			old |= swapl(MMU_STD_INVALIDPTE, ipte);
			if (local) {
				LOCAL_PROLOG;
				srmmu_tlbflush(level, addr, cxn);
				LOCAL_EPILOG;
			} else {
				XCALL_PROLOG;
				srmmu_tlbflush(level, addr, cxn);
				XCALL_EPILOG;
			}
		} while (*ipte != MMU_STD_INVALIDPTE);
	}
	value |= old & rmkeep;
	swapl(value, ipte);
	if (viking_ropte_bug)
		vb18_save_mbit(value, pte);
	return (old & PTE_RM_MASK);
}

/*
 * The viking writeptp function.
 */
void
vik_mmu_writeptp(ptp, value, addr, level, cxn)
	struct ptp *ptp;
	u_int value;
	caddr_t addr;
	int level;
	int cxn;
{
	u_int old;

	old = swapl(value, (u_int *)ptp);
	if (PTE_ETYPE(old) == MMU_ET_PTP && cxn != -1) {
		XCALL_PROLOG;
		srmmu_tlbflush(level, addr, cxn);
		XCALL_EPILOG;
	}
}

/*
 * A bug in the mmu (Viking parts < 2.2) sets the M bit on a store to
 * read-only page.  The initial workaround was to ignore the M bit when
 * reading a pte if the mapping was read-only.  This leaves open the
 * possibility of losing the M bit when a modified page has its
 * protection changed from read/write to read-only.
 *
 * Instead of having srmmu_ptesync ignore the M bit for read-only pages,
 * we have srmmu_update_pte call the routines below to fix up the pte
 * before returning it to srmmu_ptesync.  In one case srmmu_ptesync
 * reads the pte directly, so it uses vb18_read_pte() to get the correct
 * M bit info.
 *
 * The basic idea is to store the M bit from the pte into the
 * corresponding hme when the pte is updated.  Later when the
 * srmmu_ptesync gets the M bit, the pte M bit is ignored if the mapping
 * is read-only and the M bit saved in the hme is used.
 */

/*
 * Save the M bit in the hme if the pte is valid, otherwise
 * clear the M bit in the hme.
 */
void
vb18_save_mbit(u_int pte, struct pte *pteaddr)
{
	ASSERT(pteaddr >= ptes && pteaddr < eptes);

	if (PTE_ETYPE(pte) == MMU_ET_PTE)
		ptetohme(pteaddr)->hme_impl = ((pte & PTE_MOD_MASK) != 0);
	else
		ptetohme(pteaddr)->hme_impl = 0;
}

/*
 * Read a pte using the M bit info in the hme, if necessary, to
 * return the correct modified status.
 */
u_int
vb18_read_pte(struct pte *pteaddr, u_int new)
{
	struct hment *hme;
	u_int pte, fixpte;
	int ro, nro;

	ASSERT(pteaddr >= ptes && pteaddr < eptes);

	mmu_readpte(pteaddr, &pte);
	hme = ptetohme(pteaddr);
	ro = PTE_ETYPE(pte) == MMU_ET_PTE && !((pte >> 2) & 1);
	nro = PTE_ETYPE(new) == MMU_ET_PTE && !((new >> 2) & 1);

	/*
	 * If it's a ro pte:
	 *   Kill any bogus mbits in the pte or in the return value
	 *   If we have a saved mbit in the hme, add it back to the return value
	 *	If the new pte is rw, transfer the saved mbit back to the pte
	 * If going from rw to ro:
	 *   Save the current mbit in the hme so we can safely quash any
	 *   subsequent mbits set by the hw bug
	 * Kill saved mbit when the pte is invalidated
	 */
	if (ro) {
		pte &= ~PTE_MOD_MASK;
		fixpte = pte;
		if (hme->hme_impl) {
			pte |= PTE_MOD_MASK;
			if (!nro)
				fixpte |= PTE_MOD_MASK;
		}
		*(u_int *)pteaddr = fixpte;
	} else if (nro)
		hme->hme_impl = (pte & PTE_MOD_MASK) != 0;
	if (new == MMU_STD_INVALIDPTE)
		hme->hme_impl = 0;
	return (pte);
}
