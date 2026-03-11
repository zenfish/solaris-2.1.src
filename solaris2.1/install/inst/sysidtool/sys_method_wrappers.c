
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

#pragma	ident	"@(#)sys_method_wrappers.c	1.18	92/06/09 SMI"

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <sys/param.h>
#include <dirent.h>
#include <sys/dirent.h>
#include <fcntl.h>
#include <sys/procfs.h>
#include "admin/adm_fw.h"
#include "cl_system_parms.h"
#include "cl_database_parms.h"
#include "sysidtool.h"

#define LOOPBACK	"lo0"
#define LOOPBACK_IP	"127.0.0.1"
#define LOCAL_HOST	"localhost"
#define LOG_HOST	"loghost"
#define PROC_DIR "/proc"
#define	ROUTE_DAEMON	"in.routed"
#define	SLEEP_INTERVALS	5
#define	INTERVAL	5

extern	int	dispatch_flag;

/*
 * Get the name of the first (non-loopback) network interface
 */

int
get_net_if_name(if_name)
char *if_name;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;
	Adm_arg		*argp;

	inargs = adm_args_newh();
	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(GET_NET_IF_NAMES_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

		/*
		 * Strip off the i/f name and save.
		 */
		adm_err_freeh(errbuf);	/* free errbuf handle */
		adm_args_reset(outargs);
		while (adm_args_nexta(outargs, ADM_STRING, &argp) ==
						ADM_SUCCESS) {
			if (strcmp(argp->valuep, LOOPBACK) != 0) {
				strcpy(if_name, argp->valuep);
				adm_args_freeh(outargs);	
				return(ADM_SUCCESS);
			}
			if (adm_args_nextr(outargs) != ADM_SUCCESS) {
				adm_args_freeh(outargs);	
				return(ADM_FAILURE);
			}
		}
		adm_args_freeh(outargs);	
		return(ADM_FAILURE);
	}
	else {
#ifdef DEBUG
		printf("get_net_if_names: errbuf = %s\n",errbuf->message);
#endif DEBUG
		return(ADM_FAILURE);
	}
}

/*
 * Get the ethernet address from the network interface.
 */
int
get_net_ethers(if_name, ether_addr, errmess)
        char            *if_name, *ether_addr, *errmess;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;
 
        /*
         * Determine the Ethernet address.
         */
        inargs = adm_args_newh();
        adm_args_puta(inargs, NETIF_PAR, ADM_STRING,
                strlen(if_name), if_name);
 
        outargs = NULL;
        errbuf = NULL;
        if (adm_perf_method(GET_NET_IF_ETHER_ADDR_MTHD, inargs,
                            &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
                            ADM_HOST, ADM_LOCALHOST,
                            ADM_LOCAL_DISPATCH, dispatch_flag,
                            ADM_ENDOPTS) != ADM_SUCCESS) {
 
                /*
                 * Return error here
                 */
#ifdef DEBUG
                printf("get_net_ethers: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {

                adm_args_geta(outargs, ETHERADDR_PAR, ADM_STRING, &argp);
                strcpy(ether_addr, argp->valuep);

                return(ADM_SUCCESS);
        }
}

/*
 * Get the IP address, if it is set on the specified network interface.
 */

int
get_net_ipaddr( if_name, ip_addr)
char *if_name, *ip_addr;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;


	/*
	 * Get the IP address, if it is set on the i/f. This
	 * method takes the i/f name as input.
	 */
	inargs = adm_args_newh();
	adm_args_puta(inargs, NETIF_PAR, ADM_STRING,
		strlen(if_name), if_name);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(GET_NET_IF_IP_ADDR_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

		/*
		 * Got the IP address. This means the RARP worked.
		 */
		adm_err_freeh(errbuf);	/* free errbuf handle */

		adm_args_geta(outargs, IPADDR_PAR, ADM_STRING, &argp);
		strcpy(ip_addr, argp->valuep);
		adm_args_freeh(outargs);

		/*
		 * If the ip address is all zeros, it wasn't really set.
		 */
		if(strcmp(ip_addr, "0.0.0.0") != 0) {
			return(ADM_SUCCESS);
		}
	}
	*ip_addr = NULL;
	return(ADM_FAILURE);
}

