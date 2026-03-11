/*
 * Copyright (c) 1988-1991, by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)scsi_resource.c 1.26     92/09/18 SMI"

#include <sys/scsi/scsi.h>

extern kmutex_t scsi_rmutex;
static int scsi_cb_id = 0;

#define	A_TO_TRAN(ap)	((struct scsi_transport *) (ap)->a_cookie)
#define	P_TO_TRAN(pkt)	((struct scsi_transport *) (pkt)->pkt_address.a_cookie)

struct buf *
scsi_alloc_consistent_buf(struct scsi_address *ap,
    struct buf *in_bp, int datalen, ulong bflags,
    int (*callback) (), caddr_t callback_arg)
{
	dev_info_t 	*pdip;
	struct 		buf *bp;
	long		kmflag;

	if (callback != SLEEP_FUNC && callback != NULL_FUNC)
		return (NULL);

	if (!in_bp) {
		kmflag = (callback == SLEEP_FUNC) ? KM_SLEEP : KM_NOSLEEP;
		if ((bp = getrbuf(kmflag)) == NULL)
			return (NULL);
	} else
		bp = in_bp;

	bp->b_un.b_addr = 0;
	if (datalen) {
		pdip = (A_TO_TRAN(ap))->tran_dev;

		if (ddi_iopb_alloc(pdip, (ddi_dma_lim_t *) 0, (u_int) datalen,
		    &bp->b_un.b_addr)) {
			if (!in_bp)
				freerbuf(bp);
			return (NULL);
		}
		bp->b_flags |= bflags;
	}
	bp->b_bcount = datalen;
	bp->b_resid = 0;

#ifdef lint
	callback_arg = callback_arg;
#endif
	return (bp);
}

void
scsi_free_consistent_buf(struct buf *bp)
{
	ddi_iopb_free((caddr_t) bp->b_un.b_addr);
	freerbuf(bp);
}

#define	ROUNDUP(X)	((X + 0x03) & ~0x03)

struct scsi_pkt *
scsi_init_pkt(struct scsi_address *ap, struct scsi_pkt *in_pktp,
    opaque_t dmatoken, int cmdlen, int statuslen, int pplen,
    int flags, int (*callback)(), caddr_t callback_arg)
{
	register struct	scsi_pkt *pktp;
	register struct	buf *bp = (struct buf *) dmatoken;
	register struct	scsi_transport *tranp =
		(struct scsi_transport *) ap->a_cookie;

	if (in_pktp) {
		pktp = in_pktp;
	} else {
		if (pplen > PKT_PRIV_LEN) {
			/*
			 * add pkt_private length (pplen) to statuslen so
			 * it gets allocated in one chunk; we'll break it up on
			 * return
			 */
			register struct scsi_cmd *cmd;

			statuslen = ROUNDUP(statuslen);
			pktp = (*tranp->tran_pktalloc) (ap, cmdlen,
				statuslen + pplen, callback, callback_arg);
			if (pktp == (struct scsi_pkt *) 0) {
				if (callback == SLEEP_FUNC) {
					panic(
					"scsi_resalloc: No packet after sleep");
					/*NOTREACHED*/
				}
				return (NULL);
			}
			cmd = ((struct scsi_cmd *) pktp);
			cmd->cmd_scblen = (u_char) statuslen;
			pktp->pkt_private = (opaque_t)
			    ((char *)(cmd->cmd_pkt.pkt_scbp) + statuslen);
		} else {
			pktp = (*tranp->tran_pktalloc) (ap, cmdlen,
				statuslen, callback, callback_arg);
			if (pktp == (struct scsi_pkt *) 0) {
				if (callback == SLEEP_FUNC) {
					panic(
					"scsi_resalloc: No packet after sleep");
					/*NOTREACHED*/
				}
				return (NULL);
			}
			if (pplen) {
				register struct scsi_cmd *cmd;

				cmd = ((struct scsi_cmd *) pktp);
				pktp->pkt_private = (opaque_t)
				    (cmd->cmd_pkt_private);
			}
		}
	}

	if (bp) {
		if (flags & PKT_CONSISTENT) {
			((struct scsi_cmd *)pktp)->cmd_flags |= CFLAG_CMDIOPB;
		}

		if ((*tranp->tran_dmaget)(pktp, bp,
		    callback, callback_arg) == NULL) {
			if (callback == SLEEP_FUNC) {
				panic("scsi_resalloc: No dma after sleep");
				/*NOTREACHED*/
			}
			/*
			 * if we didn't get dma resources in this function,
			 * free up the packet resources.
			 */
			if (!in_pktp)
				(*tranp->tran_pktfree)(pktp);
			return (NULL);
		}
	}

	return (pktp);
}

