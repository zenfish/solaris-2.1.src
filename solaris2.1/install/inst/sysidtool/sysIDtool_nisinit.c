
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 * sysIDtool_nisinit - nis/nis+ configuration tool.
 *
 * sysIDtool_nisinist is called directly from the system startup scripts. 
 * Its default mode of behaviour is to check files in the /root filesystem
 * for the * system's configuration parameters. If these parameters are not
 * set, syIDtool consults network services first, and then prompts the user
 * for the configuration information for this system.
 */

#pragma	ident	"@(#)sysIDtool_nisinit.c	1.21	92/07/06 SMI"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "admin/adm_fw.h"
#include "cl_database_parms.h"
#include "sysidtool.h"

#define	BAD_USAGE	-1

#define NSSWITCH_CONF		"/etc/nsswitch.conf"
#define NSSWITCH_FILES		"/etc/nsswitch.files"
#define NSSWITCH_NIS		"/etc/nsswitch.nis"
#define NSSWITCH_NISPLUS	"/etc/nsswitch.nisplus"

extern char name_server_name[];

/*
 * Local variables
 */
int	dispatch_flag = B_TRUE;

/* used for name service initialization & error handling */
static int		autobound;
static char		ns_bcast[64];
static char		ns_type[40];
static char		domainname[MAX_DOMAINNAME+2];
static char		ns_server_name[MAX_HOSTNAME+2]; 
static char		ns_server_addr[MAX_IPADDR+2];

/*
 * Local routines
 */
static	void	done();
static	int	system_configured();
static	void	init_nsswitch();
static	int	init_ns();

