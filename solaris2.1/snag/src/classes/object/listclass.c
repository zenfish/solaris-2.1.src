
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <unistd.h>
#include <errno.h>

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <sys/param.h>

#include <admin/adm_fw.h>

#include "cl_object_parms.h"
#include "cl_object_errs.h"
#include "cl_object_impl.h"

#define METHOD_NAME OBJ_ADMINTOOL_UI_MTHD

#define DEBUG_LEVEL 0

extern int errno;

/*
 * This method lists the classes in the class directory that
 * are considered "visible"
 * Current definition of "visible" is the existance of .icon
 * file in the class.
 *
 * The method imports adm_find_object_class from the library
 *
 * J. Parker	Nov 21, 1990 	Based on MLautman's add entry
 *		Nov 26: 	changed to formated output for BobY
 *		May 1, 1991	removed path, used new calls
 */


/* 
 * filter_class_name() decides which files to display
 * For now, it just tests to see if the first char is a '.'
 */

static int
filter_class_name(char *s, char *path)
{
	struct stat stat_buf;
	char file_name[MAXPATHLEN];
	int err;
	
	if ((s == (char *) NULL) || (*s == '.')) 
		return (1);

	strcpy(file_name, path);
	adm_build_path(file_name, s);
	
	if (stat(file_name, &stat_buf) == -1) {
		adm_err_setf(ADM_NOCATS, OBJ_ERR_IN_LIB_2,
		    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME,
		    "stat", file_name, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	} else {
		if (!S_ISDIR(stat_buf.st_mode))
			return (1);
		else 
			return (adm_search_dir(file_name, MAXPATHLEN, OM_ICON));
	}
}

/*
 * list_classes() steps through the directory and prints candidates
 */

static int
list_classes (char *path)
{
	/* Step through the directory, looking at each file 	*/
	/* if it passes muster, print it			*/

	DIR *dir_d_p;		/* Pointer to directory descriptor */		
 	struct dirent *dir_e_p;	/* Pointer to directory entry 	*/
	
	errno = 0;

	if ((dir_d_p = opendir(path)) == NULL)	{
		adm_err_setf(ADM_NOCATS, OBJ_ERR_IN_LIB_2,
		    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME,
		    "opendir", path, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}
	
	while((dir_e_p = readdir(dir_d_p)) != NULL) {
		if (!filter_class_name(dir_e_p->d_name, path)) { 
			(void) adm_args_set("class_name", ADM_STRING, 
				strlen(dir_e_p->d_name), dir_e_p->d_name);
			adm_args_markr();
		}
	}

	if (closedir(dir_d_p) == -1)	{
		adm_err_setf(ADM_NOCATS, OBJ_ERR_IN_LIB_2,
		    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME,
		    "closedir", path, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}

	return(ADM_SUCCESS);
}

main(u_int argc, char *argv[])
{
	/* wrap this around the procedure above? Keep as is? */
	char h_name[MAXPATHLEN];	/* Holds path name to hierarchy */
	
	int result;

	if (adm_find_object_class(h_name, MAXPATHLEN) == ADM_SUCCESS) {
		list_classes(h_name);
		exit (ADM_SUCCESS);
	}
	else {				/* Well, this isn't a library */
		adm_err_setf(ADM_NOCATS, OBJ_ERR_IN_LIB_2,
		    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME,
		    "find_object_class", h_name, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}
}