void
scsi_destroy_pkt(struct scsi_pkt *pkt, opaque_t dmatoken)
{

	if (pkt) {
		/*
		 * Free DMA resources if any need to be freed.
		 */
		(*P_TO_TRAN(pkt)->tran_dmafree)(pkt);

		if ((dmatoken != NULL) &&
		    ((struct scsi_cmd *) pkt)->cmd_flags & CFLAG_CMDIOPB) {
			scsi_free_consistent_buf((struct buf *) dmatoken);
		}
		/*
		 * free packet.
		 */
		(*P_TO_TRAN(pkt)->tran_pktfree)(pkt);
	}
#ifdef lint
	dmatoken = dmatoken;
#endif /* lint */

}


/*
 *	Generic Resource Allocation Routines
 */

struct scsi_pkt *
scsi_resalloc(struct scsi_address *ap, int cmdlen, int statuslen,
    opaque_t dmatoken, int (*callback)())
{
	register struct scsi_pkt *pktp;
	register struct scsi_transport *tranp;

	/*
	 * The first part of the address points to
	 * an array of transport function points
	 */

	tranp = (struct scsi_transport *) ap->a_cookie;

	pktp = (*tranp->tran_pktalloc)(ap, cmdlen, statuslen, callback);

	if (pktp == (struct scsi_pkt *) 0) {
		if (callback == SLEEP_FUNC) {
			panic("scsi_resalloc: No packet after sleep");
			/*NOTREACHED*/
		}
	} else if (dmatoken != (opaque_t) 0) {
		if ((*tranp->tran_dmaget)(pktp, dmatoken, callback) == NULL) {
			if (callback == SLEEP_FUNC) {
				panic("scsi_resalloc: No dma after sleep");
				/*NOTREACHED*/
			}
			/*
			 * if we didn't get dma resources in this function,
			 * free up the packet resources.
			 */
			(*tranp->tran_pktfree)(pktp);
			pktp = (struct scsi_pkt *) 0;
		}
	}
	return (pktp);
}

struct scsi_pkt *
scsi_pktalloc(struct scsi_address *ap, int cmdlen, int statuslen,
    int (*callback)())
{
	register struct scsi_pkt *pktp;

	pktp = (*A_TO_TRAN(ap)->tran_pktalloc)(ap, cmdlen, statuslen, callback);
	if (pktp == (struct scsi_pkt *) 0) {
		if (callback == SLEEP_FUNC) {
			panic("scsi_resalloc: No packet after sleep");
			/*NOTREACHED*/
		}
	}
	return (pktp);
}

struct scsi_pkt *
scsi_dmaget(struct scsi_pkt *pkt, opaque_t dmatoken, int (*callback)())
{
	return ((*P_TO_TRAN(pkt)->tran_dmaget)(pkt, dmatoken, callback));
}


/*
 *	Generic Resource Deallocation Routines
 */

void
scsi_dmafree(struct scsi_pkt *pkt)
{
	(*P_TO_TRAN(pkt)->tran_dmafree)(pkt);
}

void
scsi_resfree(struct scsi_pkt *pkt)
{
	/*
	 * Free DMA resources if any need to be freed.
	 */

	(*P_TO_TRAN(pkt)->tran_dmafree)(pkt);

	/*
	 * free packet.
	 */
	(*P_TO_TRAN(pkt)->tran_pktfree)(pkt);
}

/*
 *	Standard Resource Allocation/Deallocation Routines
 */

/*
 * When Host Adapters don't want to supply their own resource allocation
 * routines, and they can live with certain assumptions about DVMA,
 * these routines are stuffed into their scsi_transport structures
 * which they then export to the library.
 */

/*
 * Local resource management data && defines
 */

static caddr_t scmds = (caddr_t) 0;
static caddr_t secmds = (caddr_t) 0; /* extended cmd pkts, see below */

