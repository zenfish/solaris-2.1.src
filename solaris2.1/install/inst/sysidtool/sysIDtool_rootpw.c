
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 * sysIDtool_rootpw - system configuration tool.
 *
 * sysIDtool_sysinit is called directly from the system startup scripts. 
 * Its default mode of behaviour is to check files in the /root filesystem 
 * for the system's configuration parameters. If these parameters are not set,
 * syIDtool consults network services first, and then prompts the user for
 * the configuration information for this system.
 */

#pragma	ident	"@(#)sysIDtool_rootpw.c	1.1	92/06/17 SMI"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/fcntl.h>
#include <sys/systeminfo.h>
#include <time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <rpcsvc/nis.h>
#include <rpcsvc/nislib.h>
#include "admin/adm_fw.h"
#include "cl_database_parms.h"
#include "sysidtool.h"

#define	BAD_USAGE	-1
#define SEPARATOR	'.'
#define PERIOD		'.'
#define NIS_PLUS_DIR    "/var/nis"
#define NIS_COLD_START	"NIS_COLD_START"
#define NIS_DIR         "/var/yp/binding"
#define SERVER_FILE     "ypservers"
#define UNCONFIG_FILE	"/etc/.UNCONFIGURED"
#define TZ_FMT		"TZ=%s"

/*
 * Local variables
 */
static	char	errmess[1024];
int	dispatch_flag = B_TRUE;

/* 
 * Local routines
 */
static	void	done();
static	void	save_to_ethers();
static	void	save_to_hosts();
static	void	save_to_bootp();
static	void	save_to_netmasks();
static	void	save_to_timezone();
static  int     system_configured();
static  int     system_namesrv();
static	void	get_hostname();
static	void	remove_unconfig_file();

/*
 * Globals referenced
 */
extern	char	*strrchr();
extern	int	errno;

