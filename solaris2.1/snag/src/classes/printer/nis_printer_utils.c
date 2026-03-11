/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)nis_printer_utils.c	1.2	92/06/09 SMI"

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <rpcsvc/nis.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


int
do_nis_register(char *domainname,
		char *printername,
		char *printerhost,
		char *description,
		char *methodname)
{
	int err;

	err = addentry(domainname, printername, printerhost, description);
	if (err != PRT_SUCCESS) {
		if (err == NIS_NOTFOUND) {
			err = add_printer_table(domainname);
			if (err != PRT_SUCCESS) {
				if (err == PRT_NO_MEMORY) {
					adm_err_setf(ADM_NOCATS,
					    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
					    methodname,
					    PRT_NIS_TABLE_NAME);
				} else {
					adm_err_setf(ADM_NOCATS,
					    PRT_CODE_AND_MSG(PRT_ERR_NIS_TABLE_CREATE_FAILED),
					    methodname,
					    domainname,
					    nis_sperrno(err));
				}
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				return (ADM_FAILURE);
			}
			err = addentry(domainname, printername,
				printerhost, description);
			if (err != PRT_SUCCESS) {
				if (err == PRT_NO_MEMORY) {
					adm_err_setf(ADM_NOCATS,
					    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
					    methodname,
					    PRT_NIS_TABLE_NAME);
				} else {
					adm_err_setf(ADM_NOCATS,
					    PRT_CODE_AND_MSG(PRT_ERR_ADD_NIS_ENTRY_FAILED),
					    methodname,
					    printername,
					    domainname,
					    nis_sperrno(err));
				}
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				return (ADM_FAILURE);
			}
		} else {
			if (err == PRT_NO_MEMORY) {
				adm_err_setf(ADM_NOCATS,
				    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
				    methodname,
				    PRT_NIS_TABLE_NAME);
			} else {
				adm_err_setf(ADM_NOCATS,
				    PRT_CODE_AND_MSG(PRT_ERR_ADD_NIS_ENTRY_FAILED),
				    methodname,
				    printername,
				    domainname,
				    nis_sperrno(err));
			}
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			return (ADM_FAILURE);
		}
	}
}

