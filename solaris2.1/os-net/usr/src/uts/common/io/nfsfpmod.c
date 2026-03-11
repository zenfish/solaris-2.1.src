/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)nfsfpmod.c	1.1	92/08/21 SMI"

/*
 * NFS Fast Path STREAMS Tap
 *
 * This streams module siphons off NFS Requests comin up the stream for use
 * by the NFS fast path.  It should be pushed on top of the UDP module,
 * although it can eventually be turned into a transport independent
 * module.  No filtering is performed on messages going down the
 * stream
 */

#include	<sys/types.h>
#include	<sys/errno.h>
#include	<sys/debug.h>
#include	<sys/conf.h>
#include	<sys/ddi.h>
#include	<sys/sunddi.h>
#include	<sys/stream.h>
#include	<sys/tihdr.h>
#include	<sys/t_kuser.h>

/*
 * Function prototypes.
 */
STATIC	int	nfsfp_open(queue_t *, dev_t *, int, int, cred_t *);
STATIC	int	nfsfp_close(queue_t *);
STATIC	int	nfsfp_rput(queue_t *, mblk_t *);

struct module_info	nfsfp_minfo = {
	2049,		/* mi_idnum */
	"nfsfpmod",	/* mi_idname */
	1,		/* mi_minpsz */
	INFPSZ,		/* mi_maxpsz */
	INFPSZ,		/* mi_hiwat */
	0		/* mi_lowat */
};

struct qinit	nfsfp_rinit = {
	nfsfp_rput,	/* qi_putp */
	NULL,		/* qi_srvp */
	nfsfp_open,	/* qi_qopen */
	nfsfp_close,	/* qi_qclose */
	NULL,		/* qi_qadmin */
	&nfsfp_minfo,	/* qi_minfo */
	NULL		/* qi_mstat */
};

struct qinit	nfsfp_winit = {
	putnext,	/* qi_putp */
	NULL,		/* qi_srvp */
	nfsfp_open,	/* qi_qopen */
	nfsfp_close,	/* qi_qclose */
	NULL,		/* qi_qadmin */
	&nfsfp_minfo,	/* qi_minfo */
	NULL		/* qi_mstat */
};

struct streamtab	nfsfp_info = {
	&nfsfp_rinit,	/* st_rdinit */
	&nfsfp_winit,	/* st_wrinit */
	NULL,		/* st_muxrinit */
	NULL		/* st_muxwinit */
};

/*
 * This is the loadable module wrapper.
 */
#include <sys/conf.h>
#include <sys/modctl.h>

static struct fmodsw fsw = {
	"nfsfpmod",
	&nfsfp_info,
	D_NEW | D_MP
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_strmodops;

static struct modlstrmod modlstrmod = {
	&mod_strmodops, "NFS fast path", &fsw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlstrmod, NULL
};

static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	if (module_keepcnt != 0)
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

/* ARGSUSED */
STATIC int
nfsfp_open(q, dev, oflag, sflag, crp)
	queue_t	*q;
	dev_t	*dev;
	int	oflag;
	int	sflag;
	cred_t	*crp;
{
	extern int	(*nfsfp_entry)();

	if (sflag != MODOPEN)
		return (EINVAL);

	if (nfsfp_entry == NULL)
		return (ENOPKG);

	qprocson(q);
	module_keepcnt++;
	return (0);
}

STATIC int
nfsfp_close(q)
	queue_t	*q;
{
	qprocsoff(q);
	module_keepcnt--;
	return (0);
}

/*
 * Read-side put procedure.  It's responsible for buffering up incoming
 * messages and grouping them into aggregates according to the current
 * buffering parameters.
 */
STATIC int
nfsfp_rput(q, mp)
	register queue_t	*q;
	register mblk_t		*mp;
{
	register struct T_unitdata_ind	*up;
	register int			hdr_length;
	register int			(*fp_entry)();
	extern int			(*nfsfp_entry)();

	/* LINTED pointer alignment */
	up = (struct T_unitdata_ind *)mp->b_rptr;

	if ((mp->b_datap->db_type == M_PROTO) &&
	    (((union T_primitives *)up)->type == T_UNITDATA_IND)) {

		hdr_length = mp->b_wptr - mp->b_rptr;

		/*
		 * check everything for consistency
		 */
		if (hdr_length < TUNITDATAINDSZ ||
		    hdr_length < (up->OPT_length + up->OPT_offset) ||
		    hdr_length < (up->SRC_length + up->SRC_offset) ||
		    mp->b_cont == NULL) {
			freemsg(mp);
			return (EPROTO);
		}

		/*
		 * Call the the fastpath enqueuing routine.
		 * Routine returns following values:
		 *  0 = Request not processed, push up stream.
		 *  1 = Request successfully processed.
		 *
		 * NOTE:
		 * 1) Put the fast path entry point in a reg so that the value
		 *    cannot be set to NULL after the test, but before
		 *    the call.
		 */
		fp_entry = nfsfp_entry;
		if ((fp_entry != NULL) && ((*fp_entry)(q, mp) == 1)) {
			return (0);
		}
	}
	putnext(q, mp);
	return (0);
}
