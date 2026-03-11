/*
 * Copyright (c) 1990, 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sunddi.c	1.27	92/09/06 SMI"

/* From prototype sunddi.c 1.24 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/uio.h>
#include <sys/cred.h>
#include <sys/poll.h>
#include <sys/mman.h>
#include <sys/kmem.h>
#include <sys/proc.h>
#include <sys/open.h>
#include <sys/user.h>
#include <sys/t_lock.h>
#include <sys/vm.h>
#include <sys/stat.h>
#include <vm/hat.h>
#include <vm/seg.h>
#include <vm/as.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/psw.h>
#include <sys/cpu.h>
#include <sys/sunddi.h>
#include <sys/esunddi.h>
#include <sys/kstat.h>
#include <sys/conf.h>
#include <sys/ddi_impldefs.h>	/* include implementation structure defs */
#include <sys/promif.h>
#include <sys/hwconf.h>
#include <sys/pathname.h>
#include <sys/autoconf.h>
#include <sys/modctl.h>

/*
 * DDI(Sun) Function and flag definitions:
 */

/* #define	MEASURE_DDI */
#ifdef	MEASURE_DDI
#define	SDECL	static kstat_t *kp
#define	SINIT(name)							\
	if (kp == 0) {							\
		kp = kstat_create("unix", 0, name, "misc",		\
			KSTAT_TYPE_TIMER, 1, 0);			\
		if (kp) {						\
			kstat_timer_init(KSTAT_TIMER_PTR(kp), name);	\
			kstat_install(kp);				\
		}							\
	}
#define	SSTART	if (kp) kstat_timer_start(KSTAT_TIMER_PTR(kp))
#define	SSEND	if (kp) kstat_timer_stop(KSTAT_TIMER_PTR(kp))
#else
#define	SDECL
#define	SINIT
#define	SSTART
#define	SSEND
#endif

/*
 * Creating register mappings and handling interrupts:
 */

/*
 * Generic ddi_map: Call parent to fulfil request...
 */

int
ddi_map(dev_info_t *dp, ddi_map_req_t *mp, off_t offset,
    off_t len, caddr_t *addrp)
{
	register dev_info_t *pdip;
	ASSERT(dp);
	pdip = (dev_info_t *) DEVI(dp)->devi_parent;
	return ((DEVI(pdip)->devi_ops->devo_bus_ops->bus_map)(pdip,
	    dp, mp, offset, len, addrp));
}

/*
 * ddi_apply_range: (Called by nexi only.)
 * Apply ranges in parent node dp, to child regspec rp...
 */

int
ddi_apply_range(dev_info_t *dp, dev_info_t *rdip, struct regspec *rp)
{
	return (i_ddi_apply_range(dp, rdip, rp));
}

int
ddi_map_regs(dev_info_t *dip, u_int rnumber, caddr_t *kaddrp, off_t offset,
    off_t len)
{
	ddi_map_req_t mr;

	mr.map_op = DDI_MO_MAP_LOCKED;
	mr.map_type = DDI_MT_RNUMBER;
	mr.map_obj.rnumber = rnumber;
	mr.map_flags = DDI_MF_KERNEL_MAPPING;
	mr.map_prot = PROT_READ | PROT_WRITE;

	/*
	 * Call my parent to map in my regs.
	 */

	return (ddi_map(dip, &mr, offset, len, kaddrp));
}

void
ddi_unmap_regs(dev_info_t *dip, u_int rnumber, caddr_t *kaddrp, off_t offset,
    off_t len)
{
	ddi_map_req_t mr;

	mr.map_op = DDI_MO_UNMAP;
	mr.map_type = DDI_MT_RNUMBER;
	mr.map_obj.rnumber = rnumber;
	mr.map_flags = DDI_MF_KERNEL_MAPPING;
	mr.map_prot = PROT_READ | PROT_WRITE;	/* who cares? */

	/*
	 * Call my parent to unmap my regs.
	 */

	(void) ddi_map(dip, &mr, offset, len, kaddrp);
	*kaddrp = (caddr_t) 0;
}

int
ddi_bus_map(dev_info_t *dip, dev_info_t *rdip, ddi_map_req_t *mp,
	off_t offset, off_t len, caddr_t *vaddrp)
{
	return (i_ddi_bus_map(dip, rdip, mp, offset, len, vaddrp));
}

/*
 * nullbusmap:	The/DDI default bus_map entry point for nexi
 *		not conforming to the reg/range paradigm (i.e. scsi, etc.)
 *		with no HAT/MMU layer to be programmed at this level.
 *
 *		If the call is to map by rnumber, return an error,
 *		otherwise pass anything else up the tree to my parent.
 *
 *		XXX: Is the name `nullbusmap' misleading?
 */

/*ARGSUSED*/
int
nullbusmap(dev_info_t *dip, dev_info_t *rdip, ddi_map_req_t *mp,
	off_t offset, off_t len, caddr_t *vaddrp)
{
	if (mp->map_type == DDI_MT_RNUMBER)
		return (DDI_ME_UNSUPPORTED);

	return (ddi_map(dip, mp, offset, len, vaddrp));
}

/*
 * ddi_rnumber_to_regspec: Not for use by leaf drivers.
 *			   Only for use by nexi using the reg/range paradigm.
 */
struct regspec *
ddi_rnumber_to_regspec(dev_info_t *dip, int rnumber)
{
	return (i_ddi_rnumber_to_regspec(dip, rnumber));
}

/*
 * Peek and poke whilst giving a chance for the nexus drivers to
 * intervene to flush write buffers for us.
 *
 * Note that we allow the dip to be nil because we may be called
 * prior even to the instantiation of the devinfo tree itself - all
 * regular leaf and nexus drivers should always use a non-nil dip!
 *
 * We treat peek in a somewhat cavalier fashion .. assuming that we'll
 * simply get a synchronous fault as soon as we touch a missing address.
 *
 * Poke is rather more carefully handled because we might poke to a write
 * buffer, "succeed", then only find some time later that we got an
 * asynchronous fault that indicated that the address we were writing to
 * was not really backed by hardware.
 */
/*ARGSUSED*/
static int
ddi_peek(dev_info_t *devi, size_t size,
    register void *addr, register void *value_p)
{
	register label_t *saved_jb;
	register int err = DDI_SUCCESS;
	auto label_t jb;
	auto longlong_t trash;

	/*
	 * arrange that peeking to a nil destination pointer silently succeeds
	 */
	if (value_p == (void *)0)
		value_p = &trash;

	saved_jb = curthread->t_nofault;
	curthread->t_nofault = &jb;

	if (!setjmp(&jb)) {
		switch (size) {
		case sizeof (char):
			*(char *)value_p = *(char *)addr;
			break;

		case sizeof (short):
			*(short *)value_p = *(short *)addr;
			break;

		case sizeof (long):
			*(long *)value_p = *(long *)addr;
			break;

		case sizeof (longlong_t):
			*(longlong_t *)value_p = *(longlong_t *)addr;
			break;

		default:
			err = DDI_FAILURE;
			break;
		}
					/* if we get to here, it worked */
	} else
		err = DDI_FAILURE;	/* else .. a fault occurred */

	curthread->t_nofault = saved_jb;
	return (err);
}

int
ddi_peekc(dev_info_t *dip, char *addr, char *val_p)
{
	return (ddi_peek(dip, sizeof (char), addr, val_p));
}

int
ddi_peeks(dev_info_t *dip, short *addr, short *val_p)
{
	return (ddi_peek(dip, sizeof (short), addr, val_p));
}

int
ddi_peekl(dev_info_t *dip, long *addr, long *val_p)
{
	return (ddi_peek(dip, sizeof (long), addr, val_p));
}

int
ddi_peekd(dev_info_t *dip, longlong_t *addr, longlong_t *val_p)
{
	return (ddi_peek(dip, sizeof (longlong_t), addr, val_p));
}

static int
ddi_poke(dev_info_t *devi, size_t size,
    register void *addr, register void *value_p)
{
	register label_t *saved_jb;
	register int err = DDI_SUCCESS;
	auto label_t jb;

	saved_jb = curthread->t_nofault;
	curthread->t_nofault = &jb;

	if (!setjmp(&jb)) {

		/*
		 * Inform our parent nexi what we're about to do, giving them
		 * an early opportunity to tell us not to even try.
		 */
		if (devi && ddi_ctlops(devi, devi, DDI_CTLOPS_POKE_INIT,
		    addr, 0) != DDI_SUCCESS) {
			curthread->t_nofault = saved_jb;
			return (DDI_FAILURE);
		}

		switch (size) {
		case sizeof (char):
			*(char *)addr = *(char *)value_p;
			break;

		case sizeof (short):
			*(short *)addr = *(short *)value_p;
			break;

		case sizeof (long):
			*(long *)addr = *(long *)value_p;
			break;

		case sizeof (longlong_t):
			*(longlong_t *)addr = *(longlong_t *)value_p;
			break;

		default:
			err = DDI_FAILURE;
			break;
		}

		/*
		 * Now give our parent(s) a chance to ensure that what we
		 * did really propagated through any intermediate buffers,
		 * returning failure if we detected any problems .. more
		 * likely though, the resulting flush will cause us to
		 * longjmp into the 'else' clause below ..
		 */
		if (devi && ddi_ctlops(devi, devi, DDI_CTLOPS_POKE_FLUSH,
		    addr, (void *)0) != DDI_SUCCESS)
			err = DDI_FAILURE;
		curthread->t_nofault = saved_jb;
	} else {
		err = DDI_FAILURE;		/* a fault occurred */
		curthread->t_nofault = saved_jb;
	}

	/*
	 * Give our parents a chance to tidy up after us.  If
	 * 'tidying up' causes faults, we crash and burn.
	 */
	if (devi)
		(void) ddi_ctlops(devi, devi, DDI_CTLOPS_POKE_FINI,
		    addr, (void *)0);

	return (err);
}

int
ddi_pokec(dev_info_t *dip, char *addr, char val)
{
	return (ddi_poke(dip, sizeof (char), addr, &val));
}

int
ddi_pokes(dev_info_t *dip, short *addr, short val)
{
	return (ddi_poke(dip, sizeof (short), addr, &val));
}

int
ddi_pokel(dev_info_t *dip, long *addr, long val)
{
	return (ddi_poke(dip, sizeof (long), addr, &val));
}

int
ddi_poked(dev_info_t *dip, longlong_t *addr, longlong_t val)
{
	return (ddi_poke(dip, sizeof (longlong_t), addr, &val));
}

/*
 * ddi_peekpokeio() is used primarily by the mem drivers for moving
 * data to and from uio structures via peek and poke.  Note that we
 * use "internal" routines ddi_peek and ddi_poke to make this go
 * slightly faster, avoiding the call overhead ..
 */
int
ddi_peekpokeio(dev_info_t *devi, struct uio *uio, enum uio_rw rw,
    caddr_t addr, int len, size_t xfersize)
{
	register int c;
	int o;
	long lsh;
	char ch;

	while (len > 0) {
		if ((len|(int)addr) & 1) {
			c = sizeof (char);
			if (rw == UIO_WRITE) {
				if ((o = uwritec(uio)) == -1)
					return (DDI_FAILURE);
				if (ddi_pokec(devi, (char *)addr,
				    (char)o) != DDI_SUCCESS)
					return (DDI_FAILURE);
			} else {
				if (ddi_peek(devi, c, (char *)addr,
				    &ch) != DDI_SUCCESS)
					return (DDI_FAILURE);
				if (ureadc(ch, uio))
					return (DDI_FAILURE);
			}
		} else {
			/*
			 * XXX	Should probably add support for
			 *	all-char and aligned longlong transfers
			 *	too.
			 */
			if ((xfersize == sizeof (long)) &&
			    (((int)addr % sizeof (long)) == 0) &&
			    (len % sizeof (long)) == 0)
				c = sizeof (long);
			else
				c = sizeof (short);

			if (rw == UIO_READ) {
				if (ddi_peek(devi, c, (long *)addr,
				    &lsh) != DDI_SUCCESS)
					return (DDI_FAILURE);
			}

			if (uiomove((caddr_t)&lsh, c, rw, uio))
				return (DDI_FAILURE);

			if (rw == UIO_WRITE) {
				if (ddi_poke(devi, c, (long *)addr,
				    &lsh) != DDI_SUCCESS)
					return (DDI_FAILURE);
			}
		}
		addr += c;
		len -= c;
	}
	return (DDI_SUCCESS);
}

/*
 * These routines are used by drivers that do layered ioctls
 * On sparc, they're implemented in assembler to avoid spilling
 * register windows in the common (copyin) case ..
 */
#ifndef	sparc
int
ddi_copyin(caddr_t buf, caddr_t kernbuf, size_t size, int flags)
{
	extern int kcopy(caddr_t, caddr_t, size_t);

	if (flags & FKIOCTL)
		return (kcopy(buf, kernbuf, size) ? -1 : 0);
	return (copyin(buf, kernbuf, size));
}
#endif	/* !sparc */

#ifndef	sparc
int
ddi_copyout(caddr_t buf, caddr_t kernbuf, size_t size, int flags)
{
	extern int kcopy(caddr_t, caddr_t, size_t);

	if (flags & FKIOCTL)
		return (kcopy(buf, kernbuf, size) ? -1 : 0);
	return (copyout(buf, kernbuf, size));
}
#endif	/* !sparc */

/*
 * Conversions in nexus pagesize units.  We don't duplicate the
 * 'nil dip' semantics of peek/poke because btopr/btop/ptob are DDI/DKI
 * routines anyway.
 */
unsigned long
ddi_btop(dev_info_t *dip, unsigned long bytes)
{
	auto unsigned long pages;

	(void) ddi_ctlops(dip, dip, DDI_CTLOPS_BTOP, &bytes, &pages);
	return (pages);
}

unsigned long
ddi_btopr(dev_info_t *dip, unsigned long bytes)
{
	auto unsigned long pages;

	(void) ddi_ctlops(dip, dip, DDI_CTLOPS_BTOPR, &bytes, &pages);
	return (pages);
}

unsigned long
ddi_ptob(dev_info_t *dip, unsigned long pages)
{
	auto unsigned long bytes;

	(void) ddi_ctlops(dip, dip, DDI_CTLOPS_PTOB, &pages, &bytes);
	return (bytes);
}

/*
 * Controlled (MT-safe) access to shared device registers
 */

#ifdef notdef
/*
 * Helper function for inspecting bit arrays
 *
 * XXX	Check out the existing bitfield manipulation functions -
 *	won't they do?
 */
static int
bitcmp(void *bitset_a, void *bitset_b, register size_t bitset_size)
{
	register unsigned char *a, *b;

	/*
	 * If either bit set is a nil pointer, or there are
	 * zero bits to compare, then we know there's
	 * no bit set intersection
	 */
	if ((a = bitset_a) == (void *)0 ||
	    (b = bitset_b) == (void *)0 ||
	    bitset_size == 0)
		return (0);

	while (bitset_size--)
		if (((int)*a++ & (int)*b++) != 0)
			return (1);

	return (0);
}
#endif notdef

/*
 * ddi_shared_reg_fetch:	get a reference to a shared register
 *
 * XXX	This isn't implemented.  Maybe it shouldn't be..
 *
 * The caller indicates which bits of the named register he
 * intends to read and write, and whether shared or exclusive
 * access is expected by filling in the various bitfield arguments.
 * The 'size' field is the length (in bytes) of the shortest
 * non-null bitfield argument.
 *
 * A register bit can be marked read-shared, read-exclusive
 * write-shared, or write-exclusive.  Only the first caller
 * that attempts it will succeed in getting exclusive read or write
 * access to a given bit. Many callers may obtain read or
 * write shared access to a location, but once a location has
 * been marked shared, an exclusive lock cannot be held.
 *
 * For convenience, a null bitfield argument means that the
 * caller has no interest in that particular form of access
 * for the register.
 *
 * If the named register is not known to the implementation,
 * the routine returns 'DDI_SHREG_UNKNOWN_REG'
 *
 * If the named register is known to the implementation, but the
 * requested access to the register could not be achieved, the
 * routine returns 'DDI_SHREG_BAD_ACCESS'
 *
 * The implementation returns the value 'DDI_SHREG_SUCCESS' to
 * the caller if all went well. In this case the register and
 * mutex pointers will be updated. The mutex should be used
 * to guard *all* access to the shared register.
 *
 * It is the responsibility of the caller to ensure that when
 * claimed bits are updated, the remaining unclaimed bits of the
 * register are kept consistent.
 *
 * A given devinfo node is only permitted to make one
 * shared register request for a given register.
 */
