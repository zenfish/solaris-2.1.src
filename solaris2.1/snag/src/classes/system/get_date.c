#ifndef lint
static  char sccsid[] = "@(#)get_date.c 1.4 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <time.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define METHOD_NAME	GET_DATE_MTHD

main()
{
	time_t clock_val;
	struct tm *tp;
	char *fmt="%C";
	char buf[100];
	int status;

	adm_init();	/* give framework a hook */

	(void) time(&clock_val);
	tp = localtime(&clock_val);
	strftime(buf, sizeof(buf), fmt, tp);
	adm_args_set(DATE_PAR, ADM_STRING, strlen(buf), buf);
	exit(ADM_SUCCESS);
}
