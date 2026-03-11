#ifndef lint
static char     sccsid[] = "@(#)common.c 1.3 24 Apr 1992 Copyright 1985 Sun Micro";
#endif

/*
 * Common (shared) DLPI test routines.
 * Mostly pretty boring boilerplate sorta stuff.
 * These can be split into individual library routines later
 * but it's just convenient to keep them in a single file
 * while they're being developed.
 *
 * CURRENT DLPI VERSION:  1.2
 * Not supported:
 *   Connection Oriented stuff
 *   QOS stuff
 */

/*LINTLIBRARY*/

#include	<sys/types.h>
#include	<sys/stream.h>
#include	<sys/stropts.h>

#ifdef SVR4
#include	<sys/dlpi.h>
#endif SVR4

#include	<stdio.h>
#include	<string.h>
#include	<errno.h>

#ifdef SVR4
#include	<sys/ethernet.h>
#endif SVR4

#include	"dltest.h"

#include	<sdrtns.h>


#ifdef SVR4
#define		CASERET(s)	case s:  return (get_string(s))
#else
#define		CASERET(s)	case s:  return ("s")
#endif SVR4

char *
get_string(s)
long s;
{

    char string[30];

    sprintf(string, "%x", s);

    return(string);

}

/*
 * Print any DLPI msg in human readable format.
 */
#ifdef SVR4
printdlprim(dlp)
union	DL_primitives	*dlp;
{
	switch (dlp->dl_primitive) {
		case DL_INFO_REQ:
			printdlinforeq(dlp);
			break;

		case DL_INFO_ACK:
			printdlinfoack(dlp);
			break;

		case DL_ATTACH_REQ:
			printdlattachreq(dlp);
			break;

		case DL_OK_ACK:
			printdlokack(dlp);
			break;

		case DL_ERROR_ACK:
			printdlerrorack(dlp);
			break;

		case DL_DETACH_REQ:
			printdldetachreq(dlp);
			break;

		case DL_BIND_REQ:
			printdlbindreq(dlp);
			break;

		case DL_BIND_ACK:
			printdlbindack(dlp);
			break;

		case DL_UNBIND_REQ:
			printdlunbindreq(dlp);
			break;

		case DL_SUBS_BIND_REQ:
			printdlsubsbindreq(dlp);
			break;

		case DL_SUBS_BIND_ACK:
			printdlsubsbindack(dlp);
			break;

		case DL_UNITDATA_REQ:
			printdlunitdatareq(dlp);
			break;

		case DL_UNITDATA_IND:
			printdlunitdataind(dlp);
			break;

		case DL_UDERROR_IND:
			printdluderrorind(dlp);
			break;

		case DL_UDQOS_REQ:
			printdludqosreq(dlp);
			break;

		default:
			err("printdlprim:  unsupported primitive type 0x%x",
				dlp->dl_primitive);
			break;
	}
}
#endif SVR4

#ifdef SVR4
printdlinforeq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_INFO_REQ");
}
#endif SVR4

#ifdef SVR4
printdlinfoack(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_INFO_ACK:  max_sdu %d min_sdu %d addr_length %d mac_type %s current_state %s sap_len %d service_mode %s qos_length %d qos_offset %d qos_range_length %d qos_range_offset %d provider_style %s addr_offset %d [addr %s]",
		dlp->info_ack.dl_max_sdu,
		dlp->info_ack.dl_min_sdu,
		dlp->info_ack.dl_addr_length,
		dlmactype(dlp->info_ack.dl_mac_type),
		dlstate(dlp->info_ack.dl_current_state),
		dlp->info_ack.dl_sap_length,
		dlservicemode(dlp->info_ack.dl_service_mode),
		dlp->info_ack.dl_qos_length,
		dlp->info_ack.dl_qos_offset,
		dlp->info_ack.dl_qos_range_length,
		dlp->info_ack.dl_qos_range_offset,
		dlstyle(dlp->info_ack.dl_provider_style),
		dlp->info_ack.dl_addr_offset,
		addrtostring((char *) OFFADDR(dlp, dlp->info_ack.dl_addr_offset),
			dlp->info_ack.dl_addr_length));
}
#endif SVR4