/*
 * This routine sets the hostname in the following places
 * in the following order:
 *
 * 	hostname set in /etc/nodename
 * 	hostname set in loopback transport mapping files
 *	loopback set in /etc/hosts
 *
 * If the system is networked (i.e. if_name != NULL):
 *
 *	hostname and ip addr set in /etc/hosts
 *	hostname set in /etc/hostname.<if_name>
 *
 * Returns TRUE if successful, and FALSE otherwise.
 */


int
set_net_hostname( hostname, ip_addr, if_name )
char *hostname, *ip_addr, *if_name;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
	char		errmess[MAXPATHLEN+1];
	char		aliases[MAX_HOSTNAME+MAX_HOSTNAME+5];

	/*
	 * Set the hostname. If the syntax is not valid,
	 * show the error to the user.  This method takes
	 * the hostname, and IP addr as input, as well as a
	 * parameter that specifies where this should be
	 * placed. We want this hostname set in the UFS
	 * files.
	 *
	 */

	/*
	 * First set the hostname in /etc/nodename.
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, NODENAME_PAR,
		ADM_STRING, strlen(hostname),
		hostname);
	adm_args_puta(inargs, TE_PAR, ADM_STRING,
		strlen(TE_NOWANDBOOT), TE_NOWANDBOOT);

	outargs = NULL;
	errbuf = NULL;
#ifdef DEBUG
	printf("set_net_hostname: calling set_nodename\n");
		fflush(stdout);
#endif DEBUG
	if (adm_perf_method(SET_NODENAME_MTHD,
		inargs, &outargs, &errbuf, ADM_CLASS,
		CL_SYSTEM, ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

			adm_err_freeh(errbuf);
        		adm_args_freeh(inargs);
               		adm_args_freeh(outargs);

			/*
			 * Couldn't set the hostname. Display the error.
			 */
			prompt_error(SYSID_BAD_NODENAME, hostname,
				errbuf->message);
			return(FALSE);
	}
	adm_err_freeh(errbuf);
        adm_args_freeh(inargs);
        adm_args_freeh(outargs);

	/*
	 * Up date the loopback transport
	 * name-to-address mapping files.
	 */
#ifdef DEBUG
	printf("set_net_hostname: calling set_lb_ntoa_entry\n");
	fflush(stdout);
#endif DEBUG
	inargs = adm_args_newh();
	adm_args_puta(inargs, HOSTNAME_PAR,
			ADM_STRING, strlen(hostname),
			hostname);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SYS_SET_LB_NTOA_MTHD, inargs, &outargs,
			&errbuf, ADM_CLASS, CL_SYSTEM, 
			ADM_HOST, ADM_LOCALHOST, 
			ADM_LOCAL_DISPATCH, dispatch_flag,
			ADM_ENDOPTS) != ADM_SUCCESS) {

		adm_err_freeh(errbuf);
        	adm_args_freeh(inargs);
               	adm_args_freeh(outargs);
		/*
		 * Couldn't set the hostname. Display the error.
		 */
		prompt_error(SYSID_BAD_LOOPBACK, hostname,
			errbuf->message);
		return(FALSE);
	}
	adm_err_freeh(errbuf);
        adm_args_freeh(inargs);
        adm_args_freeh(outargs);

	/*
	 * Next set the loopback entry in the UFS hosts file.
	 */

#ifdef DEBUG
	printf("set_net_hostname: setting loopback in /etc/hosts: %s\n",
		LOCAL_HOST);
	fflush(stdout);