/*ARGSUSED*/
int
ddi_shared_reg_fetch(dev_info_t *devi, char *name, void *bits_rd_shr,
    void *bits_wr_shr, void *bits_rd_excl, void *bits_wr_excl,
    size_t size, kmutex_t **reg_mutex_p, caddr_t *reg_kvaddr_p)
{
#ifdef notdef
	auto struct ddi_sreg_impl		*sregp;
	register struct ddi_sreg_impl_list	*this;
	register int				nvalid;

	/*
	 * Sanity check
	 */
	if ((bits_rd_excl == (void *)0 && bits_rd_shr == (void *)0 &&
	    bits_wr_excl == (void *)0 && bits_wr_shr == (void *)0) ||
	    size == 0) {
		return (DDI_SHREG_BADACCESS);
	}
#endif
	/*
	 * Ask the implementation for the underlying
	 * data structure that describes the named register.
	 *
	 * XXX	Urk - this whole routine needs more justification.
	 */
	return (DDI_SHREG_UNKNOWN);

#ifdef notdef
	/*
	 * The register is known to the implementation, so walk the list of
	 * clients, testing if the caller should be allowed to access it in
	 * the way requested.
	 */
	size = min(size, sregp->sreg_size);
	mutex_enter(&sregp->sreg_impl_mutex);
	for (this = sregp->sreg_list; this; this = this->sreg_next) {
		nvalid = min(this->sreg_bits_valid, size);
		if (devi == this->sreg_devi ||
		    bitcmp(this->sreg_bits_rd_excl, bits_rd_excl, nvalid) ||
		    bitcmp(this->sreg_bits_rd_shr, bits_rd_excl, nvalid) ||
		    bitcmp(this->sreg_bits_rd_excl, bits_rd_shr, nvalid) ||
		    bitcmp(this->sreg_bits_wr_excl, bits_wr_excl, nvalid) ||
		    bitcmp(this->sreg_bits_wr_shr, bits_rd_excl, nvalid) ||
		    bitcmp(this->sreg_bits_wr_excl, bits_wr_shr, nvalid)) {
			mutex_exit(&sregp->sreg_impl_mutex);
			return (DDI_SHREG_BADACCESS);
		}
	}

	/*
	 * Ok, so it's allowed.  Add an element to the list describing
	 * this allocation.
	 */
	this = kmem_zalloc(sizeof (struct ddi_sreg_impl_list *), KM_SLEEP);
	this->sreg_devi = devi;

	/*
	 * We copy the four bit arrays into one piece of actual heap,
	 * and direct the pointers to the right places.  Not pretty.
	 */
	this->sreg_bits = kmem_alloc(size << 2, KM_SLEEP);

	if (bits_rd_excl) {
		this->sreg_bits_rd_excl = this->sreg_bits;
		bcopy(bits_rd_excl, this->sreg_bits_rd_excl, size);
	}

	if (bits_rd_shr) {
		this->sreg_bits_rd_shr = this->sreg_bits + size;
		bcopy(bits_rd_shr, this->sreg_bits_rd_shr, size);
	}

	if (bits_wr_excl) {
		this->sreg_bits_wr_excl = this->sreg_bits + 2 * size;
		bcopy(bits_wr_excl, this->sreg_bits_wr_excl, size);
	}

	if (bits_wr_shr) {
		this->sreg_bits_wr_shr = this->sreg_bits + 3 * size;
		bcopy(bits_wr_shr, this->sreg_bits_wr_shr, size);
	}

	this->sreg_bits_valid = size;

	this->sreg_next = sregp->sreg_list;
	sregp->sreg_list = this;
	mutex_exit(&sregp->sreg_impl_mutex);

	if (reg_mutex_p != (kmutex_t **)0)
		*reg_mutex_p = &sregp->sreg_mutex;

	if (reg_kvaddr_p != (caddr_t *)0)
		*reg_kvaddr_p = sregp->sreg_kvaddr;

	return (DDI_SHREG_SUCCESS);
#endif /* notdef */
}

/*
 * ddi_shared_reg_rele:		release a reference to a shared register
 *
 * Release a shared register named 'name' associated with dev_info
 * node 'devi'.  The routine will complain if the named register has
 * never been fetched by the given dev_info node, or it an attempt it
 * made to free a register unknown to the implementation.
 */
/*ARGSUSED*/
void
ddi_shared_reg_rele(dev_info_t *devi, char *name, kmutex_t **reg_mutex_p,
    caddr_t *reg_kvaddr_p)
{
#ifdef notdef
	auto struct ddi_sreg_impl		*sregp;
	register struct ddi_sreg_impl_list	*this, **this_p;
#endif
	/*
	 * Ask the implementation for the underlying
	 * data structures that describes the named register.
	 */
	cmn_err(CE_WARN, "%s%d: cannot access unknown reg '%s'",
	    DEVI(devi)->devi_name, DEVI(devi)->devi_instance, name);
	return;

#ifdef notdef
	/*
	 * Find the corresponding 'devi' on the linked list
	 * and patch the list back together again.
	 */
	mutex_enter(&sregp->sreg_impl_mutex);
	this_p = &sregp->sreg_list;
	while (*this_p) {
		this = *this_p;
		if (this->sreg_devi == devi) {
			*this_p = this->sreg_next;
			mutex_exit(&sregp->sreg_impl_mutex);
			goto found;
			/* NOTREACHED */
		} else
			this_p = &this->sreg_next;
	}
	mutex_exit(&sregp->sreg_impl_mutex);

	cmn_err(CE_WARN, "%s%d: reg '%s' never fetched by this instance",
	    DEVI(devi)->devi_name, DEVI(devi)->devi_instance, name);
	return;

found:
	kmem_free(this->sreg_bits, this->sreg_bits_valid);
	kmem_free(this, sizeof (struct ddi_sreg_impl_list));

	*reg_mutex_p = (kmutex_t *)0;
	*reg_kvaddr_p = (caddr_t)0;
#endif /* notdef */
}

/*
 * Return non-zero if the specified interrupt exists and the handler
 * will be restricted to using only certain functions because the
 * interrupt level is not blocked by the scheduler.  I.e., it cannot
 * signal other threads.
 */
int
ddi_intr_hilevel(dev_info_t *dip, u_int inumber)
{
	ddi_intrspec_t ispec;
	int	r;

	/*
	 * Get the named interrupt specification.  If found, perform the
	 * bus op to find out whether it is hilevel or not.
	 */
	ispec = i_ddi_get_intrspec(dip, dip, inumber);
	if (ispec != NULL &&
	    ddi_ctlops(dip, dip, DDI_CTLOPS_INTR_HILEVEL, (void *)ispec,
	    (void *)&r) == DDI_SUCCESS)
		return (r);
	return (0);
}

/* Comments in <sys/sunddi.h> */
int
ddi_add_intr(dev_info_t *dip, u_int inumber,
    ddi_iblock_cookie_t *iblock_cookiep,
    ddi_idevice_cookie_t *idevice_cookiep,
    u_int (*int_handler)(caddr_t int_handler_arg),
    caddr_t int_handler_arg)
{
	ddi_intrspec_t ispec;

	/* get the named interrupt specification */
	if ((ispec = i_ddi_get_intrspec(dip, dip, inumber)) == NULL) {
		return (DDI_INTR_NOTFOUND);
	}

	/* request the parent node to add it */
	return (i_ddi_add_intrspec(dip, dip, ispec, iblock_cookiep,
	    idevice_cookiep, int_handler, int_handler_arg,
	    IDDI_INTR_TYPE_NORMAL));
}

int
ddi_add_fastintr(dev_info_t *dip, u_int inumber,
    ddi_iblock_cookie_t *iblock_cookiep,
    ddi_idevice_cookie_t *idevice_cookiep,
    u_int (*hi_int_handler)())
{
	ddi_intrspec_t ispec;

	/* get the named interrupt specification */
	if ((ispec = i_ddi_get_intrspec(dip, dip, inumber)) == NULL) {
		return (DDI_INTR_NOTFOUND);
	}

	/* request the parent node to add it */
	return (i_ddi_add_intrspec(dip, dip, ispec, iblock_cookiep,
	    idevice_cookiep, hi_int_handler, 0,	IDDI_INTR_TYPE_FAST));
}

int
ddi_add_softintr(dev_info_t *dip, int preference, ddi_softintr_t *idp,
    ddi_iblock_cookie_t *iblock_cookiep,
    ddi_idevice_cookie_t *idevice_cookiep,
    u_int (*int_handler)(caddr_t int_handler_arg),
    caddr_t int_handler_arg)
{
	return (i_ddi_add_softintr(dip, preference, idp, iblock_cookiep,
	    idevice_cookiep, int_handler, int_handler_arg));
}

void
ddi_trigger_softintr(ddi_softintr_t id)
{
	i_ddi_trigger_softintr(id);
}

void
ddi_remove_softintr(ddi_softintr_t id)
{
	i_ddi_remove_softintr(id);
}

void
ddi_remove_intr(dev_info_t *dip, u_int inum, ddi_iblock_cookie_t iblock_cookie)
{
	ddi_intrspec_t ispec;

	/* get the named interrupt specification */
	if ((ispec = i_ddi_get_intrspec(dip, dip, inum)) != NULL) {
		/* request the parent node to remove it */
		i_ddi_remove_intrspec(dip, dip, ispec, iblock_cookie);
	}
}

unsigned int
ddi_enter_critical(void)
{
	extern int spl7(void);
	return (spl7());
}

void
ddi_exit_critical(unsigned int spl)
{
	extern void splx(int);
	splx((int)spl);
}

/*
 * Nexus ctlops punter
 */

/*
 * In sparc_subr.s
 */
#ifdef	notdef
int
ddi_ctlops(dev_info_t *d, dev_info_t *r, ddi_ctl_enum_t op, void *a, void *v)
{
	register int (*fp)();

	if (!d || !r)
		return (DDI_FAILURE);

	if ((d = (dev_info_t *) DEVI(d)->devi_parent) == NULL)
		return (DDI_FAILURE);
	/*
	 * While all intervening nexi point to us, pop up a level.
	 */

	while ((fp = DEVI(d)->devi_ops->devo_bus_ops->bus_ctl) == ddi_ctlops) {
		d = (dev_info_t *) DEVI(d)->devi_parent;
	}

	/*
	 * Request (grand)parent to handle a bus_ctl request
	 */
	return ((*fp)(d, r, op, a, v));
}
#endif

/*
 * DMA/DVMA setup
 */

static ddi_dma_lim_t standard_limits = {
	(u_long) 0,	/* addr_t dlim_addr_lo */
	(u_long) -1,	/* addr_t dlim_addr_hi */
	(u_int) -1,	/* u_int dlim_cntr_max */
	(u_int) 1,	/* u_int dlim_burstsizes */
	(u_int) 1,	/* u_int dlim_minxfer */
	0		/* u_int dlim_dmaspeed */
};

/*
 * in sparc_subr.s
 */
#ifdef	notdef
int
ddi_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareqp, ddi_dma_handle_t *handlep)
{
	register int (*fp)();

	dip = (dev_info_t *) DEVI(dip)->devi_parent;

	/*
	 * While all intervening nexi point to us, pop up a level.
	 */
	while ((fp = DEVI(dip)->devi_ops->devo_bus_ops->bus_dma_map) ==
	    ddi_dma_map) {
		dip = (dev_info_t *) DEVI(dip)->devi_parent;
	}
	/*
	 * Request (grand)parent to setup a dma request
	 */
	return ((*fp)(dip, rdip, dmareqp, handlep));
}
#endif

int
ddi_dma_setup(dev_info_t *dip, struct ddi_dma_req *dmareqp,
		ddi_dma_handle_t *handlep)
{
	register int (*funcp)() = ddi_dma_map;
	auto ddi_dma_lim_t dma_lim;
	register struct bus_ops *bop;

	if (dmareqp->dmar_limits == (ddi_dma_lim_t *) 0) {
		dma_lim = standard_limits;
	} else {
		dma_lim = *dmareqp->dmar_limits;
	}
	dmareqp->dmar_limits = &dma_lim;

	/*
	 * Handle the case that the requestor is both a leaf
	 * and a nexus driver simultaneously by calling the
	 * requestor's bus_dma_map function directly instead
	 * of ddi_dma_map.
	 */
	bop = DEVI(dip)->devi_ops->devo_bus_ops;
	if (bop && bop->bus_dma_map)
		funcp = bop->bus_dma_map;
	return ((*funcp)(dip, dip, dmareqp, handlep));
}

/*
 * The following three functions are convenience wrappers for ddi_dma_setup().
 */

int
ddi_dma_addr_setup(dev_info_t *dip, struct as *as, caddr_t addr, u_int len,
    u_int flags, int (*waitfp)(), caddr_t arg,
    ddi_dma_lim_t *limits, ddi_dma_handle_t *handlep)
{
	register int (*funcp)() = ddi_dma_map;
	auto ddi_dma_lim_t dma_lim;
	auto struct ddi_dma_req dmareq;
	register struct bus_ops *bop;
#ifdef	MEASURE_DDI
	int rval;
	SDECL;

	SINIT("dma_aset");
	SSTART;
#endif

	if (limits == (ddi_dma_lim_t *) 0) {
		dma_lim = standard_limits;
	} else {
		dma_lim = *limits;
	}
	dmareq.dmar_limits = &dma_lim;
	dmareq.dmar_flags = flags;
	dmareq.dmar_fp = waitfp;
	dmareq.dmar_arg = arg;
	dmareq.dmar_object.dmao_size = len;
	dmareq.dmar_object.dmao_type = DMA_OTYP_VADDR;
	dmareq.dmar_object.dmao_obj.virt_obj.v_as = as;
	dmareq.dmar_object.dmao_obj.virt_obj.v_addr = addr;

	/*
	 * Handle the case that the requestor is both a leaf
	 * and a nexus driver simultaneously by calling the
	 * requestor's bus_dma_map function directly instead
	 * of ddi_dma_map.
	 */
	bop = DEVI(dip)->devi_ops->devo_bus_ops;
	if (bop && bop->bus_dma_map)
		funcp = bop->bus_dma_map;

#ifdef	MEASURE_DDI
	rval = ((*funcp)(dip, dip, &dmareq, handlep));
	SSEND;
	return (rval);
#else
	return ((*funcp)(dip, dip, &dmareq, handlep));
#endif
}

int
ddi_dma_buf_setup(dev_info_t *dip, struct buf *bp, u_int flags,
    int (*waitfp)(), caddr_t arg, ddi_dma_lim_t *limits,
    ddi_dma_handle_t *handlep)
{
	register int (*funcp)() = ddi_dma_map;
	auto ddi_dma_lim_t dma_lim;
	auto struct ddi_dma_req dmareq;
	register struct bus_ops *bop;
#ifdef	MEASURE_DDI
	register rval;
	SDECL;

	SINIT("dma_bset");
	SSTART;
#endif

	if (limits == (ddi_dma_lim_t *) 0) {
		dma_lim = standard_limits;
	} else {
		dma_lim = *limits;
	}
	dmareq.dmar_limits = &dma_lim;
	dmareq.dmar_flags = flags;
	dmareq.dmar_fp = waitfp;
	dmareq.dmar_arg = arg;
	dmareq.dmar_object.dmao_size = (u_int) bp->b_bcount;

	if ((bp->b_flags & (B_PAGEIO|B_REMAPPED)) == B_PAGEIO) {
		dmareq.dmar_object.dmao_type = DMA_OTYP_PAGES;
		dmareq.dmar_object.dmao_obj.pp_obj.pp_pp = bp->b_pages;
		dmareq.dmar_object.dmao_obj.pp_obj.pp_offset =
		    (u_int) (((u_int)bp->b_un.b_addr) & MMU_PAGEOFFSET);
	} else {
		/*
		 * If the buffer has no proc pointer, or the proc
		 * struct has no address space, or the buffer has
		 * been marked B_REMAPPED (meaning that it is now
		 * mapped into the kernel's address space), then
		 * the address space is kas (kernel address space).
		 *
		 * Otherwise, the address space described by the
		 * the buffer's process owner had better be valid!
		 */

		dmareq.dmar_object.dmao_type = DMA_OTYP_VADDR;
		dmareq.dmar_object.dmao_obj.virt_obj.v_addr = bp->b_un.b_addr;

		if (bp->b_proc == (struct proc *) NULL ||
		    bp->b_proc->p_as == (struct as *) NULL ||
		    (bp->b_flags & B_REMAPPED) != 0) {
			dmareq.dmar_object.dmao_obj.virt_obj.v_as = 0;
		} else {
			dmareq.dmar_object.dmao_obj.virt_obj.v_as =
			    bp->b_proc->p_as;
		}
	}

	/*
	 * Handle the case that the requestor is both a leaf
	 * and a nexus driver simultaneously by calling the
	 * requestor's bus_dma_map function directly instead
	 * of ddi_dma_map.
	 */
	bop = DEVI(dip)->devi_ops->devo_bus_ops;
	if (bop && bop->bus_dma_map)
		funcp = bop->bus_dma_map;

#ifdef	MEASURE_DDI
	rval = ((*funcp)(dip, dip, &dmareq, handlep));
	SSEND;
	return (rval);
#else
	return ((*funcp)(dip, dip, &dmareq, handlep));
#endif
}

