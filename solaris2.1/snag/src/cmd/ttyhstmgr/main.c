#ident "@(#)main.c 1.3 91/12/11 SMI"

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
#include <admin/adm_fw.h>
#include "cl_database_parms.h"
#include "tthostmgr.h"

#define METHOD_NAME "tty.display"

/*
 * Local variables
 */
/* 
 * The following flags are used for forcing a return to the main menu. 
 * A return is only possible if the program is in a certain state; 
 * hence, the possible_return flag is set by a caller. Once this is 
 * set and the user types Control Q, the return_to_main flag is set
 * and the caller takes appropriate actions to re-display the main menu. 
 */ 
int     possible_return; /* Flag = TRUE, can return to main */
int     return_to_main; /* Flag = TRUE, return to main menu*/

/*
 * Local routines
 */

/*
 * Externals referenced.
 */
extern	int	errno;


int
main(int argc, char *argv[])
{
        Adm_data *inargs;
	Adm_arg *argp;
	int	action, action_item;
	int	name_service, nameservice_item;
	char	ns[MAXSTR];
	char	nameserver[MAX_HOSTNAME];
	char	domainname[MAX_DOMAINNAME];
	char	tmp[MAXPATHLEN];

        /* Parse params from command line */
	adm_init();     /* give framework a hook */

        if (adm_args_geti("term", ADM_STRING, &argp) == ADM_SUCCESS) {
		sprintf(tmp,"TERM=%s",argp->valuep);
		putenv(tmp);
        } else {
		/* If term set in env, Ok, Else set to default */
		if(getenv("TERM") == NULL) {
			putenv("TERM=sun-cmd");
		}
	}

	while(1) {
		/*
	 	 * First get the name service type from the user.
		 */
		return_to_main = FALSE;
		possible_return = FALSE;
		nameservice_item = 0;
		nameserver[0] = NULL;
		domainname[0] = NULL;
		name_service = prompt_ns(&nameservice_item);
	
		switch(name_service) {
	
		case UFS:
			strcpy(ns, DB_VAL_NS_UFS);
			get_localhostname(domainname,MAX_DOMAINNAME);
			prompt_nameserver(&domainname);
			break;
	
		case NIS:
			strcpy(ns, DB_VAL_NS_NIS);
			get_localdomainname(domainname,MAX_DOMAINNAME);
			prompt_domainname(&domainname);
			break;

		case NIS_PLUS:
			strcpy(ns, DB_VAL_NS_NIS_PLUS);
			get_localdomainname(domainname,MAX_DOMAINNAME);
			prompt_domainname(&domainname);
			break;
	
		case NS_EXIT:
		default:
			clear();
			end_curses();
			exit(1);
		}
	
		/* 
	 	* Main loop - selection of function to perform.
	 	*/
		action_item = 0;
		while(1) {
			return_to_main = FALSE;
			possible_return = FALSE;
			action = prompt_whatfunction(&action_item,
					name_service);
	
			possible_return = TRUE;
			switch (action) {
	
			case ACTION_ADD:
				addit(ns, domainname);
				continue;
	
			case ACTION_DELETE:
				deleteit(ns, domainname);
				clear();
				continue;
		
			case ACTION_VIEW:
				viewit(ns, domainname); 
				continue;
	
			case ACTION_EXIT:
				clear();
				end_curses();
				exit(1);

			case ACTION_RETURN:
				clear();
				break;
	
			default:
				continue;
			}
			break;
		}
	}
			
}
