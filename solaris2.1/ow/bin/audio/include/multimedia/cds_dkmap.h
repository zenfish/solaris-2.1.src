/*	@(#)cds_dkmap.h 1.5 89/08/17 SMI	*/
/* Copyright (c) 1988 by Sun Microsystems, Inc. */

/*
 * CD/I Simulator (simple-minded contiguous disk map)
 */

#include <nmw/cds_var.h>


/*
 * A CD/I disk image consists, in the UNIX domain, of a set of one or more
 * disk image segments.  The CDIOC_DKMAP ioctl() command provides the
 * device driver with a full description of a CD/I disk image by passing
 * an array of cdioc_dkmap structures, each member of which describes a
 * single segment.  Each segment has a starting absolute block number and
 * length.  There may be holes where disk segments are not provided
 * (indicated by cds_fd == CDI_FDNULL);  the driver will return an error
 * indication if the CD/I simulator attempts to read from such holes.
 *
 * Ordinarily, file descriptors and offsets (cds_fd & cds_offset) are
 * specified for each segment.  However, the special fildes CDI_FDMEM
 * indicates that the segment exists in the application's virtual address
 * space (at cds_vaddr).
 */
typedef struct cdioc_dkmap {
	int		cds_fd;		/* fildes | CDI_FD* */
	u_long		cds_len;	/* # bytes in segment;
					   if CDI_FDNULL, # sectors in hole */
	CDImode		cds_mode;	/* type of data blocks */
	union {
	    u_long	b;		/* byte offset, in fd, of data */
	    caddr_t	v;		/* user virtual address of data */
	} _offset;
#define cds_offset	_offset.b	/* if cds_fd == fildes */
#define cds_vaddr	_offset.v	/* if cds_fd == CDI_FDMEM */
} Cdioc_dkmap;

/* cds_fd types */
#define CDI_FDNULL	-1	/* pseudo-fildes to indicate hole */
#define CDI_FDEOF	-2	/* pseudo-fildes to indicate normal EOF */
#define CDI_FDMEM	-3	/* pseudo-fildes to indicate user buffer */


typedef struct cdioc_dkp {
	Cdioc_dkmap	*cds_map;	/* ptr to disk map */
	u_int		cds_entries;	/* # map entries */
} Cdioc_dkp;



#if defined(KERNEL) || defined(SIMULATOR)

/* Data structures used only by the driver */

/*
 * Driver-internal disk map
 *
 * XXX - If used for KERNEL source, the cds_vp/cds_fd mess has to be fixed
 */
typedef struct cds_dkmap {
#ifdef KERNEL
	struct vnode	*cds_vp;	/* vnode ptr | CDI_FD* */
#else /*SIMULATOR*/
	int		cds_fd;		/* fildes | CDI_FD* */
	u_long		cds_seekloc;	/* seek point of file */
#endif /*SIMULATOR*/

	CDImode		cds_mode;	/* type of data blocks */
	union {
	    u_long	b;		/* byte offset, in vp, of start */
	    caddr_t	v;		/* user virtual address of start */
	} _offset;
	u_long		cds_len;	/* # bytes in segment;
					   if CDI_FDNULL, # sectors in hole */

	CDIblock	cds_blk;	/* abs blknum of first complete blk */
	u_long		cds_blkoff;	/* offset, in this segment, to blk */
} Cds_dkmap;

#ifdef SIMULATOR
#define cds_vp	cds_fd
#endif /*SIMULATOR*/

/* XXX - the (long) cast is disgusting */
#define DKM(x)		((Cds_dkmap *)(long)(x))


/*
 * Driver-internal disk map pointer
 */
typedef struct {
	Cds_dkmap	*ptr;		/* pointer to map entry */
	u_long		off;		/* offset in map entry */
} Cds_dkptr;

/* XXX - the (long) cast is disgusting */
#define DKP(x)		((Cds_dkptr *)(long)(x))

#endif /*KERNEL||SIMULATOR*/