#ifdef SVR4
printdlattachreq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_ATTACH_REQ:  ppa %d",
		dlp->attach_req.dl_ppa);
}
#endif SVR4

#ifdef SVR4
printdlokack(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_OK_ACK:  correct_primitive %s ",
		dlprim(dlp->ok_ack.dl_correct_primitive));
}
#endif SVR4

#ifdef SVR4
printdlerrorack(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_ERROR_ACK:  error_primitive %s errno %s unix_errno %d",
		dlprim(dlp->error_ack.dl_error_primitive),
		dlerrno(dlp->error_ack.dl_errno),
		dlp->error_ack.dl_unix_errno);
}
#endif SVR4

#ifdef SVR4
printdldetachreq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_DETACH_REQ");
}
#endif SVR4

#ifdef SVR4
printdlbindreq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_BIND_REQ:  sap %d max_conind %d service_mode %s conn_mgmt %d",
		dlp->bind_req.dl_sap,
		dlp->bind_req.dl_max_conind,
		dlservicemode(dlp->bind_req.dl_service_mode),
		dlp->bind_req.dl_conn_mgmt);
}
#endif SVR4

#ifdef SVR4
printdlbindack(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_BIND_ACK:  sap %d addr_length %d addr_offset %d max_conind %d [addr %s] ",
		dlp->bind_ack.dl_sap,
		dlp->bind_ack.dl_addr_length,
		dlp->bind_ack.dl_addr_offset,
		dlp->bind_ack.dl_max_conind,
		addrtostring((char *) OFFADDR(dlp, dlp->bind_ack.dl_addr_offset),
			dlp->bind_ack.dl_addr_length));
}
#endif SVR4

#ifdef SVR4
printdlunbindreq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_UNBIND_REQ ");
}
#endif SVR4

#ifdef SVR4
printdlsubsbindreq(dlp)
union	DL_primitives	*dlp;
{
	u_long	sap;

	memcpy(&sap, OFFADDR(dlp, dlp->subs_bind_req.dl_subs_sap_offset), sizeof (u_long));

	send_message(0, DEBUG, "DL_SUBS_BIND_REQ:  subs_sap_offset %d sub_sap_len %d [sap %d] ",
		dlp->subs_bind_req.dl_subs_sap_offset,
		dlp->subs_bind_req.dl_subs_sap_length,
		sap);
}
#endif SVR4

#ifdef SVR4
printdlsubsbindack(dlp)
union	DL_primitives	*dlp;
{
	u_long	sap;

	memcpy(&sap, OFFADDR(dlp, dlp->subs_bind_ack.dl_subs_sap_offset), sizeof (u_long));

	send_message(0, DEBUG, "DL_SUBS_BIND_ACK:  subs_sap_offset %d sub_sap_len %d [sap %d] ",
		dlp->subs_bind_ack.dl_subs_sap_offset,
		dlp->subs_bind_ack.dl_subs_sap_length,
		sap);
}
#endif SVR4

#ifdef SVR4
printdlunitdatareq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_UNITDATA_REQ:  dest_addr_length %d dest_addr_offset %d [addr %s] ",
		dlp->unitdata_req.dl_dest_addr_length,
		dlp->unitdata_req.dl_dest_addr_offset,
		addrtostring((char *) OFFADDR(dlp, dlp->unitdata_req.dl_dest_addr_offset),
			dlp->unitdata_req.dl_dest_addr_length));
}
#endif SVR4