int
ddi_dma_pp_setup(dev_info_t *dip, struct page *pp, off_t ppoff, u_int len,
    u_int flags, int (*waitfp)(), caddr_t arg,
    ddi_dma_lim_t *limits, ddi_dma_handle_t *handlep)
{
	register int (*funcp)() = ddi_dma_map;
	auto ddi_dma_lim_t dma_lim;
	auto struct ddi_dma_req dmareq;

	if (limits == (ddi_dma_lim_t *) 0) {
		dma_lim = standard_limits;
	} else {
		dma_lim = *limits;
	}
	dmareq.dmar_limits = &dma_lim;
	dmareq.dmar_flags = flags;
	dmareq.dmar_fp = waitfp;
	dmareq.dmar_arg = arg;
	dmareq.dmar_object.dmao_size = len;
	dmareq.dmar_object.dmao_type = DMA_OTYP_PAGES;
	dmareq.dmar_object.dmao_obj.pp_obj.pp_pp = pp;
	dmareq.dmar_object.dmao_obj.pp_obj.pp_offset = ppoff;
	/*
	 * Handle the case that the requestor is both a leaf
	 * and a nexus driver simultaneously by calling the
	 * requestor's bus_dma_map function directly instead
	 * of ddi_dma_map.
	 */
	if (DEVI(dip)->devi_ops->devo_bus_ops) {
		funcp = DEVI(dip)->devi_ops->devo_bus_ops->bus_dma_map;
	}
	return ((*funcp)(dip, dip, &dmareq, handlep));
}

/*
 * In sparc_subr.s
 */
#ifdef	notdef
int
ddi_dma_mctl(register dev_info_t *dip, dev_info_t *rdip,
    ddi_dma_handle_t handle, enum ddi_dma_ctlops request,
    off_t *offp, u_int *lenp, caddr_t *objp, u_int flags)
{
	register int (*fp)();

	dip = (dev_info_t *) DEVI(dip)->devi_parent;

	/*
	 * While all intervening nexi point to us, pop up a level.
	 */

	while ((fp = DEVI(dip)->devi_ops->devo_bus_ops->bus_dma_ctl) ==
	    ddi_dma_mctl) {
		dip = (dev_info_t *) DEVI(dip)->devi_parent;
	}

	/*
	 * Request (grand)parent to fiddle with a dma request.
	 */
	return ((*fp) (dip, rdip, handle, request, offp, lenp, objp, flags));
}
#endif

/*
 * For all dma control functions, call the dma control
 * routine and return status.
 *
 * Just plain assume that the parent is to be called.
 * If a nexus driver or a thread outside the framework
 * of a nexus driver or a leaf driver calls these functions,
 * it is up to them to deal with the fact that the parent's
 * bus_dma_ctl function will be the first one called.
 */

#define	HD	((ddi_dma_impl_t *) h)->dmai_rdip

int
ddi_dma_kvaddrp(ddi_dma_handle_t h, off_t off, u_int len, caddr_t *kp)
{
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_KVADDR, &off, &len, kp, 0));
}

int
ddi_dma_htoc(ddi_dma_handle_t h, off_t o, ddi_dma_cookie_t *c)
{
#ifdef	MEASURE_DDI
	register int rval;
	SDECL;
	SINIT("htoc");
	SSTART;
	rval = (ddi_dma_mctl(HD, HD, h, DDI_DMA_HTOC, &o, 0, (caddr_t *)c, 0));
	SSEND;
	return (rval);
#else
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_HTOC, &o, 0, (caddr_t *)c, 0));
#endif
}


int
ddi_dma_coff(ddi_dma_handle_t h, ddi_dma_cookie_t *c, off_t *o)
{
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_COFF,
	    (off_t *)c, 0, (caddr_t *)o, 0));
}

int
ddi_dma_movwin(ddi_dma_handle_t h, off_t *o, u_int *l, ddi_dma_cookie_t *c)
{
#ifdef	MEASURE_DDI
	register int rval;
	SDECL;
	SINIT("movw");
	SSTART;
	rval = (ddi_dma_mctl(HD, HD, h, DDI_DMA_MOVWIN,
	    o, l, (caddr_t *) c, 0));
	SSEND;
	return (rval);
#else
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_MOVWIN, o,
	    l, (caddr_t *) c, 0));
#endif
}

int
ddi_dma_curwin(ddi_dma_handle_t h, off_t *o, u_int *l)
{

	if ((((ddi_dma_impl_t *) h)->dmai_rflags & DDI_DMA_PARTIAL) == 0)
		return (DDI_FAILURE);

	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_REPWIN, o, l, 0, 0));
}

int
ddi_dma_get_error(ddi_dma_handle_t h, u_int len, caddr_t errblk)
{
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_GETERR, 0, &len, &errblk, 0));
}

int
ddi_dma_sync(ddi_dma_handle_t h, off_t o, u_int l, u_int whom)
{
	register ddi_dma_impl_t *dimp = (ddi_dma_impl_t *) h;
#ifdef	MEASURE_DDI
	register rval;
	SDECL;
#endif
	if ((whom == DDI_DMA_SYNC_FORDEV) &&
	    (dimp->dmai_rflags & DMP_NODEVSYNC)) {
		return (DDI_SUCCESS);
	} else if ((whom == DDI_DMA_SYNC_FORCPU ||
	    whom == DDI_DMA_SYNC_FORKERNEL) &&
	    (dimp->dmai_rflags & DMP_NOCPUSYNC)) {
		return (DDI_SUCCESS);
	}
#ifdef	MEASURE_DDI
	SINIT("sync");
	SSTART;
	rval = (ddi_dma_mctl(HD, HD, h, DDI_DMA_SYNC, &o, &l, 0, whom));
	SSEND;
	return (rval);
#else
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_SYNC, &o, &l, 0, whom));
#endif
}

int
ddi_dma_free(ddi_dma_handle_t h)
{
#ifdef	MEASURE_DDI
	register rval;
	SDECL;
	SINIT("free");
	SSTART;
	rval = (ddi_dma_mctl(HD, HD, h, DDI_DMA_FREE, 0, 0, 0, 0));
	SSEND;
	return (rval);
#else
	return (ddi_dma_mctl(HD, HD, h, DDI_DMA_FREE, 0, 0, 0, 0));
#endif
}

int
ddi_iopb_alloc(dev_info_t *dip, ddi_dma_lim_t *limp, u_int len, caddr_t *iopbp)
{
	auto ddi_dma_lim_t defalt;
	if (!limp) {
		defalt = standard_limits;
		limp = &defalt;
	}
	return (i_ddi_mem_alloc(dip, limp, len, 0, 0, iopbp, (u_int *)0));
}

void
ddi_iopb_free(caddr_t iopb)
{
	i_ddi_mem_free(iopb, 0);
}

int
ddi_mem_alloc(dev_info_t *dip, ddi_dma_lim_t *limits, u_int length,
	u_int flags, caddr_t *kaddrp, u_int *real_length)
{
	auto ddi_dma_lim_t defalt;
	if (!limits) {
		defalt = standard_limits;
		limits = &defalt;
	}
	return (i_ddi_mem_alloc(dip, limits, length, flags & 0x1, 1, kaddrp,
	    real_length));
}

void
ddi_mem_free(caddr_t kaddr)
{
	i_ddi_mem_free(kaddr, 1);
}

/*
 * DMA alignment, burst sizes, and transfer minimums
 */

int
ddi_dma_burstsizes(ddi_dma_handle_t handle)
{
	register ddi_dma_impl_t *dimp = (ddi_dma_impl_t *) handle;

	if (!dimp)
		return (0);
	else
		return (dimp->dmai_burstsizes);
}

int
ddi_dma_devalign(ddi_dma_handle_t handle, u_int *alignment, u_int *mineffect)
{
	register ddi_dma_impl_t *dimp = (ddi_dma_impl_t *) handle;

	if (!dimp || !alignment || !mineffect)
		return (DDI_FAILURE);
	*alignment = 1 << ddi_ffs(dimp->dmai_burstsizes);
	*mineffect = dimp->dmai_minxfer;
	return (DDI_SUCCESS);
}

int
ddi_iomin(dev_info_t *a, int i, int stream)
{
	int r;
	/*
	 * Make sure that the initial value is sane
	 */
	if (i & (i - 1))
		return (0);
	if (i == 0)
		i = (stream) ? 4 : 1;

	r = ddi_ctlops(a, a, DDI_CTLOPS_IOMIN, (void *) stream, (void *) &i);
	if (r != DDI_SUCCESS || (i & (i - 1)))
		return (0);
	else
		return (i);
}

void
ddi_dmalim_merge(ddi_dma_lim_t *limit, ddi_dma_lim_t *mod)
{
	limit->dlim_addr_hi = (u_long)
	    min((u_int) limit->dlim_addr_hi, (u_int) mod->dlim_addr_hi);
	limit->dlim_cntr_max =
	    min(limit->dlim_cntr_max, mod->dlim_cntr_max);
	limit->dlim_burstsizes =
	    limit->dlim_burstsizes & mod->dlim_burstsizes;
	limit->dlim_minxfer =
	    maxbit(limit->dlim_minxfer, mod->dlim_minxfer);
	limit->dlim_dmaspeed = max(limit->dlim_dmaspeed, mod->dlim_dmaspeed);
}

/*
 * mmap/segmap interface:
 */

/*
 * ddi_segmap:		setup the default segment driver. Calls the drivers
 *			XXmmap routine to validate the range to be mapped.
 *			Return ENXIO of the range is not valid.  Create
 *			a seg_dev segment that contains all of the
 *			necessary information and will reference the
 *			default segment driver routines. It returns zero
 *			on success or non-zero on failure.
 */
int
ddi_segmap(dev_t dev, off_t offset, struct as *asp, caddr_t *addrp, off_t len,
    u_int prot, u_int maxprot, u_int flags, cred_t *credp)
{
	extern int spec_segmap(dev_t, u_int, struct as *, caddr_t *,
	    u_int, u_int, u_int, u_int, struct cred *);

	return (spec_segmap(dev, (u_int)offset, asp, addrp, (u_int)len,
	    prot, maxprot, flags, credp));
}

/*
 * ddi_map_fault:	Resolve mappings at fault time.  Used by segment
 *			drivers. Allows each successive parent to resolve
 *			address trasnslations and add its mappings to the
 *			mapping list supplied in the page structure. It
 *			returns zero on success	or non-zero on failure.
 */

int
ddi_map_fault(dev_info_t *dip, struct hat *hat, struct seg *seg,
    caddr_t addr, struct devpage *dp, u_int pfn, u_int prot, u_int lock)
{
	return (i_ddi_map_fault(dip, dip, hat, seg, addr, dp, pfn, prot, lock));
}

/*
 * Property functions:   See also, ddipropdefs.h.
 *
 * These functions are the framework for the property functions,
 * i.e. they support software defined properties.  All implementation
 * specific property handling (i.e.: self-identifying devices and
 * PROM defined properties are handled in the implementation specific
 * functions (defined in ddi_implfuncs.h).
 */

/*
 * nopropop:	Shouldn't be called, right?
 */

/* ARGSUSED */
int
nopropop(dev_t dev, dev_info_t *dip, ddi_prop_op_t prop_op, int mod_flags,
    char *name, caddr_t valuep, int *lengthp)
{
	/*
	 * Should this be a panic?
	 */

	cmn_err(CE_CONT, "nopropop for driver <%s>", DEVI(dip)->devi_name);
	return (DDI_PROP_NOT_FOUND);
}

#ifdef	DDI_PROP_DEBUG
int ddi_prop_debug_flag = 0;

int
ddi_prop_debug(int enable)
{
	int prev = ddi_prop_debug_flag;

	if ((enable != 0) || (prev != 0))
		printf("ddi_prop_debug: debugging %s\n",
		    enable ? "enabled" : "disabled");
	ddi_prop_debug_flag = enable;
	return (prev);
}

#endif	DDI_PROP_DEBUG

/*
 * Search a property list for a match, if found return pointer
 * to matching prop struct, else return NULL.
 */

static ddi_prop_t *
ddi_prop_search(dev_t dev, char *name, ddi_prop_t **list_head)
{
	ddi_prop_t	*propp;

	/*
	 * find the property in child's devinfo:
	 */

	/*
	 * Search order defined by this search function is
	 * first matching property with input dev ==
	 * DDI_DEV_T_ANY matching any dev (plus name must match)
	 */

	for (propp = *list_head; propp != NULL; propp = propp->prop_next)  {

		if (strcmp(propp->prop_name, name) != 0)
			continue;

		if ((dev != DDI_DEV_T_ANY) && (propp->prop_dev != dev))
			continue;

		return (propp);
	}

	return ((ddi_prop_t *)0);
}

/*
 * ddi_prop_op: The basic property operator for drivers.
 *
 * In ddi_prop_op, the type of valuep is interpreted based on prop_op:
 *
 *	prop_op			valuep
 *	------			------
 *
 *	PROP_LEN		<unused>
 *
 *	PROP_LEN_AND_VAL_BUF	Pointer to callers buffer
 *
 *	PROP_LEN_AND_VAL_ALLOC	Address of callers pointer (will be set to
 *				address of allocated buffer, if successful)
 */

static char *prop_no_mem_msg = "can't allocate memory for ddi property <%s>";

