/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)vm_machdep.c	1.27	92/09/26 SMI"

/*
 * UNIX machine dependent virtual memory support.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/cpuvar.h>
#include <sys/disp.h>
#include <sys/vm.h>
#include <sys/mman.h>
#include <sys/vnode.h>
#include <sys/cred.h>
#include <sys/exec.h>
#include <sys/exechdr.h>

#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/seg_vn.h>
#include <vm/page.h>
#include <vm/seg_kmem.h>

#include <sys/mmu.h>
#include <sys/pte.h>
#include <sys/cpu.h>
#include <sys/vm_machparam.h>

#include <vm/hat_srmmu.h>

/*
 * Handle a pagefault.
 */
faultcode_t
pagefault(addr, type, rw, iskernel)
	register caddr_t addr;
	register enum fault_type type;
	register enum seg_rw rw;
	register int iskernel;
{
	register struct as *as;
	register struct proc *p;
	register faultcode_t res;
	klwp_id_t lwp = ttolwp(curthread);
	caddr_t base;
	u_int len;
	int err;

	if (iskernel) {
		as = &kas;
	} else {
		p = lwp->lwp_procp;
		as = p->p_as;
	}

	/*
	 * Dispatch pagefault.
	 */
	res = as_fault(as->a_hat, as, addr, 1, type, rw);

	/*
	 * If this isn't a potential unmapped hole in the user's
	 * UNIX data or stack segments, just return status info.
	 */
	if (!(res == FC_NOMAP && iskernel == 0))
		return (res);

	/*
	 * Check to see if we happened to faulted on a currently unmapped
	 * part of the UNIX data or stack segments.  If so, create a zfod
	 * mapping there and then try calling the fault routine again.
	 */
	base = p->p_brkbase;
	len = p->p_brksize;

	if (addr < base || addr >= base + len) {		/* data seg? */
		base = (caddr_t)((caddr_t)USRSTACK - p->p_stksize);
		len = p->p_stksize;
		if (addr < base || addr >= (caddr_t)USRSTACK) {	/* stack seg? */
			/* not in either UNIX data or stack segments */
			return (FC_NOMAP);
		}
	}

	as_rangelock(as);
	if (as_gap(as, NBPG, &base, &len, AH_CONTAIN, addr) != 0) {
		/*
		 * Since we already got an FC_NOMAP return code from
		 * as_fault, there must be a hole at `addr'.  Therefore,
		 * as_gap should never fail here.
		 */
		panic("pagefault as_gap");
	}

	err = as_map(as, base, len, segvn_create, zfod_argsp);
	as_rangeunlock(as);
	if (err)
		return (FC_MAKE_ERR(err));

	return (as_fault(as->a_hat, as, addr, 1, F_INVAL, rw));
}

/*
 * map_addr() is the routine called when the system is to
 * chose an address for the user.  We will pick an address
 * range which is just below the current stack limit.  The
 * algorithm used for cache consistency on machines with virtual
 * address caches is such that offset 0 in the vnode is always
 * on a shm_alignment'ed aligned address.  Unfortunately, this
 * means that vnodes which are demand paged will not be mapped
 * cache consistently with the executable images.  When the
 * cache alignment for a given object is inconsistent, the
 * lower level code must manage the translations so that this
 * is not seen here (at the cost of efficiency, of course).
 *
 * addrp is a value/result parameter.
 *	On input it is a hint from the user to be used in a completely
 *	machine dependent fashion.  We decide to completely ignore this hint.
 *
 *	On output it is NULL if no address can be found in the current
 *	processes address space or else an address that is currently
 *	not mapped for len bytes with a page of red zone on either side.
 *	If align is true, then the selected address will obey the alignment
 *	constraints of a vac machine based on the given off value.
 */
/*ARGSUSED*/
void
map_addr(addrp, len, off, align)
	caddr_t *addrp;
	register u_int len;
	off_t off;
	int align;
{
	register struct proc *p = curproc;
	register struct as *as = p->p_as;
	register caddr_t addr;
	caddr_t base;
	u_int slen;

	base = p->p_brkbase;
	slen = (caddr_t)USRSTACK - u.u_rlimit[RLIMIT_STACK].rlim_cur - base;
	len = (len + PAGEOFFSET) & PAGEMASK;

	/*
	 * Redzone for each side of the request. This is done to leave
	 * one page unmapped between segments. This is not required, but
	 * it's useful for the user because if their program strays across
	 * a segment boundary, it will catch a fault immediately making
	 * debugging a little easier.
	 */
	len += 2 * PAGESIZE;

#ifdef VAC
	if (vac && align)
		len += 2 * shm_alignment;
#endif

	/*
	 * Look for a large enough hole starting below the stack limit.
	 * After finding it, use the upper part.  Addition of PAGESIZE is
	 * for the redzone as described above.
	 */
	if (as_gap(as, len, &base, &slen, AH_HI, (caddr_t)NULL) == 0) {
		addr = base + slen - len + PAGESIZE;
#ifdef VAC
		if (vac && align) {
			/*
			 * Adjust up to the next shm_alignment boundary, then
			 * up by the pos offset in shm_alignment from there.
			 */
			addr = (caddr_t)roundup((u_int)addr, shm_alignment);
			addr += off & (shm_alignment - 1);
		}
#endif
		*addrp = addr;
	} else {
		*addrp = ((caddr_t)NULL);	/* no more virtual space */
	}
}

