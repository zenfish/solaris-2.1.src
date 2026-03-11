#ifndef lint
static char     sccsid[] = "@(#)dlprims.c 1.2 4/9/92 Copyright 1985 Sun Micro";
#endif

#include	<sys/types.h>
#include	<sys/stropts.h>

#ifdef SVR4
#include	<sys/dlpi.h>
#endif

#include	<sys/signal.h>
#include	<stdio.h>
#include	<ctype.h>
#include	<varargs.h>
#include	<sdrtns.h>

#ifdef SVR4
#include	<sys/ethernet.h>
#endif SVR4

#include 	"dltest.h"

#define	MAXDLBUF	1024
#define	MAXWAIT		15

/*
 * Alarm timeout routine used internally.
 */
static	int	sigalrm();


#ifdef SVR4
dlinforeq(fd)
int	fd;
{
	dl_info_req_t	info_req;
	struct	strbuf	ctl;
	int	flags;

	info_req.dl_primitive = DL_INFO_REQ;

	ctl.maxlen = 0;
	ctl.len = sizeof (info_req);
	ctl.buf = (char *) &info_req;

	flags = RS_HIPRI;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlinforeq:  putmsg");
}
#endif SVR4

#ifdef SVR4
dlinfoack(fd, infoack)
int	fd;
dl_info_ack_t	*infoack;
{
	union	DL_primitives	*dlp;
	long	ctlbuf[MAXDLBUF];
	struct	strbuf	ctl;
	int	flags;

	ctl.maxlen = MAXDLBUF;
	ctl.len = 0;
	ctl.buf = (char *) ctlbuf;

	strgetmsg(fd, &ctl, NULL, &flags, "dlinfoack");

	dlp = (union DL_primitives *) ctl.buf;

	expecting(DL_INFO_ACK, dlp, "dlinfoack");

	if (ctl.len < sizeof (dl_info_ack_t))
		err("dlinfoack:  response ctl.len too short:  %d", ctl.len);

	if (flags != RS_HIPRI)
		err("dlinfoack:  DL_INFO_ACK was not M_PCPROTO");

	if (ctl.len < sizeof (dl_info_ack_t))
		err("dlinfoack:  short response ctl.len:  %d", ctl.len);

	if (infoack)
		*infoack = dlp->info_ack;
	else
		printdlinfoack(dlp);
}
#endif SVR4

#ifdef SVR4
dlattachreq(fd, ppa)
int	fd;
u_long	ppa;
{
	dl_attach_req_t	attach_req;
	struct	strbuf	ctl;
	int	flags;

	attach_req.dl_primitive = DL_ATTACH_REQ;
	attach_req.dl_ppa = ppa;

	ctl.maxlen = 0;
	ctl.len = sizeof (attach_req);
	ctl.buf = (char *) &attach_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlattachreq:  putmsg");
}
#endif SVR4

#ifdef SVR4
dlpromiscon(fd)
int	fd;
{
	dl_promiscon_req_t	promiscon_req;
	struct	strbuf	ctl;
	int	flags;

	promiscon_req.dl_primitive 	= DL_PROMISCON_REQ;
	promiscon_req.dl_level 		= DL_PROMISC_PHYS;

	ctl.maxlen = 0;
	ctl.len = sizeof (promiscon_req);
	ctl.buf = (char *) &promiscon_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlpromiscon:  putmsg");

}
#endif SVR4

#ifdef SVR4
dlallsapon(fd)
int	fd;
{
	dl_promiscon_req_t	promiscon_req;
	struct	strbuf	ctl;
	int	flags;

	promiscon_req.dl_primitive 	= DL_PROMISCON_REQ;
	promiscon_req.dl_level 		= DL_PROMISC_SAP;

	ctl.maxlen = 0;
	ctl.len = sizeof (promiscon_req);
	ctl.buf = (char *) &promiscon_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlpromiscon:  putmsg");

}
#endif SVR4
#ifdef SVR4
dlpromiscoff(fd)
int	fd;
{
	dl_promiscoff_req_t	promiscoff_req;
	struct	strbuf	ctl;
	int	flags;

	promiscoff_req.dl_primitive = DL_PROMISCOFF_REQ;

	ctl.maxlen = 0;
	ctl.len = sizeof (promiscoff_req);
	ctl.buf = (char *) &promiscoff_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlpromiscoff:  putmsg");

}
#endif SVR4

