#ifndef lint
static  char sccsid[] = "@(#)get_timezone.c 1.4 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <string.h>
#include <stdlib.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"

#define METHOD_NAME	GET_TIMEZONE_MTHD

#define	UFS_DB	"/etc/TIMEZONE"
#define TZ_VAR	"TZ"

main()
{
	char perm_tz[1024];
	char *curr_tz;
	int status;


	adm_init();	/* give framework a hook */

	if ((status = get_env_var(UFS_DB, TZ_VAR, perm_tz)) > 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    "get_env_var", strerror(status));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else if (status == -1)
		perm_tz[0] = '\0';

	if ((curr_tz = getenv(TZ_VAR)) == NULL)
		curr_tz = "";

	adm_args_set(CURR_TZ_PAR, ADM_STRING, strlen(curr_tz), curr_tz);
	adm_args_set(PERM_TZ_PAR, ADM_STRING, strlen(perm_tz), perm_tz);
	exit(ADM_SUCCESS);
}
