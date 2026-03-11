#ident "@(#)view.c 1.2 91/12/09 SMI"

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
 * Local defines
 */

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
extern	void	get_localhostname();


int
viewit(name_service, domainname)
	char *name_service, *domainname;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;
        char	hostname[MAX_HOSTNAME];
	char	type[MAXSTR];
	char	ip_addr[MAX_IPADDR], ether_addr[MAX_IPADDR];
	char	tz[MAX_TZ], install_host[MAX_HOSTNAME];
        char	file_server[MAX_HOSTNAME];
	char	rootdir[MAXPATHLEN], swap_path[MAXPATHLEN];
	char	core_path[MAXPATHLEN]; 
	char	errmess[MAXPATHLEN];
	int	row, numlines;

        adm_init();     /* give framework a hook */

        /* all failures are clean until further notice */
        adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/*
	 * Get the name of the host to view.
	 */
	hostname[0] = NULL;
	if(prompt_viewinfo(hostname) == RETURN_TO_MAIN)
		return;
	clear();

	print_message(SMSG(TAG(VIEW_IN_PROGRESS)), 0, 0, 0);

	/*
	 * Call the method to get the host's attributes.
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

        adm_args_puta(inargs, SYS_HOSTNAME_PAR, ADM_STRING,
               	strlen(hostname), hostname);
	
 
        outargs = NULL;
        errbuf = NULL;
        if (adm_perf_method(SYS_SHOW_CLIENT_PROPS_MTHD, inargs,
                            &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
                            ADM_HOST, ADM_LOCALHOST,
                            ADM_ENDOPTS) != ADM_SUCCESS) {
 
                /*
                 * Show error here.
                 */
#ifdef DEBUG
                printf("show_client_props: method failed, %s \n", errbuf->message);                fflush(stdout);
#endif DEBUG
 
		row = 0;
		print_message(SMSG(TAG(VIEW_FAILED_HEADER)), row, &numlines, 0);
		row = row + numlines + 2;

		sprintf(errmess,SMSG(TAG(VIEW_FAILED)),hostname,errbuf->message);
		print_message(errmess, row, &numlines, 0);
		row = row + numlines;

		prompt_error(TAG(BLANK_LINE),
			&row, TAG(BLANK_LINE), NULL);
        }
        else {
 
		/*
		 * Success - get the parms we care about.
		 */
                if(adm_args_geta(outargs, SYS_CLIENTTYPE_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS) {
			assign_value(argp->valuep,type);

			if(strcmp(type,UNKNOWN)) {
				if(!strcmp(type,SYS_VAL_CLIENTTYPE_DISKLESS)) {
					strcpy(type,DISKLESS_DISPLAY);
				} else {
					if(!strcmp(type,SYS_VAL_CLIENTTYPE_DATALESS)) {
                                		strcpy(type,DATALESS_DISPLAY);
					} else {
                                		strcpy(type,DISKFULL_DISPLAY);
					}
				}
			}
		}

                if(adm_args_geta(outargs, SYS_IPADDR_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,ip_addr);

                if(adm_args_geta(outargs, SYS_ETHERADDR_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,ether_addr);

                if(adm_args_geta(outargs, SYS_TIMEZONE_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,tz);

                if(adm_args_geta(outargs, SYS_INSTALL_HOSTNAME_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,install_host);

                if(adm_args_geta(outargs, SYS_RUN_HOSTNAME_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,file_server);

                if(adm_args_geta(outargs, SYS_ROOTPATH_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,rootdir);

                if(adm_args_geta(outargs, SYS_SWAPPATH_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,swap_path);

                if(adm_args_geta(outargs, SYS_DUMPPATH_PAR, ADM_STRING, &argp) ==
			ADM_SUCCESS)
			assign_value(argp->valuep,core_path);


		/*
	 	 * Display the host's attributes
	 	 */
		display_hostinfo(hostname,type,ip_addr,ether_addr,tz,install_host,
        		file_server,rootdir,swap_path,core_path);
        }

	clear();
}


assign_value(value,holder)
	char *value, *holder;
{
	if((!strcmp(value,UNKNOWN)) || (!strcmp(value,NOT_DETERMINED)))
		holder[0] = NULL;
	else
		strcpy(holder,value);
}