int
main(argc, argv)
int argc;
char *argv[];
{
	int		sys_bootparamed, sys_networked, sys_autobound;
	char		termtype[MAX_TERM+1];
	char		passwd[MAX_PASSWORD+2];
	char		e_passwd[MAX_PASSWORD+2];
	boolean_t	do_chkey;
	char		ns_type[11];
	char		ip_addr[MAX_IPADDR+2], domainname[MAX_DOMAINNAME+2];
	char		hostname[MAX_HOSTNAME+2];
	int		auto_netmask;
	int		subnet_item;
	int		subnetted;
	int		syspasswd;
	char		netmask[MAX_NETMASK+3];
	char		netnum[MAX_NETMASK+2], tmpnum[MAX_NETMASK+2],if_name[17];
	int		auto_timezone;
	int		region_item;
	int		tz_item;
	char		timezone[MAX_TZ+2];
	int		auto_date;
	int		init_date;
	char		year[MAX_YEAR+2];
	char		month[MAX_MONTH+2];
	char		day[MAX_DAY+2];
	char		hour[MAX_HOUR+2];
	char		minute[MAX_MINUTE+2];
	char		confirm_date[64];
	char		date[13];
	int		save_item;
	int		save_to_NIS;
	int		num_items;
	Confirm_data	list_data[5];
	int		configured;
	int		confirmed;
	char		env_tz[MAX_TZ+sizeof(TZ_FMT)];
	int		tmp_int;
	char		*tmp_ptr;
	char		tmpstr[MAX_TERM+11];
	struct in_addr	in;
	time_t		clock_val;
	struct tm	*tp;

	do_chkey = B_TRUE;
	subnet_item = 0;
	auto_netmask = FALSE;
	strcpy(netmask, DEFAULT_NETMASK);
	region_item = 0;
	tz_item = 0;
	auto_timezone = FALSE;
	timezone[0] = NULL;
	auto_date = FALSE;
	init_date = TRUE;
	date[0] = NULL;
	save_item = 0;

	/*
	 * First check to see if this system is configured. For now this is a
	 * black and white decision; if the hostname is set, then we exit
	 * sysIDtool. In future versions, we will check each parameter so
	 * that you could have a partially configured system.
	 */
	system_configured( &sys_bootparamed, &sys_networked,
			       &sys_autobound, &subnetted, &syspasswd,
				termtype );
	if (syspasswd == TRUE) {
		done(ADM_SUCCESS);
	}

#ifdef DEBUG
	printf("sysIDtool_rootpw: system is not configured\n");
	fflush(stdout);
#endif DEBUG

	/*
	 * This system is not configured. Proceed with the configuration.
	 */

	/*
	 * Set the terminal type.
	 */

	sprintf(tmpstr, "TERM=%s", termtype);
	putenv(tmpstr);

	/*
	 * Determine the system's host name.
	 */

	get_hostname(hostname, MAX_HOSTNAME + 1);

	
	/* 
	 * Determine if a name service is in use.
	 */

	ns_type[0] = NULL;
	domainname[0] = NULL;
	if (sys_networked == TRUE) {
		get_net_domainname( domainname );
		system_namesrv( domainname, ns_type );
#ifdef DEBUG
		printf("sysIDtool_sysinit: system using name service: %s\n",
			ns_type);
		fflush(stdout);
#endif DEBUG
	}

	/*
	 * Next try to automatically determine as much configuration
	 * information as possible.  Get the system's IP address from
	 * its network I/F.  If a name service is in use and the netmask
	 * has not already been configured (it may have been configured
	 * in order to contact a name server that potentially resides on
	 * a non-local subnet), try to get the system's netmask (based on
	 * its network number) and timezone from the name service.  If a
	 * name service is in use, also try to get the time from the server.
	 */

	if(sys_networked == TRUE) {

#ifdef DEBUG
		printf("sysIDtool_sysinit: system is on a network\n");
		fflush(stdout);
#endif DEBUG
		get_net_if_name( if_name );

		/*
		 * Get network number here from the ip addr.
		 */
	
		netnum[0] = NULL;
		if( get_net_ipaddr( if_name, ip_addr ) 
			== ADM_SUCCESS ){
	
			in.s_addr = inet_addr(ip_addr);
			tmp_int = inet_netof(in);
			in = inet_makeaddr(tmp_int, 0);
			tmp_ptr = inet_ntoa(in);
			strcpy(netnum, tmp_ptr);

#ifdef DEBUG
			printf("netnum = %s\n",netnum);
			fflush(stdout);
#endif DEBUG
		} else {
			while (B_TRUE) {
				prompt_error(SYSID_NO_IPADDR, if_name);
			}
		}

		/*
		 * Get the system's netmask if it was previously configured.
		 */

		if (!sys_autobound && subnetted) {
			if (get_ent_netmask(netmask, DB_VAL_NS_UFS, netnum)
				!= ADM_SUCCESS) {
				while (B_TRUE) {
					prompt_error(SYSID_NO_NETMASK, netnum);
				}
			}
		}
	}


	    /*
	     * Prompt for any information that could not be determined
	     * from the network.  Keep re-prompting until the user
	     * positively confirms their input.
	     */

	    sync();
	    sync();

            /*
             * Configure the root password for the system.
             */
            if (prompt_password(passwd, e_passwd) == 0) {
	        if (passwd[0] != NULL) {
		    if (set_root_password(e_passwd, errmess) != ADM_SUCCESS) {
		        do_chkey = B_FALSE;
		        if ((sys_networked == TRUE) &&
			    (strcmp(ns_type, DB_VAL_NS_UFS))) {
			    prompt_error(SYSID_CANT_DO_PASSWORD_PLUS, errmess);
		        } else {
			    prompt_error(SYSID_CANT_DO_PASSWORD, errmess);
		        }
		    }
	        }
	    } else {
		    passwd[0] = NULL;
	    }
	    sync();
	    sync();

	    /* 
	     * Setup a public key entry for the host.
	     */

/*****
	    if (sys_networked == TRUE) {
		if (strcmp(ns_type, DB_VAL_NS_UFS)) {
			if ((*passwd != NULL) && (do_chkey == B_TRUE)) {
				set_publickey(passwd);
			}
		}
	    }
	    sync();
	    sync();
*****/

	    /*
	     * mark sysIDtool_rootpw as completed in the state file.
	     */

	    put_state(TRUE, sys_bootparamed, sys_networked,
			sys_autobound, subnetted, TRUE, termtype);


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
		  sys_autobound, sys_subnetted, sys_passwd, term_type, &err_num);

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
#endif DEBUG

		return (sys_configured);
}

/*
 * Get the name services in use by this system.
 */
