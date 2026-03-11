/*
 * Copyright (c) 1991, 1992 by Sun Microsystems, Inc.
 */

#ifndef _SYS_ISVAR_H
#define	_SYS_ISVAR_H

#pragma ident	"@(#)isvar.h	1.4	92/07/14 SMI"

#include <sys/ipi_chan.h>

#ifdef __cplusplus
extern "C" {
#endif

#define	IS_RESP_PER_CH	3		/* number of response areas to alloc */
#define	IS_NLIST	2		/* number of packet free lists */
#define	IS_SIZE(index)	(64 << (index))	/* size of packet for list 'index' */
#define	IS_INIT_ALLOC	8		/* initial allocation */
#define	IS_INIT_SIZE	128		/* initial allocation size */
#define	IS_MAX_SIZE	IS_SIZE(IS_NLIST-1)	/* max cmd/resp area size */

#define	IS_MAX_ALLOC	8192		/* maximum cmd/response allocation */
#define	IS_MAX_IOPB	(ctob(IOPBMEM)/4) /* maximum alloc from IOPBMEM */


/*
 * Sun VME IPI string controller/channel:  controller and device structure.
 *
 * This all assumes only one channel or string controller per board.
 */
struct is_ctlr {
	dev_info_t	*ic_dip;	/* controller dev_info */

	is_reg_t	*ic_reg;	/* I/O registers */
	struct ipiq	*ic_resp_q;	/* response queue */
	short		ic_cmd_pend;	/* total commands pending */

	u_short		ic_chan;	/* System Channel Number */
	char		ic_resp_pend;	/* pending response buffers */
	char		ic_flags;	/* flags */
	u_short		ic_alloc[IS_NLIST];	/* current allocation */

	struct ipiq_list ic_wait;	/* wait list */
/* fields from mb_ctlr structure */
	int 		ic_vec;		/* for vectored intrs. vector no. */
	u_short		ic_ctlr;		/* controller/slave no. */
	u_char		ic_intpri;		/* interrupt priority */
/* fields from mb_device structure */
	int		ic_csflags;		/* for channel&slave no. */

};

/*
 * Flags in is_ctlr.
 */
#define	IS_ENABLE_RESET	1		/* enable reset */
#define	IS_PRESENT	2		/* controller probed successfully */
#define	IS_RESET_WAIT	4		/* waiting after reset */

#ifdef __cplusplus
}
#endif

#endif	/* !_SYS_ISVAR_H */
