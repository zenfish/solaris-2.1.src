#ident "@(#)get_best_net_if.c 1.10 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */


/*
 * get_best_net_if
 *
 * Procedure to find which network interface on this host
 * provides direct (no external or internal hops) to the
 * the host with the specified IP address.
 *
 * Example use: find the best possible network interface
 * to serve a new diskless client.
 *
 * Execute this method ON THE SERVER HOST.  "Server" is
 * an _implied_parameter_ to this method.  
 *
 * Scenario:
 *
 *    An IP address is provided as input.  If the server
 *    (the host we're executing on) has more than one
 *    network interface, figure out which one is the best
 *    one to use.  If the server has only one network
 *    interface, figure out whether or not it will work.  
 *
 *    When the interface is found, return i) its device name
 *    (ex: sle0), ii) its IP name (ex: server-bb), and
 *    iii) its IP address.  
 *
 *    This is "exact match" or "same wire" mode.  In the 
 *    case where the server only has one interface, it becomes 
 *    a validity check on the usability of that interface.  
 *
 * An alternate mode that could also be supported, although
 * it isn't currently, is a "best fit" or "least hops" mode. 
 *
 *    If the server only had one interface, it would be used
 *    no matter what.  
 *
 *    If the server had several interfaces, the one "closest"
 *    (fewest hops) to the target IP address would be selected
 *    even though it wasn't on the same wire.  
 *
 * Another possible behavior, also not currently implemented,
 * is to accept a target hostname in lieu of a target IP address.  
 *
 * Yet another possible behavior, also not currently implemented,
 * is to support protocols other than TCP/IP, perhaps even
 * returning an indication of "best protocol".  
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"


#define EXECUTABLE_NAME SYS_GET_BEST_NET_IF_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thisipaddr[SYS_NMLN] = "";	/* for error messages */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

static int check_reachability(char *targetipaddr, char *interfacedevice,
    char **result_interfaceipname, char **result_interfaceipaddr);

int
main(int argc, char *argv[])
{
	/*
	 * This whole problem stems from the field's report
	 * that if the server has more than one network
	 * interface, and the diskless client is actually
	 * on the subnet connected to the 2nd network
	 * interface, there is a 70% performance hit
	 * due to the server's internal routing of all
	 * packets. (4.x add_client automatically
	 * specified the 0th hostname in the client's
	 * bootparam entry.)
	 *
	 * A long time ago we didn't have any interfaces
	 * that could handle the volume of diskless traffic,
	 * so diskless workstations could only be supported
	 * off the 0th network interface of a server.  
	 *
	 * More recently it was thought that even though
	 * fast network interfaces were available, it was
	 * still not possible to support diskless workstations
	 * off other than the 0th network interface because 
	 * the SYS_RARP daemon was only running on the 0th 
	 * network interface.  That restriction has been
	 * removed (partly by the daemon-starting code in
	 * the check_server_status sub-method.)
	 */

	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *targetipaddr;
	char *targethost;
	int real_interfaces = 0;
	char *interfacedevice;
	char *interfaceipaddr;
	char *interfaceipname;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* all failures during parameter parsing are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/* Get the target ipaddr - no default */

	if (adm_args_geti(SYS_IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		targetipaddr = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the target hostname for use in error messages */

	if ((adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) ==
	    ADM_SUCCESS) && (argp->valuep) && (*(argp->valuep)))
		targethost = argp->valuep;
	else
		targethost = "";

	/* done getting input parameters */

	/* start doing something */

	/* all execution errors are clean since we don't modify anything */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	inargs = adm_args_newh();

	err = adm_perf_method(SYS_GET_NET_IF_NAMES_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME,
		    SYS_GET_NET_IF_NAMES_MTHD, errbuf->message);
		exit(ADM_FAILURE);
	}

	/*
	 * first, make sure we did get some values back from method.
	 * If no values returned, system has no network interfaces ?!?
	 */
	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_NETIF_FOUND),
		    METHOD_NAME, targetipaddr);
		exit(ADM_FAILURE);
	}


	do {
		adm_args_geta(outargs, SYS_NETIF_PAR, ADM_STRING, &argp);
		interfacedevice = argp->valuep;

		if (strcmp(argp->valuep, SYS_VAL_NETIF_LOOPBACK) != 0) {
			/* keep count of # of network interfaces */
			real_interfaces++;

			if (check_reachability(targetipaddr, interfacedevice,
			    &interfaceipname, &interfaceipaddr)
			    == SYS_RET_CLIENT_MATCH) {
				adm_args_set(SYS_HOSTNAME_PAR, ADM_STRING,
				    strlen(interfaceipname), interfaceipname);
				adm_args_set(SYS_NETIF_PAR, ADM_STRING,
				    strlen(interfacedevice), interfacedevice);
				adm_args_set(SYS_IPADDR_PAR, ADM_STRING,
				    strlen(interfaceipaddr), interfaceipaddr);

				exit(ADM_SUCCESS);
			}
		}
	} while (adm_args_nextr(outargs) != ADM_ERR_ENDOFTABLE);

	/* fell off end without finding exact match */
	adm_err_setf(ADM_NOCATS,
	    SYS_CODE_AND_MSG(SYS_ERR_NOT_DIRECTLY_CONNECTED),
	    METHOD_NAME, thishost, thisipaddr,
	    targethost, targetipaddr);
	exit(ADM_FAILURE);
}