#endif DEBUG
	strcpy(aliases, LOG_HOST);
	if (ip_addr == NULL) {
		strcat(aliases, " ");
		strcat(aliases, hostname);
	}
	if(set_ent_hosts(LOOPBACK_IP, LOCAL_HOST, aliases, DB_VAL_NS_UFS, errmess)
			!= ADM_SUCCESS) {

		prompt_error(SYSID_BAD_HOSTS_ENT, LOCAL_HOST, errmess);
		return(FALSE);
	}

	/*
	 * If there is no network, then we're done.
	 */

	if (ip_addr == NULL) return(TRUE);

	/*
	 * Next set the hostname in the UFS hosts file.
	 */

#ifdef DEBUG
	printf("set_net_hostname: setting hostname in /etc/hosts: %s\n",
		hostname);
	fflush(stdout);
#endif DEBUG
	if(set_ent_hosts(ip_addr, hostname, NULL, DB_VAL_NS_UFS, errmess)
			!= ADM_SUCCESS) {

		prompt_error(SYSID_BAD_HOSTS_ENT, hostname, errmess);
		return(FALSE);
	}

	/*
	 * Now set the hostname in /etc/hostname.<if_name>
	 */
	inargs = adm_args_newh();
	adm_args_puta(inargs, NETIF_PAR, ADM_STRING,
		strlen(if_name), if_name);
	adm_args_puta(inargs, TE_PAR, ADM_STRING,
		strlen(TE_BOOT), TE_BOOT);
	adm_args_puta(inargs, HOSTNAME_PAR, ADM_STRING,
		strlen(hostname), hostname);
	adm_args_puta(inargs, IPADDR_PAR, ADM_STRING,
		strlen(ip_addr), ip_addr);

#ifdef DEBUG
	printf("set_net_hostname: calling SET_NET_IF_IP_ADDR with hostname = %s,\n ip addr = %s\n, take effect = %s,\nnet i/f = %s\n",hostname, ip_addr, TE_BOOT, if_name);
	fflush(stdout);
#endif DEBUG
	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SET_NET_IF_IP_ADDR_MTHD,
		inargs, &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
		ADM_HOST, ADM_LOCALHOST, 
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

		adm_err_freeh(errbuf);
               	adm_args_freeh(inargs);
               	adm_args_freeh(outargs);
		/*
		 * We couldn't set the IP addr.  Display the error.
		 */
		prompt_error(SYSID_BAD_IP_ADDR, ip_addr,
			if_name, errbuf->message);
		return(FALSE);
	} 
	adm_err_freeh(errbuf);
        adm_args_freeh(inargs);
        adm_args_freeh(outargs);

	return(TRUE);
}

/*
 * Set the netmask in /etc/netmasks.
 */

int
set_ent_netmask( netnum, netmask, errmess )
char *netnum, *netmask, *errmess;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;

#ifdef DEBUG
	printf("set_ent_netmask: netnum = %s, netmask = %s\n",netnum, netmask);
	fflush(stdout);
#endif DEBUG

	inargs = adm_args_newh();

	adm_args_puta(inargs, DB_NETNUM_PAR, ADM_STRING,
		strlen(netnum), netnum);

	adm_args_puta(inargs, NETMASK_PAR, ADM_STRING,
		strlen(netmask), netmask);

	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(DB_VAL_NS_UFS), DB_VAL_NS_UFS);

	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

#ifdef DEBUG
	printf("set_ent_netmask: calling method\n");
	fflush(stdout);
#endif DEBUG

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(
		DB_SET_NETMASKS_MTHD,
		inargs, &outargs, &errbuf,
		ADM_CLASS, DB_CLASS,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

#ifdef DEBUG
		printf("set_ent_netmask: method failed \n");
		fflush(stdout);
#endif DEBUG

		strcpy(errmess, (errbuf->message == NULL ? "<nil message>" : errbuf->message));
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(ADM_FAILURE);
	}
	else {
#ifdef DEBUG
		printf("set_ent_netmask: method succeeded\n");
		fflush(stdout);
#endif DEBUG
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(ADM_SUCCESS);
	}
}

