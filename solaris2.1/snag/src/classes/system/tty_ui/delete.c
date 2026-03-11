#ident "@(#)delete.c 1.2 91/12/09 SMI"

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */



/*
 */

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/fcntl.h>
#include <sys/systeminfo.h>
#include "admin/adm_fw.h"
#include "cl_system_parms.h"
#include "system_impl.h"
#include "cl_system_errs.h"
#include "cl_database_parms.h"
#include "tthostmgr.h"

/*
 * Local variables
 */

/*
 * Local routines
 */

/*
 * Externals referenced.
 */
extern	int	errno;
extern  void    get_localhostname();


int
deleteit(name_service, domainname)
	char *name_service, *domainname;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;
	char		hostname[MAX_HOSTNAME];
	char		errmess[MAXPATHLEN];
	int		row, numlines, really_delete;

	/*
	 * Get the name of the host to delete
	 */
	hostname[0] = NULL;
	if(prompt_deleteinfo(hostname) == RETURN_TO_MAIN)
		return;
	clear();

	/*
	 * Make sure they really wanted to do this.
	 */
	really_delete = 0;
	if(prompt_reallydelete(&really_delete) == RETURN_TO_MAIN)
		return;
	if(really_delete == TRUE) {

        	adm_init();     /* give framework a hook */

        	/* all failures are clean until further notice */
        	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

        	print_message(SMSG(TAG(DELETE_IN_PROGRESS)), 0, 0, 0);
 
        	/*
		 * Call the method to delete host
        	 */
 
        	/*
        	 * Set up the input values.
        	 */
        	inargs = adm_args_newh();

        	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
                	strlen(name_service), name_service);

        	if(!(strcmp(name_service,DB_VAL_NS_UFS))) {
                	adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
                        	strlen(domainname), domainname);
                	adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
                        	0, NULL);
        	} else {
                	adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
                        	0, NULL);
                	adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
                        	strlen(domainname), domainname);
        	}

        	adm_args_puta(inargs, SYS_CLIENTDBDEL_PAR, ADM_STRING,
                	strlen(SYS_VAL_CLIENTDBDEL_REMOVE), SYS_VAL_CLIENTDBDEL_REMOVE);
        	 
        	adm_args_puta(inargs, SYS_RUN_HOSTNAME_PAR, ADM_STRING,
                	0, NULL);
	
        	adm_args_puta(inargs, SYS_ROOTPATH_PAR, ADM_STRING,
                	0, NULL);
	
        	adm_args_puta(inargs, SYS_SWAPPATH_PAR, ADM_STRING,
                	0, NULL);
	
        	adm_args_puta(inargs, SYS_DUMPPATH_PAR, ADM_STRING,
                	0, NULL);
	
        	adm_args_puta(inargs, SYS_EXECPATH_PAR, ADM_STRING,
                	0, NULL);
	
        	adm_args_puta(inargs, SYS_KVMPATH_PAR, ADM_STRING,
                	0, NULL);

        	adm_args_puta(inargs, SYS_HOSTNAME_PAR, ADM_STRING,
                	strlen(hostname), hostname);
         
        	outargs = NULL;
        	errbuf = NULL;
        	if (adm_perf_method(SYS_RMCLIENT_MTHD, inargs,
                            	&outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
                            	ADM_HOST, ADM_LOCALHOST,
                            	ADM_ENDOPTS) != ADM_SUCCESS) {
	 
                	/*
                 	* Show error here.
                 	*/
	 
			clear();
                	row = 0;
                	print_message(SMSG(TAG(DELETE_FAILED_HEADER)), row, &numlines, 0);                row = row + numlines + 2;
	 
                	sprintf(errmess,SMSG(TAG(DELETE_FAILED)),hostname,errbuf->message);
                	print_message(errmess, row, &numlines, 0);
                	row = row + numlines;
	 
                	prompt_error(TAG(BLANK_LINE),
                        	&row, TAG(BLANK_LINE), NULL);
        	}
        	else {
	
                	/*
                 	* Success - tell the user.
                 	*/
                	clear();
	
                	row = 0;
                	prompt_error(TAG(DELETE_SUCCEEDED),
                        	&row, TAG(BLANK_LINE), NULL);
        	}
	
	}
       	return;
	
	
}

