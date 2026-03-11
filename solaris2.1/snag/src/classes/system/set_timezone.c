/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)set_timezone.c	1.6	92/06/16 SMI"

#include <string.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/param.h>	/* for definition of MAXPATHLEN */
#include <tzfile.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"
#include "valid.h"

#define METHOD_NAME	SET_TIMEZONE_MTHD

#define	UFS_DB	"/etc/TIMEZONE"
#define TZ_VAR	"TZ"

main()
{
	char *timezone;
	Adm_arg *argp;
	int status;
	char path[MAXPATHLEN];

	adm_init();	/* give framework a hook */

	/*
	 * Get required arguments first, abort if any missing, then get
	 * the optional ones, giving them null values if not specified.
	 */
	if (adm_args_geti(TIMEZONE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, TIMEZONE_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else {
		timezone = argp->valuep;
		if ((strlen(timezone) == 0) || !valid_timezone(timezone)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_TIMEZONE),
			    METHOD_NAME, timezone);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if ((status = set_env_var(UFS_DB, TZ_VAR, timezone)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "set_env_var", strerror(status));
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}

	/*
	 * Now that setting of machine's timezone is complete, try
	 * to also create a symlink that some programs use when they
	 * can't find or don't understand the machine's TZ.
	 *
	 * Since this symlink is of secondary importance, just ignore
	 * errors if we fail to create it.  
	 */
	
	sprintf(path, "%s/%s", TZDIR, TZDEFAULT);
	unlink(path);	/* remove old link if any */
	mklink(timezone, path);

	exit(ADM_SUCCESS);
}