int
check_daemon(char *daemon, pid_t *pid)
{
	DIR *dirptr;
	dirent_t *direntptr;
	prpsinfo_t proc_info;
	int proc_fd;
	int retval;
	char buf[MAXPATHLEN];
	int zombie_process_found = 0;

	/* 
	 * Check to see if daemon passed as input is running
	 */
	dirptr = opendir(PROC_DIR);
	if (dirptr == (DIR *) NULL) {
		return (-1);
	}
	while ((direntptr = readdir(dirptr)) != NULL) {
		sprintf(buf, PROC_DIR"/%s", direntptr->d_name);
		if ((proc_fd = open(buf, O_RDONLY)) < 0) {
			continue;	/* skip this one */
		}
		retval = ioctl(proc_fd, PIOCPSINFO, &proc_info);
		if (retval != 0) {
			close(proc_fd);
			continue;	/* skip this one also */
		}

		/*
		 * We look for a match of the process name to
		 * what gets passed in. If we find a match,
		 * we save the pid and exit with proper status.
		 * If we find a match, and that process is in
		 * the zombie, we save the pid and keep looking
		 * just in case there is another version there
		 * that is not a zombie. If there is, that one
		 * gets returned. If there isn't the zombie
		 * gets returned with the proper return code.
		 */

		if (strstr(proc_info.pr_psargs, daemon)
			!= (char *) NULL) {
#ifdef DEBUG
printf("\"%s\" matches \"%s\", pid = %d, zomb = %d\n",
    daemon, proc_info.pr_psargs, proc_info.pr_pid, proc_info.pr_zomb);
fflush(stdout);
#endif
			if (proc_info.pr_zomb == 0) {
				if (pid != (pid_t *) NULL)
					*pid = proc_info.pr_pid;
				close(proc_fd);
				closedir(dirptr);
				return (0);
			} else {
				if (pid != (pid_t *) NULL)
					*pid = proc_info.pr_pid;
				zombie_process_found++;	/* keep looking */
			}
		}
		close(proc_fd);
	}
	closedir(dirptr);
	return (-1);
}



/*
 * Set the netmask on the network interface.
 */

int
set_net_netmask( if_name, netmask, errmess )
char *if_name, *netmask, *errmess;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
	pid_t		pid;
	int		i;
	char 		buff[80];
	extern int	curses_on;

#ifdef DEBUG
	printf("set_netmask: if_name = %s, netmask = %s\n",if_name, netmask);
	fflush(stdout);
#endif DEBUG

	inargs = adm_args_newh();
	adm_args_puta(inargs, NETIF_PAR, ADM_STRING,
		strlen(if_name), if_name);

	adm_args_puta(inargs, NETMASK_PAR, ADM_STRING,
		strlen(netmask), netmask);

#ifdef DEBUG
	printf("set_netmask: calling method\n");
	fflush(stdout);
#endif DEBUG

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(
		SET_NET_IF_IP_NETMASK_MTHD,
		inargs, &outargs, &errbuf,
		ADM_CLASS, CL_SYSTEM, 
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

#ifdef DEBUG
		printf("set_netmask: method failed \n");
		fflush(stdout);
#endif DEBUG

		strcpy(errmess, (errbuf->message == NULL ? "<nil message>" : errbuf->message));
		return(ADM_FAILURE);
	}
	else {
#ifdef DEBUG
		printf("set_netmask: method succeeded\n");
		fflush(stdout);
#endif DEBUG
		if (check_daemon(ROUTE_DAEMON, &pid) == 0) {
			if (kill(pid, SIGHUP) != 0) {
#ifdef DEBUG
				perror("kill");
				fflush(stderr);
#endif DEBUG
			} else {
				for (i = SLEEP_INTERVALS; i > 0; --i) {
					if (curses_on) {
						clear();
						refresh();
						sprintf(buff, MSG(PLEASE_WAIT),
							(i * INTERVAL));
						(void) print_message(buff, 0, 
						                     0, NULL);
					}
					(void) sleep(INTERVAL);
				}
				if (curses_on) {
					clear();
					refresh();
				}
			}
#ifdef DEBUG
		} else {
			printf("set_netmask: couldn't find %s in %s\n",
			       ROUTE_DAEMON, PROC_DIR);
			fflush(stdout);
#endif DEBUG
		}
		        
		return(ADM_SUCCESS);
	}
}

