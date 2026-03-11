/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)xdr_mblk.c	1.12	92/07/14 SMI"	/* SVr4.0 1.3	*/

/*
 *		PROPRIETARY NOTICE (Combined)
 *
 *  This source code is unpublished proprietary information
 *  constituting, or derived under license from AT&T's Unix(r) System V.
 *  In addition, portions of such source code were derived from Berkeley
 *  4.3 BSD under license from the Regents of the University of
 *  California.
 *
 *
 *
 *		Copyright Notice
 *
 *  Notice of copyright on this source code product does not indicate
 *  publication.
 *
 *	(c) 1986, 1987, 1988, 1989  Sun Microsystems, Inc.
 *	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#ifdef _KERNEL
/*
 * xdr_mblk.c, XDR implementation on kernel streams mblks.
 */

#include <sys/param.h>
#include <sys/types.h>
#include <rpc/types.h>
#include <sys/stream.h>
#include <rpc/xdr.h>
#include <netinet/in.h>

bool_t	xdrmblk_getlong(), xdrmblk_putlong();
bool_t	xdrmblk_getbytes(), xdrmblk_putbytes();
u_int	xdrmblk_getpos();
bool_t	xdrmblk_setpos();
long *	xdrmblk_inline();
void	xdrmblk_destroy();

/*
 * Xdr on mblks operations vector.
 */
struct	xdr_ops xdrmblk_ops = {
	xdrmblk_getlong,
	xdrmblk_putlong,
	xdrmblk_getbytes,
	xdrmblk_putbytes,
	xdrmblk_getpos,
	xdrmblk_setpos,
	xdrmblk_inline,
	xdrmblk_destroy
};

/*
 * Initialize xdr stream.
 */
void
xdrmblk_init(xdrs, m, op)
	register XDR *xdrs;
	register mblk_t *m;
	enum xdr_op op;
{

	xdrs->x_op = op;
	xdrs->x_ops = &xdrmblk_ops;
	xdrs->x_base = (caddr_t)m;
	xdrs->x_public = (caddr_t)0;

	if (op == XDR_DECODE) {
		xdrs->x_handy = m->b_wptr - m->b_rptr;
	} else	{
		xdrs->x_handy = m->b_datap->db_lim - m->b_datap->db_base;
	}
}

void
/* ARGSUSED */
xdrmblk_destroy(xdrs)
	XDR *xdrs;
{
	/* do nothing */
}

bool_t
xdrmblk_getlong(xdrs, lp)
	register XDR *xdrs;
	long *lp;
{
	register mblk_t *m;

	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;
	if ((xdrs->x_handy -= sizeof (long)) < 0) {
		if (xdrs->x_handy != -sizeof (long))
			printf("xdr_mblk: long crosses mblks!\n");
		if (m) {
			m = m->b_cont;
			xdrs->x_base = (caddr_t)m;
			if (m == NULL)
				return (FALSE);
			xdrs->x_handy = m->b_wptr - m->b_rptr - sizeof (long);
		} else {
			return (FALSE);
		}
	}
	/* LINTED pointer alignment */
	*lp = ntohl(*((long *)(m->b_rptr)));
	m->b_rptr += sizeof (long);
	return (TRUE);
}

bool_t
xdrmblk_putlong(xdrs, lp)
	register XDR *xdrs;
	long *lp;
{
	register mblk_t *m;

	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;
	if ((xdrs->x_handy -= sizeof (long)) < 0) {
		if (xdrs->x_handy != -sizeof (long))
			printf("xdr_mblk: putlong, long crosses mblks!\n");
		if (m) {
			m = m->b_cont;
			xdrs->x_base = (caddr_t)m;
			if (m == NULL)
				return (FALSE);
			xdrs->x_handy = m->b_datap->db_lim -
			    m->b_datap->db_base - sizeof (long);
		} else {
			return (FALSE);
		}
	}
	/* LINTED pointer alignment */
	*(long *)m->b_wptr = htonl(*lp);
	m->b_wptr += sizeof (long);
	return (TRUE);
}

bool_t
xdrmblk_getbytes(xdrs, addr, len)
	register XDR *xdrs;
	caddr_t addr;
	register u_int len;
{
	register mblk_t *m;

	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;
	while ((xdrs->x_handy -= (int)len) < 0) {
		if ((xdrs->x_handy += len) > 0) {
			bcopy(m->b_rptr, addr, (u_int)xdrs->x_handy);
			addr += xdrs->x_handy;
			len -= xdrs->x_handy;
		}
		if (m) {
			m = m->b_cont;
			xdrs->x_base = (caddr_t)m;
			if (m == NULL)
				return (FALSE);
			xdrs->x_handy = m->b_wptr - m->b_rptr;
		} else {
			return (FALSE);
		}
	}
	bcopy(m->b_rptr, addr, (u_int)len);
	m->b_rptr += len;
	return (TRUE);
}

/*
 * Sort of like getbytes except that instead of getting
 * bytes we return the mblk chain which contains all the rest
 * of the bytes.
 */
bool_t
xdrmblk_getmblk(xdrs, mm, lenp)
	register XDR *xdrs;
	register mblk_t **mm;
	register u_int *lenp;
{
	register mblk_t *m;
	register int len;

	if (! xdrmblk_getlong(xdrs, lenp)) {
		return (FALSE);
	}
	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;
	*mm = m;
	/*
	 * Consistency check.
	 */
	len = 0;
	while (m) {
		len += (m->b_wptr - m->b_rptr);
		m = m->b_cont;
	}
	if (len < *lenp) {
		printf("xdrmblk_getmblk failed\n");
		return (FALSE);
	}
	xdrs->x_base = NULL;
	xdrs->x_handy = 0;
	return (TRUE);
}

