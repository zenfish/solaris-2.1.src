#ifndef lint
static  char sccsid[] = "@(#)set_timezone.c 1.2 91/04/10 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <string.h>
#include <unistd.h>
#include <admin/adm_fw.h>
#include <sys/param.h>
#include "sys_param_names.h"
#include "cl_object_errs.h"
#include "db_entry.h"
#include "valid.h"
#include "cl_object_parms.h"
#include "cl_object_errs.h"
#include "cl_object_impl.h"

#define METHOD_NAME		OBJ_WHERE_AM_I_MTHD

#define	UFS_DB	"/etc/TIMEZONE"
#define TZ_VAR	"TZ"

main()
{
	char *class_name;
	Adm_arg *argp;
	int status;
	char buff[MAXPATHLEN];

	/*
	 * Get arguments, abort if missing
	 */
	if (adm_args_geti(OBJ_CLASS_NAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, OBJ_ERR_REQ_PAR, OBJ_ERR_REQ_PAR_TXT,
		    METHOD_NAME, TIMEZONE_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else {
		class_name = argp->valuep;
		if(adm_find_class(class_name, "", buff, MAXPATHLEN) !=
		    ADM_SUCCESS)	{ 
			adm_err_setf(ADM_NOCATS, OBJ_ERR_NO_CLASS, 
			    OBJ_ERR_NO_CLASS_TXT, METHOD_NAME, class_name);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	/*
	 * Return path to class directory
	 */
	adm_args_set(OBJ_PATH_NAME_PAR, ADM_STRING, strlen(buff), buff);
	adm_args_markr();

	exit(ADM_SUCCESS);
}