int
ddi_prop_op(dev_t dev, dev_info_t *dip, ddi_prop_op_t prop_op, int mod_flags,
    char *name, caddr_t valuep, int *lengthp)
{
	ddi_prop_t	*propp;
	int		i;
	caddr_t		buffer;
	caddr_t		prealloc = NULL;
	int		plength = 0;
	dev_info_t	*pdip;
	int		(*bop)();

	/*CONSTANTCONDITION*/
	while (1)  {

		mutex_enter(&(DEVI(dip)->devi_lock));

		/*
		 * find the property in child's devinfo:
		 * Search order is driver defined properties before
		 * system defined properties...
		 */

		if ((propp = ddi_prop_search(dev, name,
		    &(DEVI(dip)->devi_drv_prop_ptr))) == NULL)
			propp = ddi_prop_search(dev, name,
			    &(DEVI(dip)->devi_sys_prop_ptr));

		/*
		 * Software property found?
		 */
		if (propp != (ddi_prop_t *)0)   {

			/*
			 * If explicit undefine, return now.
			 */
			if (propp->prop_undef != 0)  {
				mutex_exit(&(DEVI(dip)->devi_lock));
				if (prealloc)
					kmem_free((_VOID *)prealloc,
					    (size_t)plength);
				return (DDI_PROP_UNDEFINED);
			}

			/*
			 * If length only request or prop length == 0,
			 * service request and return now.
			 */
			if ((prop_op == PROP_LEN) || (propp->prop_len == 0))  {
				*lengthp = propp->prop_len;
				mutex_exit(&(DEVI(dip)->devi_lock));
				if (prealloc)
					kmem_free((_VOID *)prealloc,
					    (size_t)plength);
				return (DDI_PROP_SUCCESS);
			}

			/*
			 * If LEN_AND_VAL_ALLOC and the request can sleep,
			 * drop the mutex, allocate the buffer, and go
			 * through the loop again.  If we already allocated
			 * the buffer, and the size of the property changed,
			 * keep trying...
			 */
			if ((prop_op == PROP_LEN_AND_VAL_ALLOC) &&
			    (mod_flags & DDI_PROP_CANSLEEP))  {
				if (prealloc && (propp->prop_len != plength)) {
					kmem_free((_VOID *)prealloc,
					    (size_t)plength);
					prealloc = NULL;
				}
				if (prealloc == 0)  {
					plength = propp->prop_len;
					mutex_exit(&(DEVI(dip)->devi_lock));
					prealloc = kmem_alloc((size_t)plength,
					    KM_SLEEP);
					continue;
				}
			}

			/*
			 * Allocate buffer, if required.  Either way,
			 * set `buffer' variable.
			 */
			i = *lengthp;			/* Get callers length */
			*lengthp = propp->prop_len;	/* Set callers length */

			switch (prop_op)  {

			case PROP_LEN_AND_VAL_ALLOC:

				if (prealloc == NULL)
					buffer = kmem_alloc(
					    (size_t)propp->prop_len,
					    KM_NOSLEEP);
				else
					buffer = prealloc;

				if (buffer == NULL)  {
					mutex_exit(&(DEVI(dip)->devi_lock));
					cmn_err(CE_CONT, prop_no_mem_msg, name);
					return (DDI_PROP_NO_MEMORY);
				}
				/* Set callers buf ptr */
				*(caddr_t *)valuep = buffer;
				break;

			case PROP_LEN_AND_VAL_BUF:

				if (propp->prop_len > (i))  {
					mutex_exit(&(DEVI(dip)->devi_lock));
					return (DDI_PROP_BUF_TOO_SMALL);
				}

				buffer = valuep;  /* get callers buf ptr */
				break;
			}

			/*
			 * Do the copy.
			 */
			(void) bcopy(propp->prop_val, buffer, propp->prop_len);
			mutex_exit(&(DEVI(dip)->devi_lock));
			return (DDI_PROP_SUCCESS);
		}

		mutex_exit(&(DEVI(dip)->devi_lock));
		if (prealloc)
			kmem_free((_VOID *)prealloc, (size_t)plength);
		prealloc = NULL;

		/*
		 * Prop not found, call parent bus_ops to deal with possible
		 * h/w layer (possible PROM defined props, etc.) and to
		 * possibly ascend the hierarchy, if allowed by mod_flags.
		 */
		pdip = (dev_info_t *) DEVI(dip)->devi_parent;

		/*
		 * One last call for the root driver PROM props?
		 */
		if (pdip == NULL)  {
			ASSERT(dip == ddi_root_node());
			return (ddi_bus_prop_op(dev, dip, dip, prop_op,
			    mod_flags, name, valuep, lengthp));
		}

		/*
		 * Instead of recursing, we do interative calls up the tree.
		 * As a bit of optimization, skip the bus_op level if the
		 * node is a s/w node and if the parent's bus_prop_op function
		 * is `ddi_bus_prop_op', because we know that in this case,
		 * this function does nothing.
		 */
		i = DDI_PROP_NOT_FOUND;
		bop = DEVI(pdip)->devi_ops->devo_bus_ops->bus_prop_op;

		if ((bop != ddi_bus_prop_op) ||
		    (DEVI(dip)->devi_nodeid != DEVI_PSEUDO_NODEID))  {
			i = (*bop)(dev, pdip, dip, prop_op,
			    mod_flags | DDI_PROP_DONTPASS,
			    name, valuep, lengthp);
		}

		if ((mod_flags & DDI_PROP_DONTPASS) ||
		    (i != DDI_PROP_NOT_FOUND))
			return (i);

		dip = pdip;
	}
	/*NOTREACHED*/
}

/*
 * Variable length props...
 */

/*
 * ddi_getlongprop:	Get variable length property len+val into a buffer
 *		allocated by property provider via kmem_alloc. Requestor
 *		is responsible for freeing returned property via kmem_free.
 *
 * 	Arguments:
 *
 *	dev_t:	Input:	dev_t of property.
 *	dip:	Input:	dev_info_t pointer of child.
 *	flags:	Input:	Possible flag modifiers are:
 *		DDI_PROP_DONTPASS:	Don't pass to parent if prop not found.
 *		DDI_PROP_CANSLEEP:	Memory allocation may sleep.
 *	name:	Input:	name of property.
 *	valuep:	Output:	Addr of callers buffer pointer.
 *	lengthp:Output:	*lengthp will contain prop length on exit.
 *
 * 	Possible Returns:
 *
 *		DDI_PROP_SUCCESS:	Prop found and returned.
 *		DDI_PROP_NOT_FOUND:	Prop not found
 *		DDI_PROP_UNDEFINED:	Prop explicitly undefined.
 *		DDI_PROP_NO_MEMORY:	Prop found, but unable to alloc mem.
 */

int
ddi_getlongprop(dev_t dev, dev_info_t *dip, int flags,
    char *name, caddr_t valuep, int *lengthp)
{
	return (ddi_prop_op(dev, dip, PROP_LEN_AND_VAL_ALLOC,
	    flags, name, valuep, lengthp));
}

/*
 *
 * ddi_getlongprop_buf:		Get long prop into pre-allocated callers
 *				buffer. (no memory allocation by provider).
 *
 *	dev_t:	Input:	dev_t of property.
 *	dip:	Input:	dev_info_t pointer of child.
 *	flags:	Input:	DDI_PROP_DONTPASS or NULL
 *	name:	Input:	name of property
 *	valuep:	Input:	ptr to callers buffer.
 *	lengthp:I/O:	ptr to length of callers buffer on entry,
 *			actual length of property on exit.
 *
 *	Possible returns:
 *
 *		DDI_PROP_SUCCESS	Prop found and returned
 *		DDI_PROP_NOT_FOUND	Prop not found
 *		DDI_PROP_UNDEFINED	Prop explicitly undefined.
 *		DDI_PROP_BUF_TOO_SMALL	Prop found, callers buf too small,
 *					no value returned, but actual prop
 *					length returned in *lengthp
 *
 */

int
ddi_getlongprop_buf(dev_t dev, dev_info_t *dip, int flags,
    char *name, caddr_t valuep, int *lengthp)
{
	return (ddi_prop_op(dev, dip, PROP_LEN_AND_VAL_BUF,
	    flags, name, valuep, lengthp));
}

/*
 * Integer/boolean sized props.
 *
 * Call is value only... returns found boolean or int sized prop value or
 * defvalue if prop not found or is wrong length or is explicitly undefined.
 * Only flag is DDI_PROP_DONTPASS...
 *
 * By convention, this interface returns boolean (0) sized properties
 * as value (int)1.
 *
 * This never returns an error, if property not found or specifically
 * undefined, the input `defvalue' is returned.
 */

int
ddi_getprop(dev_t dev, dev_info_t *dip, int flags, char *name, int defvalue)
{
	int	propvalue = defvalue;
	int	proplength = sizeof (int);
	int	error;

	error = ddi_prop_op(dev, dip, PROP_LEN_AND_VAL_BUF,
	    flags, name, (caddr_t)&propvalue, &proplength);

	if ((error == DDI_PROP_SUCCESS) && (proplength == 0))
		propvalue = 1;

	return (propvalue);
}

/*
 * Get prop length interface: flags are 0 or DDI_PROP_DONTPASS
 * if returns DDI_PROP_SUCCESS, length returned in *lengthp.
 */

int
ddi_getproplen(dev_t dev, dev_info_t *dip, int flags, char *name, int *lengthp)
{
	return (ddi_prop_op(dev, dip, PROP_LEN, flags, name, NULL, lengthp));
}

/*
 * Interface to create/modify a managed property on child's behalf...
 * Flags interpreted are:
 *	DDI_PROP_CANSLEEP:	Allow memory allocation to sleep.
 *	DDI_PROP_SYSTEM_DEF:	Manipulate system list rather than driver list.
 *
 * Use same dev_t when modifying or undefining a property.
 * Search for properties with DDI_DEV_T_ANY to match first named
 * property on the list.
 *
 * Properties are stored LIFO and subsequently will match the first
 * `matching' instance.
 */

/*
 * ddi_prop_create_common:	Internal common code for ddi_prop_create
 *				and ddi_prop_undefine (which is a create).
 *				undef_flag != 0 means explicit undefine.
 */

/*
 * define to get a new ddi_prop_t.
 * km_flags are KM_SLEEP or KM_NOSLEEP.
 */

#define	DDI_NEW_PROP_T(km_flags)	\
	((ddi_prop_t *)kmem_zalloc(sizeof (ddi_prop_t), km_flags))

static int
ddi_prop_create_common(dev_t dev, dev_info_t *dip, int flag, int undef_flag,
    char *name, caddr_t value, int length)
{
	ddi_prop_t	*new_propp, *propp;
	ddi_prop_t	**list_head = &(DEVI(dip)->devi_drv_prop_ptr);
	int		km_flags = KM_NOSLEEP;
	int		name_buf_len;

	/*
	 * If dev_t is DDI_DEV_T_ANY or name's length is zero return error.
	 */

	if ((dev == DDI_DEV_T_ANY) || (name == (char *)0) ||
	    (strlen(name) == 0))
		return (DDI_PROP_INVAL_ARG);

	if (flag & DDI_PROP_CANSLEEP)
		km_flags = KM_SLEEP;

	if (flag & DDI_PROP_SYSTEM_DEF)  {
		list_head = &(DEVI(dip)->devi_sys_prop_ptr);
	}

	if ((new_propp = DDI_NEW_PROP_T(km_flags)) == NULL)  {
		cmn_err(CE_CONT, prop_no_mem_msg, name);
		return (DDI_PROP_NO_MEMORY);
	}

	new_propp->prop_dev = dev;

	/*
	 * Allocate space for property name and copy it in...
	 */

	name_buf_len = strlen(name)+1;
	new_propp->prop_name = (char *)kmem_alloc((size_t)name_buf_len,
	    km_flags);
	if (new_propp->prop_name == 0)  {
		(void) kmem_free((_VOID *)new_propp, sizeof (ddi_prop_t));
		cmn_err(CE_CONT, prop_no_mem_msg, name);
		return (DDI_PROP_NO_MEMORY);
	}
	(void) bcopy((caddr_t)name, (caddr_t)new_propp->prop_name, (u_int)
	    name_buf_len);


	/*
	 * Set length and value ONLY if not an explicit property undefine:
	 * NOTE: value and length are zero for explicit undefines.
	 */

	if ((new_propp->prop_undef = undef_flag) == 0) {
		if  ((new_propp->prop_len = length) != 0) {
			new_propp->prop_val = (caddr_t)kmem_alloc(
			    (size_t)length, km_flags);
			if (new_propp->prop_val == 0)  {
				(void) kmem_free((_VOID *)new_propp->prop_name,
				    (size_t)name_buf_len);
				(void) kmem_free((_VOID *)new_propp,
				    sizeof (ddi_prop_t));
				cmn_err(CE_CONT, prop_no_mem_msg, name);
				return (DDI_PROP_NO_MEMORY);
			}
			(void) bcopy((caddr_t)value,
			    (caddr_t)new_propp->prop_val, (u_int)length);
		}
	}

	/*
	 * Link property into beginning of list. (Properties are LIFO order.)
	 */

	mutex_enter(&(DEVI(dip)->devi_lock));
	propp = *list_head;
	new_propp->prop_next = propp;
	*list_head = new_propp;
	mutex_exit(&(DEVI(dip)->devi_lock));
	return (DDI_PROP_SUCCESS);
}

/*
 * ddi_prop_create:	Define a managed property:
 *			See above for details.
 */

int
ddi_prop_create(dev_t dev, dev_info_t *dip, int flag,
    char *name, caddr_t value, int length)
{
	return (ddi_prop_create_common(dev, dip, flag & ~DDI_PROP_SYSTEM_DEF,
	    0, name, value, length));
}

int
e_ddi_prop_create(dev_t dev, dev_info_t *dip, int flag,
    char *name, caddr_t value, int length)
{
	return (ddi_prop_create_common(dev, dip, flag | DDI_PROP_SYSTEM_DEF,
	    0, name, value, length));
}

/*
 * ddi_prop_modify_common:	Modify a software managed property value
 *
 *			Set new length and value if found.
 *			returns DDI_PROP_NOT_FOUND, if s/w defined prop
 *			not found or no exact match of input dev_t.
 *			DDI_PROP_INVAL_ARG if dev is DDI_DEV_T_ANY or
 *			input name is the NULL string.
 *			DDI_PROP_NO_MEMORY if unable to allocate memory
 *
 *			Note: an undef can be modified to be a define,
 *			(you can't go the other way.)
 */

static int
ddi_prop_modify_common(dev_t dev, dev_info_t *dip, int flag,
    char *name, caddr_t value, int length)
{
	ddi_prop_t	*propp;
	int		km_flags = KM_NOSLEEP;
	caddr_t		p = NULL;

	if ((dev == DDI_DEV_T_ANY) || (name == (char *)0) ||
	    (strlen(name) == 0))
		return (DDI_PROP_INVAL_ARG);

	if (flag & DDI_PROP_CANSLEEP)
		km_flags = KM_SLEEP;

	/*
	 * Preallocate buffer, even if we don't need it...
	 */
	if (length != 0)  {
		p = (caddr_t)kmem_alloc((size_t)length, km_flags);
		if (p == NULL)  {
			cmn_err(CE_CONT, prop_no_mem_msg, name);
			return (DDI_PROP_NO_MEMORY);
		}
	}

	mutex_enter(&(DEVI(dip)->devi_lock));

	propp = DEVI(dip)->devi_drv_prop_ptr;
	if (flag & DDI_PROP_SYSTEM_DEF)  {
		propp = DEVI(dip)->devi_sys_prop_ptr;
	}

	while (propp != NULL) {
		if ((strcmp(name, propp->prop_name) == 0) &&
		    (dev == propp->prop_dev)) {

			/*
			 * Need to reallocate buffer?  If so, do it
			 * (carefully). (Reuse same space if new prop
			 * is same size and non-NULL sized).
			 */

			if (length != 0)
				bcopy((caddr_t)value, p, (u_int)length);

			if (propp->prop_len != 0)
				(void) kmem_free((_VOID *)propp->prop_val,
				    (size_t)propp->prop_len);

			propp->prop_len = length;
			propp->prop_val = p;
			propp->prop_undef = 0;	/* Modified an undef? */
			mutex_exit(&(DEVI(dip)->devi_lock));
			return (DDI_PROP_SUCCESS);
		}
		propp = propp->prop_next;
	}

	mutex_exit(&(DEVI(dip)->devi_lock));
	if (length != 0)
		(void) kmem_free((_VOID *)p, (size_t)length);
	return (DDI_PROP_NOT_FOUND);
}

int
ddi_prop_modify(dev_t dev, dev_info_t *dip, int flag,
    char *name, caddr_t value, int length)
{
	return (ddi_prop_modify_common(dev, dip, flag & ~DDI_PROP_SYSTEM_DEF,
	    name, value, length));
}

int
e_ddi_prop_modify(dev_t dev, dev_info_t *dip, int flag,
    char *name, caddr_t value, int length)
{
	return (ddi_prop_modify_common(dev, dip, flag | DDI_PROP_SYSTEM_DEF,
	    name, value, length));
}

/*
 * ddi_prop_remove_common:	Undefine a managed property:
 *			Input dev_t must match dev_t when defined.
 *			Returns DDI_PROP_NOT_FOUND, possibly.
 *			DDI_PROP_INVAL_ARG is also possible if dev is
 *			DDI_DEV_T_ANY or incoming name is the NULL string.
 */

static int
ddi_prop_remove_common(dev_t dev, dev_info_t *dip, char *name, int flag)
{
	ddi_prop_t	**list_head = &(DEVI(dip)->devi_drv_prop_ptr);
	ddi_prop_t	*propp;
	ddi_prop_t	*lastpropp = NULL;

	if ((dev == DDI_DEV_T_ANY) || (name == (char *)0) ||
	    (strlen(name) == 0)) {
		return (DDI_PROP_INVAL_ARG);
	}

	if (flag & DDI_PROP_SYSTEM_DEF)
		list_head = &(DEVI(dip)->devi_sys_prop_ptr);

	mutex_enter(&(DEVI(dip)->devi_lock));

	for (propp = *list_head; propp != NULL; propp = propp->prop_next)  {
		if ((strcmp(name, propp->prop_name) == 0) &&
		    (dev == propp->prop_dev)) {
			/*
			 * Unlink this propp allowing for it to
			 * be first in the list:
			 */

			if (lastpropp == NULL)
				*list_head = propp->prop_next;
			else
				lastpropp->prop_next = propp->prop_next;

			mutex_exit(&(DEVI(dip)->devi_lock));

			/*
			 * Free memory and return...
			 */
			(void) kmem_free((_VOID *)propp->prop_name,
			    (size_t)(strlen(propp->prop_name) + 1));
			if (propp->prop_len != 0)
				(void) kmem_free((_VOID *)propp->prop_val,
				    (size_t)(propp->prop_len));
			(void) kmem_free((_VOID *)propp, sizeof (ddi_prop_t));
			return (DDI_PROP_SUCCESS);
		}
		lastpropp = propp;
	}
	mutex_exit(&(DEVI(dip)->devi_lock));
	return (DDI_PROP_NOT_FOUND);
}

