#ifndef lint
static  char sccsid[] = "@(#)get_net_if_ether_addr.c 1.7 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This method is just a reworked version of the rarp_open() routine from
 * in.rarpd.  Still needs upgrade to use the new dlpi phys addr req to
 * retrieve the info.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/fcntl.h>
#include <sys/ethernet.h>
#include <sys/dlpi.h>
#include <sys/stropts.h>
#include <netinet/in.h>
#include <stdio.h>
#include <ctype.h>
#include <signal.h>
#include <syslog.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define	METHOD_NAME	GET_NET_IF_ETHER_ADDR_MTHD
#define	BUFSIZE	2048
#define DEVDIR	"/dev"

extern char *ether_ntoa();

void getdevice();
int getunit();
void sigalarm();

char *alarmmsg;
char *net_if;		/* Interface name */

main()
{
	struct ether_addr *addr;		/* Interface ethernet address */
	char *addr_string;
	char device[MAXPATHLEN];
	int unit;
	u_short type = htons(ETHERTYPE_REVARP);
	register int fd;
	char	path[MAXPATHLEN];
	union DL_primitives *dlp;
	char	buf[BUFSIZE];
	struct	strbuf	ctl, data;
	int	flags;
	struct	dladdr	*dladdrp;
	Adm_arg *argp;

	adm_init();	/* give framework a hook */

	/*
	 * Get the interface name from the input arguments
	 */
	if (adm_args_geti(NETIF_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, NETIF_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		net_if = argp->valuep;

	getdevice(net_if, device);
	unit = getunit(net_if);
	(void) sprintf(path, "%s/%s", DEVDIR, device);

	/*
	 * Open the datalink provider.
	 */
	if ((fd = open(path, O_RDWR)) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "open", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/*
	 * Issue DL_INFO_REQ and check DL_INFO_ACK for sanity.
	 */
	dlp = (union DL_primitives*) buf;
	dlp->info_req.dl_primitive = DL_INFO_REQ;

	ctl.buf = (char *) dlp;
	ctl.len = DL_INFO_REQ_SIZE;

	if (putmsg(fd, &ctl, NULL, 0) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "putmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) signal(SIGALRM, sigalarm);

	alarmmsg = "INFO";
	(void) alarm(10);

	ctl.buf = (char *) dlp;
	ctl.len = 0;
	ctl.maxlen = BUFSIZE;
	flags = 0;
	if (getmsg(fd, &ctl, NULL, &flags) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "getmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) alarm(0);
	(void) signal(SIGALRM, SIG_DFL);

	/*
	 * Validate DL_INFO_ACK reply.
	 */
	if ((ctl.len < sizeof (ulong)) ||
	    (dlp->dl_primitive != DL_INFO_ACK) ||
	    (ctl.len < DL_INFO_ACK_SIZE) ||
	    (dlp->info_ack.dl_version != DL_VERSION_2) ||
	    (dlp->info_ack.dl_sap_length != -2) ||
	    ((dlp->info_ack.dl_service_mode & DL_CLDLS) == 0)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_DLPI_INFO),
		    METHOD_NAME, net_if);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	/*
	 * Issue DL_ATTACH_REQ.
	 */
	dlp = (union DL_primitives*) buf;
	dlp->attach_req.dl_primitive = DL_ATTACH_REQ;
	dlp->attach_req.dl_ppa = unit;

	ctl.buf = (char *) dlp;
	ctl.len = DL_ATTACH_REQ_SIZE;

	if (putmsg(fd, &ctl, NULL, 0) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "putmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) signal(SIGALRM, sigalarm);

	alarmmsg = "ATTACH";
	(void) alarm(10);

	ctl.buf = (char *) dlp;
	ctl.len = 0;
	ctl.maxlen = BUFSIZE;
	flags = 0;
	if (getmsg(fd, &ctl, NULL, &flags) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "getmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) alarm(0);
	(void) signal(SIGALRM, SIG_DFL);

	/*
	 * Validate DL_OK_ACK reply.
	 */
	if ((ctl.len < sizeof (ulong)) ||
	    (dlp->dl_primitive == DL_ERROR_ACK) ||
	    (dlp->dl_primitive != DL_OK_ACK) ||
	    (ctl.len < DL_OK_ACK_SIZE)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_DLPI_ATTACH),
		    METHOD_NAME, net_if);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	/*
	 * Issue DL_BIND_REQ.
	 */
	dlp = (union DL_primitives*) buf;
	dlp->bind_req.dl_primitive = DL_BIND_REQ;
	dlp->bind_req.dl_sap = type;
	dlp->bind_req.dl_max_conind = 0;
	dlp->bind_req.dl_service_mode = DL_CLDLS;
	dlp->bind_req.dl_conn_mgmt = 0;

	ctl.buf = (char*) dlp;
	ctl.len = DL_BIND_REQ_SIZE;

	if (putmsg(fd, &ctl, NULL, 0) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "putmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) signal(SIGALRM, sigalarm);

	alarmmsg = "BIND";
	(void) alarm(10);

	ctl.buf = (char*) dlp;
	ctl.len = 0;
	ctl.maxlen = BUFSIZE;
	flags = 0;
	if (getmsg(fd, &ctl, NULL, &flags) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "getmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) alarm(0);
	(void) signal(SIGALRM, SIG_DFL);

	/*
	 * Validate DL_BIND_ACK reply.
	 */
	if ((ctl.len < sizeof (ulong)) ||
	    (dlp->dl_primitive == DL_ERROR_ACK) ||
	    (dlp->dl_primitive != DL_BIND_ACK) ||
	    (ctl.len < DL_BIND_ACK_SIZE) ||
	    (dlp->bind_ack.dl_sap != type)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_DLPI_BIND),
		    METHOD_NAME, net_if);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	/*
	 * Issue DL_PHYS_ADDR_REQ to get our local ethernet address.
	 */
	dlp = (union DL_primitives*) buf;
	dlp->physaddr_req.dl_primitive = DL_PHYS_ADDR_REQ;
	dlp->physaddr_req.dl_addr_type = DL_CURR_PHYS_ADDR;

	ctl.buf = (char*) dlp;
	ctl.len = DL_PHYS_ADDR_REQ_SIZE;

	if (putmsg(fd, &ctl, NULL, 0) < 0){
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "putmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) signal(SIGALRM, sigalarm);

	alarmmsg = "DL_PHYS_ADDR_REQ";
	(void) alarm(10);

	ctl.buf = (char*) dlp;
	ctl.len = 0;
	ctl.maxlen = BUFSIZE;
	flags = 0;
	if (getmsg(fd, &ctl, NULL, &flags) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "getmsg", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	(void) alarm(0);
	(void) signal(SIGALRM, SIG_DFL);

	/*
	 * Validate DL_PHYS_ADDR_ACK reply.
	 */
	if ((ctl.len < sizeof (ulong)) ||
	    (dlp->dl_primitive == DL_ERROR_ACK) ||
	    (dlp->dl_primitive != DL_PHYS_ADDR_ACK) ||
	    (ctl.len < DL_PHYS_ADDR_ACK_SIZE) ||
	    (dlp->physaddr_ack.dl_addr_length != ETHERADDRL)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_DLPI_PHYS_ADDR_REQ),
		    METHOD_NAME, net_if);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	/*
	 * Save our ethernet address.
	 */
	addr = (struct ether_addr *) ((char *) dlp +
		dlp->physaddr_ack.dl_addr_offset);
	(void) close(fd);

	addr_string = ether_ntoa(addr);
	adm_args_set(ETHERADDR_PAR, ADM_STRING, 
	    strlen(addr_string), addr_string);
	exit(ADM_SUCCESS);
}

/*
 * Pick out leading alphabetic part of string 's'.
 */
void
getdevice(
	u_char	*s,
	u_char	*dev)
{
	while (isalpha(*s))
		*dev++ = *s++;
	*dev = '\0';
}

/*
 * Pick out trailing numeric part of string 's' and return int.
 */
int
getunit(char *s)
{
	char intbuf[128];
	char *p = intbuf;

	while (isalpha(*s))
		s++;
	while (isdigit(*s))
		*p++ = *s++;
	*p = '\0';
	return (atoi(intbuf));
}

void
sigalarm()
{
	extern char *alarmmsg, *net_if;

	adm_err_setf(ADM_NOCATS,
	    SYS_CODE_AND_MSG(SYS_ERR_DLPI_ACK_TIMEO),
	    METHOD_NAME, alarmmsg, net_if);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
}