#ifdef SVR4
printdlunitdataind(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_UNITDATA_IND:  dest_addr_length %d dest_addr_offset %d [destaddr %s] src_addr_length %d src_addr_offset %d [srcaddr %s] ",
		dlp->unitdata_ind.dl_dest_addr_length,
		dlp->unitdata_ind.dl_dest_addr_offset,
		addrtostring((char *) OFFADDR(dlp, dlp->unitdata_ind.dl_dest_addr_offset),
			dlp->unitdata_ind.dl_dest_addr_length),
		dlp->unitdata_ind.dl_src_addr_length,
		dlp->unitdata_ind.dl_src_addr_offset,
		addrtostring((char *) OFFADDR(dlp, dlp->unitdata_ind.dl_src_addr_offset),
			dlp->unitdata_ind.dl_src_addr_length));
}
#endif SVR4

#ifdef SVR4
printdluderrorind(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_UDERROR_IND:  dest_addr_length %d dest_addr_offset %d [destaddr %s] errno %s ",
		dlp->uderror_ind.dl_dest_addr_length,
		dlp->uderror_ind.dl_dest_addr_offset,
		addrtostring((char *) OFFADDR(dlp, dlp->uderror_ind.dl_dest_addr_offset),
			dlp->uderror_ind.dl_dest_addr_length),
		dlerrno(dlp->uderror_ind.dl_errno));
}
#endif SVR4

#ifdef SVR4
printdludqosreq(dlp)
union	DL_primitives	*dlp;
{
	send_message(0, DEBUG, "DL_UDQOS_REQ:  qos_length %d qos_offset %d ",
		dlp->udqos_req.dl_qos_length,
		dlp->udqos_req.dl_qos_offset);
}
#endif SVR4

/*
 * Return string.
 */
#ifdef SVR4
char*
addrtostring(addr, length)
u_char	*addr;
u_long	length;
{
	static	char	addrbuf[1024];
	int	i;
	char	*p;

	p = addrbuf;
	for (i = 0; i < length; i++) {
		sprintf(p, "%x:", addr[i] & 0xff);
		p = p + strlen(p);
	}
	if (length)
		*(--p) = '\0';

	return (addrbuf);
}
#endif SVR4

/*
 * Return length
 */
#ifdef SVR4
stringtoaddr(sp, addr)
char	*sp;
char	*addr;
{
	int	n = 0;
	char	*p;
	int	len;
	int	val;

	p = sp;
	while (p = strtok(p, ":")) {
		if (sscanf(p, "%x", &val) != 1)
			err("stringtoaddr:  invalid input string:  %s", sp);
		if (val > 0xff)
			err("stringtoaddr:  invalid input string:  %s", sp);
		*addr++ = val;
		n++;
		p = NULL;
	}
	
	return (n);
}
#endif SVR4


#ifdef SVR4
static char
hexnibble(c)
char	c;
{
	static	char	hextab[] = {
		'0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
		'a', 'b', 'c', 'd', 'e', 'f'
	};

	return (hextab[c & 0x0f]);
}
#endif SVR4

#ifdef SVR4
char*
dlprim(prim)
u_long	prim;
{
	static	char	primbuf[80];

	switch (prim) {
		CASERET(DL_INFO_REQ);
		CASERET(DL_INFO_ACK);
		CASERET(DL_ATTACH_REQ);
		CASERET(DL_DETACH_REQ);
		CASERET(DL_BIND_REQ);
		CASERET(DL_BIND_ACK);
		CASERET(DL_UNBIND_REQ);
		CASERET(DL_OK_ACK);
		CASERET(DL_ERROR_ACK);
		CASERET(DL_SUBS_BIND_REQ);
		CASERET(DL_SUBS_BIND_ACK);
		CASERET(DL_UNITDATA_REQ);
		CASERET(DL_UNITDATA_IND);
		CASERET(DL_UDERROR_IND);
		CASERET(DL_UDQOS_REQ);
		CASERET(DL_CONNECT_REQ);
		CASERET(DL_CONNECT_IND);
		CASERET(DL_CONNECT_RES);
		CASERET(DL_CONNECT_CON);
		CASERET(DL_TOKEN_REQ);
		CASERET(DL_TOKEN_ACK);
		CASERET(DL_DISCONNECT_REQ);
		CASERET(DL_DISCONNECT_IND);
		CASERET(DL_RESET_REQ);
		CASERET(DL_RESET_IND);
		CASERET(DL_RESET_RES);
		CASERET(DL_RESET_CON);
		default:
			(void) sprintf(primbuf, "unknown primitive 0x%x", prim);
			return (primbuf);
	}
}
#endif SVR4