#ifdef SVR4
dladdmulti(fd, addrp, len)
int	fd;
char	*addrp;
int	len;
{
	char	buf[MAXDLBUF];
	dl_enabmulti_req_t	*addmcp;
	struct	strbuf	ctl;
	int	flags;

	addmcp = (dl_enabmulti_req_t *) buf;

	addmcp->dl_primitive = DL_ENABMULTI_REQ;
	addmcp->dl_addr_length = len;
	addmcp->dl_addr_offset = sizeof (dl_enabmulti_req_t);
	memcpy(OFFADDR(buf, sizeof (dl_enabmulti_req_t)), addrp, len);

	ctl.maxlen = 0;
	ctl.len = sizeof (dl_enabmulti_req_t) + len;
	ctl.buf = buf;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlenabmulti:  putmsg");
}
#endif SVR4

#ifdef SVR4
dldelmulti(fd, addrp, len)
int	fd;
char	*addrp;
int	len;
{
	char	buf[MAXDLBUF];
	dl_disabmulti_req_t	*delmcp;
	struct	strbuf	ctl;
	int	flags;

	delmcp = (dl_disabmulti_req_t *) buf;

	delmcp->dl_primitive = DL_DISABMULTI_REQ;
	delmcp->dl_addr_length = len;
	delmcp->dl_addr_offset = sizeof (dl_disabmulti_req_t);
	memcpy(OFFADDR(buf, sizeof (dl_disabmulti_req_t)), addrp, len);

	ctl.maxlen = 0;
	ctl.len = sizeof (dl_disabmulti_req_t) + len;
	ctl.buf = buf;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dldisabmulti:  putmsg");
}
#endif SVR4

#ifdef SVR4
dldetachreq(fd)
int	fd;
{
	dl_detach_req_t	detach_req;
	struct	strbuf	ctl;
	int	flags;

	detach_req.dl_primitive = DL_DETACH_REQ;

	ctl.maxlen = 0;
	ctl.len = sizeof (detach_req);
	ctl.buf = (char *) &detach_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dldetachreq:  putmsg");
}
#endif SVR4

#ifdef SVR4
dlbindreq(fd, sap, max_conind, service_mode, conn_mgmt)
int	fd;
u_long	sap;
u_long	max_conind;
u_short	service_mode;
u_short	conn_mgmt;
{
	dl_bind_req_t	bind_req;
	struct	strbuf	ctl;
	int	flags;

	bind_req.dl_primitive = DL_BIND_REQ;
	bind_req.dl_sap = sap;
	bind_req.dl_max_conind = max_conind;
	bind_req.dl_service_mode = service_mode;
	bind_req.dl_conn_mgmt = conn_mgmt;
	bind_req.dl_xidtest_flg = 0;

	ctl.maxlen = 0;
	ctl.len = sizeof (bind_req);
	ctl.buf = (char *) &bind_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlbindreq:  putmsg");
}
#endif SVR4

#ifdef SVR4
dlunbindreq(fd)
int	fd;
{
	dl_unbind_req_t	unbind_req;
	struct	strbuf	ctl;
	int	flags;

	unbind_req.dl_primitive = DL_UNBIND_REQ;

	ctl.maxlen = 0;
	ctl.len = sizeof (unbind_req);
	ctl.buf = (char *) &unbind_req;

	flags = 0;

	if (putmsg(fd, &ctl, NULL, flags) < 0)
		syserr("dlunbindreq:  putmsg");
}
#endif SVR4

#ifdef SVR4
dlokack(fd, ok_ack)
int	fd;
dl_ok_ack_t	*ok_ack;
{
	union	DL_primitives	*dlp;
	long	ctlbuf[MAXDLBUF];
	struct	strbuf	ctl;
	int	flags;

	ctl.maxlen = MAXDLBUF;
	ctl.len = 0;
	ctl.buf = (char *) ctlbuf;

	strgetmsg(fd, &ctl, NULL, &flags, "dlokack");

	dlp = (union DL_primitives *) ctl.buf;

	expecting(DL_OK_ACK, dlp, "dlokack");

	if (ctl.len < sizeof (dl_ok_ack_t))
		err("dlokack:  response ctl.len too short:  %d", ctl.len);

	if (flags != RS_HIPRI)
		err("dlokack:  DL_OK_ACK was not M_PCPROTO");

	if (ctl.len < sizeof (dl_ok_ack_t))
		err("dlokack:  short response ctl.len:  %d", ctl.len);

	if (ctl.len > sizeof (dl_ok_ack_t))
		send_message(0, VERBOSE,"dlokack:  ctl.len > sizeof (dl_ok_ack_t):  %d", ctl.len);

	if (ok_ack)
		*ok_ack = dlp->ok_ack;
	else
		printdlokack(dlp);
}
#endif SVR4

