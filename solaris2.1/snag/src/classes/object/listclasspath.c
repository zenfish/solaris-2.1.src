/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)listclasspath.c	1.7	92/07/17 SMI"

/*
 * listclasspath.c
 *
 * This method lists the classes that have display methods 
 * and the paths to those methods.
 *
 * This method takes no inputs, and returns formatted data as these parameters:
 *	"class_name"  the name of a class that has a display method
 *	"class_path"  the path to the directory for that class
 * Any number of rows of these pairs may be returned.
 *
 * The method imports adm_find_object_class from the library
 *
 * J. Parker	Nov 21, 1990 Based on MLautman's add entry
 *		Nov 26: changed to formated output for BobY
 *		May 3, 91: Changed to use new calls
 * P. Sawyer	Oct 30, 91: This module is now an official part of the SNAG
 *		deliverables. Search looks for 'admintool.display' file rather
 *		than a '.icon' file.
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

#define DEBUG_LEVEL 0
#define	METHOD_NAME	OBJ_LISTCLASSPATH_MTHD

extern int errno;
extern char *adm_build_path();
extern int adm_err_set();


/* =================================================================== */

/* 
 * filter_class_name() decides whether to accept a given class
 * Inputs are a file name (s) and a path specification (path) to that file,
 * and a file to look for (target).  We are looking for directories 
 * which contain the target file.  We filter out all other files.
 * The function returns true (1) for any of these conditions:
 *	the file name is null
 *	the file name begins with "."
 *	the file name is "object" (we already know about ourself)
 *		XXX This could change if we rename object/admintool.display
 *	the specified file does not exist or cannot be opened
 *	the specified file is not a directory
 *	the specified file is a directory, but the directory does not 
 *		contain a file named <target>
 */

static int
filter_class_name (
	char *s,
	char *path,
	char *target)
{
	struct stat	stat_buf;
	char		file_name[MAXPATHLEN];
	int		found_display_method;

	if ((s == (char *) NULL) || (*s == '.') || strcmp(s, "object") == 0)
		return (1);
	
	strcpy (file_name, path);
	adm_build_path (file_name, s);
	
	if (stat (file_name, &stat_buf) != 0)
		return (1);

	if (!S_ISDIR(stat_buf.st_mode))
		return (1);

	found_display_method = 
		!stat (adm_build_path (file_name, target), &stat_buf);

	return (!found_display_method);
}


/* =================================================================== */


/*
 * list_class_and_paths() steps through a specified directory and returns
 * a list of classes that have display methods.
 * Input is a path to the directory to be searched. We are looking for
 * subdirectories in this directory that in turn contain display methods.
 * We use function filter_class_name to discard files in 'path' that are
 * not interesting. 
 */

static int
list_class_and_paths (
	char *top_dir_path)
{
	DIR		*dir_d_p;	/* Pointer to directory descriptor */
	struct dirent	*dir_e_p;	/* Pointer to directory entry 	*/
	int		err;		/* Error condition */
	int		count;		/* counts the number of classes seen */
	int		i;		/* local working variable */
	char		buf[MAXPATHLEN];
	char		*target;	/* Which file do we want? */
	Adm_arg		*argp;	
	errno = 0;
	dir_d_p = opendir(top_dir_path);
	if (dir_d_p == NULL)	{
		adm_err_setf (ADM_NOCATS, OBJ_ERR_IN_LIB_2,
		    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME,
		    "opendir", top_dir_path, strerror(errno));
		exit (ADM_FAILURE);
	}

	errno = 0;
	count = 0;


	adm_init();

	/* We get the target we are looking for */
	if (adm_args_geti(OBJ_DISPLAY_TYPE_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		target = argp->valuep;
	} else {
		/* XXX This is a kludge to allow interoperation */	
		/* XXX Might otherwise be an error condition */
		target = DISP_METH_NAME;
	}

	while ((dir_e_p = readdir(dir_d_p)) != NULL) {
		if (!filter_class_name (dir_e_p->d_name, top_dir_path, target))
		{
			/* We found a good one, so return it */
			(void) adm_args_set (OBJ_CLASS_NAME_PAR, ADM_STRING, 
				strlen(dir_e_p->d_name), dir_e_p->d_name);

			strcpy(buf, dir_e_p->d_name);
			i = strlen(buf) - 1;	/* index of last non-null char */
			while ((i >= 0) && (isdigit(buf[i]) || ispunct(buf[i]))) {
				buf[i--] = '\0';
			};
			(void) adm_args_set (OBJ_CLASS_GENERIC_NAME_PAR,
			    ADM_STRING, strlen(buf), buf);
			
			strcpy(buf, top_dir_path);
			adm_build_path (buf, dir_e_p->d_name);

			(void) adm_args_set(OBJ_CLASS_PATH_PAR, ADM_STRING, 
			    strlen(buf), buf); 

			adm_args_markr();

			count++;
		}
	}

	err = closedir (dir_d_p);
	if (err != 0)	{
		adm_err_setf (ADM_NOCATS, OBJ_ERR_IN_LIB_2,
		    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME, "closedir", 
	    	    top_dir_path, strerror (errno));
		exit (ADM_FAILURE);
	}

	return (ADM_SUCCESS);
}


/* =================================================================== */


main (
	u_int argc,
	char *argv[])
{
	char	obj_class[MAXPATHLEN];	/* Holds path name to hierarchy */
	int	result;

	/*
 	* Find the directory path for class 'object', then search it
 	*/
	if (adm_find_object_class (obj_class, MAXPATHLEN) == ADM_SUCCESS) {
		list_class_and_paths (obj_class);	
		exit (ADM_SUCCESS);
	} else {
		adm_err_setf (ADM_NOCATS, OBJ_ERR_IN_LIB_2,
	    	    OBJ_ERR_IN_LIB_2_TXT, METHOD_NAME, "adm_find_object_class", 
	    	    obj_class, strerror(errno));
		exit (ADM_FAILURE);
	}
}
