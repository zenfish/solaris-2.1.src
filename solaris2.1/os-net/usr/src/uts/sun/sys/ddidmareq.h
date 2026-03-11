/*
 * Copyright (c) by 1990 Sun Microsystems, Inc.
 */

#ifndef	_SYS_DDIDMAREQ_H
#define	_SYS_DDIDMAREQ_H

#pragma ident	"@(#)ddidmareq.h	1.7	92/07/14 SMI"	/* SVr4.0 */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Memory Objects
 *
 * Definitions of structures that can describe
 * an object that can be mapped for DMA.
 */

/*
 * Structure describing a random virtual address
 */

struct v_address {
	caddr_t		v_addr;		/* base virtual address */
	struct	as	*v_as;		/* pointer to address space */
};

/*
 * Structure describing a page-based address
 */

struct pp_address {
	/*
	 * A pointer to a circularly linked list of page structures.
	 */
	struct page *pp_pp;
	u_int pp_offset;	/* offset within first page */
};


/*
 * Structure to describe a physical memory address.
 */

struct phy_address {
	u_long	p_addr;		/* base physical address */
	u_long	p_memtype;	/* memory type */
};


/*
 * A union of all of the above structures.
 *
 * This union describes the relationship between
 * the kind of an address description and an object.
 */

typedef union {
	struct v_address virt_obj;	/* Some virtual address		*/
	struct pp_address pp_obj;	/* Some page-based address	*/
	struct phy_address phys_obj;	/* Some physical address	*/
} ddi_dma_aobj_t;


/*
 * dma object types - used to select how the object
 * being mapped is being addressed by the IU.
 */

typedef enum {
	DMA_OTYP_VADDR = 0,	/* enforce starting value of zero */
	DMA_OTYP_PAGES,
	DMA_OTYP_PADDR
} ddi_dma_atyp_t;

/*
 * A compact package to describe an object that is to be mapped for dma.
 */

typedef struct {
	u_int		dmao_size;	/* size, in bytes, of the object */
	ddi_dma_atyp_t	dmao_type;	/* type of object */
	ddi_dma_aobj_t	dmao_obj;	/* the object described */
} ddi_dma_obj_t;

/*
 * DMA addressing limits.
 *
 * This structure describes the constraints that a particular device's
 * DMA engine has to its parent so that the parent may correctly set
 * things up for a DMA mapping. Each parent may in turn modify the
 * constraints listed in a dma request structure in order to describe
 * to its parent any changed or additional constraints. The rules
 * are that each parent may modify a constraint in order to further
 * constrain things (e.g., picking a more limited address range than
 * that permitted by the child), but that the parent may not ignore
 * a child's constraints.
 *
 * A particular constraint that we do *not* address is whether or not
 * a requested mapping is too large for a DMA engine's counter to
 * correctly track. It is still up to each driver to explicitly handle
 * transfers that are too large for its own hardware to deal with directly.
 * Mapping a request partially (with DDI_DMA_PARTIAL flag set) and
 * using the ddi_dma_movewindow() function is one strategy for dealing
 * with this.
 *
 * The mapping routines that are cognizant of this structure will
 * copy any user defined limits structure if they need to modify
 * the fields (as alluded to above).
 *
 * A note as to how to define constraints:
 *
 *	How you define the constraints for your device depends on how
 * you define your device. For example, you may have an SBus card with
 * a device on it that address only the bottom 16mb of virtual DMA space.
 * However, if the card also has ancillary circuitry that pulls the high 8
 * bits of address lines high, the more correct expression for your device
 * is that it address 0xff000000..0xffffffff rather than 0..0x00ffffff.
 *
 *	On the other hand, if you have a VME card plugged into an older Sun
 * workstation, you shouldn't define the addressing constraints of your
 * VME card to be cognizant that that specific Sun VME implementation maps
 * the bottom megabyte of the VME address space to the top megabyte of
 * the Sun's address space. The VME nexus driver will translate this for
 * you. You should instead define the VME card to have the constraints
 * that are appropriate for the VME bus.
 */

