#ifndef lint
static	char sccsid[] = "@(#)get_sysinfo.c 1.4 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define	METHOD_NAME	GET_SYSINFO_MTHD

main()
{
	char buf[SYS_NMLN];	/* Buffer for sysinfo() return values */
	long serial;		/* Serial number for conversion to hex */

	adm_init();	/* give framework a hook */

	/*
	 * Retrieve all of the info available through sysinfo(), one command
	 * at a time.  If any fails we fail immediately, but none should fail.
	 */
	if (sysinfo(SI_SYSNAME, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(SYSNAME_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_HOSTNAME, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(HOSTNAME_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_RELEASE, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(RELEASE_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_VERSION, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(VERSION_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_MACHINE, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(MACHINE_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_ARCHITECTURE, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(ARCHITECTURE_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_HW_PROVIDER, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(HW_PROVIDER_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_HW_SERIAL, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	sscanf(buf, "%d", &serial);
	sprintf(buf, "%x", serial);
	adm_args_set(HW_SERIAL_PAR, ADM_STRING, strlen(buf), buf);

	if (sysinfo(SI_SRPC_DOMAIN, buf, sizeof(buf)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_set(DOMAIN_PAR, ADM_STRING, strlen(buf), buf);

	exit(ADM_SUCCESS);
}
