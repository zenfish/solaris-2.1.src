#ifndef lint
static	char sccsid[] = "@(#)findclassicon.c 1.2 92/05/29 SMI";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * Findclassicon
 *
 * This method takes a string representing a class name and returns a string
 * representing a path to the icon of the "closest" visible implementation
 * Based on find_class, implemented in pathlib.c
 * This is a special for BobY & Demo
 *
 * J. Parker	Nov 26, 1990
 */

#include <admin/adm_fw.h>
#include "cl_object_parms.h"
#include "cl_object_errs.h"
#include "cl_object_impl.h"


#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/param.h>
	
#define DEBUG_LEVEL 0

#define METHOD_NAME OBJ_FINDCLASSICON_MTHD

	/* Function declarations */
extern int   adm_find_class(); 
extern char *adm_build_path();
extern char *getenv();

	/* Local functions */
static void
usage()		/* This is not called */
{
	printf ("\nUsage: findclassicon\n" );

}


main(argc, argv)
	u_int argc;
	char *argv[];
{
	char *c_name;
	char i_path[MAXPATHLEN];
	
	int err;
	
	c_name = getenv(ADM_CLASS);
	if ( (c_name == (char *) NULL) || (!strcmp(c_name, "") ) )	{
		adm_err_setf(ADM_NOCATS,
		    OBJ_ERR_REQ_PAR, OBJ_ERR_REQ_PAR_TXT, 
		    METHOD_NAME, CLASS);
		exit (ADM_FAILURE);
	}

	if ((err = adm_find_class(c_name, "1", i_path, MAXPATHLEN)) != ADM_SUCCESS){
		adm_err_setf(ADM_NOCATS,
		    OBJ_ERR_NOCLASS, OBJ_ERR_NOCLASS_TXT,
		    METHOD_NAME, c_name);
	        exit (ADM_FAILURE);
	}
	
	/* This assumes that MAXPATHLEN is long enough for any path */
	(void) adm_build_path ( i_path, OM_ICON );

	(void) adm_args_seto ("icon", ADM_STRING, strlen(i_path), i_path ); 
	adm_args_markr();

	return(ADM_SUCCESS);
}







