/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_openwin_rev.c	1.4	92/05/27 SMI"

#include <stdio.h>
#include <stdlib.h>
#include <sys/param.h>
#include <errno.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include <admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	SYS_GET_OPENWIN_REV_MTHD
#define	OPENWINHOME_VAR	"OPENWINHOME"
#define	XNEWS_REL_LOC	"bin/xnews"

main()
{
	Adm_data *ohp, *ihp;
	Adm_error *ehp;
	Adm_arg *argp;
	char *owhome;
	char xnews[MAXPATHLEN];
	
	adm_init();
	
	if ((owhome = getenv(OPENWINHOME_VAR)) == NULL) {
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	sprintf(xnews, "%s/%s", owhome, XNEWS_REL_LOC);
	
	ihp = adm_args_newh();
	adm_args_puta(ihp, SYS_FILE_PAR, ADM_STRING, strlen(xnews), xnews);
	if (adm_perf_method(SYS_GET_COMMAND_REV_MTHD,
	    ihp, &ohp, &ehp, ADM_CLASS, SYS_CLASS, 
	    ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME,
			     SYS_GET_COMMAND_REV_MTHD, ehp->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	
	adm_args_geta(ohp, SYS_COMMAND_REV_PAR, ADM_STRING, &argp);
	adm_args_set(SYS_OPENWIN_REV_PAR, ADM_STRING, strlen(argp->valuep), 
	    argp->valuep);
	
	exit(ADM_SUCCESS);
}

	   
		



