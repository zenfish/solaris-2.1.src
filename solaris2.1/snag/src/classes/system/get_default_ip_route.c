#ifndef lint
static  char sccsid[] = "@(#)get_default_ip_route.c 1.6 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * Method to retrieve the default IP route from both the current routing
 * table and the system config file.  Kernel portion borrowed from netstat,
 * will need to be updated when new IP is ready.
 */

#include <sys/types.h>
#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/stream.h>
#include <net/route.h>
#include <nlist.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"

#define METHOD_NAME	GET_DEFAULT_IP_ROUTE_MTHD

#define UFS_DB	"/etc/defaultrouter"

int readmem(const long, const char *, const int);

struct nlist nl[] = {
	{"rthashsize"},
	{"rtnet"},
	{""}
};

int fd;

main()
{
	char route[MAXHOSTNAMELEN + 1];
	int status;
	mblk_t **routehash;
	struct rtentry rt;
	mblk_t mb, *m;
	int i;
	int hashsize;
	int found_default = 0;
	struct sockaddr_in *sinp;
	char *sp;
	struct hostent *hp;

	adm_init();	/* give framework a hook */

	if ((fd = open("/dev/kmem", 0)) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "open", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else if (nlist("/unix", nl) < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "nlist", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	} else if (readmem(nl[0].n_value, (char *)&hashsize, sizeof(hashsize))
	    != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "readmem", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	routehash = (mblk_t **) malloc(hashsize * sizeof(mblk_t *));
	if (readmem(nl[1].n_value, (char *)routehash, 
	    (hashsize * sizeof(mblk_t *))) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "readmem", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		(void) close(fd);
		exit(ADM_FAILURE);
	}

	for (i = 0; ((i < hashsize) && !found_default); ++i) {
		if (routehash[i] == NULL)
			continue;
		for (m = routehash[i]; m != NULL; m = mb.b_cont) {
			if ((readmem((int)m, (char *)&mb, sizeof(mb)) != 0) ||
			    (readmem((int)mb.b_rptr, (char *)&rt, sizeof(rt)) 
			    != 0)) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
				    METHOD_NAME,
				    "readmem", strerror(errno));
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				(void) close(fd);
				exit(ADM_FAILURE);
			}

			sinp = (struct sockaddr_in *) &rt.rt_dst;
			if (sinp->sin_addr.s_addr == 0) {
				found_default = 1;
				break;
			}
		}
	}

	(void) close(fd);

	if ((status = read_db(UFS_DB, route, sizeof(route))) == 0) {
		adm_args_set(PERM_ROUTE_PAR, ADM_STRING, strlen(route), route);
		status = ADM_SUCCESS;
	} else if (status != ENOENT) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "read_db", strerror(status));
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else
		status = ADM_FAILURE;

	if (found_default) {
		sinp = (struct sockaddr_in *) &rt.rt_gateway;
		if ((hp = gethostbyaddr((char *)&sinp->sin_addr, sizeof(struct in_addr),
		    AF_INET)) != NULL)
			adm_args_set(CURR_ROUTE_PAR, ADM_STRING, 
			    strlen(hp->h_name), hp->h_name);
		else
			adm_args_set(CURR_ROUTE_PAR, ADM_STRING,
			    strlen((sp = inet_ntoa(sinp->sin_addr))), sp);
		status = ADM_SUCCESS;
	}

	exit(status);
}

int
readmem(const long addr, const char *buffer, const int buffsize)
{

	if (lseek(fd, addr, SEEK_SET) == -1)
		return (-1);
	else if (read(fd, buffer, buffsize) != buffsize)
		return (-1);
	else
		return (0);
}
