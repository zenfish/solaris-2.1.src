
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 * sysIDtool_netinit - network interface configuration tool.
 *
 * sysIDtool_netinit is called directly from the system startup scripts. 
 * Its default mode of behaviour is to check files in the /root filesystem 
 * for the system's configuration parameters. If these parameters are not set,
 * syIDtool_netinit consults network services first, and then prompts the 
 * user for the configuration information for this system.
 */

#pragma	ident	"@(#)sysIDtool_netinit.c	1.22	92/06/18 SMI"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <sys/socket.h>
#include <sys/errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "admin/adm_fw.h"
#include "sysidtool.h"

#define	SUN_CONSOLE	"sun"
#define TERMINAL_INIT	"/usr/bin/tput init"

/*
 * Local variables
 */
int	dispatch_flag = B_TRUE;

/*
 * Local routines
 */
static	void	done();
static	int	system_configured();

/*
 * Externals referenced.
 */
extern	int	errno;


int
main(argc, argv)
int argc;
char *argv[];
{
	int		is_net_if;
	char		if_name[17];
	int		net_item;
	int		networked;
	int		auto_ip_addr;
	char		ip_addr[MAX_IPADDR+2];
	int		auto_hostname;
	char		hostname[MAX_HOSTNAME+2];
	char		domainname[MAX_DOMAINNAME+2];
	int		confirmed;
	int		configured;
	Confirm_data	list_data[3];
	int		num_items;
	char		termtype[MAX_TERM+2];
	char		tmp_str[MAX_TERM+11];
	char		*tp;

	is_net_if = FALSE;
	if_name[0] = NULL;
	net_item = 0;
	networked = FALSE;
	auto_ip_addr = FALSE;
	ip_addr[0] = NULL;
	auto_hostname = FALSE;
	hostname[0] = NULL;

	/*
	 * First check to see if this system is configured. For now this is a
	 * black and white decision; if the hostname is set (and sysIDtool
	 * previously ran), then we exit sysIDtool. In future versions, we
	 * will check each parameter so that you could have a partially
	 * configured system.
	 */
	if (system_configured() == TRUE) {
		done(ADM_SUCCESS);
	}

#ifdef DEBUG
	printf("sysIDtool_netinit: system is not configured\n");
#endif DEBUG

	/*
	 * This system is not configured. Proceed with the configuration.
	 * First get the users locale, then the system's default terminal
	 * type for the console.  Check the environment and also probe to
	 * see if this is a Sun frame buffer.
	 */

	get_locale();

	if ((tp = getenv("TERM")) == NULL) {

#ifdef DEBUG
		printf("TERM not set\n");
		fflush(stdout);
#endif DEBUG

		sprintf(termtype,SUN_CONSOLE);
		if(!ws_is_cons())
			prompt_terminal(termtype);
		sprintf(tmp_str, "TERM=%s",termtype);
#ifdef DEBUG
		printf("putting \"%s\" into environment\n",tmp_str);
		fflush(stdout);
#endif DEBUG
		putenv(tmp_str);
	} else {
		strcpy(termtype, tp);
	}
	system(TERMINAL_INIT);

	/*
	 * Next try to automatically determine as much configuration
	 * information as possible. First, get the name of the first
	 * ethernet interface.  Then, check to see if an IP address has
	 * been set for that interface. If so, then the RARP for this
	 * address succeeded; this RARP is done by the booting procedure
	 * that occurs before sysIDtool is called.  If the RARP succeeded,
	 * then also try to get other associated parameters (such as the
	 * hostname set on the I/F).
	 */

	/*
	 * First get the I/F name.
	 */
	if (get_net_if_name(if_name) == ADM_SUCCESS) {

#ifdef DEBUG
		printf("sysIDtool_netinit: found network interface: %s\n",if_name);
		fflush(stdout);
#endif DEBUG
		is_net_if = TRUE;

		/*
		 * Now get the IP address, if it is set on the i/f. This
		 * method takes the i/f name as input.
		 */
		if (get_net_ipaddr(if_name, ip_addr) == ADM_SUCCESS) {

			/*
			 * Got the IP address. This means the RARP worked.
			 */
			networked = TRUE;
			auto_ip_addr = TRUE;
#ifdef DEBUG
			printf("sysIDtool_netinit: found ip address: %s\n",ip_addr);
			fflush(stdout);
#endif DEBUG

			/*
			 * Now get the hostname from the i/f.
			 */
			if(get_net_hostname( hostname ) == ADM_SUCCESS ) {
				auto_hostname = TRUE;

#ifdef DEBUG
				printf("sysIDtool_netinit: found hostname: %s\n",
					hostname);
				fflush(stdout);
#endif DEBUG
				/*
				 * Since we got the hostname, the bootparams
				 * done by the booting procedure before
				 * sysIDtool was called succeeded. Get the
				 * domainname and associated parameters.
				 */
				get_net_domainname( domainname );
			}
		}
	}

	/*
	 * Ask the user for any configuaration information that could
	 * not be determined from the network, and then configure the
	 * network interface.  If an error occurs in the configuration,
	 * re-prompt for the information.
	 */

	configured = FALSE;
	while (!configured) {

	    /*
	     * Prompt for any information that we could not determine
	     * from the network.  Keep re-prompting until the user
	     * positively confirms their input.
	     */

	    sync();
	    sync();
	    confirmed = FALSE;
	    while (!confirmed) {

		num_items = 0;

		/*
		 * Prompt for hostname.
		 */
		if (!auto_hostname) {
			prompt_hostname(hostname);
			list_data[num_items].field_id = MSG(HOST_NAME);
			list_data[num_items++].value = hostname;
		}

		/*
		 * Prompt to see if system will be using network.
		 * Only applies to systems with a network I/F.
		 */

		if (is_net_if && !auto_ip_addr) {

			if (!prompt_isit_standalone(&net_item)) {

				networked = TRUE;
				list_data[num_items].field_id =
					MSG(NETWORKED);
				list_data[num_items++].value =
					MSG(YES);

				/*
				 * Prompt for IP address.
				 */

				prompt_hostIP(ip_addr);

				list_data[num_items].field_id =
					MSG(IP_ADDRESS);
				list_data[num_items++].value =
					ip_addr;

			} else {

				networked = FALSE;
				list_data[num_items].field_id =
					MSG(NETWORKED);
				list_data[num_items++].value =
					MSG(NO);

			}
		}

		/*
		 * Confirm input if it was not all taken from the
		 * network.  Only confirm the information manually
		 * entered by the user.
		 */

		if (num_items > 0) {
			confirmed = prompt_confirm(list_data, num_items);
		} else {
			confirmed = TRUE;
		}
	    }

	    /*
	     * Write the state file and indicate that sysIDtool has
	     * not completed.
	     */

	    put_state( FALSE, auto_hostname, networked, FALSE, FALSE, FALSE,
			termtype);

	    /*
	     * Configure the network interface using the information
	     * gathered above.  If an error occurs in the configuration,
	     * re-prompt for the configuration information.
	     */

	    if (networked) {
#ifdef DEBUG
	    	printf("sysIDtool_netinit: setting ip addr on interface: %s\n",
				ip_addr);
	    	fflush(stdout);
#endif DEBUG
		if (!set_net_ipaddr( if_name, ip_addr)) {
			continue;
		}
		if (!set_net_ifup( if_name, B_TRUE )) {
			continue;
		}
	    }
#ifdef DEBUG
	    printf("sysIDtool_netinit: setting hostname on interface: %s\n",
			hostname);
	    fflush(stdout);
#endif DEBUG
	    if (!set_net_hostname( hostname, (networked ? ip_addr : NULL),
				  if_name)) {
		continue;
	    }

	    configured = TRUE;
	}

#ifdef DEBUG
	printf("sysIDtool_netinit: done\n");
	fflush(stdout);
#endif

	/*
	 * Clean up the terminal interface and exit.
	 */
	done(ADM_SUCCESS);

	/*
	 * Never reached.
	 */
	return (ADM_SUCCESS);
}