bool_t
xdrmblk_putbytes(xdrs, addr, len)
	register XDR *xdrs;
	caddr_t addr;
	register u_int len;
{
	register mblk_t *m;

	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;
	while ((xdrs->x_handy -= len) < 0) {
		if ((xdrs->x_handy += len) > 0) {
			bcopy(addr, m->b_wptr, (u_int)xdrs->x_handy);
			addr += xdrs->x_handy;
			len -= xdrs->x_handy;
		}
		if (m) {
			m = m->b_cont;
			xdrs->x_base = (caddr_t)m;
			if (m == NULL)
				return (FALSE);
			xdrs->x_handy = m->b_datap->db_lim -
			    m->b_datap->db_base;
		} else {
			return (FALSE);
		}
	}
	bcopy(addr, m->b_wptr, len);
	m->b_wptr += len;
	return (TRUE);
}

struct xdrmblkfree {
	frtn_t myfree;
	frtn_t rfree;
};

void
xdrmblk_putbuffree(frp)
	struct xdrmblkfree *frp;
{

	(*frp->rfree.free_func)(frp->rfree.free_arg);
	kmem_free((caddr_t)frp, sizeof (*frp));
}

/*
 * Like putbytes, only we avoid the copy by esballoc'ing an mblk
 * to point at the buffer.  Not safe if the buffer goes away before
 * the mblk chain is deallocated.
 */
bool_t
xdrmblk_putbuf(xdrs, addr, len, func, arg)
	register XDR *xdrs;
	caddr_t addr;
	u_int len;
	void (*func)();
	int arg;
{
	register mblk_t *m;
	struct xdrmblkfree *frp;
	extern mblk_t *esballoca();

	frp = kmem_alloc(sizeof (*frp), KM_SLEEP);
	frp->rfree.free_func = func;
	frp->rfree.free_arg = (char *)arg;
	frp->myfree.free_func = xdrmblk_putbuffree;
	frp->myfree.free_arg = (char *)frp;
	m = esballoca((unsigned char *)addr, len, BPRI_LO, &frp->myfree);
	if (m == NULL) {
		kmem_free((caddr_t)frp, sizeof (*frp));
		printf("xdrmblk_putbuf: esballoc failed\n");
		return (FALSE);
	}

	if (! xdrmblk_putmblk(xdrs, m, len)) {
		kmem_free((caddr_t)frp, sizeof (*frp));
		return (FALSE);
	}
	return (TRUE);
}

/*
 * Like putbuf, only all we have to do is add this mblk to the list.
 * The caller is responsible for allocating the mblk.
 */
bool_t
xdrmblk_putmblk(xdrs, m, len)
	register XDR *xdrs;
	register mblk_t *m;
	u_int len;
{
	long llen = (long)len;

	if (len & 3) {	/* can't handle roundup problems */
		return (FALSE);
	}

	if (! xdrmblk_putlong(xdrs, &llen)) {
		return (FALSE);
	}
	/* LINTED pointer alignment */
	((mblk_t *)xdrs->x_base)->b_cont = m;
	xdrs->x_base = (caddr_t)m;
	xdrs->x_handy = 0;
	return (TRUE);
}

u_int
xdrmblk_getpos(xdrs)
	register XDR *xdrs;
{
	register u_int tmp;
	register mblk_t *m;

	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;

	if (xdrs->x_op == XDR_DECODE) {
		tmp = (u_int)(m->b_rptr) - (u_int)(m->b_datap->db_base);
	} else {
		tmp = (u_int)(m->b_wptr) - (u_int)(m->b_datap->db_base);
	}
	return (tmp);

}

bool_t
xdrmblk_setpos(xdrs, pos)
	register XDR *xdrs;
	u_int pos;
{
	register mblk_t *m;
	register caddr_t newaddr;
	register caddr_t lastaddr;

	/* LINTED pointer alignment */
	m = (mblk_t *)xdrs->x_base;

	/* calculate the new address from the base */
	newaddr = (caddr_t)(m->b_datap->db_base + pos);

	/* calculate the last valid address in the mblk */
	lastaddr = (caddr_t)(m->b_wptr + xdrs->x_handy);

	if ((int)newaddr > (int)lastaddr)
		return (FALSE);
	m->b_wptr = (unsigned char *)newaddr;
	m->b_rptr = m->b_wptr;
	xdrs->x_handy = (int)lastaddr - (int)newaddr;
	return (TRUE);
}

int xdrmblk_inline_hits = 0;
int xdrmblk_inline_misses = 0;

long *
xdrmblk_inline(xdrs, len)
	register XDR *xdrs;
	int len;
{
	long *buf = 0;
	register mblk_t *m;

	if (xdrs->x_op == XDR_FREE)
		return (buf);

	if (xdrs->x_handy >= len) {
		xdrs->x_handy -= len;
		/* LINTED pointer alignment */
		m = (mblk_t *)xdrs->x_base;
		if (xdrs->x_op == XDR_DECODE) {
			/* LINTED pointer alignment */
			buf = (long *)m->b_rptr;
			m->b_rptr += len;
		} else {
			/* LINTED pointer alignment */
			buf = (long *)m->b_wptr;
			m->b_wptr += len;
		}
		xdrmblk_inline_hits++;
	} else {
		xdrmblk_inline_misses++;
	}

	return (buf);
}
#endif	/* _KERNEL */