int
main(argc, argv)
int argc;
char *argv[];
{
	int		sys_configured, sys_bootparamed, sys_networked;
	char		*tmp_ptr, errmess[1024];
	char		ip_addr[MAX_IPADDR+2];
	char		if_name[17], netnum[MAX_NETMASK+2];
	int		ns_item;
	int		bcast_item;
	int		subnetted;
	int		subnet_item;
	char		netmask[MAX_NETMASK+3];
	int		syspasswd;
	char		termtype[MAX_TERM+2];
	char		tmpstr[MAX_TERM+11];
	int		confirmed;
	int		configured;
	int		num_items;
	Confirm_data	list_data[7];
	struct in_addr	in;
	int		tmp_int;

/*
 * The following macro defines the conditions under which this program
 * should prompt for and set the netmask.  The netmask should NOT be
 * prompted for when it could be automatically retrieved later on
 * from NIS(+).  In order to start NIS(+) without the netmask, however,
 * the server must be on the same subnet.  The only way we can be sure
 * this is true is if the autobinder succeeds, or if the user elects
 * to broadcast to find the server.  If this is not true, then we need
 * to ask for and set the netmask before the boot scripts try to
 * bind to the server (which may potentially be on another subnet).
 */

#define NEED_NETMASK							\
	((sys_bootparamed &&						\
	    ((strcmp(domainname, NO_DOMAIN) == 0) ||			\
	     (!autobound && ((strcmp(ns_type, MSG(NIS_NONE)) == 0) ||	\
			     (strcmp(ns_bcast, MSG(BROADCAST)) != 0))))) || \
	 (!sys_bootparamed &&						\
	    ((strcmp(ns_type, MSG(NIS_NONE)) == 0) ||			\
			     (strcmp(ns_bcast, MSG(BROADCAST)) != 0))))

	if ((sys_configured = system_configured( &sys_bootparamed,
				&sys_networked, &autobound,
				&subnetted, &syspasswd, termtype )) == TRUE) {
		done(ADM_SUCCESS);
	}
	if (sys_networked == FALSE) {
		done(ADM_SUCCESS);
	}

#ifdef DEBUG
	printf("sysIDtool_nisinit: system is not configured\n");
	fflush(stdout);
#endif DEBUG

	/*
	 * Set the terminal type.
	 */

	sprintf(tmpstr, "TERM=%s", termtype);
	putenv(tmpstr);

	/*
	 * NIS is not configured. Proceed with the configuration.
	 */

	autobound = FALSE;
	subnet_item = 0;
	strcpy(netmask, DEFAULT_NETMASK);
	ns_item = 0;
	bcast_item = 0;
	ns_type[0] = NULL;
	strcpy(domainname, NO_DOMAIN);
	ns_server_name[0] = NULL;
	ns_server_addr[0] = NULL;
	strcpy(ns_bcast, MSG(SPECNAME));

	/*
	 * Get the system's IP address and network number.
	 */

	get_net_if_name(if_name);
	netnum[0] = NULL;
	if (get_net_ipaddr(if_name, ip_addr) == ADM_SUCCESS) {
		in.s_addr = inet_addr(ip_addr);
		tmp_int = inet_netof(in);
		in = inet_makeaddr(tmp_int, 0);
		tmp_ptr = inet_ntoa(in);
		strcpy(netnum, tmp_ptr);
	} else {
		while (B_TRUE) {
			prompt_error(SYSID_NO_IPADDR, if_name);
		}
	}

	/*
	 * Get the domainname from the network interface, if this
	 * was retrieved via the bootparams.  If a domainname is found,
	 * they try autobind to find a server.
	 */
	if(sys_bootparamed == TRUE) {
		get_net_domainname( domainname );
#ifdef DEBUG
		printf("sysIDtool_nisinit: found domainname on interface: %s\n",domainname);
		fflush(stdout);
#endif DEBUG
		if (strcmp(domainname, NO_DOMAIN)) {
			autobound = autobind(domainname, ns_type);
			if (autobound) strcpy(ns_server_name, name_server_name);
#ifdef DEBUG
		printf("sysIDtool_nisinit: found server for ns type %s\n",
			ns_type);
		fflush(stdout);
#endif DEBUG
		}
	} else {
		strcpy(domainname, NO_DOMAIN);
	}

	/*
	 * Ask the user for any name service configuration information that
	 * could not be determined from the network, and then configure
	 * the name service (if any).  If an error occurs during the
	 * configuration, re-prompt for the configuration information.
	 */

	configured = FALSE;
	while (!configured) {

	    /*
	     * Prompt for any information not available on the
	     * network.  Keep re-prompting until the user positively
	     * confirms their input.
	     */

	    sync();
	    sync();
	    confirmed = FALSE;
	    while (!confirmed) {

		num_items = 0;

		/*
		 * Prompt for name service type.
		 */

		if (!sys_bootparamed ||
		    (!autobound && strcmp(domainname, NO_DOMAIN))) {
			prompt_name_service(ns_type, &ns_item);
			list_data[num_items].field_id = MSG(NAME_SERVICE);
			list_data[num_items++].value = ns_type;
		}

		/*
		 * Prompt for domainname.
		 */

		if (!sys_bootparamed && strcmp(ns_type, MSG(NIS_NONE))) {
			prompt_domain(domainname);
			list_data[num_items].field_id = MSG(DOMAIN_NAME);
			list_data[num_items++].value = domainname;
		}

		/*
		 * Prompt to determine if we should use broadcast
		 * to locate the server.
		 */

		if (strcmp(ns_type, MSG(NIS_NONE)) &&
		    (!sys_bootparamed ||
			(strcmp(domainname, NO_DOMAIN) && !autobound))) {
			prompt_broadcast(ns_bcast, &bcast_item);
			list_data[num_items].field_id = MSG(LOC_METHOD);
			list_data[num_items++].value =
				(strcmp(ns_bcast, MSG(BROADCAST)) ?
					MSG(SPECNAME_S) : MSG(BROADCAST_S));
		}

		/*
		 * Prompt for server name and IP address.
		 */

		if (strcmp(ns_type, MSG(NIS_NONE)) &&
		   (strcmp(ns_bcast, MSG(BROADCAST))) &&
		    (!sys_bootparamed ||
			(strcmp(domainname, NO_DOMAIN) && !autobound))) {
			prompt_nisservers(ns_server_name, ns_server_addr);
			list_data[num_items].field_id = MSG(SERVERNAME);
			list_data[num_items++].value = ns_server_name;
			list_data[num_items].field_id = MSG(SERVER_ADDR);
			list_data[num_items++].value = ns_server_addr;
		}
	
		/*
		 * Prompt for netmask (so that we can contact the name
		 * server in case it is not on the local subnet).
		 */

		if (NEED_NETMASK) {
			subnetted = prompt_isit_subnet(&subnet_item);
			if (subnetted) {
				list_data[num_items].field_id = MSG(SUBNETTED);
				list_data[num_items++].value = MSG(YES);
				prompt_netmask(netmask);
				list_data[num_items].field_id = MSG(NETMASK);
				list_data[num_items++].value = netmask;
			} else {
				list_data[num_items].field_id = MSG(SUBNETTED);
				list_data[num_items++].value = MSG(NO);
			}
		}

		/*
		 * Confirm the name service information entered by the
		 * user.
		 */

		if (num_items > 0) {
			confirmed = prompt_confirm(list_data, num_items);
		} else {
			confirmed = TRUE;
		}
	    }

	    /*
	     * Now configure the system using the information just
	     * collected.
	     */

	    /*
	     * Configure the system's netmask (if potentially needed
	     * to contact a name server not on the local subnet).
	     * Set the netmask in the /etc/netmasks file, and on the
	     * network interface.
	     */

	    if (NEED_NETMASK && subnetted) {
		if (set_ent_netmask(netnum, netmask, errmess) != ADM_SUCCESS) {
			prompt_error(SYSID_STORE_NETMASK, netmask,
				netnum, errmess);
			continue;
		}
		if (set_net_netmask(if_name, netmask, errmess) != ADM_SUCCESS) {
			prompt_error(SYSID_BAD_NETMASK, netmask,
				if_name, errmess);
			continue;
		}
	    }

	    /*
	     * Save any state changes to the sysIDtool state file.
	     */

	    put_state(sys_configured, sys_bootparamed, sys_networked,
		      !NEED_NETMASK, subnetted, syspasswd, termtype);

	    if (((sys_bootparamed && strcmp(domainname,NO_DOMAIN) == 0)) ||
	        (strcmp(ns_type, MSG(NIS_NONE)) == 0)) {
		ns_type[0] = NULL;
	    }

	    /*
	     * Configure the /etc/nsswitch.conf file.
	     */ 
	    init_nsswitch();

	    /*
	     * If no name service is to be used, we are done.
	     */

	    if (ns_type[0] == NULL) {
		done(ADM_SUCCESS);
	    }

	    /* 
	     * Set the domainname on this system
	     */
#ifdef DEBUG
	    printf("sysIDtool_nisinit: setting domainname: %s\n",domainname);
	    fflush(stdout);
#endif DEBUG
	    if (set_domain( domainname, errmess ) != ADM_SUCCESS) {
		prompt_error(SYSID_BAD_DOMAIN, domainname, errmess);
		sys_bootparamed = FALSE;
		autobound = FALSE;
		continue;
	    }


	    while (init_ns()) {
		prompt_name_service(ns_type, &ns_item);

		if (strcmp(ns_type, MSG(NIS_NONE)))
			prompt_broadcast(ns_bcast, &bcast_item);

		if (strcmp(ns_type, MSG(NIS_NONE)) &&
		   (strcmp(ns_bcast, MSG(BROADCAST))))
			prompt_nisservers(ns_server_name, ns_server_addr);

		if (strcmp(ns_type, MSG(NIS_NONE)) == 0)
			ns_type[0] = NULL;
	    	init_nsswitch();
	    	if (ns_type[0] == NULL)
			done(ADM_SUCCESS);
	    }

	    configured = TRUE;
	}

	/*
	 * Clean up the terminal interface and exit.
	 */
	done(ADM_SUCCESS);

	/*
	 * Never reached.
	 */
	return (ADM_SUCCESS);
}