static int
system_configured()
{
	int sys_configured;
	int sys_bootparamed;
	int sys_networked;
	int sys_autobound;
	int sys_subnetted;
	int sys_passwd;
	char termtype[MAX_TERM+1];
	int err_num;

	/*
	 * To see if this system is configured, check to see if the hostname
	 * is set both on the network interface and in the local /etc/hosts
	 * file, and that sysIDtool had previously completed.
	 *
	 * If a hostname has been configured on the system, but there is
	 * no state file, then the system must have been configured
	 * through some other mechanism (such as netinstall), and so
	 * sysIDtool should not attempt to configure it.
	 */

	if (get_nodename()) {
		if (get_state(&sys_configured, &sys_bootparamed,
			      &sys_networked, &sys_autobound, &sys_subnetted,
			      &sys_passwd, termtype, &err_num) == ADM_SUCCESS) {

			if (sys_configured) {
				return(TRUE);
			}
		} else {
			if (err_num == ENOENT) {
	    			put_state( TRUE, FALSE, FALSE, FALSE, FALSE,
					   FALSE, "");
				return(TRUE);
			}
		}
	}

	return(FALSE);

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
	goodbye(NETINIT);
	end_curses();
	sync();
	sync();
	exit(status);

	/*
	 * Never reached.
	 */
	return;
}