/*
 * define size of std extended scsi cmd pkt (ie. includes ARQ)
 */
#define	SECMDS_STATUS_SIZE  (sizeof (struct scsi_arq_status))
#define	SECMDS_SIZE  (SECMDS_STATUS_SIZE + sizeof (struct scsi_cmd))

#ifdef DEBUG
int pkt_alloc1;
int pkt_alloc2;
int pkt_alloc3;
int pkt_alloc4;
#endif

/*
 * pktalloc
 */
struct scsi_pkt *
scsi_std_pktalloc(struct scsi_address *ap, int cmdlen, int statuslen,
    int (*callback)())
{
	return (scsi_impl_pktalloc(ap, cmdlen, statuslen, callback, 0));
}

/*
 * pktalloc with callback arg
 */
struct scsi_pkt *
scsi_impl_pktalloc(struct scsi_address *ap, int cmdlen, int statuslen,
    int (*callback)(), caddr_t callback_arg)
{
	int kf, failure;
	register struct scsi_cmd *cmd;
	register caddr_t cdbp, scbp;

	cdbp = scbp = (caddr_t) 0;
	kf = (callback == SLEEP_FUNC)? KM_SLEEP: KM_NOSLEEP;
	failure = 0;
	cmd = (struct scsi_cmd *) 0;


	if (cmdlen > sizeof (union scsi_cdb)) {
#ifdef DEBUG
		pkt_alloc1++;
#endif
		if ((cdbp = kmem_zalloc((size_t) cmdlen, kf)) == NULL) {
			failure++;
		}
	}

	/*
	 * drive on regardless of failures; cleanup later
	 * we do fast allocs only for pkts with 2 types of statuslen's
	 */
	if ((statuslen > STATUS_SIZE) &&
	    (statuslen != SECMDS_STATUS_SIZE)) {
#ifdef DEBUG
		pkt_alloc2++;
#endif
		if ((scbp = kmem_zalloc((size_t) statuslen, kf)) == NULL) {
			failure++;
		}
	}

	mutex_enter (&scsi_rmutex);
	if (statuslen == SECMDS_STATUS_SIZE) {
#ifdef DEBUG
		pkt_alloc3++;
#endif
		cmd = (struct scsi_cmd *)
			kmem_fast_zalloc(&secmds, SECMDS_SIZE, 1, kf);
		if (cmd) {
			cmd->cmd_flags |= CFLAG_SECMDS_ALLOC;
		}
	} else {
#ifdef DEBUG
		pkt_alloc4++;
#endif
		cmd = (struct scsi_cmd *)
			kmem_fast_zalloc(&scmds, sizeof (*cmd), 1, kf);
	}
	mutex_exit (&scsi_rmutex);
	if (cmd == (struct scsi_cmd *) NULL) {
		failure++;
	}

	if (!failure) {
		if (cdbp != (caddr_t) 0) {
			cmd->cmd_pkt.pkt_cdbp = (opaque_t) cdbp;
			cmd->cmd_flags |= CFLAG_CDBEXTERN;
		} else {
			cmd->cmd_pkt.pkt_cdbp = (opaque_t) &cmd->cmd_cdb_un;
		}

		if (statuslen == SECMDS_STATUS_SIZE) {
			cmd->cmd_pkt.pkt_scbp = (opaque_t)
			    ((u_char *) cmd + sizeof (*cmd));
		} else if (scbp != (caddr_t) 0) {
			cmd->cmd_pkt.pkt_scbp = (opaque_t) scbp;
			cmd->cmd_flags |= CFLAG_SCBEXTERN;
		} else {
			cmd->cmd_pkt.pkt_scbp = (opaque_t) &cmd->cmd_scb[0];
		}

		cmd->cmd_cdblen = (u_char) cmdlen;
		cmd->cmd_scblen = (u_char) statuslen;
		cmd->cmd_pkt.pkt_address = *ap;
	} else {
		if (cdbp) {
			kmem_free(cdbp, (size_t) cmdlen);
		}
		if (scbp) {
			kmem_free(scbp, (size_t) statuslen);
		}
		if (callback != NULL_FUNC) {
			ddi_set_callback(callback, callback_arg, &scsi_cb_id);
		}
	}
	return ((struct scsi_pkt *) cmd);
}

/*
 * packet free
 */
