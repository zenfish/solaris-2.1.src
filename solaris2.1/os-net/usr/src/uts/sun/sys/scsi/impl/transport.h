/*
 * Copyright (c) 1989-1991 by Sun Microsystems, Inc.
 */

#ifndef	_SYS_SCSI_IMPL_TRANSPORT_H
#define	_SYS_SCSI_IMPL_TRANSPORT_H

#pragma ident	"@(#)transport.h	1.10	92/08/18 SMI"

#include	<sys/scsi/scsi_types.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * SCSI transport structures
 *
 *	As each Host Adapter makes itself known to the system,
 *	it will create and register with the library the structure
 *	described below. This is so that the library knows how to route
 *	packets, resource control requests, and capability requests
 *	for any particular host adapter. The 'a_cookie' field of a
 *	scsi_address structure made known to a Target driver will
 *	point to one of these transport structures.
 *
 * The functional interfaces defined below follow, and are expected
 * to follow, the Sun SCSI specification. They are the implementation.
 *
 */

struct scsi_transport {
	dev_info_t *tran_dev;			/* backpointer to dev_info */
	void	*tran_lkarg;			/* arg for DRIVER lock */
	kmutex_t	tran_mutex;			/* transport mutex */
	int	(*tran_start)();		/* transport start */
	int	(*tran_reset)();		/* transport reset */
	int	(*tran_abort)();		/* transport abort */
	int	(*tran_getcap)();		/* capability retrieval */
	int	(*tran_setcap)();		/* capability establishment */
	struct scsi_pkt	*(*tran_pktalloc)();	/* packet allocation */
	struct scsi_pkt *(*tran_dmaget)();	/* dma allocation */
	void	(*tran_pktfree)();		/* packet deallocation */
	void	(*tran_dmafree)();		/* dma deallocation */
};

/*
 * This implementation provides some 'standard' allocation and
 * deallocation functions. Host Adapters may provide their own
 * functions, but if they use the standard functions, they
 * must use all of them.
 */

#ifdef	_KERNEL

#ifdef	__STDC__
extern struct scsi_pkt *
scsi_std_pktalloc(struct scsi_address *, int, int, int (*)());

extern struct scsi_pkt *
scsi_std_dmaget(struct scsi_pkt *, opaque_t, int (*)());

extern void scsi_std_pktfree(struct scsi_pkt *);
extern void scsi_std_dmafree(struct scsi_pkt *);

extern struct scsi_pkt *
scsi_impl_pktalloc(struct scsi_address *, int, int, int (*)(), caddr_t);

extern struct scsi_pkt *
scsi_impl_dmaget(struct scsi_pkt *, opaque_t, int (*)(), caddr_t);

extern void scsi_impl_pktfree(struct scsi_pkt *);
extern void scsi_impl_dmafree(struct scsi_pkt *);

#else	/* __STDC__ */
extern struct scsi_pkt *scsi_std_pktalloc();
extern struct scsi_pkt *scsi_std_dmaget();
extern void scsi_std_pktfree();
extern void scsi_std_dmafree();
#endif	/* __STDC__ */

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_SCSI_IMPL_TRANSPORT_H */