/*
 * Routines used to set the date using rdate
 */

int
set_rdate()
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, TIMEHOST_PAR, ADM_STRING,
		strlen(TIMEHOST), TIMEHOST);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SYNC_DATE_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS)
		return(ADM_SUCCESS);
	else
		return(ADM_FAILURE);
}

/*
 * Routines used to set the date using rdate
 */

int
set_date( date, timezone, errmess )
char *date, *timezone, *errmess;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;

/*******************
 *
 * THE FOLLOWING HACK IS NEEDED TO ENSURE THAT THE SET_DATE METHOD SETS
 * THE DATE ACCORDING TO THE USERS TIMEZONE.  WITHOUT IT, THE TZ ENVIRONMENT
 * VARIABLE MAY NOT BE SET TO THE USERS TIMEZONE, AND SO THE DATE WILL
 * BE SET ACCORDING TO THE WRONG TIMEZONE.  NOTE: THIS HACK ONLY WORKS
 * BECAUSE SET_DATE IS INVOKED IN "LOCAL DISPATCH" MODE, AND SO IT'S
 * ENVIRONMENT IS INHERITED FROM THIS CLIENT.
 *
 * AS SOON AS THE SET_DATE METHOD IS EXTENDED TO TAKE THE TIMEZONE AS AN
 * OPTIONAL ARGUMENT, THIS HACK WILL BE REMOVED.
 */

#define TZ_FMT "TZ=%s"
char env_tz[MAX_TZ+sizeof(TZ_FMT)];
sprintf(env_tz, TZ_FMT, timezone);
putenv(env_tz);

/*
 *******************/

	inargs = adm_args_newh();
	adm_args_puta(inargs, DATE_PAR, ADM_STRING,
		strlen(date), date);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SET_DATE_MTHD, inargs,
		&outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) == ADM_SUCCESS)

		return(ADM_SUCCESS);
	else {
		sprintf(errmess, "%s", errbuf->message);
		return(ADM_FAILURE);
	}
}

/*
 * Set the timezone environment variable.
 */

int
set_env_timezone( timezone, errmess )
char *timezone;
char *errmess;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, TIMEZONE_PAR, ADM_STRING,
		strlen(timezone), timezone);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SET_TIMEZONE_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS)

		return(ADM_SUCCESS);
	else {
		sprintf(errmess, "%s", errbuf->message);
		return(ADM_FAILURE);
	}
}

/*
 * Check to see if the nodename is set in the kernel and in /etc/hosts.
 */

int
get_nodename()
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;


#ifdef FW_DEBUG_LEVEL
	printf("get_nodename: setting local dispatch debugging\n");
	fflush(stdout);
	adm_set_local_dispatch_info(FW_DEBUG_LEVEL, TRUE);
#endif
#ifdef DEBUG
	printf("get_nodename: going to call adm_perf_method()\n");
	fflush(stdout);
#endif
	inargs = adm_args_newh();

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(GET_NODENAME_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

#ifdef DEBUG
		printf("get_nodename: found the nodename\n");
		fflush(stdout);
#endif DEBUG

		return(TRUE);
	}
	else
		return(FALSE);

}

/*
 * This routine sets the ip address on the network interface.
 *
 * Returns TRUE if successful, FALSE otherwise.
 */