static int
system_namesrv( domainname, ns_type )
char *domainname, *ns_type;
{
	int fd;
	char tmp_str[MAXPATHLEN+1];
	nis_result *rp;
	char domain_buf[MAX_DOMAINNAME+3];
	struct stat stat_buf;

	/*
	 * See if NIS+ in use.
	 */
	sprintf(tmp_str,"%s/%s",NIS_PLUS_DIR, NIS_COLD_START);

	if((fd = open(tmp_str,O_RDONLY)) > 0) {
#ifdef DEBUG
		printf("name service found = NIS+\n");
		fflush(stdout);
#endif DEBUG
		close(fd);
		/* Make sure name ends in a period */
		if (domainname[strlen(domainname)-1] == PERIOD) {
			strcpy(domain_buf, domainname);
		} else {
			sprintf(domain_buf, "%s.", domainname);
		}
		rp = nis_lookup(domain_buf, (u_long) NO_CACHE);
		if ((rp->status == NIS_SUCCESS) ||
		    (rp->status == NIS_S_SUCCESS)) {
			sprintf(ns_type,DB_VAL_NS_NIS_PLUS);
			return(ADM_SUCCESS);
		}
	}

	/*
	 * See if NIS in use.
	 */
	sprintf(tmp_str,"%s/%s",NIS_DIR,domainname);
#ifdef DEBUG
	printf("trying to stat %s\n",tmp_str);
	fflush(stdout);
#endif DEBUG

	if(stat(tmp_str, &stat_buf) == 0) {
#ifdef DEBUG
		printf("name service found = NIS\n");
		fflush(stdout);
#endif DEBUG
		sprintf(ns_type,DB_VAL_NS_NIS);
		return(ADM_SUCCESS);
	}
#ifdef DEBUG
	else {
		printf("error on stat = %d\n",errno);
		fflush(stdout);
	}
#endif DEBUG

	/*
	 * Return that UFS is in use.
	 */
#ifdef DEBUG
	printf("name service found = UFS\n");
	fflush(stdout);
#endif DEBUG
	sprintf(ns_type,DB_VAL_NS_UFS);

	return (ADM_SUCCESS);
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
	goodbye(SYSINIT);
	end_curses();
	sync();
	sync();
	exit(status);

	/*
	 * Never reached.
	 */
	return;
}


static void
save_to_ethers(if_name, hostname, ns_type)
	char		*if_name, *hostname, *ns_type;
{
	char	ether_addr[37];

	/*
	 * First determine the Ethernet address.
	 */
	if (get_net_ethers(if_name, ether_addr, errmess) != ADM_SUCCESS) {

		/*
		 * Display error here and return.
		 */
		prompt_error(SYSID_GET_ETHER, if_name,
			errmess);
	} else {

		if (set_ent_ethers(ether_addr, hostname, ns_type, errmess)
				!= ADM_SUCCESS) {

			/*
			 * We couldn't set the ethers entry. Display the error.
			 */
			prompt_error(SYSID_BAD_ETHER, ether_addr, hostname,
				errmess);
		}
	}
	return;
}

static void
save_to_hosts(ip_addr, hostname, ns_type)
	char		*ip_addr, *hostname, *ns_type;
{
	if (set_ent_hosts(ip_addr, hostname, NULL, ns_type, errmess) != ADM_SUCCESS) {

		/*
		 * We couldn't set the entry in hosts database. Display the
		 * error.
		 */
		prompt_error(SYSID_BAD_HOSTS_ENT, hostname,
			errmess);
	}
	return;
}

static void
save_to_bootp(hostname, ns_type)
	char		*hostname, *ns_type;
{
	if (set_ent_bootp( hostname, ns_type, errmess) != ADM_SUCCESS) {

		/*
		 * We couldn't set the hostname in bootparams. Display the
		 * error.
		 */
		prompt_error(SYSID_BAD_BOOTP, hostname, errmess);
	}
	return;
}

static void
save_to_netmasks(netmask, netnum, ns_type)
	char		*netmask, *netnum, *ns_type;
{
	if (set_ent_netmasks( netmask, netnum, ns_type, errmess) != ADM_SUCCESS) {

		/*
		 * We couldn't set the netmask. Display the error.
		 */
		prompt_error(SYSID_BAD_NETMASK_ENT, netmask, errmess);
	}
}

static void
save_to_timezone(hostname, timezone, ns_type)
	char		*hostname, *timezone, *ns_type;
{
	if (set_ent_timezone(hostname, timezone, ns_type, errmess) != ADM_SUCCESS) {

		prompt_error(SYSID_BAD_TIMEZONE_ENT, timezone, errmess);

	}
	return;
}

static void
get_hostname(hostname, buflen)
char *hostname;
int buflen;
{
	*hostname = NULL;
	sysinfo(SI_HOSTNAME, hostname, (long) buflen);

	return;
}

