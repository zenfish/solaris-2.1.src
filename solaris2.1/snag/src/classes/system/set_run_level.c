/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)set_run_level.c	1.2	92/05/27 SMI"

/* 
 * 	Name:		set_run_level
 *
 *	Input:  	run_level
 *
 *	Output:		none
 *
 *	Requires:	none
 *
 *	Modifies:	none
 *
 *	Effects:	Changes system state to given run level
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define METHOD_NAME	SYS_SET_RUN_LEVEL_MTHD

main()
{
	Adm_arg *arg_p;
	char *run_level;
	char command[20];
	int cond;
	
	adm_init();

	if (adm_args_geti(SYS_RUN_LEVEL_PAR, ADM_STRING, &arg_p)!=ADM_SUCCESS)
	{
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "set_run_level", 
		    strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	run_level = arg_p->valuep;
	strcpy(command,"/sbin/init ");
	strcat(command,run_level);
	cond=system(command);
	exit(ADM_SUCCESS);
}

	



	




