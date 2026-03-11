
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 * sysIDtool_sysinit - system configuration tool.
 *
 * sysIDtool_sysinit is called directly from the system startup scripts. 
 * Its default mode of behaviour is to check files in the /root filesystem 
 * for the system's configuration parameters. If these parameters are not set,
 * syIDtool consults network services first, and then prompts the user for
 * the configuration information for this system.
 */

#pragma	ident	"@(#)sysIDtool_sysinit.c	1.23	92/06/09 SMI"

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
#include "cl_system_parms.h"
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
static	int	strip_netnum();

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
	if (system_configured( &sys_bootparamed, &sys_networked,
			       &sys_autobound, &subnetted, termtype ) == TRUE) {
		remove_unconfig_file();
		done(ADM_SUCCESS);
	}

#ifdef DEBUG
	printf("sysIDtool_sysinit: system is not configured\n");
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

		if (strcmp(ns_type, DB_VAL_NS_UFS)) {

			/*
 		 	 * Get netmask from the NIS database.
 		 	 */

			if (sys_autobound) {
			    if(get_ent_netmask(netmask, ns_type, 
				netnum) == ADM_SUCCESS) {
				auto_netmask = TRUE;
#ifdef DEBUG
				printf("sysIDtool_sysinit: netmask retrieved from name service: %s\n",netmask);
				fflush(stdout);
#endif DEBUG
			    }

			    memcpy(tmpnum, netnum, (size_t) MAX_NETMASK+1);
			    if(strip_netnum(tmpnum) == TRUE) {
				if(get_ent_netmask(netmask, ns_type,
					    tmpnum) == ADM_SUCCESS) {
					auto_netmask = TRUE;
#ifdef DEBUG
					printf("sysIDtool_sysinit: netmask retrieved from name service: %s\n",netmask);
					fflush(stdout);
#endif DEBUG
				}
			    }
			}

			/*
			 * Try to get the system's timezone based on
			 * it's hostname or domainname.
			 */
#ifdef DEBUG
			printf("trying to get timezone from NIS\n");
				fflush(stdout);
#endif DEBUG

			if(get_timezone(ns_type, hostname, timezone) ==
				ADM_SUCCESS) {
#ifdef DEBUG
				printf("got timezone %s from NIS\n",timezone);
				fflush(stdout);
#endif DEBUG
				auto_timezone = TRUE;
			} else if(get_timezone(ns_type, domainname, timezone) ==
					ADM_SUCCESS) {
#ifdef DEBUG
				printf("got timezone %s from NIS\n",timezone);
				fflush(stdout);
#endif DEBUG
				auto_timezone = TRUE;
			}

		}
	}

	/*
	 * Ask the user for any configuration information that could
	 * not be determined from the network, and then configure the
	 * system.  If an error occurs during the configuration,
	 * re-prompt the user for the information.
	 */

	configured = FALSE;
	while (!configured) {

	    /*
	     * Prompt for any information that could not be determined
	     * from the network.  Keep re-prompting until the user
	     * positively confirms their input.
	     */

	    sync();
	    sync();
	    confirmed = FALSE;
	    while (!confirmed) {

		num_items = 0;

		/*
		 * Prompt for the netmask.
		 */

		if ((sys_networked == TRUE) && (!auto_netmask) && (sys_autobound)) {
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
		 * Set the netmask on the network interface.  This is
		 * done here so that we can contact the tiemhost if
		 * it is not on the local subnet.
		 */

		if ((sys_networked) && (auto_netmask || subnetted) &&
		    (sys_autobound)) {
			if (set_net_netmask(if_name, netmask, errmess) !=
			    ADM_SUCCESS) {
				prompt_error(SYSID_BAD_NETMASK, netmask,
					if_name, errmess);
				continue;
			}
		}

		/*
		 * Prompt for timezone.
		 */

		if (!auto_timezone) {
			prompt_timezone(timezone, &region_item, &tz_item);
			list_data[num_items].field_id = MSG(TIMEZONE);
			list_data[num_items++].value = timezone;
		}

		/*
		 * Trying using rdate to determine the date and time.
		 * If unsuccessful, prompt for the date and time.
		 */

		if (sys_networked && strcmp(ns_type, DB_VAL_NS_UFS)) {
			if (set_rdate() == ADM_SUCCESS) {
				auto_date = TRUE;
			} else {
				auto_date = FALSE;
			}
		}

		if (!auto_date) {
			if (init_date) {
				sprintf(env_tz, TZ_FMT, timezone);
				putenv(env_tz);
				(void) time(&clock_val);
				tp = localtime(&clock_val);
				tmp_int = tp->tm_mon + 1;
				sprintf(year, "19%02d", tp->tm_year);
				sprintf(month, "%02d", tmp_int);
				sprintf(day, "%02d", tp->tm_mday);
				sprintf(hour, "%02d", tp->tm_hour);
				sprintf(minute, "%02d", tp->tm_min);
				init_date = FALSE;
			}
			prompt_date(year, month, day, hour, minute);
			sprintf(confirm_date, MSG(DATE_AND_TIME_FMT),
				month, day, year[2], year[3], hour, minute);
			list_data[num_items].field_id = MSG(DATE_AND_TIME);
			list_data[num_items++].value = confirm_date;
		}

		/*
		 * Should the configuration information be pushed
		 * out into the NIS+ databases?  Only ask if some
		 * information was NOT determined from the network.
		 */

		if ((sys_networked == TRUE) &&
		    (strcmp(ns_type, DB_VAL_NS_NIS_PLUS) == 0) &&
		    (!sys_bootparamed || !auto_timezone || 
		     (!auto_netmask && subnetted ))) {
			save_to_NIS = prompt_save_NIS(&save_item);
			list_data[num_items].field_id = MSG(SAVE_TO_NIS);
			list_data[num_items++].value =
				(save_to_NIS ? MSG(YES) : MSG(NO));
		}

		/*
		 * Confirm any input entered by the user.
		 */

		if (num_items > 0) {
			confirmed = prompt_confirm(list_data, num_items);
		} else {
			confirmed = TRUE;
		}
	    }

	    /*
	     * Configure the system using the information gathered above.
	     * If an error occurs, re-prompt for the configuration
	     * information.
	     */

	    /*
	     * Set the netmask in the /etc/netmasks file, unless
	     * the netmask has already previously been set.  The
	     * netmask has already been set on the network interface
	     * above.
	     */

	    if ((sys_networked) && (auto_netmask || subnetted) &&
		(sys_autobound)) {
#ifdef DEBUG
		printf("sysIDtool_sysinit: storing netmask of %s\n",
			netmask);
		fflush(stdout);
#endif DEBUG
		if(set_ent_netmask(netnum, netmask, errmess) != ADM_SUCCESS) {
			prompt_error(SYSID_STORE_NETMASK, netmask,
					netnum, errmess);
			continue;
		}
	    }

	    /*
	     * Set the timezone in /etc/TIMEZONE.
	     */

#ifdef DEBUG
	    printf("setting timezone to %s\n",timezone);
	    fflush(stdout);
#endif DEBUG
	    if(set_env_timezone( timezone, errmess ) != ADM_SUCCESS) {
		prompt_error(SYSID_BAD_TIMEZONE, timezone, errmess);
		continue;
	    }

	    /*
	     * Set the date and time on the system.
	     */

	    if (!auto_date) {
		sprintf(date, "%s%s%s%s%c%c", month, day, hour, minute,
			year[2], year[3]);
#ifdef DEBUG
		printf("setting date to %s\n",date);
		fflush(stdout);
#endif DEBUG
		if (set_date( date, timezone, errmess ) != ADM_SUCCESS) {
			prompt_error(SYSID_BAD_DATE, date, errmess);
			continue;
		}
	    }
	    sync();
	    sync();

	    /*
	     * Save the configuration information in the NIS+ databases.
	     */

	    if ((sys_networked == TRUE) &&
		(strcmp(ns_type, DB_VAL_NS_NIS_PLUS) == 0) &&
		(save_to_NIS == TRUE) &&
		(!sys_bootparamed || !auto_timezone || 
		 (!auto_netmask && subnetted))) {
#ifdef DEBUG
		printf("doing name service storage\n");
		fflush(stdout);
#endif DEBUG
		if (sys_bootparamed == FALSE) {
			save_to_ethers(if_name, hostname, ns_type);
			save_to_hosts(ip_addr, hostname, ns_type);
			save_to_bootp(hostname, ns_type);
		}
		if (!auto_netmask && subnetted) {
			save_to_netmasks(netmask, netnum, ns_type);
		}
		if (!auto_timezone) {
			save_to_timezone(hostname, timezone, ns_type);
		}
	    }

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
	     * Remove /etc/.UNCONFIGURED and mark sysIDtool as
	     * completed in the state file.
	     */

	    remove_unconfig_file();
	    put_state(TRUE, sys_bootparamed, sys_networked,
			sys_autobound, subnetted, termtype);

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

static int
system_configured( sys_bootparamed, sys_networked, sys_autobound,
		   sys_subnetted, term_type )
int *sys_bootparamed, *sys_networked, *sys_autobound, *sys_subnetted;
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
		  sys_autobound, sys_subnetted, term_type, &err_num );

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

/*
 * Search the netnum for trailing zeros, and strip if found.
 */
int
strip_netnum( netnum )
char *netnum;
{
	char *ptr;
	int flag = FALSE;

	while((ptr = strrchr(netnum, SEPARATOR)) != NULL) {

                if(!strcmp(ptr+1,"0") || !strcmp(ptr+1,"00") ||
                        !strcmp(ptr+1,"000")) {

                        *ptr = '\0';
			flag = TRUE;
                }
                else
                        break;

        }
#ifdef DEBUG
        printf("sysIDtool_sysinit: netnum now = %s\n",netnum);
#endif DEBUG
	return(flag);
}


static void
remove_unconfig_file()
{
	/*
	 * We don't check the error here because this will fail on the CD, but
	 * we can't easily distinguish that situation so don't worry about it.
	 */
	(void) unlink(UNCONFIG_FILE);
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