int
ddi_prop_remove(dev_t dev, dev_info_t *dip, char *name)
{
	return (ddi_prop_remove_common(dev, dip, name, 0));
}

int
e_ddi_prop_remove(dev_t dev, dev_info_t *dip, char *name)
{
	return (ddi_prop_remove_common(dev, dip, name, DDI_PROP_SYSTEM_DEF));
}

/*
 * ddi_prop_remove_all_common:		Used before unloading a driver to remove
 *				all properties. (undefines all dev_t's props.)
 *				Also removes `explicitly undefined' props.
 *
 *				No errors possible.
 */

static void
ddi_prop_remove_all_common(dev_info_t *dip, int flag)
{
	ddi_prop_t	**list_head = &(DEVI(dip)->devi_drv_prop_ptr);
	ddi_prop_t	*propp;
	ddi_prop_t	*freep;

	if (flag & DDI_PROP_SYSTEM_DEF)
		list_head = &(DEVI(dip)->devi_sys_prop_ptr);

	mutex_enter(&(DEVI(dip)->devi_lock));
	propp = *list_head;

	while (propp != NULL)  {
		freep = propp;
		propp = propp->prop_next;
		(void) kmem_free((_VOID *)freep->prop_name,
		    (size_t)(strlen(freep->prop_name) + 1));
		if (freep->prop_len != 0)
			(void) kmem_free((_VOID *)freep->prop_val,
			    (size_t)(freep->prop_len));
		kmem_free((_VOID *)freep, sizeof (ddi_prop_t));
	}

	*list_head = NULL;
	mutex_exit(&(DEVI(dip)->devi_lock));
}


/*
 * ddi_prop_remove_all:		Remove all driver prop definitions.
 */

void
ddi_prop_remove_all(dev_info_t *dip)
{
	ddi_prop_remove_all_common(dip, 0);
}

/*
 * e_ddi_prop_remove_all:	Remove all system prop definitions.
 */

void
e_ddi_prop_remove_all(dev_info_t *dip)
{
	ddi_prop_remove_all_common(dip, (int)DDI_PROP_SYSTEM_DEF);
}

/*
 * ddi_prop_undefine:	Explicitly undefine a property.  Property
 *			searches which match this property return
 *			the error code DDI_PROP_UNDEFINED.
 *
 *			Use ddi_prop_remove to negate effect of
 *			ddi_prop_undefine
 *
 * 			See above for error returns.
 */

int
ddi_prop_undefine(dev_t dev, dev_info_t *dip, int flag, char *name)
{
	return (ddi_prop_create_common(dev, dip, flag & ~DDI_PROP_SYSTEM_DEF,
	    (int) -1, name, (caddr_t) NULL, (int) 0));
}

int
e_ddi_prop_undefine(dev_t dev, dev_info_t *dip, int flag, char *name)
{
	return (ddi_prop_create_common(dev, dip, flag | DDI_PROP_SYSTEM_DEF,
	    (int) -1, name, (caddr_t) NULL, (int) 0));
}

/*
 * The ddi_bus_prop_op default bus nexus prop op function.
 *
 * Code to search hardware layer (PROM), if it exists,
 * on behalf of child, then, if appropriate, ascend and check
 * my own software defined properties...
 *
 * if input dip != child_dip, then call is on behalf of child
 * to search PROM, do it via ddi_bus_prop_op and ascend only
 * if allowed.
 *
 * if input dip == ch_dip (child_dip), call is on behalf of root driver,
 * to search for PROM defined props only.
 *
 * Note that the PROM search is done only if the requested dev
 * is either DDI_DEV_T_ANY or DDI_DEV_T_NONE. PROM properties
 * have no associated dev, thus are automatically associated with
 * DDI_DEV_T_NONE.
 *
 * Modifying flag DDI_PROP_NOTPROM inhibits the search in the h/w layer.
 */

int
ddi_bus_prop_op(dev_t dev, dev_info_t *dip, dev_info_t *ch_dip,
    ddi_prop_op_t prop_op, int mod_flags,
    char *name, caddr_t valuep, int *lengthp)
{

	int	len;
	caddr_t	buffer;
	extern void impl_fix_props(dev_info_t *dip, dev_info_t *ch_dip,
	    char *name, int len, caddr_t buffer);

	/*
	 * If requested dev is DDI_DEV_T_NONE or DDI_DEV_T_ANY, then
	 * Look in callers PROM if it's a self identifying device...
	 * XXX: For sun4c, we use nodeid == DEVI_PSEUDO_NODEID
	 * to indicate a non-self identifying device.
	 *
	 * Note that this is very similar to ddi_prop_op, but we
	 * search the PROM instead of the s/w defined properties,
	 * and we are called on by the parent driver to do this for
	 * the child.
	 */

	if (((dev == DDI_DEV_T_NONE) || (dev == DDI_DEV_T_ANY)) &&
	    (DEVI(ch_dip)->devi_nodeid != DEVI_PSEUDO_NODEID) &&
	    ((mod_flags & DDI_PROP_NOTPROM) == 0))  {
		len = prom_getproplen(DEVI(ch_dip)->devi_nodeid, name);
		if (len == -1)
			goto prop_not_in_prom;

		/*
		 * If length only request or prop length == 0, get out
		 */

		if ((prop_op == PROP_LEN) || (len == 0))  {
			*lengthp = len;
			return (DDI_PROP_SUCCESS);
		}

		/*
		 * Allocate buffer if required... (either way `buffer'
		 * is receiving address).
		 */

		switch (prop_op)  {

		case PROP_LEN_AND_VAL_ALLOC:

			buffer = (caddr_t)kmem_alloc((size_t)len,
			    mod_flags & DDI_PROP_CANSLEEP ?
			    KM_SLEEP : KM_NOSLEEP);
			if (buffer == NULL)  {
				cmn_err(CE_CONT, prop_no_mem_msg, name);
				return (DDI_PROP_NO_MEMORY);
			}
			*(caddr_t *)valuep = buffer;
			break;

		case PROP_LEN_AND_VAL_BUF:

			if (len > (*lengthp))  {
				*lengthp = len;
				return (DDI_PROP_BUF_TOO_SMALL);
			}

			buffer = valuep;
			break;
		}

		/*
		 * Call the PROM function to do the copy.
		 */
		(void) prom_getprop(DEVI(ch_dip)->devi_nodeid, name, buffer);
		*lengthp = len;	/* return the actual length to the caller */
		/*
		 * Give the implementation a chance to correct things.
		 */
		(void) impl_fix_props(dip, ch_dip, name, len, buffer);
		return (DDI_PROP_SUCCESS);
	}

prop_not_in_prom:

	if ((mod_flags & DDI_PROP_DONTPASS) != 0)
		return (DDI_PROP_NOT_FOUND);

	if (ch_dip == ddi_root_node())  {
		static char *options = "options";
		static dev_info_t *options_dip;
		/*
		 * As a last resort, when we've reached
		 * the top and still haven't found the
		 * property, find the 'options' node
		 * (if it exists) and see if the desired
		 * property is attached to it.
		 *
		 * Load the driver if we haven't already done it,
		 * and we know it is not unloadable.
		 */
		if ((options_dip == NULL) &&
		    (ddi_install_driver(options) == DDI_SUCCESS))  {
			options_dip = ddi_find_devinfo(options, 0, 0);
		}
		ASSERT(options_dip != NULL);
		/*
		 * Force the "don't pass" flag to *just* see
		 * what the options node has to offer.
		 */
		return (ddi_prop_op(dev, options_dip, prop_op,
		    mod_flags|DDI_PROP_DONTPASS, name, valuep, lengthp));
	}

	/*
	 * Otherwise, continue search with parent's s/w defined properties...
	 * NOTE: Using `dip' in following call increments the level.
	 */

	return (ddi_prop_op(dev, dip, prop_op, mod_flags,
	    name, valuep, lengthp));
}

/*
 * External property functions used by other parts of the kernel...
 */

/*
 * e_ddi_getlongprop: See comments for ddi_get_longprop.
 *			dev to dip conversion performed by driver.
 */

int
e_ddi_getlongprop(dev_t dev, vtype_t type, char *name, int flags,
    caddr_t valuep, int *lengthp)
{
	dev_info_t *devi;
	ddi_prop_op_t prop_op = PROP_LEN_AND_VAL_ALLOC;
	register int error;

	if ((devi = e_ddi_get_dev_info(dev, type)) == NULL)
		return (DDI_PROP_NOT_FOUND);	/* XXX */
	error = cdev_prop_op(dev, devi, prop_op, flags, name, valuep, lengthp);
	ddi_rele_driver(getmajor(dev));
	return (error);
}

/*
 * e_ddi_getlongprop_buf:	See comments for ddi_getlongprop_buf.
 *				dev to dip conversion done by driver.
 */

int
e_ddi_getlongprop_buf(dev_t dev, vtype_t type, char *name, int flags,
    caddr_t valuep, int *lengthp)
{
	dev_info_t *devi;
	ddi_prop_op_t prop_op = PROP_LEN_AND_VAL_BUF;
	register int error;

	if ((devi = e_ddi_get_dev_info(dev, type)) == NULL)
		return (DDI_PROP_NOT_FOUND);	/* XXX */
	error = cdev_prop_op(dev, devi, prop_op, flags, name, valuep, lengthp);
	ddi_rele_driver(getmajor(dev));
	return (error);
}

/*
 * e_ddi_getprop:	See comments for ddi_getprop.
 *			dev to dip conversion done by driver.
 */


int
e_ddi_getprop(dev_t dev, vtype_t type, char *name, int flags, int defvalue)
{
	dev_info_t *devi;
	ddi_prop_op_t prop_op = PROP_LEN_AND_VAL_BUF;
	int	propvalue = defvalue;
	int	proplength = sizeof (int);
	int	error;

	if ((devi = e_ddi_get_dev_info(dev, type)) == NULL)
		return (defvalue);
	error = cdev_prop_op(dev, devi, prop_op,
	    flags, name, (caddr_t)&propvalue, &proplength);
	ddi_rele_driver(getmajor(dev));

	if ((error == DDI_PROP_SUCCESS) && (proplength == 0))
		propvalue = 1;

	return (propvalue);
}


/*
 * e_ddi_getproplen:	See comments for ddi_getproplen.
 *			dev to dip conversion done by driver.
 */
int
e_ddi_getproplen(dev_t dev, vtype_t type, char *name, int flags, int *lengthp)
{
	dev_info_t *devi = e_ddi_get_dev_info(dev, type);
	ddi_prop_op_t prop_op = PROP_LEN;
	register int error;

	if ((devi = e_ddi_get_dev_info(dev, type)) == NULL)
		return (DDI_PROP_NOT_FOUND);	/* XXX */
	error = cdev_prop_op(dev, devi, prop_op, flags, name, NULL, lengthp);
	ddi_rele_driver(getmajor(dev));
	return (error);
}


/*
 * e_ddi_get_dev_info:	Call driver's devo_getinfo entry point if defined.
 *
 * NOTE: The dev_get_dev_info() routine returns with a hold on the
 * devops for the underlying driver.  The caller should ensure that
 * they get decremented again (once the object is freeable!)
 */

static char *bad_dev =
	"e_ddi_get_dev_info: Illegal major device number <%d>";

dev_info_t *
e_ddi_get_dev_info(dev_t dev, vtype_t type)
{
	register dev_info_t *dip = (dev_info_t *)0;

	switch (type) {
	case VCHR:
	case VBLK:
		if (getmajor(dev) >= devcnt)  {
			cmn_err(CE_CONT, bad_dev, getmajor(dev));
		} else {
			dip = dev_get_dev_info(dev, OTYP_CHR);
		}
		break;

	default:
		break;
	}

	return (dip);
}

/*
 * Functions for the manipulation of dev_info structures
 */

/*
 * This general-purpose routine traverses the tree of dev_info nodes,
 * starting from the given node, and calls the given function for each
 * node that it finds with the current node and the pointer arg (which
 * can point to a structure of information that the function
 * needs) as arguments.
 *
 * It does the walk a layer at a time, not depth-first.
 *
 * The given function must return one of the values defined above.
 *
 */

void
ddi_walk_devs(dev_info_t *dev, int (*f)(dev_info_t *, void *), void *arg)
{
	register dev_info_t *lw, *stop = (dev_info_t *) NULL;
	dev_info_t *parent, *child;

	if (dev == (dev_info_t *) NULL || f == (int (*)())  NULL)
		return;

	/*
	 * Save the parent pointer so that the list of siblings can be found
	 * after this loop, even if dev has been deleted.
	 */
	parent = ddi_get_parent(dev);
	lw = dev;
	while (lw) {
		/*
		 * Save the sibling pointer in case lw gets deleted.
		 */
		register dev_info_t *sibling = ddi_get_next_sibling(lw);
		switch ((*f)(lw, arg)) {
		case DDI_WALK_PRUNECHILD:
			/*
			 * This gets tricky here. We need to prune any
			 * search of the children of this node, but we
			 * aren't normally going to do any searching until
			 * later (below). How to get around this? Well,
			 * do a ddi_walk_devs on our next sibling, if
			 * any, and set this sibling as a sentinel
			 * that will keep us from going further than
			 * here down below.
			 * XXX - of course this won't work if f causes the
			 * sibling to be removed.  So functions (f) which
			 * do that shouldn't return DDI_WALK_PRUNECHILD!!
			 */
			stop = lw;
			ddi_walk_devs((dev_info_t *) DEVI(lw)->devi_sibling,
			    f, arg);

			/*
			 * We NULL lw out because we are now unconditionally
			 * done traversing the list of siblings.
			 */
			lw = (dev_info_t *) NULL;
			break;
		case DDI_WALK_TERMINATE:
			return;
		case DDI_WALK_PRUNESIB:
			lw = (dev_info_t *) NULL;
			/*FALLTHROUGH*/
		case DDI_WALK_CONTINUE:
		default:
			break;
		}
		if (lw == (dev_info_t *)NULL)
			break;
		lw = sibling;
	}
	if (parent == NULL)
		lw = ddi_root_node();
	else
		lw = ddi_get_child(parent);
	while (lw != stop) {
		register dev_info_t *sibling = ddi_get_next_sibling(lw);
		if ((child = (dev_info_t *) DEVI(lw)->devi_child) != NULL)
			ddi_walk_devs(child, f, arg);
		lw = sibling;
	}
}

/*
 * Routines to get at elements of the dev_info structure
 */

/*
 * ddi_get_name: Return the name of the devinfo node
 */
char *
ddi_get_name(dev_info_t *dip)
{
	return (DEVI(dip)->devi_name);
}

/*
 * ddi_get_nodeid:	Get nodeid stored in dev_info structure.
 */
int
ddi_get_nodeid(dev_info_t *dip)
{
	return (DEVI(dip)->devi_nodeid);
}

int
ddi_get_instance(dev_info_t *dip)
{
	return (DEVI(dip)->devi_instance);
}

struct dev_ops *
ddi_get_driver(dev_info_t *dip)
{
	return (DEVI(dip)->devi_ops);
}

void
ddi_set_driver(dev_info_t *dip, struct dev_ops *devo)
{
	DEVI(dip)->devi_ops = devo;
}

/*
 * ddi_set_driver_private/ddi_get_driver_private:
 * Get/set device driver private data in devinfo.
 */
void
ddi_set_driver_private(dev_info_t *dip, caddr_t data)
{
	DEVI(dip)->devi_driver_data = data;
}

caddr_t
ddi_get_driver_private(dev_info_t *dip)
{
	return ((caddr_t) DEVI(dip)->devi_driver_data);
}