/*
 * Determine whether [base, base+len] contains a mapable range of
 * addresses at least minlen long. base and len are adjusted if
 * required to provide a mapable range.
 */
int
valid_va_range(basep, lenp, minlen, dir)
	register caddr_t *basep;
	register u_int *lenp;
	register u_int minlen;
	register int dir;
{
	register caddr_t hi, lo;

	lo = *basep;
	hi = lo + *lenp;

	/*
	 * If hi rolled over the top, try cutting back.
	 */
	if (hi < lo) {
		if (0 - (u_int)lo + (u_int)hi < minlen)
			return (0);
		if (0 - (u_int)lo < minlen)
			return (0);
		*lenp = 0 - (u_int)lo;
	} else if (hi - lo < minlen)
		return (0);
	return (1);
}

/*
 * Determine whether [addr, addr+len] are valid user addresses.
 */
valid_usr_range(addr, len)
	register caddr_t addr;
	register u_int len;
{
	register caddr_t eaddr = addr + len;

	if (eaddr <= addr || addr >= (caddr_t)USRSTACK ||
	    eaddr > (caddr_t)USRSTACK)
		return (0);
	return (1);
}

/*
 * Move pages from one kernel virtual address to another.
 * Both addresses are assumed to reside in the Sysmap,
 * and size must be a multiple of PAGESIZE.
 */
pagemove(from, to, size)
	register caddr_t from, to;
	int size;
{
	register struct pte *fpte;

	if ((size % PAGESIZE) != 0)
		panic("pagemove");

	for (fpte = &Sysmap[mmu_btop((int)from - SYSBASE)]; size > 0;
	    size -= PAGESIZE, from += PAGESIZE,
	    to += PAGESIZE, fpte += CLSIZE) {
		u_int tpf;

		/*
		 * We save the old page frame info and unmap
		 * the old address "from" before we set up the
		 * new mapping to new address "to" to avoid
		 * VAC conflicts
		 */
		tpf = MAKE_PFNUM(fpte);
		segkmem_mapout(&kvseg, (caddr_t)from, PAGESIZE);
		segkmem_mapin(&kvseg, (caddr_t)to, PAGESIZE,
		    PROT_READ | PROT_WRITE, tpf, 0);
	}
}

/*
 * Check for valid program size
 */
/*ARGSUSED*/
chksize(ts, ds, ss)
	unsigned ts, ds, ss;
{
	/*
	 * Most of the checking is done by the as layer routines, we
	 * simply check the resource limits for data and stack here.
	 */
	if (ctob(ds) > u.u_rlimit[RLIMIT_DATA].rlim_cur ||
	    ctob(ss) > u.u_rlimit[RLIMIT_STACK].rlim_cur) {
		return (ENOMEM);
	}

	return (0);
}

/*
 * Routine used to check to see if an a.out can be executed
 * by the current machine/architecture.
 */
chkaout(exp)
	struct exdata *exp;
{

	if (exp->ux_mach == M_SPARC)
		return (0);
	else
		return (ENOEXEC);
}

/*
 * The following functions return information about an a.out
 * which is used when a program is executed.
 */

/*
 * Return the size of the text segment.
 */
long
getts(exp)
	struct exec *exp;
{

	return ((long)clrnd(btoc(exp->a_text)));
}

/*
 * Return the size of the data segment.
 */
long
getds(exp)
	struct exec *exp;
{

	return ((long)clrnd(btoc(exp->a_data + exp->a_bss)));
}

/*
 * Return the load memory address for the data segment.
 */
caddr_t
getdmem(exp)
	struct exec *exp;
{
	/*
	 * XXX - Sparc Reference Hack approaching
	 * Remember that we are loading
	 * 8k executables into a 4k machine
	 * DATA_ALIGN == 2 * NBPG
	 */
	if (exp->a_text)
		return ((caddr_t)(roundup(USRTEXT + exp->a_text, DATA_ALIGN)));
	else
		return ((caddr_t)USRTEXT);
}

/*
 * Return the starting disk address for the data segment.
 */
getdfile(exp)
	struct exec *exp;
{

	if (exp->a_magic == ZMAGIC)
		return (exp->a_text);
	else
		return (sizeof (struct exec) + exp->a_text);
}

/*
 * Return the load memory address for the text segment.
 */

/*ARGSUSED*/
caddr_t
gettmem(exp)
	struct exec *exp;
{

	return ((caddr_t)USRTEXT);
}

/*
 * Return the file byte offset for the text segment.
 */
gettfile(exp)
	struct exec *exp;
{