#ifdef SVR4
char*
dlstate(state)
u_long	state;
{
	static	char	statebuf[80];

	switch (state) {
		CASERET(DL_UNATTACHED);
		CASERET(DL_ATTACH_PENDING);
		CASERET(DL_DETACH_PENDING);
		CASERET(DL_UNBOUND);
		CASERET(DL_BIND_PENDING);
		CASERET(DL_UNBIND_PENDING);
		CASERET(DL_IDLE);
		CASERET(DL_UDQOS_PENDING);
		CASERET(DL_OUTCON_PENDING);
		CASERET(DL_INCON_PENDING);
		CASERET(DL_CONN_RES_PENDING);
		CASERET(DL_DATAXFER);
		CASERET(DL_USER_RESET_PENDING);
		CASERET(DL_PROV_RESET_PENDING);
		CASERET(DL_RESET_RES_PENDING);
		CASERET(DL_DISCON8_PENDING);
		CASERET(DL_DISCON9_PENDING);
		CASERET(DL_DISCON11_PENDING);
		CASERET(DL_DISCON12_PENDING);
		CASERET(DL_DISCON13_PENDING);
		CASERET(DL_SUBS_BIND_PND);
		default:
			(void) sprintf(statebuf, "unknown state 0x%x", state);
			return (statebuf);
	}
}
#endif SVR4

#ifdef SVR4
char*
dlerrno(errno)
u_long	errno;
{
	static	char	errnobuf[80];

	switch (errno) {
		CASERET(DL_ACCESS);
		CASERET(DL_BADADDR);
		CASERET(DL_BADCORR);
		CASERET(DL_BADDATA);
		CASERET(DL_BADPPA);
		CASERET(DL_BADPRIM);
		CASERET(DL_BADQOSPARAM);
		CASERET(DL_BADQOSTYPE);
		CASERET(DL_BADSAP);
		CASERET(DL_BADTOKEN);
		CASERET(DL_BOUND);
		CASERET(DL_INITFAILED);
		CASERET(DL_NOADDR);
		CASERET(DL_NOTINIT);
		CASERET(DL_OUTSTATE);
		CASERET(DL_SYSERR);
		CASERET(DL_UNSUPPORTED);
		CASERET(DL_UNDELIVERABLE);
		CASERET(DL_NOTSUPPORTED);
		default:
			(void) sprintf(errnobuf, "unknown error return code 0x%x", errno);
			return (errnobuf);
	}
}
#endif SVR4

#ifdef SVR4
char*
dlservicemode(servicemode)
u_long	servicemode;
{
	static	char	servicemodebuf[80];

	switch (servicemode) {
		CASERET(DL_CODLS);
		CASERET(DL_CLDLS);
		CASERET(DL_CODLS|DL_CLDLS);
		default:
			(void) sprintf(servicemodebuf,
				"unknown provider service mode 0x%x", servicemode);
			return (servicemodebuf);
	}
}
#endif SVR4

#ifdef SVR4
char*
dlstyle(style)
long	style;
{
	static	char	stylebuf[80];

	switch (style) {
		CASERET(DL_STYLE1);
		CASERET(DL_STYLE2);
		default:
			(void) sprintf(stylebuf, "unknown provider style 0x%x", style);
			return (stylebuf);
	}
}
#endif SVR4