static int
check_reachability(char *targetipaddr, char *interfacedevice,
    char **result_interfaceipname, char **result_interfaceipaddr)
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *interfaceipaddr = NULL;
	unsigned long interfaceipaddr_binary;
	char *interfaceipname = NULL;
	char *netmask = NULL;
	unsigned long netmask_binary;
	unsigned long targetipaddr_binary;

	inargs = adm_args_newh();
	adm_args_puta(inargs, SYS_NETIF_PAR, ADM_STRING,
			strlen(interfacedevice), interfacedevice);

	err = adm_perf_method(SYS_GET_NET_IF_IP_ADDR_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME,
		    SYS_GET_NET_IF_IP_ADDR_MTHD, errbuf->message);
		exit(ADM_FAILURE);
	}

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_NETIF_FOUND),
		    METHOD_NAME, targetipaddr);
		exit(ADM_FAILURE);
	}

	err = adm_args_geta(outargs, SYS_IPADDR_PAR, ADM_STRING, &argp);
	interfaceipaddr = strdup(argp->valuep);
	/*
	 * save a rough idea of our own address for use in error messages
	 * first interface we check (which is first real one we found)
	 * is the best bet to be the "canonical" address of this node
	 */
	if (strlen(thisipaddr) == 0)
		strcpy(thisipaddr, interfaceipaddr);

	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	err = adm_perf_method(SYS_GET_NET_IF_IP_NETMASK_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME,
		    SYS_GET_NET_IF_IP_NETMASK_MTHD, errbuf->message);
		exit(ADM_FAILURE);
	}

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_NETIF_FOUND),
		    METHOD_NAME, targetipaddr);
		exit(ADM_FAILURE);
	}

	err = adm_args_geta(outargs, SYS_NETMASK_PAR, ADM_STRING, &argp);
	netmask = strdup(argp->valuep);

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	interfaceipaddr_binary = inet_addr(interfaceipaddr);
	targetipaddr_binary = inet_addr(targetipaddr);
	netmask_binary = inet_addr(netmask);

	if ((interfaceipaddr_binary & netmask_binary) !=
	    (targetipaddr_binary & netmask_binary)) {
		if (interfaceipaddr)
			free (interfaceipaddr);
		if (netmask)
			free (netmask);
		if (interfaceipname)
			free (interfaceipname);
		return (SYS_RET_NO_CLIENT_MATCH);
	}

	/*
	 * we found the right interface, 
	 * so look up information about it and return it to caller
	 *
	 * look in local /etc file no matter what "nameservice"
	 * was specified - it's faster and more reliable - entries
	 * will never be wrong else the system wouldn't have
	 * booted up sucessfully
	 */
	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
	    strlen(DB_VAL_NS_UFS), DB_VAL_NS_UFS);
	if (strlen(interfaceipaddr))
		adm_args_puta(inargs, DB_IPADDR_PAR, ADM_STRING,
		    strlen(interfaceipaddr), interfaceipaddr);

	err = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, DB_GET_HOSTS_MTHD,
		    errbuf->message);
		exit(ADM_FAILURE);
	}

	if (((adm_args_htype(outargs) & ADM_FORMATTED) == 0)
	    || ((adm_args_geta(outargs, DB_SRCH_RES_PAR, ADM_STRING, &argp) == ADM_SUCCESS) 
	      && (strcmp(argp->valuep, DB_VAL_SRCH_NOTFOUND) == 0))) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
		    METHOD_NAME,
		    interfaceipaddr);
		exit(ADM_FAILURE);
	}

	err = adm_args_geta(outargs, DB_HOSTNAME_PAR, ADM_STRING, &argp);
	interfaceipname = strdup(argp->valuep);

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	*result_interfaceipname = interfaceipname;
	*result_interfaceipaddr = interfaceipaddr;

	/*
	 * don't free the memory for the interfaceipname string
	 * or the interfaceipaddr string since we've passed
	 * pointers to those back to our caller
	 */
	if (netmask)
		free (netmask);
	return (SYS_RET_CLIENT_MATCH);
}