void
scsi_impl_pktfree(struct scsi_pkt *pkt)
{
	struct scsi_cmd *sp = (struct scsi_cmd *) pkt;

	if (sp->cmd_flags & CFLAG_FREE) {
		cmn_err (CE_PANIC, "scsi_std_pktfree: freeing free packet");
		/* NOTREACHED */
	}
	if (sp->cmd_flags & CFLAG_CDBEXTERN) {
		kmem_free((caddr_t) sp->cmd_pkt.pkt_cdbp,
		    (size_t) sp->cmd_cdblen);
	}
	if (sp->cmd_flags & CFLAG_SCBEXTERN) {
		kmem_free((caddr_t) sp->cmd_pkt.pkt_scbp,
		    (size_t) sp->cmd_scblen);
	}
	mutex_enter (&scsi_rmutex);
	if (sp->cmd_flags & CFLAG_SECMDS_ALLOC) {
		sp->cmd_flags = CFLAG_FREE;
		kmem_fast_free(&secmds, (caddr_t) sp);
	} else {
		sp->cmd_flags = CFLAG_FREE;
		kmem_fast_free(&scmds, (caddr_t) sp);
	}
	mutex_exit (&scsi_rmutex);
	if (scsi_cb_id) {
		ddi_run_callback(&scsi_cb_id);
	}
}


/*
 * packet free
 */
void
scsi_std_pktfree(struct scsi_pkt *pkt)
{
	scsi_impl_pktfree(pkt);
}


/*
 * Dma resource allocation
 */

struct scsi_pkt *
scsi_std_dmaget(struct scsi_pkt *pkt, opaque_t dmatoken,  int (*callback)())
{
	return (scsi_impl_dmaget(pkt, dmatoken, callback, (caddr_t) 0));
}


/*
 * Dma resource allocation
 */

struct scsi_pkt *
scsi_impl_dmaget(struct scsi_pkt *pkt, opaque_t dmatoken,
    int (*callback)(), caddr_t callback_arg)
{
	struct buf *bp = (struct buf *) dmatoken;
	struct scsi_cmd *cmd = (struct scsi_cmd *) pkt;
	dev_info_t *dip;
	int flags, rval;

	/*
	 * clear any stale flags
	 */

	cmd->cmd_flags &= ~(CFLAG_DMASEND|CFLAG_DMAVALID);

	/*
	 * Get the host adapter's dev_info pointer
	 */
	dip = ((struct scsi_transport *) pkt->pkt_address.a_cookie)->tran_dev;
	if (bp->b_flags & B_READ) {
		flags = DDI_DMA_READ;
	} else {
		cmd->cmd_flags |= CFLAG_DMASEND;
		flags = DDI_DMA_WRITE;
	}
	if (cmd->cmd_flags & CFLAG_CMDIOPB)
		flags |= DDI_DMA_CONSISTENT;
	rval = ddi_dma_buf_setup(dip, bp, flags, callback,
	    callback_arg, 0, &cmd->cmd_dmahandle);

	if (rval && rval != DDI_DMA_PARTIAL_MAP) {
		switch (rval) {
		case DDI_DMA_NORESOURCES:
			bp->b_error = 0;
			break;
		case DDI_DMA_NOMAPPING:
			bp->b_error = EFAULT;
			break;
		case DDI_DMA_TOOBIG:
			bp->b_error = EFBIG;	/* ??? */
			break;
		}
		return ((struct scsi_pkt *) NULL);
	}
	cmd->cmd_dmacount = bp->b_bcount;
	if ((bp->b_flags & B_READ) == 0)
		cmd->cmd_flags |= CFLAG_DMASEND;
	cmd->cmd_flags |= CFLAG_DMAVALID;
	return ((struct scsi_pkt *) cmd);
}

void
scsi_impl_dmafree(struct scsi_pkt *pkt)
{
	struct scsi_cmd *cmd = (struct scsi_cmd *) pkt;

	if ((cmd->cmd_flags & CFLAG_DMAVALID) == 0) {
		return;
	}

	/*
	 * Free the mapping.
	 */
	ddi_dma_free (cmd->cmd_dmahandle);
	cmd->cmd_flags ^= CFLAG_DMAVALID;
}

void
scsi_std_dmafree(struct scsi_pkt *pkt)
{
	scsi_impl_dmafree(pkt);
}