#ifdef SVR4
char*
dlmactype(media)
u_long	media;
{
	static	char	mediabuf[80];

	switch (media) {
		CASERET(DL_CSMACD);
		CASERET(DL_TPB);
		CASERET(DL_TPR);
		CASERET(DL_METRO);
		CASERET(DL_ETHER);
		CASERET(DL_HDLC);
		CASERET(DL_CHAR);
		CASERET(DL_CTCA);
		default:
			(void) sprintf(mediabuf, "unknown media type 0x%x", media);
			return (mediabuf);
	}
}
#endif SVR4

#ifdef SVR4
dlerror(dlerrno)
int	dlerrno;
{
	switch (dlerrno) {
		case DL_ACCESS:
			warn("improper permissions for request");
			break;

		case DL_BADADDR:
			warn("DLSAP address in improper format or invalid");
			break;

		case DL_BADCORR:
			warn("sequence number not from outstanding DL_CONN_IND");
			break;

		case DL_BADDATA:
			warn("user data exceeded provider limit");
			break;

		case DL_BADPPA:
			warn("specified PPA was invalid");
			break;

		case DL_BADPRIM:
			warn("primitive received is not known by DLS provider");
			break;

		case DL_BADQOSPARAM:
			warn("QOS parameters contained invalid values");
			break;

		case DL_BADQOSTYPE:
			warn("QOS structure type is unknown or unsupported");
			break;

		case DL_BADSAP:
			warn("bad LSAP selector");
			break;

		case DL_BADTOKEN:
			warn("token used not associated with an active stream");
			break;

		case DL_BOUND:
			warn("attempted second bind with dl_max_conind or dl_conn_mgmt > 0 on same DLSAP or PPA");
			break;

		case DL_INITFAILED:
			warn("physical link initialization failed");
			break;

		case DL_NOADDR:
			warn("provider couldn't allocate alternate address");
			break;

		case DL_NOTINIT:
			warn("physical link not initialized");
			break;

		case DL_OUTSTATE:
			warn("primitive issued in improper state");
			break;

		case DL_SYSERR:
			warn("UNIX system error occurred");
			break;

		case DL_UNSUPPORTED:
			warn("requested service not supplied by provider");
			break;

		case DL_UNDELIVERABLE:
			warn("previous data unit could not be delivered");
			break;

		case DL_NOTSUPPORTED:
			warn("primitive is known but not supported by DLS provider");
			break;

		default:
			warn("unknown dlerrno %d", dlerrno);
			break;
	}
}
#endif SVR4

/*VARARGS1*/
#ifdef SVR4
err(fmt, a1, a2, a3, a4)
char	*fmt;
char	*a1, *a2, *a3, *a4;
{
	send_message(-2, ERROR, fmt, a1, a2, a3, a4);
}
#endif SVR4

/*VARARGS1*/
#ifdef SVR4
warn(fmt, a1, a2, a3, a4)
char	*fmt;
char	*a1, *a2, *a3, *a4;
{
	send_message(0, WARNING, fmt, a1, a2, a3, a4);
}
#endif SVR4

#ifdef SVR4
void
syserr(s)
char	*s;
{
	send_message(-2, ERROR, "%s (%s)", s, errmsg(errno));	
}
#endif SVR4

/*
	This function was provided by the drivers group.  We are using
	our own strioctl() which works for both 4.x and SVR4 


strioctl(fd, cmd, timout, len, dp)
int	fd;
int	cmd;
int	timout;
int	len;
char	*dp;
{
	struct	strioctl	sioc;
	int	rc;

	sioc.ic_cmd = cmd;
	sioc.ic_timout = INFTIM;
	sioc.ic_len = len;
	sioc.ic_dp = dp;
	rc = ioctl(fd, I_STR, &sioc);

	if (rc < 0)
		return (rc);
	else
		return (sioc.ic_len);
}
*/