	if (exp->a_magic == ZMAGIC)
		return (0);
	else
		return (sizeof (struct exec));
}

#ifdef XXX

/*
 * XXX - The support for this stuff has not been implemented.
 *
 * Give up this page, which contains the address that caused the
 * parity error.  While we are at it, see if the parity error is permanent
 * If it is, then lock the page so that it will be never be used again (at
 * least until we reboot).
 */
page_giveup(addr, ppte, pp)
	caddr_t		 addr;
	struct pte	*ppte;
	struct page	*pp;
{
	int remove_page;

	ASSERT(se_assert(&pp->p_selock));

	/*
	 * Check to see if we get another parity error when we access
	 * this address again.
	 */
	remove_page = parerr_reset(addr, ppte);

	hat_pageunload(pp);

	/*
	 * Destroy the association of this page with its data.
	 * If retry failed (returned -1), then tell page_destroy to not
	 * free or unlock the page to keep it from being used again.
	 * This will let the machine stay up for now, without the
	 * parity error affecting future processes.
	 */
	page_destroy(pp, (remove_page == -1));

	/* Tell what we did. */
	printf("page %x %s service.\n", ptob(ppte->PhysicalPageNumber),
	    remove_page == -1 ? "marked out of" : "back in");
}
#endif	XXX

int
getexinfo(edp_in, edp_out, pagetext, pagedata)
	struct exdata *edp_in, *edp_out;
	int *pagetext;
	int *pagedata;
{
	extern vnodeops_t	*rf_vnopsp;
	extern int		rf_vp_preSVR4();	/* predicate */

	*edp_out = *edp_in;	/* structure copy */

	if ((edp_in->ux_mag == ZMAGIC) &&
	    ((edp_in->vp->v_flag & VNOMAP) == 0)) {
		*pagetext = 1;
		*pagedata = 1;
	} else {
		*pagetext = 0;
		*pagedata = 0;
	}

	/*
	 * KLUDGE to reduce the number of old-style DU hooks.
	 * Pre-SVR4 RFS servers don't know how to page, so for
	 * a remote vnode on an old server, overwrite magic number to 410.
	 */
	if (edp_in->vp->v_op == rf_vnopsp && rf_vp_preSVR4(edp_in->vp)) {
		edp_in->ux_mag = 0410;
		*pagetext = 0;
		*pagedata = 0;
	}
}

/*
 * Return 1 if the page frame is onboard memory, else 0.
 */
int
pf_is_memory(pf)
	u_int pf;
{
	/*
	 * If the upper four bits of the 36-bit physical address
	 * are less than 8, then it's memory (see sec. 3.2 of
	 * the sun4d architecture).
	 */
	return ((pf >> (32 - PAGESHIFT)) < 8);
}

extern int do_pg_coloring;

#define	PAGE_COLORS	256
#define	pp_to_flnum(pp) (page_pptonum(pp) % PAGE_COLORS)

static	page_t *page_freelists[PAGE_COLORS];	/* free list of pages */
u_int	page_freelists_size[PAGE_COLORS];	/* size of free list */
u_int	page_fl_zeros;

page_freelist_sub(pp)
	register page_t *pp;
{
	u_int fl = 0;

	if (do_pg_coloring)
		fl = pp_to_flnum(pp);

	page_sub(&page_freelists[fl], pp);
	page_freelists_size[fl]--;
}

/*
 * put a page on the appropriate page freelist.
 *
 * we append the page so that it will age, and hopefully
 * be displaced from the caches before it is next used.
 * This avoids unnecessary write-update bus traffic that
 * could occur if the page were re-used immediately.
 */
page_freelist_add(pp)
	register page_t *pp;
{
	u_int fl = 0;
	page_t **ppp;

	if (do_pg_coloring)
		fl = pp_to_flnum(pp);

	ppp = &page_freelists[fl];

	page_add(ppp, pp);
	*ppp = (*ppp)->p_next;
	page_freelists_size[fl]++;
}

static u_int freelist_lookahead = 100;

/*
 * return a pointer to a page_freelist.
 * look ahead freelist_lookahead non-empty lists and pick the largest.
 * remember that index as starting location for next call.
 */
page_t **
get_page_freelist()
{
	static u_int cur_freelist;

	u_int looks = 0;
	u_int compares = 0;

	u_int index = (cur_freelist + 1) % PAGE_COLORS;
	u_int max_val = 0;
	u_int max_index = index;

	if (!do_pg_coloring)
		return (&page_freelists[0]);

	for (; looks < PAGE_COLORS && compares <= freelist_lookahead;
		++looks, ++index) {
		index %= PAGE_COLORS;
		if (page_freelists_size[index] == 0) {
			page_fl_zeros++;
			continue;
		}
		if (page_freelists_size[index] > max_val) {
			max_val = page_freelists_size[index];
			max_index = index;
		}
		++compares;
	}
	cur_freelist = max_index;
	return (&page_freelists[max_index]);
}