typedef struct ddi_dma_lim {
	/*
	 * Low range of 32 bit addressing capability.
	 */

	u_long	dlim_addr_lo;

	/*
	 * Upper Inclusive bound of addressing capability. It is an
	 * inclusive boundary limit to allow for the addressing range
	 * [ 0 .. 0xffffffff ] to be specified in preference to [ 0 .. 0).
	 */

	u_long	dlim_addr_hi;

	/*
	 * Inclusive upper bound with which The DMA engine's counter acts as
	 * a register.
	 *
	 * This handles the case where an upper portion of a DMA address
	 * register is a latch instead of being a full 32 bit register
	 * (e.g., the upper 8 bits may remain constant while the lower
	 * 24 bits are the real address register).
	 *
	 * This essentially gives a hint about segment limitations
	 * to the mapping routines.
	 */

	u_int	dlim_cntr_max;

	/*
	 * DMA burst sizes.
	 *
	 * At the time of a mapping request, this tag defines the possible
	 * DMA burst cycle sizes that the requestor's dma engine can
	 * emit. The format of the data is binary encoding of burst sizes
	 * assumed to be powers of two. That is, if a dma engine is capable
	 * of doing 1, 2, 4 and 16 byte transfers, the encoding would be 0x17.
	 *
	 * As the mapping request is handled by intervening nexi, the
	 * burstsizes value may be modified. Prior to enabling DMA for
	 * the specific device, the driver that owns the DMA engine should
	 * check (via ddi_dma_burstsizes()) what the allowed burstsizes
	 * have become and program their dma engine appropriately.
	 */

	u_int	dlim_burstsizes;


	/*
	 * Minimum effective dma transfer size, in units of bytes.
	 *
	 * This value specifies the minimum effective granularity of the
	 * dma engine. It is distinct from dlim_burtsizes in that it
	 * describes the minimum amount of access a DMA transfer will
	 * effect. dlim_burtsizes describes in what electrical fashion
	 * the DMA engine might perform its accesses, while dlim_minxfer
	 * describes the minimum amount of memory that can be touched by
	 * the DMA transfer.
	 *
	 * As the mapping request is handled by intervening nexi, the
	 * dlim_minxfer value may be modifed contingent upon the presence
	 * (and use) of I/O caches and DMA write buffers in between the
	 * DMA engine and the object that DMA is being performed on.
	 *
	 */

	u_int	dlim_minxfer;

	/*
	 * Expected average data rate for this dma engine
	 * while transferring data. Note that this should
	 * not be the burst maximum data rate but a reasonable
	 * guess as to the average throughput. It need not
	 * be precise, and should err toward the high side.
	 *
	 * This is used as a hint for a number of operations
	 * that might want to know the possible optimal latency
	 * requirements of this device.
	 *
	 * The value is in units of kbytes/second.
	 * A value of zero will be interpreted as either
	 * a 'very slow device' or a 'do not care'.
	 */
	u_int	dlim_dmaspeed;

} ddi_dma_lim_t;

/*
 * Handy macro to set a maximum bit value (should be elsewhere)
 *
 * Clear off all bits lower then 'mybit' in val; if there are no
 * bits higher than or equal to mybit in val then set mybit. Assumes
 * mybit equals some power of 2 and is not zero.
 */

#define	maxbit(val, mybit)	\
	((val) & ~((mybit)-1)) | ((((val) & ~((mybit)-1)) == 0) ? (mybit) : 0)

/*
 * Handy macro to set a minimum bit value (should be elsewhere)
 *
 * Clear off all bits higher then 'mybit' in val; if there are no
 * bits lower than or equal to mybit in val then set mybit. Assumes
 * mybit equals some pow2 and is not zero.
 */

#define	minbit(val, mybit)	\
	(((val)&((mybit)|((mybit)-1))) | \
	((((val) & ((mybit)-1)) == 0) ? (mybit) : 0))

/*
 * Structure of a request to map an object for dma.
 */


typedef struct ddi_dma_req {
	/*
	 * Caller's DMA engine constraints.
	 *
	 * If there are no particular constraints to the caller's DMA
	 * engine, this field may be set to NULL. The implementation dma
	 * setup functions will then select a set of standard beginning
	 * constraints.
	 *
	 * In either case, as the mapping proceeds, the initial dma
	 * constraints may become more restrictive as each intervening
	 * nexus might add further restrictions.
	 */

	ddi_dma_lim_t	*dmar_limits;

	/*
	 * Contains the information passed to the dma mapping allocation
	 * routine(s).
	 */

	u_int		dmar_flags;

	/*
	 * Callback function. A caller of the DMA mapping functions must
	 * specify by filling in this field whether the allocation routines
	 * can sleep awaiting mapping resources, must *not* sleep awaiting
	 * resources, or may *not* sleep awaiting any resources and must
	 * call the function specified by dmar_fp with the the argument
	 * dmar_arg when resources might have become available at a future
	 * time.
	 *
	 * See the discussion in <sun/sunddi.h> for more details.
	 */

	int		(*dmar_fp)();

	caddr_t		dmar_arg;	/* Callback function argument */

	/*
	 * Description of the object to be mapped for dma.
	 * Must be last in this structure in case that the
	 * union ddi_dma_obj_t changes in the future.
	 */
	ddi_dma_obj_t	dmar_object;

} ddi_dma_req_t;

/*
 * Defines for the DMA mapping allocation functions
 */

/*
 * If a DMA callback funtion is set to anything other than the following
 * defines then it is assumed that one wishes a callback and is providing
 * a function address.
 */

#define	DDI_DMA_DONTWAIT	((int (*)())0)
#define	DDI_DMA_SLEEP		((int (*)())1)

/*
 * Flag definitions for the allocation functions.
 */

#define	DDI_DMA_WRITE		0x0001	/* Direction memory --> IO 	*/
#define	DDI_DMA_READ		0x0002	/* Direction IO --> memory	*/
#define	DDI_DMA_RDWR		(DDI_DMA_READ | DDI_DMA_WRITE)

