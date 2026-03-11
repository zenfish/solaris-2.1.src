/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)setup_network_access.c	1.4	92/06/09 SMI"

/*
 * setup_network_access
 *
 * This subroutine setups everything that a system needs to serve
 * remotely originated printer requests.
 *
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


int
setup_network_access(char *num_restart, char *method_name)
{
	int err;
	FILE *result_desc;
	char workbuf[PRT_MAXSTRLEN];
	char msgbuf[PRT_MAXSTRLEN];
	char universal_addr[PRT_UNIVERSAL_ADDR_SIZE+10];
	size_t amount;
	char *tmpstr;
	int tcp_portmon_found = FALSE;
	int listenBSD_found = FALSE;
	int listenS5_found = FALSE;
	int listen0_found = FALSE;


	/*
	 * First, check to see if the tcp port monitor
	 * is already configured and enabled:
	 */

	if ((result_desc = popen(PRT_SACADM_LIST, "r")) == NULL) {
		return (PRT_SAC_LIST_FAILED);
	}

	while (err = fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {
		if (strstr(msgbuf, PRT_TCP_PORTMON)) {
			tcp_portmon_found = TRUE;
			break;
		} else {
			continue;
		}
	}

	pclose(result_desc);

	/*
	 * If not, we need to create the tcp port monitor
	 * using the Service Access Facility:
	 */
	if (tcp_portmon_found == FALSE) {
		sprintf(workbuf, PRT_SAC_TCP_CREATE" -n %s", num_restart);
		err = do_system(workbuf, method_name);

		if (err != ADM_SUCCESS) {
			return (PRT_TCP_PM_CREATE_FAILED);
		}
	}

	/*
	 * Next, check to see which, if any, services are
	 * already registered with the tcp port monitor:
	 */

	if ((result_desc = popen(PRT_PMADM_LIST, "r")) == NULL) {
		return (PRT_PM_LIST_FAILED);
	}

	while (err = fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {
		if (strstr(msgbuf, PRT_LISTENBSD)) {
			listenBSD_found = TRUE;
			continue;
		}
		if (strstr(msgbuf, PRT_LISTENS5)) {
			listenS5_found = TRUE;
			continue;
		}
		if (strstr(msgbuf, PRT_LISTEN0)) {
			listen0_found = TRUE;
			continue;
		}
	}

	pclose(result_desc);

	/*
	 * If not, we need to create the various listener
	 * services under the tcp port monitor:
	 *
	 * Service for System 5:
	 */
	if (listenS5_found == FALSE) {
		sprintf(workbuf, PRT_PM_LS5, PRT_LP);
		err = do_system(workbuf, method_name);

		if (err != ADM_SUCCESS) {
			return (PRT_LS5_CREATE_FAILED);
		}
	}

	/*
	 * We now need to register the BSD listen service with
	 * the tcp port monitor.
	 *
	 * In order to do that, we need this system's "Universal"
	 * address. We can get that by doing "lpsystem -A"
	 *
	 */

	if ((result_desc = popen(PRT_LPSYSTEM_A, "r")) == NULL) {
		return (PRT_LPSYSTEM_FAILED);
	}

	fgets(universal_addr, PRT_UNIVERSAL_ADDR_SIZE, result_desc);

	pclose(result_desc);

	/*
	 * Next, the listen service for BSD:
	 */
	if (listenBSD_found == FALSE) {
		sprintf(workbuf, PRT_PM_LBSD, PRT_LPD, universal_addr);
		err = do_system(workbuf, method_name);

		if (err != ADM_SUCCESS) {
			return (PRT_LBSD_CREATE_FAILED);
		}
	}

	/*
	 * Next, we need to set up Service 0. In order to
	 * do that, we need to massage the universal address
	 * by replacing port 0203 with port 0ace
	 */

	if (listen0_found == FALSE) {
		tmpstr = strstr(universal_addr, PRT_LINEPRINTER_PORT_NUM);

		strncpy(msgbuf, universal_addr, 4);
		msgbuf[4] = '\0';
		strcat(msgbuf, PRT_SERVICE0_PORT_NUM);
		strcat(msgbuf, (tmpstr+4));

		sprintf(workbuf, PRT_PM_L0, PRT_SVC0, msgbuf);

		err = do_system(workbuf, method_name);

		if (err != ADM_SUCCESS) {
			return (PRT_L0_CREATE_FAILED);
		}
	}
	return (ADM_SUCCESS);
}