int
set_net_ipaddr( if_name, ip_addr)
char *if_name, *ip_addr;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, NETIF_PAR, ADM_STRING,
		strlen(if_name), if_name);
	adm_args_puta(inargs, TE_PAR, ADM_STRING,
		strlen(TE_NOW), TE_NOW);
	adm_args_puta(inargs, IPADDR_PAR, ADM_STRING,
		strlen(ip_addr), ip_addr);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SET_NET_IF_IP_ADDR_MTHD,
		inargs, &outargs, &errbuf,
		ADM_CLASS, CL_SYSTEM,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

		/*
		 * We couldn't set the IP addr.
		 * Display the error. Then prompt
		 * (possibly again) for the ip addr.
		 */
		prompt_error(SYSID_BAD_IP_ADDR, ip_addr,
			if_name, errbuf->message);
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(FALSE);
	}

	/*
	 * We were able to sucessfully set
	 * the ip addr. Continue.
	 */

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	return(TRUE);
}

/*
 * This routine sets the "UP" flag on the network interface.
 *
 * Returns TRUE if successful, FALSE otherwise.
 */

int
set_net_ifup( if_name, up_flag )
char *if_name;
boolean_t up_flag;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
	char		*ifup;
	int		ret_stat;


	ifup = (up_flag ? SYS_VAL_STATUS_UP : SYS_VAL_STATUS_DOWN);
	inargs = adm_args_newh();
	adm_args_puta(inargs, SYS_NETIF_PAR, ADM_STRING,
		strlen(if_name), if_name);
	adm_args_puta(inargs, SYS_STATUS_PAR, ADM_STRING,
		strlen(ifup), ifup);
	adm_args_puta(inargs, SYS_TRAILERS_PAR, ADM_STRING,
		strlen(SYS_VAL_NO), SYS_VAL_NO);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SYS_SET_NET_IF_STATUS_MTHD,
		inargs, &outargs, &errbuf,
		ADM_CLASS, CL_SYSTEM,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

			/*
			 * We couldn't set the "UP" flag appropriately.
			 * Display the error.
			 */
			prompt_error(SYSID_BAD_UP_FLAG, ifup, if_name,
				     (errbuf->message == NULL ?
					"<unknown error>" : errbuf->message));
			ret_stat = FALSE;
		} else {
			/*
			 * We were able to sucessfully set
			 * the "UP" or "DOWN" flag.
			 */
			ret_stat = TRUE;
		}
	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	return(ret_stat);
}

/*
 * Get the hostname set on the network interface.
 */
int
get_net_hostname( hostname )
char *hostname;
{

	/*
	 * Now get the hostname set on the i/f.
	 */
	if (sysinfo(SI_HOSTNAME, hostname, MAX_HOSTNAME+1) > 1L) {

#ifdef DEBUG
		printf("get_net_hostname: hostname = %s\n",hostname);
		fflush(stdout);
#endif DEBUG

		return(ADM_SUCCESS);
	}
	else
		return(ADM_FAILURE);
}

/*
 * Get the domainname set on the network interface.
 */
int
get_net_domainname( domainname )
char *domainname;
{


	/*
	 * Now get the domainname set on the i/f.
	 */
	if (sysinfo(SI_SRPC_DOMAIN, domainname,
	    MAX_DOMAINNAME+1) != -1)

		return(ADM_SUCCESS);
	
	else {
		domainname[0] = NULL;
		return(ADM_FAILURE);
	}
}

/*
 * Set the NIS domainname in the kernel.
 */

int
set_domain( domainname, errmess)
char *domainname, *errmess;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, DOMAIN_PAR, ADM_STRING,
		strlen(domainname), domainname);
	adm_args_puta(inargs, TE_PAR, ADM_STRING,
		strlen(TE_NOWANDBOOT), TE_NOWANDBOOT);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(SET_DOMAIN_MTHD, inargs,
		&outargs, &errbuf, ADM_CLASS,
		CL_SYSTEM, ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

		strcpy(errmess, errbuf->message);
		return(ADM_FAILURE);
	}
	else
		return(ADM_SUCCESS);
}

/*
 * Initialize the aliases file of YP.
 */

