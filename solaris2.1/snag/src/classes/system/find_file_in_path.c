/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)find_file_in_path.c	1.5	92/05/27 SMI"

/* 
 * 	Name:		find_file_in_path.c
 *
 *	Input:  	PATH 
 *			file 
 *			curr_path
 *
 *	Output:		full_path 
 *
 *	Requires:	`file` must be a full pathname
 *
 *	Modifies:	none
 *
 *	Effects:	return one row for each location in the path which 
 *			contains an instance of 'file' which should be a 
 *			relative pathname
 *
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <errno.h>
#include <db_entry.h>
#include <cl_system_parms.h>
#include <cl_system_errs.h>
#include <admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	FIND_FILE_IN_PATH_MTHD

main()
{
	Adm_arg *arg_p;
	int num_col, status;
	Col_list *listp;
	Column *colp;
	char *cur_dir;
	char temp[(MAXPATHLEN + 1)];
	char *path;
	char *file;
	char *curr_path;
	struct stat stbuf;            
	
	adm_init();
	
	if (adm_args_geti(SYS_FILE_PAR, ADM_STRING, &arg_p) 
	    != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_FILE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	} else
		file = arg_p->valuep;

	if (adm_args_geti(SYS_PATH_PAR, ADM_STRING, &arg_p) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_PATH_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	} else
		path = arg_p->valuep;

	if (adm_args_geti(SYS_CURR_PATH_PAR, ADM_STRING, &arg_p) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_CURR_PATH_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	} else
		curr_path = arg_p->valuep;

	/*
	 * If the pathname is absolute, no need to go through the whole search,
	 * just stat on it and exit.
	 */
	if (*file == '/') {
		if (stat(file, &stbuf) == 0)
			adm_args_set(SYS_FULL_PATH_PAR, ADM_STRING,
				     strlen(file), file);
		exit(ADM_SUCCESS);
	}
	
	if (parse_db_buffer(path, ":", NULL, &listp) != 0) {
		for (colp = listp->start; colp != NULL; colp = colp->next) {
			cur_dir = colp->match_val;
			if (strlen(cur_dir) == 0)
				cur_dir = curr_path;
			sprintf(temp, "%s/%s", cur_dir, file);
			if ((status = stat(temp, &stbuf)) == 0) {
				adm_args_set(SYS_FULL_PATH_PAR, ADM_STRING,
					     strlen(temp), temp);
				adm_args_markr();
			}
		}
	}

	exit(ADM_SUCCESS);
}