#ifdef SVR4
dlerrorack(fd, error_ack)
int	fd;
dl_error_ack_t	*error_ack;
{
	union	DL_primitives	*dlp;
	long	ctlbuf[MAXDLBUF];
	struct	strbuf	ctl;
	int	flags;

	ctl.maxlen = MAXDLBUF;
	ctl.len = 0;
	ctl.buf = (char *) ctlbuf;

	strgetmsg(fd, &ctl, NULL, &flags, "dlerrorack");

	dlp = (union DL_primitives *) ctl.buf;

	expecting(DL_ERROR_ACK, dlp, "dlerrorack");

	if (ctl.len < sizeof (dl_error_ack_t))
		err("dlerrorack:  response ctl.len too short:  %d", ctl.len);

	if (flags != RS_HIPRI)
		err("dlerrorack:  DL_OK_ACK was not M_PCPROTO");

	if (ctl.len < sizeof (dl_error_ack_t))
		err("dlerrorack:  short response ctl.len:  %d", ctl.len);

	if (ctl.len > sizeof (dl_error_ack_t))
		send_message(0, VERBOSE,"dlerrorack:  ctl.len > sizeof (dl_error_ack_t):  %d", ctl.len);

	if (error_ack)
		*error_ack = dlp->error_ack;
	else
		printdlerrorack(dlp);
}
#endif SVR4

#ifdef SVR4
dlbindack(fd, bind_ack)
int	fd;
dl_bind_ack_t	*bind_ack;
{
	union	DL_primitives	*dlp;
	long	ctlbuf[MAXDLBUF];
	struct	strbuf	ctl;
	int	flags;

	ctl.maxlen = MAXDLBUF;
	ctl.len = 0;
	ctl.buf = (char *) ctlbuf;

	strgetmsg(fd, &ctl, NULL, &flags, "dlbindack");

	dlp = (union DL_primitives *) ctl.buf;

	expecting(DL_BIND_ACK, dlp, "dlbindack");

	if (ctl.len < sizeof (dl_bind_ack_t))
		err("dlbindack:  response ctl.len too short:  %d", ctl.len);

	if (flags != RS_HIPRI)
		err("dlbindack:  DL_OK_ACK was not M_PCPROTO");

	if (ctl.len < sizeof (dl_bind_ack_t))
		err("dlbindack:  short response ctl.len:  %d", ctl.len);

	if (bind_ack)
		*bind_ack = dlp->bind_ack;
	else
		printdlbindack(dlp);
}
#endif SVR4

#ifdef SVR4
static int
sigalrm()
{
	(void) err("sigalrm:  TIMEOUT");
}
#endif SVR4

#ifdef SVR4
strgetmsg(fd, ctlp, datap, flagsp, caller)
int	fd;
struct	strbuf	*ctlp, *datap;
int	*flagsp;
char	*caller;
{
	int	rc;
	static	char	errmsg[80];

	/*
	 * Start timer.
	 */
	signal(SIGALRM, sigalrm);
	if (alarm(MAXWAIT) < 0) {
		sprintf(errmsg, "%s:  alarm", caller);
		syserr(errmsg);
	}

	/*
	 * Set flags argument and issue getmsg().
	 */
	*flagsp = 0;
	if ((rc = getmsg(fd, ctlp, datap, flagsp)) < 0) {
		sprintf(errmsg, "%s:  getmsg", caller);
		syserr(errmsg);
	}

	/*
	 * Stop timer.
	 */
	if (alarm(0) < 0) {
		sprintf(errmsg, "%s:  alarm", caller);
		syserr(errmsg);
	}

	/*
	 * Check for MOREDATA and/or MORECTL.
	 */
	if ((rc & (MORECTL | MOREDATA)) == (MORECTL | MOREDATA))
		send_message(0, VERBOSE,"%s:  MORECTL|MOREDATA", caller);
	if (rc & MORECTL)
		send_message(0, VERBOSE,"%s:  MORECTL", caller);
	if (rc & MOREDATA)
		send_message(0, VERBOSE,"%s:  MOREDATA", caller);

	/*
	 * Check for at least sizeof (long) control data portion.
	 */
	if (ctlp->len < sizeof (long))
		send_message(0, VERBOSE,"getmsg:  control portion length < sizeof (long):  %d", ctlp->len);
}
#endif SVR4

#ifdef SVR4
expecting(prim, dlp, caller)
u_long	prim;
union	DL_primitives	*dlp;
char	*caller;
{
	if (dlp->dl_primitive != prim) {
		send_message(0, VERBOSE,"%s:  expected %s got %s", caller, dlprim(prim),
			dlprim(dlp->dl_primitive));
		if (dlp->dl_primitive == DL_ERROR_ACK)
			dlerror(dlp->error_ack.dl_errno);
		else
			printdlprim(dlp);
		exit(1);
	}
}
#endif SVR4