/*
 * ddi_get_parent, ddi_get_child, ddi_get_next_sibling
 */

dev_info_t *
ddi_get_parent(dev_info_t *dip)
{
	return ((dev_info_t *) DEVI(dip)->devi_parent);
}

dev_info_t *
ddi_get_child(dev_info_t *dip)
{
	return ((dev_info_t *) DEVI(dip)->devi_child);
}

dev_info_t *
ddi_get_next_sibling(dev_info_t *dip)
{
	return ((dev_info_t *) DEVI(dip)->devi_sibling);
}

dev_info_t *
ddi_get_next(dev_info_t *dip)
{
	return ((dev_info_t *) DEVI(dip)->devi_next);
}

void
ddi_set_next(dev_info_t *dip, dev_info_t *nextdip)
{
	DEVI(dip)->devi_next = DEVI(nextdip);
	return;
}

/*
 * ddi_add_child:	Add a child dev_info to the specified parent.
 *			A zeroed dev_info structure is allocated
 *			and added as a child of the given "dip".
 *			The new dev_info pointer is returned if
 *			successful.
 */

dev_info_t *
ddi_add_child(dev_info_t *pdip, char *name, u_int nodeid, u_int unit)
{
	return (i_ddi_add_child(pdip, name, nodeid, unit));
}

/*
 * ddi_remove_child:	Remove the given child and free the space
 *			occupied by the dev_info structure.
 *
 *			Parent and driver private data should already
 *			be released before calling this function.
 *
 *			If there are children devices to this dev, we
 *			refuse to free the device.
 */

int
ddi_remove_child(dev_info_t *dip, int lockheld)
{
	return (i_ddi_remove_child(dip, lockheld));
}


/*
 * This routine appends the second argument onto the children list for the
 * first argument. It always appends it to the end of the list.
 * It also adds the new instance to the linked list of driver instances.
 */

void
ddi_append_dev(dev_info_t *pdip, register dev_info_t *cdip)
{
	register struct dev_info *dev;
	int major;
	register struct devnames *dnp;
	extern struct devnames orphanlist;

	rw_enter(&(devinfo_tree_lock), RW_WRITER);
	if ((dev = DEVI(pdip)->devi_child) == (struct dev_info *) NULL) {
		DEVI(pdip)->devi_child = DEVI(cdip);
	} else {
		while (dev->devi_sibling != (struct dev_info *) NULL)
			dev = dev->devi_sibling;
		dev->devi_sibling = DEVI(cdip);
	}
	DEVI(cdip)->devi_parent = DEVI(pdip);
	rw_exit(&(devinfo_tree_lock));

	/*
	 * If there is no name_to_major entry for this node, add it
	 * the orphan list, and we'll try to unorphan it if we are
	 * told to read the major device number binding file.
	 */
	if ((major = ddi_name_to_major(ddi_get_name(cdip))) == -1)
		dnp = &orphanlist;
	else
		dnp = &(devnamesp[major]);

	/*
	 * Add this instance to the linked list of instances.
	 */
	LOCK_DEV_OPS(&(dnp->dn_lock));
	if ((dev = DEVI(dnp->dn_head)) == NULL)  {
		dnp->dn_head = cdip;
		UNLOCK_DEV_OPS(&(dnp->dn_lock));
		return;
	}

	while (dev->devi_next != NULL)  {
		dev = dev->devi_next;
	}
	dev->devi_next = DEVI(cdip);

	UNLOCK_DEV_OPS(&(dnp->dn_lock));
	return;
}

/*
 * Add this list of devinfos to the end of the orphan list.
 * Not an external ddi function!
 */

void
ddi_orphan_devs(register dev_info_t *dip)
{
	register dev_info_t *odip, *ndip;
	extern struct devnames orphanlist;
	register struct devnames *dnp = &orphanlist;

	LOCK_DEV_OPS(&(dnp->dn_lock));
	if ((odip = dnp->dn_head) == NULL)
		dnp->dn_head = dip;
	else {
		while ((ndip = (dev_info_t *)DEVI(odip)->devi_next) != NULL)
			odip = ndip;
		DEVI(odip)->devi_next = DEVI(dip);
	}
	UNLOCK_DEV_OPS(&(dnp->dn_lock));
}

/*
 * If we re-read the major number binding file, try to
 * add any orphaned devinfo nodes to the devices instance list.
 * Not an external DDI function!
 */
void
ddi_unorphan_devs(void)
{
	register struct dev_info *dev;
	int major;
	register struct devnames *dnp;
	register dev_info_t *dip;
	dev_info_t *ndip, *pdip;
	extern struct devnames orphanlist;

#ifdef lint
	ndip = NULL;	/* See 1094364 */
#endif
	LOCK_DEV_OPS(&(orphanlist.dn_lock));
	pdip = NULL;
	for (dip = orphanlist.dn_head; dip != NULL; dip = ndip)  {
		ndip = ddi_get_next(dip);
		if ((major = ddi_name_to_major(ddi_get_name(dip))) == -1)  {
			pdip = dip;
			continue;
		}

		/* Unlink dip from orphanlist. */
		if (pdip == NULL)
			orphanlist.dn_head = (dev_info_t *)DEVI(dip)->devi_next;
		else
			DEVI(pdip)->devi_next = DEVI(ndip);
		DEVI(dip)->devi_next = NULL;

		/* Add it to major's instance list. */
		dnp = &devnamesp[major];
		LOCK_DEV_OPS(&(dnp->dn_lock));
		if ((dev = DEVI(dnp->dn_head)) == NULL)
			dnp->dn_head = dip;
		else {
			while (dev->devi_next != NULL)
				dev = dev->devi_next;
			dev->devi_next = DEVI(dip);
		}
		UNLOCK_DEV_OPS(&(dnp->dn_lock));
	}
	UNLOCK_DEV_OPS(&(orphanlist.dn_lock));
	return;
}

/*
 * ddi_load_driver(name)
 *
 * Load a device driver.
 *
 */

ddi_load_driver(char *name)
{
	struct par_list *pl;
	major_t major;

	if ((modloadonly("drv", name) == -1) ||
	    ((major = ddi_name_to_major(name)) == -1))
		return (DDI_FAILURE);

	pl = impl_make_parlist(major);
	LOCK_DEV_OPS(&(devnamesp[major].dn_lock));
	devnamesp[major].dn_pl = pl;
	UNLOCK_DEV_OPS(&(devnamesp[major].dn_lock));
	return (DDI_SUCCESS);
}

struct dev_ops *
ddi_hold_installed_driver(major_t major)
{
	register struct devnames *dnp;
	register int circular;
	register struct dev_ops *ops;
	extern struct dev_ops *mod_hold_dev_by_major(major_t);
	extern void attach_driver_to_hw_nodes(major_t, struct dev_ops *);
	extern int impl_make_devinfos(major_t);
	extern int mod_remove_by_name(char *);

	/*
	 * Load the driver; if this fails there is nothing left to do.
	 */
	if ((ops = mod_hold_dev_by_major(major)) == NULL)
		return (NULL);

	/*
	 * Wait for or get busy/changing.
	 * Handle circular dependencies. (sbus-xbox-sbus)
	 */

	dnp = &(devnamesp[major]);
	LOCK_DEV_OPS(&(dnp->dn_lock));

	/*
	 * Is this thread already installing this driver?
	 * If yes, mark it as a circular dependency and continue.
	 * If not, wait for other threads to finish with this driver.
	 */
	if (DN_BUSY_CHANGING(dnp->dn_flags) &&
	    (dnp->dn_busy_thread == curthread))  {
		dnp->dn_circular++;
	} else {
		while (DN_BUSY_CHANGING(dnp->dn_flags))
			cv_wait(&(dnp->dn_wait), &(dnp->dn_lock));
		dnp->dn_flags |= DN_BUSY_LOADING;
		dnp->dn_busy_thread = curthread;
	}
	circular = dnp->dn_circular;
	UNLOCK_DEV_OPS(&(dnp->dn_lock));

	/*
	 * If dev_info nodes haven't been made from the hwconf file
	 * for this driver, make them.  If we are in a circular dependency,
	 * and this driver is a nexus driver, skip this to avoid
	 * infinite recursion -- non-sid nexus cycles are not supported.
	 * (a -> b -> a where `a' is a nexus is not supported unless the
	 * nodes are self-identifying.
	 */
	if ((!((circular) && NEXUS_DRV(ops))) &&
	    (!(dnp->dn_flags & DN_DEVI_MADE))) {
		(void) impl_make_devinfos(major);
	}

	/*
	 * Now we try to attach the driver to hw devinfos (if any)
	 * and check to make sure it was attached somewhere.
	 * If it wasn't attached anywhere, then we can toss it.
	 * We make sure we only go through this code once, on behalf
	 * of the first call into this function.
	 */
	if ((!circular) && (!(dnp->dn_flags & DN_WALKED_TREE))) {
		attach_driver_to_hw_nodes(major, ops);
		LOCK_DEV_OPS(&(dnp->dn_lock));
		dnp->dn_flags |= DN_WALKED_TREE;
		UNLOCK_DEV_OPS(&(dnp->dn_lock));
		if (!(dnp->dn_flags & DN_DEVS_ATTACHED)) {
			ddi_rele_driver(major);
			ops = NULL;
			LOCK_DEV_OPS(&(dnp->dn_lock));
			dnp->dn_flags = DN_BUSY_UNLOADING;
			UNLOCK_DEV_OPS(&(dnp->dn_lock));
			mod_remove_by_name(ddi_major_to_name(major));
			cmn_err(CE_CONT,
			    "?Unable to install/attach driver '%s'\n",
			    ddi_major_to_name(major));
		}
	}

	LOCK_DEV_OPS(&(dnp->dn_lock));
	if (circular)
		dnp->dn_circular--;
	else  {
		dnp->dn_flags &= ~(DN_BUSY_CHANGING_BITS);
		dnp->dn_busy_thread = NULL;
		cv_broadcast(&(dnp->dn_wait));
	}
	UNLOCK_DEV_OPS(&(dnp->dn_lock));
	return (ops);
}

void
ddi_rele_driver(major_t maj)
{
	extern void mod_rele_dev_by_major(major_t);

	mod_rele_dev_by_major(maj);
}

void
ddi_rele_devi(dev_info_t *devi)
{
	extern void mod_rele_dev_by_devi(dev_info_t *);

	mod_rele_dev_by_devi(devi);
}

/*
 * ddi_install_driver(name)
 *
 * Driver installation is currently a byproduct of driver loading.  This
 * may change.
 */

int
ddi_install_driver(char *name)
{
	register major_t major;

	if (((major = ddi_name_to_major(name)) == -1) ||
	    (ddi_hold_installed_driver(major) == NULL))
		return (DDI_FAILURE);
	ddi_rele_driver(major);
	return (DDI_SUCCESS);
}

/*
 * ddi_root_node:		Return root node of devinfo tree
 */

dev_info_t *
ddi_root_node(void)
{
	extern struct dev_info *top_devinfo;
	return ((dev_info_t *)top_devinfo);
}

/*
 * ddi_find_devinfo- these routines look for a specifically named device
 */

static dev_info_t *
ddi_find_devinfo_search(dev_info_t *dip, char *name, int unit, int need_drv)
{
	dev_info_t *rdip;

	while (dip) {
		if ((DEVI(dip)->devi_name &&
		    strcmp(DEVI(dip)->devi_name, name) == 0) &&
		    (unit == -1 || DEVI(dip)->devi_instance == unit) &&
		    (need_drv == 0 || DEVI(dip)->devi_ops)) {
			return (dip);
		}
		if (DEVI(dip)->devi_child) {
			rdip = ddi_find_devinfo_search((dev_info_t *)
			    DEVI(dip)->devi_child, name, unit, need_drv);
			if (rdip) {
				return (rdip);
			}
		}
		dip = (dev_info_t *) DEVI(dip)->devi_sibling;
	}
	return (dip);
}

dev_info_t *
ddi_find_devinfo(char *name, int unit, int need_drv)
{
	dev_info_t *dip = ddi_root_node();

	if (dip != NULL) {
		rw_enter(&(devinfo_tree_lock), RW_READER);
		dip = ddi_find_devinfo_search(dip, name, unit, need_drv);
		rw_exit(&(devinfo_tree_lock));
	}
	return (dip);
}

/*
 * Miscellaneous functions:
 */

/*
 * Implementation specific hooks
 */

void
ddi_report_dev(dev_info_t *d)
{
	register char *b;

	(void) ddi_ctlops(d, d, DDI_CTLOPS_REPORTDEV, (void *)0, (void *)0);

	/*
	 * If this devinfo node has cb_ops, it's implicitly accessible from
	 * userland, so we print its full name together with the instance
	 * number 'abbreviation' that the driver may use internally.
	 */
	if (DEVI(d)->devi_ops->devo_cb_ops != (struct cb_ops *)0 &&
	    (b = kmem_zalloc(MAXPATHLEN, KM_NOSLEEP))) {
		cmn_err(CE_CONT, "?%s%d is %s\n",
		    DEVI(d)->devi_name, DEVI(d)->devi_instance,
		    ddi_pathname(d, b));
		kmem_free(b, MAXPATHLEN);
	}
}

int
ddi_dev_regsize(dev_info_t *dev, u_int rnumber, off_t *result)
{
	return (ddi_ctlops(dev, dev, DDI_CTLOPS_REGSIZE,
	    (void *)&rnumber, (void *) result));
}

int
ddi_dev_nregs(dev_info_t *dev, int *result)
{
	return (ddi_ctlops(dev, dev, DDI_CTLOPS_NREGS, 0, (void *) result));
}

int
ddi_dev_nintrs(dev_info_t *dev, int *result)
{
	return (ddi_ctlops(dev, dev, DDI_CTLOPS_NINTRS,
	    (void *)0, (void *) result));
}

int
ddi_dev_is_sid(dev_info_t *d)
{
	return (ddi_ctlops(d, d, DDI_CTLOPS_SIDDEV, (void *)0, (void *) 0));
}

int
ddi_slaveonly(dev_info_t *d)
{
	return (ddi_ctlops(d, d, DDI_CTLOPS_SLAVEONLY, (void *)0, (void *)0));
}

int
ddi_dev_affinity(dev_info_t *a, dev_info_t *b)
{
	return (ddi_ctlops(a, a, DDI_CTLOPS_AFFINITY, (void *)b, (void *)0));
}

/*
 * set/run callback lists
 */

struct {
	u_int	nc_asked;
	u_int	nc_asked_safe;
	u_int	nc_run;
	u_int	nc_run_safe;
	u_int	nc_runouts;
} cbstats;

kmutex_t ddi_callback_mutex;
caddr_t ddi_callback_list = (caddr_t) 0;

void
ddi_set_callback(int (*funcp)(), caddr_t arg, int *listid)
{
	register struct ddi_callback *list, *new;

	mutex_enter (&ddi_callback_mutex);
	new = (struct ddi_callback *)
	    kmem_fast_alloc(&ddi_callback_list, sizeof (*new), 30, KM_NOSLEEP);
	if (new == (struct ddi_callback *) 0) {
		mutex_exit (&ddi_callback_mutex);
		cmn_err (CE_PANIC, "ddi_setcallback: no callback structures");
		/* NOTREACHED */
	}

	list = (struct ddi_callback *) *listid;
	if (list) {
		while (list->c_next != (struct ddi_callback *) 0)
			list = list->c_next;
		list->c_next  = new;
	} else {
		*listid = (int) new;
	}
	new->c_next = (struct ddi_callback *) 0;
	new->c_call = funcp;
	new->c_arg = arg;
	if (UNSAFE_DRIVER_LOCK_HELD()) {
		new->c_mutex = &unsafe_driver;
	} else {
		cbstats.nc_asked_safe++;
		new->c_mutex = (kmutex_t *) 0;
	}
	cbstats.nc_asked++;
	mutex_exit(&ddi_callback_mutex);
}