/*
 * Configure the /etc/nsswitch.conf file.
 */
static void init_nsswitch()
{
	char	errmess[1024];

	if (config_nsswitch((ns_type[0] == NULL ? MSG(NIS_NONE) : ns_type),
				errmess) != ADM_SUCCESS) {
		if ((ns_type[0] == NULL) ||
			(strcmp(ns_type, MSG(NIS_NONE)) == 0)) {
			prompt_error(SYSID_NSSWITCH_FAIL1, errmess,
				NSSWITCH_FILES, NSSWITCH_CONF);
		} else if (strcmp(ns_type, MSG(NIS_VERSION_2)) == 0) {
			prompt_error(SYSID_NSSWITCH_FAIL1, errmess,
				NSSWITCH_NIS, NSSWITCH_CONF);
		} else if (strcmp(ns_type, MSG(NIS_VERSION_3)) == 0) {
			prompt_error(SYSID_NSSWITCH_FAIL1, errmess,
				NSSWITCH_NISPLUS, NSSWITCH_CONF);
		} else {
			prompt_error(SYSID_NSSWITCH_FAIL2, errmess);
		}
	}
}

/*
 * attempt to initialize the name service
 * return 0 if ok, 1 if an error occured and the user wants to try again
 */
static int init_ns()
{
	char	errmess[1024], prompt[2048];

	/* Set up an entry in /etc/hosts for the name server */

	if (!autobound && (strcmp(ns_bcast, MSG(BROADCAST)) != 0)) {
#ifdef DEBUG
		printf("set NIS server name and address in /etc/hosts: %s %s\n",
			ns_server_name, ns_server_addr);
		fflush(stdout);
#endif DEBUG
		if(set_ent_hosts(ns_server_addr, ns_server_name, NULL,
			     DB_VAL_NS_UFS, errmess) != ADM_SUCCESS) {
			prompt_error(SYSID_BAD_NISSERVER_ENT, ns_server_name,
				ns_server_addr, errmess);
		}
	}
		
	/* 
	 * Actually initialize NIS or NIS+.
	 * Call methods that perform ypinit or nisinit.
	 */

	if (strcmp(ns_type, MSG(NIS_VERSION_2)) == 0) {
		/* Initialize YP */

		if (init_yp_aliases(domainname, errmess) != ADM_SUCCESS) {
			prompt_error(SYSID_BAD_YP_ALIASES, domainname,
				errmess);
		} else if (init_yp_binding(domainname,
				   (autobound ||
				   (strcmp(ns_bcast, MSG(BROADCAST)) == 0)),
				    ns_server_name, errmess) != ADM_SUCCESS) {
			if (autobound ||
				(strcmp(ns_bcast, MSG(BROADCAST)) == 0)) {
				prompt_error(SYSID_BAD_YP_BINDINGS1,
					domainname, errmess);
				/* sys_bootparamed = FALSE;*/
				autobound = FALSE;
			} else {
				sprintf(prompt, MSG(BAD_YP_BINDINGS2),
					domainname, errmess);
				return(prompt_bad_nis(prompt));
			}
		}
	}
	else if (strcmp(ns_type, MSG(NIS_VERSION_3)) == 0) {
		/* Initialize NIS+ */
  
		if (init_nis_plus((autobound ||
			(strcmp(ns_bcast, MSG(BROADCAST)) == 0)),
			ns_server_name, errmess) != ADM_SUCCESS) {

			if (autobound || (strcmp(ns_bcast, MSG(BROADCAST)) ==0))
				sprintf(prompt, MSG(BAD_NIS_SERVER1),
					domainname, errmess, ns_server_name);

			else
				sprintf(prompt, MSG(BAD_NIS_SERVER2),
					ns_server_name, domainname,
					errmess, ns_server_name);
			return(prompt_bad_nis(prompt));
		}
	}
	return(0);
}