/*
 * If possible, establish a mmu redzone after the mapping (to protect
 * against cheap dma hardware that might get out of control).
 */

#define	DDI_DMA_REDZONE		0x0004

/*
 * A partial allocation is allowed. That is, if the size of the object
 * exceeds the mapping resources available, only map a portion of the
 * object and return status indicating that this took place. The caller
 * can use the functions ddi_dma_current_window() and ddi_dma_move_window()
 * to change, at a later point, the actual mapped portion of the object.
 *
 * The mapped portion begins at offset 0 of the object.
 *
 */

#define	DDI_DMA_PARTIAL		0x0008

/*
 * Map the object for byte consistent access. Note that explicit
 * synchronization (via ddi_dma_sync()) will still be required.
 * Consider this flag to be a hint to the mapping routines as to
 * the intended use of the mapping.
 *
 * Normal data transfers can be usually consider to use 'streaming'
 * modes of operations. They start at a specific point, transfer a
 * fairly large amount of data sequentially, and then stop (usually
 * on a well aligned boundary).
 *
 * Control mode data transfers (for memory resident device control blocks,
 * e.g., ethernet message descriptors) do not access memory in such
 * a streaming sequential fashion. Instead, they tend to modify a few
 * words or bytes, move around and maybe modify a few more.
 *
 * There are many machine implementations that make this difficult to
 * control in a generic and seamless fashion. Therefore, explicit synch-
 * ronization steps (via ddi_dma_sync()) are still required (even if you
 * ask for a byte-consistent mapping) in order to make the view of the
 * memory object shared between a CPU and a DMA master in consistent.
 * However, judicious use of this flag can give sufficient hints to
 * the mapping routines to attempt to pick the most efficacious mapping
 * such that the synchronization steps are as efficient as possible.
 *
 */

#define	DDI_DMA_CONSISTENT	0x0010

/*
 * Some DMA mappings have to be 'exclusive' access.
 */

#define	DDI_DMA_EXCLUSIVE	0x0020

/*
 * Use A32 DVMA space on sun4m. Private communication
 * between leaf and vme nexus driver
 * XXX should belong elsewhere
 */
#define	DDI_DMA_VME_USEA32	0x1000

/*
 * Return values from the mapping allocation functions.
 */

/*
 * succeeded in satisfying request
 */

#define	DDI_DMA_MAPPED		0

/*
 * Mapping is legitimate (for advisory calls).
 */

#define	DDI_DMA_MAPOK		0

/*
 * Succeeded in mapping a portion of the request.
 */

#define	DDI_DMA_PARTIAL_MAP	1

/*
 * No resources to map request.
 */

#define	DDI_DMA_NORESOURCES	-1

/*
 * Can't establish a mapping to the specified object
 * (no specific reason).
 */

#define	DDI_DMA_NOMAPPING	-2


/*
 * The request is too big to be mapped.
 */

#define	DDI_DMA_TOOBIG		-3

/*
 * The request is too small to be mapped.
 */

#define	DDI_DMA_TOOSMALL	-4

/*
 * The request cannot be mapped because the object
 * is locked against mapping by another DMA master.
 */

#define	DDI_DMA_LOCKED		-5

/*
 * In order for the access to a memory object to be consistent
 * between a device and a CPU, the function ddi_dma_sync()
 * must be called upon the DMA handle. The following flags
 * define whose view of the object should be made consistent.
 * There are different flags here because on different machines
 * there are definite performance implications of how long
 * such synchronization takes.
 *
 * DDI_DMA_SYNC_FORDEV makes all device references to the object
 * mapped by the DMA handle up to date. It should be used by a
 * driver after a cpu modifies the memory object (over the range
 * specified by the other arguments to the ddi_dma_sync() call).
 *
 * DDI_DMA_SYNC_FORCPU makes all cpu references to the object
 * mapped by the DMA handle up to date. It should be used
 * by a driver after the receipt of data from the device to
 * the memory object is done (over the range specified by
 * the other arguments to the ddi_dma_sync() call).
 *
 */

#define	DDI_DMA_SYNC_FORDEV	0x0
#define	DDI_DMA_SYNC_FORCPU	0x1
#define	DDI_DMA_SYNC_FORKERNEL	0x2

/*
 * Bus nexus control functions for dma
 */

/*
 * Control operations, defined here so that devops.h can be included
 * by drivers without having to include a specific SYSDDI implementation
 * header file.
 */

enum ddi_dma_ctlops {
	DDI_DMA_FREE,	/* free reference to object			*/
	DDI_DMA_SYNC,	/* synchronize cache references to object	*/
	DDI_DMA_HTOC,	/* return device specific dma cookie for handle	*/
	DDI_DMA_KVADDR,	/* return kernel virtual address of object	*/
	DDI_DMA_MOVWIN,	/* change mapped dma window on object		*/
	DDI_DMA_REPWIN,	/* report current window on dma object		*/
	DDI_DMA_GETERR,	/* report any post-transfer dma errors		*/
	DDI_DMA_COFF	/* convert a dma cookie to an offset		*/
};


#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_DDIDMAREQ_H */