static int
real_callback_run(caddr_t arg)
{
	register kmutex_t *mutp;
	register int unsafe = 0;
	int *listid;
	register struct ddi_callback *list, *lnext;

	mutex_enter (&ddi_callback_mutex);
	listid = (int *) arg;
	list = (struct ddi_callback *) *listid;
	*listid = 0;
	mutex_exit (&ddi_callback_mutex);

	/*
	 * If we enter with the unsafe_driver lock held, it is
	 * 'perfectly' okay to release it since we will be reacquiring
	 * the "correct" mutex as needed as we re-traverse the
	 * list in the loop below.
	 */

	if (UNSAFE_DRIVER_LOCK_HELD()) {
		unsafe = 1;
		mutex_exit (&unsafe_driver);
	}

	while (list) {
		if ((mutp = list->c_mutex) != (kmutex_t *) 0)
			mutex_enter (mutp);
		if ((*list->c_call)(list->c_arg) == 0) {
			mutex_enter (&ddi_callback_mutex);
			lnext = (struct ddi_callback *) *listid;
			if (lnext) {
				while (lnext->c_next)
					lnext = lnext->c_next;
				lnext->c_next = list;
			} else {
				*listid = (int) list;
			}
			cbstats.nc_runouts++;
			mutex_exit (&ddi_callback_mutex);
			if (mutp)
				mutex_exit (mutp);
			break;
		}
		if (mutp)
			mutex_exit (mutp);
		lnext = list->c_next;
		mutex_enter (&ddi_callback_mutex);
		if (mutp == (kmutex_t *) 0)
			cbstats.nc_run_safe++;
		cbstats.nc_run++;
		kmem_fast_free(&ddi_callback_list, (caddr_t) list);
		mutex_exit (&ddi_callback_mutex);
		list = lnext;
	}

	if (unsafe) {
		mutex_enter (&unsafe_driver);
	}
	return (0);
}

void
ddi_run_callback(int *listid)
{
	softcall(real_callback_run, (caddr_t) listid);
}

/*ARGSUSED*/
dev_info_t *
nodevinfo(dev_t dev, int otyp)
{
	return ((dev_info_t *)0);
}

/*ARGSUSED*/
int
ddi_no_info(dev_info_t *dip, ddi_info_cmd_t infocmd, void *arg, void **result)
{
	return (DDI_FAILURE);
}

/*ARGSUSED*/
int
ddifail(dev_info_t *devi, ddi_attach_cmd_t cmd)
{
	return (DDI_FAILURE);
}

/*ARGSUSED*/
int
ddi_no_dma_map(dev_info_t *dip, dev_info_t *rdip,
    struct ddi_dma_req *dmareqp, ddi_dma_handle_t *handlep)
{
	return (DDI_FAILURE);
}

/*ARGSUSED*/
int
ddi_no_dma_mctl(register dev_info_t *dip, dev_info_t *rdip,
    ddi_dma_handle_t handle, enum ddi_dma_ctlops request,
    off_t *offp, u_int *lenp, caddr_t *objp, u_int flags)
{
	return (DDI_FAILURE);
}

void
ddivoid()
{
	return;
}

/*ARGSUSED*/
int
nochpoll(dev_t dev, short events, int anyyet, short *reventsp,
    struct pollhead **pollhdrp)
{
	return (ENXIO);
}

cred_t *
ddi_get_cred(void)
{
	return (CRED());
}


/*
 * XXX	Is this needed?
 *	If yes, does this really belong here?
 *	If no, remember to update/remove prototype in sys/sunddi.h
 *	and destroy manual page..
 */
/*
 * Swap bytes in 16-bit [half-]words
 */
void
swab(void *src, void *dst, register size_t nbytes)
{
	register u_char *pf = (u_char *)src;
	register u_char *pt = (u_char *)dst;
	register u_char tmp;

	nbytes = (nbytes+1) >> 1;

	while (--nbytes >= 0) {
		tmp = *pf++;
		*pt++ = *pf++;
		*pt++ = tmp;
	}
}

static void
ddi_append_minor_node(dev_info_t *ddip, struct ddi_minor_data *dmdp)
{
	register struct ddi_minor_data *dp;

	mutex_enter(&(DEVI(ddip)->devi_lock));
	if ((dp = DEVI(ddip)->devi_minor) == (struct ddi_minor_data *) NULL) {
		DEVI(ddip)->devi_minor = dmdp;
	} else {
		while (dp->next != (struct ddi_minor_data *) NULL)
			dp = dp->next;
		dp->next = dmdp;
	}
	mutex_exit(&(DEVI(ddip)->devi_lock));
}

/*
 * ddi_creat_minor_node:	Create a  ddi_minor_data structure and
 *				attach it to the given devinfo node.
 */
static char *warning = "Cannot create minor node for <%s> <%s> <%d>\n";

int
ddi_create_minor_common(dev_info_t *dip, char *name, int spec_type,
	int minor_num, char *node_type, int is_clone, ddi_minor_type mtype)
{
	struct ddi_minor_data *dmdp, *dmdap;
	major_t major;
	dev_info_t *ddip;
	static dev_info_t *clone_dip;
	static major_t clone_major;

	/*
	 * We don't expect the driver to know it's major number.
	 * So we look through the table of major to name mappings.
	 */

	if (spec_type != S_IFCHR && spec_type != S_IFBLK) {
		return (DDI_FAILURE);
	}
	if (name == NULL)
		return (DDI_FAILURE);
	if ((major = ddi_name_to_major(DEVI(dip)->devi_name)) == -1)  {
		cmn_err(CE_WARN, warning, ddi_get_name(dip), name, minor_num);
		cmn_err(CE_CONT, "Can't find major dev number for <%s>\n",
		    ddi_get_name(dip));
		return (DDI_FAILURE);	/* Not found so error */
	}
	/*
	 * If the driver is making a clone minor device then we find the
	 * clone driver, cache it's devinfo node in clone_dip and use that
	 * as the devinfo node for the minor device.  The major we found
	 * above becomes the minor and we find the major number of the clone
	 * device.
	 */

	if (is_clone) {
		if (clone_major == NULL) {
			clone_major = ddi_name_to_major("clone");
			if (clone_major == (dev_t)-1)  {
				cmn_err(CE_WARN, warning, ddi_get_name(dip),
				    name, minor_num);
				cmn_err(CE_CONT,
				    "Can't find clone major dev number\n");
				return (DDI_FAILURE);
			}
		}
		if ((ddip = clone_dip) == NULL) {
			(void) ddi_hold_installed_driver(clone_major);
			ddip = ddi_find_devinfo("clone", -1, 1);
			if (ddip == NULL)  {
				cmn_err(CE_WARN, warning, ddi_get_name(dip),
				    name, minor_num);
				cmn_err(CE_CONT,
				    "Can't find clone devinfo node\n");
				return (DDI_FAILURE);
			}
			clone_dip = ddip;
		} else {
			(void) ddi_hold_installed_driver(clone_major);
		}
		minor_num = major;
		major = clone_major;
	} else
		ddip = dip;
	if ((dmdp = (struct ddi_minor_data *)
	    kmem_zalloc(sizeof (struct ddi_minor_data),
	    KM_NOSLEEP)) == NULL) {
		if (is_clone)
			ddi_rele_driver(clone_major);
		return (DDI_FAILURE);
	}
	if ((dmdp->ddm_name = kmem_zalloc(strlen(name) + 1,
	    KM_NOSLEEP)) == NULL) {
		kmem_free(dmdp, sizeof (struct ddi_minor_data));
		if (is_clone)
			ddi_rele_driver(clone_major);
		return (DDI_FAILURE);
	}
	bcopy(name, dmdp->ddm_name, strlen(name));
	dmdp->dip = ddip;
	dmdp->ddm_dev = makedevice(major, minor_num);
	dmdp->ddm_spec_type = spec_type;
	dmdp->ddm_node_type = node_type;
	dmdp->type = mtype;
	ddi_append_minor_node(ddip, dmdp);
	if (is_clone) {
		dmdap = (struct ddi_minor_data *)
		    kmem_zalloc(sizeof (struct ddi_minor_data),
		    KM_NOSLEEP);
		if (dmdap == NULL) {
			ddi_remove_minor_node(ddip, name);
			ddi_rele_driver(clone_major);
			return (DDI_FAILURE);
		}
		dmdap->type = DDM_ALIAS;
		dmdap->ddm_admp = dmdp;
		dmdap->dip = dip;
		ddi_append_minor_node(dip, dmdap);
	}
	return (DDI_SUCCESS);
}

int
ddi_create_minor_node(dev_info_t *dip, char *name, int spec_type,
	int minor_num, char *node_type, int is_clone)
{
	return (ddi_create_minor_common(dip, name, spec_type, minor_num,
	    node_type, is_clone, DDM_MINOR));
}

int
ddi_create_default_minor_node(dev_info_t *dip, char *name, int spec_type,
	int minor_num, char *node_type, int is_clone)
{
	return (ddi_create_minor_common(dip, name, spec_type, minor_num,
	    node_type, is_clone, DDM_DEFAULT));
}

void
ddi_remove_minor_node(dev_info_t *dip, char *name)
{
	struct ddi_minor_data *dmdp, *dmdp1;
	struct ddi_minor_data **dmdp_prev;
	major_t major;

	mutex_enter(&(DEVI(dip)->devi_lock));
	dmdp_prev = &DEVI(dip)->devi_minor;
	dmdp = DEVI(dip)->devi_minor;
	while (dmdp != NULL) {
		dmdp1 = dmdp->next;
		if ((dmdp->type == DDM_MINOR || dmdp->type == DDM_DEFAULT) &&
		    (name == NULL || (dmdp->ddm_name != NULL &&
		    strcmp(name, dmdp->ddm_name) == 0))) {
			if (dmdp->ddm_name != NULL)
				kmem_free(dmdp->ddm_name,
				    strlen(dmdp->ddm_name) + 1);
			kmem_free(dmdp, sizeof (struct ddi_minor_data));
			*dmdp_prev = dmdp1;
		} else if (dmdp->type == DDM_ALIAS &&
		    (name == NULL || ((dmdp->ddm_atype == DDM_MINOR ||
		    dmdp->ddm_atype == DDM_DEFAULT) &&
		    (dmdp->ddm_aname != NULL &&
		    strcmp(name, dmdp->ddm_aname) == 0)))) {
			major = getmajor(dmdp->ddm_adev);
			ddi_remove_minor_node(dmdp->ddm_adip, dmdp->ddm_aname);
			ddi_rele_driver(major);
			kmem_free(dmdp, sizeof (struct ddi_minor_data));
			*dmdp_prev = dmdp1;
		} else {
			dmdp_prev = &dmdp->next;
		}
		dmdp = dmdp1;
	}
	mutex_exit(&(DEVI(dip)->devi_lock));
}


/*
 * Find first bit set in a mask (returned counting from 1 up)
 */

int
ddi_ffs(long mask)
{
	extern int ffs(long mask);
	return (ffs(mask));
}

/*
 * Find last bit set. Take mask and clear
 * all but the most significant bit, and
 * then let ffs do the rest of the work.
 *
 * Algorithm courtesy of Steve Chessin.
 */

int
ddi_fls(register long mask)
{
	extern int ffs(long);

	while (mask) {
		register long nx;

		if ((nx = (mask & (mask - 1))) == 0)
			break;
		mask = nx;
	}
	return (ffs(mask));
}

/*
 * The next five routines comprise generic storage management utilities
 * for driver soft state structures (in "the old days," this was done
 * with a statically sized array - big systems and dynamic loading
 * and unloading make heap allocation more attractive)
 */

/*
 * This data structure is entirely private to the allocator.
 */
struct i_ddi_soft_state {
	kmutex_t lock;		/* serialize access to this struct */
	size_t	size;		/* how many bytes per state struct */
	size_t	n_items;	/* how many structs herein */
	void	**array;	/* the array of pointers */
};

/*
 * Allocate a set of pointers to 'n_items' objects of size 'size'
 * bytes.  Each pointer is initialized to nil.
 *
 * The 'size' and 'n_items' values are stashed in the opaque
 * handle returned to the caller.
 *
 * This implementation interprets 'set of pointers' to mean 'array
 * of pointers' but note that nothing in the interface definition
 * precludes an implementation that uses, for example, a linked list.
 * However there should be a small efficiency gain from using an array
 * at lookup time.
 *
 * XXX	As an optimization, we make our growable array allocations in
 *	powers of two (bytes), since that's how much kmem_alloc (currently)
 *	gives us anyway.  It should save us some free/realloc's ..
 */
int
ddi_soft_state_init(void **state_p, size_t size, register size_t n_items)
{
	register struct i_ddi_soft_state *ss;

	if (state_p == NULL || *state_p != NULL || size == 0) {
		return (EINVAL);
	}

	ss = (struct i_ddi_soft_state *)kmem_zalloc(sizeof (*ss), KM_SLEEP);
	mutex_init(&ss->lock, "ddi state alloc", MUTEX_DRIVER, DEFAULT_WT);
	ss->size = size;
	if (n_items > 0) {
		int bitlog;

		if ((bitlog = ddi_fls(n_items)) == ddi_ffs(n_items))
			bitlog--;
		ss->n_items = 1 << bitlog;

		ASSERT(ss->n_items >= n_items);	/* sanity check - remove! */

		ss->array = kmem_zalloc(ss->n_items * sizeof (void *),
		    KM_SLEEP);
	}

	*state_p = ss;

	return (0);
}


/*
 * Allocate a state structure of size 'size' to be associated
 * with item 'item'.
 *
 * In this implementation, the array is extended to
 * allow the requested offset, if needed.
 */
int
ddi_soft_state_zalloc(register void *state, register int item)
{
	register struct i_ddi_soft_state *ss;
	register void **array;
	register void *new_element;

	if ((ss = state) == NULL || item < 0) {
		return (DDI_FAILURE);
	}

	mutex_enter(&ss->lock);
	if (ss->size == 0) {
		cmn_err(CE_WARN, "ddi_soft_state_zalloc: bad handle");
		mutex_exit(&ss->lock);
		return (DDI_FAILURE);
	}

	array = ss->array;	/* NULL if ss->n_items == 0 */

	/*
	 * refuse to tread on an existing element
	 */
	if (item < ss->n_items && array[item] != NULL) {
		mutex_exit(&ss->lock);
		return (DDI_FAILURE);
	}

	/*
	 * Allocate a new element to plug in
	 */
	new_element = kmem_zalloc(ss->size, KM_SLEEP);

	/*
	 * Check if the array is big enough, if not, grow it.
	 */
	if (item >= ss->n_items) {
		register void	**new_array;
		register size_t	new_n_items;
		register size_t	olen;
		register int bitlog;

		/*
		 * Allocate a new array of the right length, copy
		 * all the old pointers to the new array, then
		 * if it exists at all, discard the old array.
		 */
		new_n_items = 1 + item;
		if ((bitlog = ddi_fls(new_n_items)) == ddi_ffs(new_n_items))
			bitlog--;
		new_n_items = 1 << bitlog;	/* adjust to power of 2 */

		ASSERT(new_n_items >= 1 + item);	/* sanity check! */

		new_array = kmem_zalloc(new_n_items * sizeof (void *),
		    KM_SLEEP);
		if ((olen = ss->n_items * sizeof (void *)) > 0) {
			(void) bcopy((caddr_t)array, (caddr_t)new_array, olen);
			kmem_free(array, olen);
		}
		ss->array = (array = new_array);
		ss->n_items = new_n_items;
	}

	ASSERT(array != NULL && item < ss->n_items && array[item] == NULL);

	array[item] = new_element;

	mutex_exit(&ss->lock);
	return (DDI_SUCCESS);
}


/*
 * Fetch a pointer to the allocated soft state structure.
 *
 * This is designed to be cheap.
 *
 * There's an argument that there should be more checking for
 * nil pointers and out of bounds on the array.. but we do a lot
 * of that in the alloc/free routines.
 *
 * An array has the convenience that we don't need to lock read-access
 * to it c.f. a linked list.  However our "expanding array" strategy
 * means that we should hold a readers lock on the i_ddi_soft_state
 * structure.
 *
 * However, from a performance viewpoint, a mutex is probably better
 * here, though 'logically' we need a readers lock.
 */
void *
ddi_get_soft_state(register void *state, register int item)
{
	register struct i_ddi_soft_state *ss = state;
	register void *state_p;

	ASSERT(ss != NULL && item >= 0);

	mutex_enter(&ss->lock);

	if (item < ss->n_items && ss->array != NULL)
		state_p = ss->array[item];
	else
		state_p = NULL;

	mutex_exit(&ss->lock);

	return (state_p);
}


/*
 * Free the state structure corresponding to 'item.'   Freeing an
 * element that has either gone or was never allocated is not
 * considered an error.  Note that we free the state structure, but
 * we don't shrink our pointer array, since even a few pointers
 * don't really waste too much memory.
 *
 * Passing an item number that is out of bounds, or a null pointer will
 * provoke an error message.
 */