static int
system_configured( sys_bootparamed, sys_networked, sys_autobound,
		   sys_subnetted, sys_passwd, term_type )
int *sys_bootparamed, *sys_networked, *sys_autobound, *sys_subnetted,
    *sys_passwd;
char *term_type;
{
	int sys_configured;
	int err_num;

        /*
         * To see if this system is configured, check the state kept by
	 * the sysIDtool_netinit program. This checks to see if the hostname
         * was set, both on the network interface, and in the local /etc/hosts
         * file when the system was booted.
         */
	get_state(&sys_configured, sys_bootparamed, sys_networked,
		  sys_autobound, sys_subnetted, sys_passwd, term_type,
		  &err_num );

#ifdef DEBUG
	if(sys_configured == TRUE ) {
		printf("system is configured\n");
	}
	else {
		printf("system is not configured\n");
		if(*sys_bootparamed == TRUE )
			printf("bootparams succeeded\n");
		if(*sys_networked == TRUE)
			printf("system is on a network\n");
		printf("terminal type is %s\n", term_type);
	}
	fflush(stdout);
	sleep(3);
#endif DEBUG

	return (sys_configured);
}

void
usage()
{
	fprintf(stderr, "system config error: bad usage.\n");
	return;
}

static void
done(status)
	int	status;
{
	/*
	 * Clean up the curses interface.
	 */
	goodbye(NISINIT);
	end_curses();
	sync();
	sync();
	exit(status);

	/*
	 * Never reached.
	 */
	return;
}