int
init_yp_aliases( domain, errmess )
char *domain, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;
	int ret_stat;

	inargs = adm_args_newh();
	outargs = NULL;
	errbuf = NULL;

	adm_args_puta(inargs, DOMAIN_PAR, ADM_STRING, strlen(domain), domain);

	if (adm_perf_method(SYS_YP_INIT_ALIASES_MTHD, inargs, &outargs, &errbuf,
			    ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

		ret_stat = ADM_SUCCESS;
	}
	else {

		strcpy(errmess, (errbuf->unfmt_txt != NULL ? errbuf->unfmt_txt
							  : ""));
		ret_stat = ADM_FAILURE;
	}

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);	
	adm_err_freeh(errbuf);
	return(ret_stat);
}

/*
 * Initialize the list of servers for the specified YP domain.
 */

int
init_yp_binding( domain, bcast, servers, errmess )
char *domain;
int bcast;
char *servers;
char *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;
	int ret_stat;

	inargs = adm_args_newh();
	outargs = NULL;
	errbuf = NULL;

	adm_args_puta(inargs, DOMAIN_PAR, ADM_STRING, strlen(domain), domain);
	if (bcast) {
		adm_args_puta(inargs, "FlagArg2", ADM_STRING, 2, "-B");
	} else {
		adm_args_putu(inargs, servers, strlen(servers));
	}

	if (adm_perf_method(SYS_YP_INIT_BINDING_MTHD, inargs, &outargs, &errbuf,
			    ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

		ret_stat = ADM_SUCCESS;
	}
	else {

		strcpy(errmess, (errbuf->unfmt_txt != NULL ? errbuf->unfmt_txt
							  : ""));
		ret_stat = ADM_FAILURE;
	}

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);	
	adm_err_freeh(errbuf);
	return(ret_stat);
}

/*
 * Initialize NIS+ as the name service of choice on this host.
 */

int
init_nis_plus( bcast, server, errmess )
int bcast;
char *server, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;
	int ret_stat;

	inargs = adm_args_newh();
	outargs = NULL;
	errbuf = NULL;

	adm_args_puta(inargs, "FlagArg1", ADM_STRING, 2, "-c");
	if (bcast) {
		adm_args_puta(inargs, "FlagArg2", ADM_STRING, 2, "-B");
	} else {
		adm_args_puta(inargs, "FlagArg2", ADM_STRING, 2, "-H");
		adm_args_puta(inargs, "ServerName", ADM_STRING,
			      strlen(server), server);
	}

	if (adm_perf_method(SYS_NIS_INIT_MTHD, inargs, &outargs, &errbuf,
			    ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

		ret_stat = ADM_SUCCESS;
	}
	else {
		strcpy(errmess, (errbuf->unfmt_txt != NULL ? errbuf->unfmt_txt
							  : ""));
		ret_stat = ADM_FAILURE;
	}

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);	
	adm_err_freeh(errbuf);
	return(ret_stat);
}

/*
 * Set up the /etc/nsswitch.conf file for the specified name serice.
 */

int
config_nsswitch( nstype, errmess )
char *nstype;
char *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;
	char		*nsval;
	int ret_stat;

	inargs = adm_args_newh();
	outargs = NULL;
	errbuf = NULL;

	nsval = (strcmp(nstype, MSG(NIS_VERSION_3)) == 0 ? SYS_VAL_NS_NIS_PLUS :
		 (strcmp(nstype, MSG(NIS_VERSION_2)) == 0 ? SYS_VAL_NS_NIS :
		 (strcmp(nstype, MSG(NIS_NONE)) == 0 ? SYS_VAL_NS_UFS :
		 nstype)));
	adm_args_puta(inargs, SYS_NAMESERVICE_PAR, ADM_STRING,
		      strlen(nsval), nsval);

	if (adm_perf_method(SYS_CONFIG_NSSWITCH_MTHD, inargs, &outargs, &errbuf,
			    ADM_CLASS, CL_SYSTEM,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) != ADM_SUCCESS) {

		strcpy(errmess, errbuf->message);
		return(ADM_FAILURE);
	}

	return(ADM_SUCCESS);

}