void
ddi_soft_state_free(register void *state, register int item)
{
	register struct i_ddi_soft_state *ss;
	register void **array;
	static char msg[] = "ddi_soft_state_free:";

	if ((ss = state) == NULL) {
		cmn_err(CE_WARN, "%s null handle", msg);
		return;
	}

	mutex_enter(&ss->lock);

	if ((array = ss->array) == NULL || ss->size == 0) {
		cmn_err(CE_WARN, "%s bad handle", msg);
	} else if (item < 0 || item >= ss->n_items) {
		cmn_err(CE_WARN, "%s item %d not in range [0..%d]",
		    msg, item, ss->n_items);
	} else if (array[item] != NULL) {
		kmem_free(array[item], ss->size);
		array[item] = NULL;
	}

	mutex_exit(&ss->lock);
}


/*
 * Free the entire set of pointers, and any
 * soft state structures contained therein.
 *
 * Note that we don't grab the ss->lock mutex, even though
 * we're inspecting the various fields of the data strucuture.
 *
 * There is an implicit assumption that this routine will
 * never run concurrently with any of the above on this
 * particular state structure i.e. by the time the driver
 * calls this routine, there should be no other threads
 * running in the driver.
 */
void
ddi_soft_state_fini(register void **state_p)
{
	register struct i_ddi_soft_state *ss;
	register int item;
	static char msg[] = "ddi_soft_state_fini:";

	if (state_p == NULL || (ss = *state_p) == NULL) {
		cmn_err(CE_WARN, "%s null handle", msg);
		return;
	}

	if (ss->size == 0) {
		cmn_err(CE_WARN, "%s bad handle", msg);
		return;
	}

	if (ss->n_items > 0) {
		for (item = 0; item < ss->n_items; item++)
			ddi_soft_state_free(ss, item);
		kmem_free(ss->array, ss->n_items * sizeof (void *));
	}

	mutex_destroy(&ss->lock);
	kmem_free(ss, sizeof (*ss));

	*state_p = NULL;
}

/*
 *	This sets the devi_addr entry in the dev_info structure 'dip' to 'name'
 *	If name is NULL, this frees the devi_addr entry, if any.
 */

int
ddi_set_name_addr(dev_info_t *dip, char *name)
{
	register char *p = NULL;
	register char *oldname = DEVI(dip)->devi_addr;

	if (name != NULL)  {
		p = (caddr_t)kmem_alloc(strlen(name) + 1, KM_SLEEP);
		if (p == NULL)
			return (DDI_FAILURE);
		(void) strcpy(p, name);
	}

	if (oldname != NULL)
		kmem_free(oldname, strlen(oldname) + 1);
	DEVI(dip)->devi_addr = p;
	return (DDI_SUCCESS);
}

char *
ddi_get_name_addr(dev_info_t *dip)
{
	return (DEVI(dip)->devi_addr);
}

void
ddi_set_parent_data(dev_info_t *dip, caddr_t pd)
{
	DEVI(dip)->devi_parent_data = pd;
}

caddr_t
ddi_get_parent_data(dev_info_t *dip)
{
	return (DEVI(dip)->devi_parent_data);
}

/*
 * ddi_initchild:	Transform the prototype dev_info node into a
 *			canonical form 1 dev_info node.
 */
int
ddi_initchild(dev_info_t *parent, dev_info_t *proto)
{
	return (i_ddi_initchild(parent, proto));
}

/*
 * ddi_uninitchild:	Transform dev_info node back into a
 *			prototype form dev_info node.
 */

int
ddi_uninitchild(dev_info_t *dip)
{
	register dev_info_t *pdip;
	register struct dev_ops *ops;
	int (*f)();
	int error;

	/*
	 * If it's already a prototype node, we're done.
	 */
	if (!DDI_CF1(dip))
		return (DDI_SUCCESS);

	pdip = ddi_get_parent(dip);
	if ((pdip == NULL) || ((ops = ddi_get_driver(pdip)) == NULL) ||
	    (ops->devo_bus_ops == NULL) ||
	    ((f = ops->devo_bus_ops->bus_ctl) == NULL))
		return (DDI_FAILURE);

	error = (*f)(pdip, pdip, DDI_CTLOPS_UNINITCHILD, dip, (void *)NULL);
	ASSERT(error == DDI_SUCCESS);
	ddi_rele_devi(pdip);
	return (error);
}

major_t
ddi_name_to_major(register char *name)
{
	extern major_t mod_name_to_major();
	return (mod_name_to_major(name));
}

/*
 * ddi_major_to_name: Returns the module name bound to a major number.
 */

char *
ddi_major_to_name(major_t major)
{
	if (major < 0 || major >= devcnt)
		return (NULL);
	return ((&devnamesp[major])->dn_name);
}

/*
 * Return the name of the devinfo node pointed at by 'dip' in the buffer
 * pointed at by 'name.'  A devinfo node is named as a result of calling
 * ddi_initchild().
 *
 * Note: the driver must be held before calling this function!
 */
char *
ddi_deviname(dev_info_t *dip, char *name)
{
	register char *addrname;

	if (dip == ddi_root_node()) {
		*name = '\0';
		return (name);
	}

	ASSERT (DDI_CF1(dip));	/* Replaces ddi_initchild call */

	if (*(addrname = ddi_get_name_addr(dip)) == '\0')
		sprintf(name, "/%s", ddi_get_name(dip));
	else
		sprintf(name, "/%s@%s", ddi_get_name(dip), addrname);
	return (name);
}

/*
 * Given a pointer to a devinfo node, return the pathname of the devinfo
 * node in the buffer pointed at by "name."  The buffer is assumed to be
 * large enough to hold the pathname.
 *
 * The pathname of a devinfo node is the pathname of the parent devinfo node
 * concatenated with '/' and the name of the devinfo node (see ddi_deviname().
 * The pathname of the root devinfo node is "/".
 */
static char *
ddi_pathname_work(dev_info_t *dip, char *path)
{
	register char *bp;

	if (dip == ddi_root_node()) {
		*path = '\0';
		return (path);
	}
	ddi_pathname_work(ddi_get_parent(dip), path);
	bp = path + strlen(path);
	ddi_deviname(dip, bp);
	return (path);
}

char *
ddi_pathname(dev_info_t *dip, char *path)
{
	ASSERT(ddi_get_driver(dip));
	ASSERT(DEV_OPS_HELD(ddi_get_driver(dip)));

	return (ddi_pathname_work(dip, path));
}

/*
 * Given a dev_t, return the pathname of the corresponding device in the
 * buffer pointed at by "name."  The buffer is assumed to be large enough
 * to hold the pathname of the device.
 *
 * The pathname of a device is the pathname of the devinfo node to which
 * the device "belongs," concatenated with the character ':' and the name
 * of the minor node corresponding to the dev_t.
 */
int
ddi_dev_pathname(dev_t devt, char *name)
{
	register dev_info_t *dip;
	register char *bp;
	register struct ddi_minor_data *dmn;
	register major_t maj = getmajor(devt);
	register int error = DDI_FAILURE;

	if (ddi_hold_installed_driver(maj) == NULL)
		return (DDI_FAILURE);

	if (!(dip = e_ddi_get_dev_info(devt, VCHR)))  {
		/*
		 * e_ddi_get_dev_info() only returns with the driver
		 * held if it successfully translated its dev_t.
		 * So we only need to do a rele for ddi_hold_installed_driver
		 * at this point
		 */
		ddi_rele_driver(maj);
		return (DDI_FAILURE);
	}

	ddi_rele_driver(maj);	/* 1st for dev_get_dev_info() */

	ddi_pathname(dip, name);
	bp = name + strlen(name);

	mutex_enter(&(DEVI(dip)->devi_lock));
	for (dmn = DEVI(dip)->devi_minor; dmn; dmn = dmn->next) {
		if ((dmn->type == DDM_MINOR || dmn->type == DDM_DEFAULT) &&
		    dmn->ddm_dev == devt) {
			*bp++ = ':';
			(void) strcpy(bp, dmn->ddm_name);
			error = DDI_SUCCESS;
			break;
			/*NOTREACHED*/
		} else if (dmn->type == DDM_ALIAS &&
		    dmn->ddm_adev == devt) {
			*bp++ = ':';
			(void) strcpy(bp, dmn->ddm_aname);
			error = DDI_SUCCESS;
			break;
			/*NOTREACHED*/
		}
	}
	mutex_exit(&(DEVI(dip)->devi_lock));

	ddi_rele_driver(maj);	/* 2nd for ddi_hold_installed_driver */
	return (error);
}

static void
parse_name(char *name, char **drvname, char **addrname, char **minorname)
{
	register char *cp, ch;
	static char *nulladdrname = ":";

	cp = *drvname = name;
	*addrname = *minorname = NULL;
	while ((ch = *cp) != '\0') {
		if (ch == '@')
			*addrname = ++cp;
		else if (ch == ':')
			*minorname = ++cp;
		++cp;
	}
	if (!*addrname)
		*addrname = &nulladdrname[1];
	*((*addrname)-1) = '\0';
	if (*minorname)
		*((*minorname)-1) = '\0';
}
/*
 * Given the pathname of a device, return the dev_t of the corresponding
 * device.
 */


dev_t
ddi_pathname_to_dev_t(char *pathname)
{
	struct pathname pn;
	register struct ddi_minor_data *dmn;
	register int error = 0;
	register dev_info_t *parent;
	dev_info_t *nparent;
	char component[MAXNAMELEN], *drvname, *addrname, *minorname;
	dev_t devt = (dev_t)-1;
	major_t major = (dev_t)-1;
	major_t lastmajor = (dev_t)-1;

	if (*pathname != '/' || pn_get(pathname, UIO_SYSSPACE, &pn) ||
	    ddi_install_driver("rootnex") != DDI_SUCCESS)
		return ((dev_t) -1);

	parent = ddi_root_node();
	pn_skipslash(&pn);
	while (pn_pathleft(&pn)) {
		pn_getcomponent(&pn, component, PN_STRIP);
		parse_name(component, &drvname, &addrname, &minorname);
		lastmajor = major;
		if ((major = ddi_name_to_major(drvname)) == (dev_t)-1)  {
			error = 1;
			break;
		}
		if (ddi_hold_installed_driver(major) == NULL)  {
			major = (dev_t)-1;
			error = 1;
			break;
		}
		nparent = ddi_findchild(parent, drvname, addrname);
		if (nparent == NULL)  {
			error = 1;
			break;
		}
		if (lastmajor != (dev_t)-1)  {		/* Release old parent */
			ddi_rele_driver(lastmajor);
			lastmajor = (dev_t)-1;
		}
		parent = nparent;
		pn_skipslash(&pn);
	}
	if (!error && minorname) {
		mutex_enter(&(DEVI(parent)->devi_lock));
		for (dmn = DEVI(parent)->devi_minor; dmn; dmn = dmn->next) {
			if ((dmn->type == DDM_MINOR ||
			    dmn->type == DDM_DEFAULT) &&
			    strcmp(dmn->ddm_name, minorname) == 0) {
				devt = dmn->ddm_dev;
				break;
			}
		}
		mutex_exit(&(DEVI(parent)->devi_lock));
	} else if (!error) {
		/* check for a default entry */
		mutex_enter(&(DEVI(parent)->devi_lock));
		for (dmn = DEVI(parent)->devi_minor; dmn; dmn = dmn->next) {
			if (dmn->type == DDM_DEFAULT) {
				devt = dmn->ddm_dev;
				goto got_one;
			}
		}
		/* No default minor node, so just return the first one */
		if ((dmn = DEVI(parent)->devi_minor) != NULL &&
		    dmn->type == DDM_MINOR) {
			devt = dmn->ddm_dev;
		} else {
			/* Assume 1-to-1 mapping of instance to minor */
			devt = makedevice(major, ddi_get_instance(parent));
		}
got_one:
		mutex_exit(&(DEVI(parent)->devi_lock));
	}
	pn_free(&pn);
	/*
	 * Release the holds on these drivers now that we are done with them
	 */
	if (lastmajor != (dev_t)-1)
		ddi_rele_driver(lastmajor);
	if (major != (dev_t)-1)
		ddi_rele_driver(major);
	return (devt);
}

/*
 * Find a child of 'p' whose name matches the parameters cname@caddr.
 * The caller must ensure that we are single threading anything that
 * can change the per-driver's instance list!
 */

dev_info_t *
ddi_findchild(dev_info_t *p, char *cname, char *caddr)
{
	register dev_info_t *cdip, *ndip;
	register char *naddr;
	register major_t major;

#ifdef lint
	ndip = NULL;	/* See 1094364 */
#endif

	if (p == NULL)
		return (NULL);

	major = ddi_name_to_major(cname);
	ASSERT (major != (major_t)-1);

	/*
	 * Using the drivers instance list, init each child as we look for
	 * a match.
	 */

	for (cdip = devnamesp[major].dn_head; cdip != NULL; cdip = ndip)  {
		ndip = ddi_get_next(cdip);
		if (ddi_get_parent(cdip) == p)  {
			if (ddi_initchild(p, cdip) != DDI_SUCCESS)  {
				if (ddi_get_nodeid(cdip) == DEVI_PSEUDO_NODEID)
					ddi_remove_child(cdip, 0);
				continue;
			}
			if ((naddr = ddi_get_name_addr(cdip)) != NULL &&
			    (strcmp(caddr, naddr) == 0))
				break;
		}
	}
	return (cdip);
}

/*
 * e_ddi_deferred_attach:	Attempt to attach either a specific
 * 		devinfo or all unattached devinfos to a driver
 *
 *	dev_t == NODEV means try all unattached instances.
 *
 * Specific case returns DDI_SUCCESS if the devinfo was attached.
 *
 * DDI framework layer, only. (Not an exported interface).
 */

int
e_ddi_deferred_attach(major_t major, dev_t dev)
{
	register struct devnames *dnp = &devnamesp[major];
	register dev_info_t *dip;
	dev_info_t *ndip;
	int instance;
	int error = DDI_FAILURE;
	extern int impl_proto_to_cf2(dev_info_t *);

	/*
	 * The driver must be held before calling e_ddi_deferred_attach
	 */
	ASSERT(DEV_OPS_HELD(devopsp[major]));

	/*
	 * Prevent other threads from loading/holding/attaching/unloading this
	 * driver while we are attempting deferred attach...
	 */
	LOCK_DEV_OPS(&(dnp->dn_lock));
	while (DN_BUSY_CHANGING(dnp->dn_flags))
		cv_wait(&(dnp->dn_wait), &(dnp->dn_lock));
	dnp->dn_flags |= DN_BUSY_LOADING;
	dnp->dn_busy_thread = curthread;
	UNLOCK_DEV_OPS(&(dnp->dn_lock));

	if (dev != NODEV)  {

		/*
		 * Specific dev_t case ... Call the driver to get the
		 * instance number of the given dev_t and if it is valid,
		 * and we have the given instance, try to transform it
		 * it to CF2.
		 */
		if ((instance = dev_to_instance(dev)) < 0)
			goto out;

		for (dip = dnp->dn_head; dip != NULL; dip = ddi_get_next(dip))
			if (ddi_get_instance(dip) == instance)
				break;

		if (dip == NULL)
			goto out;

		error =  impl_proto_to_cf2(dip);
		goto out;
	}

	/*
	 * Non-specific dev_t case ... (always succeeds, even if it does
	 * nothing)
	 */

	error = DDI_SUCCESS;
	/*LINTED [bogus used-before-set: bugid 1094364]*/
	for (dip = dnp->dn_head; dip != NULL; dip = ndip)  {
		ndip = ddi_get_next(dip);

		/*
		 * If the devinfo is named, but not attached, attempt
		 * transformation, which will try to attach the node.
		 */
		if (DDI_CF1(dip) && (!DDI_CF2(dip)))
			(void) impl_proto_to_cf2(dip);
	}

out:

	/*
	 * Give up the busy/changing lock on this device driver
	 */
	LOCK_DEV_OPS(&(dnp->dn_lock));
	dnp->dn_flags &= ~(DN_BUSY_CHANGING_BITS);
	dnp->dn_busy_thread = NULL;
	cv_broadcast(&(dnp->dn_wait));
	UNLOCK_DEV_OPS(&(dnp->dn_lock));

	return (error);
}
