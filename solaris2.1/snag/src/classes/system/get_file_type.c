/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_file_type.c	1.6	92/05/27 SMI"

/* 
 * 	Name:		get_file_type.c
 *
 *	Input:  	file 
 *
 *	Output:		file_type
 *
 *	Requires:	`file` must be a full pathname
 *
 *	Modifies:	none
 *
 *	Effects:	file_type as determined by `file` will be returned
 *
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <errno.h>
#include <fcntl.h>
#include <cl_system_parms.h>
#include <cl_system_errs.h>
#include <admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	SYS_GET_FILE_TYPE_MTHD

main()
{
	Adm_arg *arg_p;
	char *path; 
	char file_name[MAXPATHLEN];
	char file_type[1024], buff[1024];
	char temp[(MAXPATHLEN + 10)];
	int fd;
	FILE *fp;
	char *cp;
	
	adm_init();
	
	if (adm_args_geti(SYS_FILE_PAR, ADM_STRING, &arg_p) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_FILE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	path = arg_p->valuep;
	/*
	 * Make sure file is readable first, helps catch most common problem.
	 */
	if ((fd = open(path, O_RDONLY)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "open",
			     strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		close(fd);
		
	temp[0]='\0';
	sprintf(temp,"file %s",path);

	if ((fp = popen(temp,"r")) == NULL ) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILE_TYPE),
		    METHOD_NAME, path);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}

	file_type[0] = '\0';
	while (fgets(buff, sizeof(buff), fp) != NULL) {
	        buff[strlen(buff) - 1] = ' ';
		cp = strncmp(buff, path, strlen(path)) ? 
		    buff : (buff + strlen(path) + 2);
		while (isspace(*cp))
		        ++cp;
		strcat(file_type, cp);
	}

	adm_args_set(SYS_FILE_TYPE_PAR, ADM_STRING, strlen(file_type),
		     file_type);

	exit(ADM_SUCCESS);
}
