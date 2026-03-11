#ident "@(#)add.c 1.2 91/12/09 SMI"


/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */



/*
 * Main routine for processing an add request. This handles all the
 * logic for putting up the appropriate screens and making the
 * method calls to do the add.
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
static	void	parse_os_release();
	void	get_localhostname();

/*
 * Local routines
 */

/*
 * Externals referenced.
 */
extern	int	errno;


int
addit(name_service, domainname)
	char *name_service, *domainname;
{
	Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;
	int	client_type, clienttype_item;
	int	net_install, netinstall_item;
	int	tz_item, region_item;
	char	hostname[MAX_HOSTNAME+1], ip_addr[MAX_IPADDR+1];
	char	media_server[MAX_HOSTNAME+1], os_release[MAX_OS_RELEASE+1];
	char	ether_addr[MAX_IPADDR+1];
	char	timezone[MAX_TZ+3];
	char	localhost[MAX_HOSTNAME+1];
	char	file_server[MAX_HOSTNAME+1];
	char	root_path[MAXPATHLEN+1], swap_path[MAXPATHLEN+1]; 
	char	tmp_root_path[MAXPATHLEN+1], tmp_swap_path[MAXPATHLEN+1]; 
	char	swap_size[MAX_SIZE+1];
	char	core_path[MAXPATHLEN+1], core_size[MAX_SIZE+1];
	char	term_type[MAX_TERM+1];
	char	cpu_type[MAX_CPU], arch[MAX_ARCH], os_name[MAX_OSNAME]; 
	char	os_version[MAX_OSVER];
	char	ct[MAXSTR], errmess[MAXPATHLEN];
	int	row, numlines;

	adm_init();     /* give framework a hook */

        /* all failures are clean until further notice */
        adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* 
	 * Start by setting default values.
	 */

	/* 
	 * Set the default fileserver to be the local system.
	 */
	get_localhostname(localhost, MAXPATHLEN+1);
	strcpy(file_server,localhost);
	strcpy(media_server,localhost);

	/*
	 * Set all other default values.
	 */
	hostname[0] = NULL;
	ether_addr[0] = NULL;
	ip_addr[0] = NULL;
	tz_item = 0;
	region_item = 0;
	netinstall_item = 0;
	clienttype_item = 0;
	strcpy(os_release,DEFAULT_OS_RELEASE);
	strcpy(tmp_root_path,DEFAULT_ROOTPATH);
	strcpy(tmp_swap_path,DEFAULT_SWAPPATH);
	strcpy(swap_size,DEFAULT_SWAPSIZE);
	strcpy(term_type,DEFAULT_TERMTYPE);
	strcpy(core_path,DEFAULT_COREPATH);
	strcpy(core_size,DEFAULT_CORESIZE);

	/*
	 * The first piece of information we need is the client type.
	 */
	if(prompt_client_type(&client_type) == RETURN_TO_MAIN)
		return;

	/*
	 * Next we need the network information that is common across
	 * across all client types.
	 */
	if(prompt_netinfo(hostname, ip_addr, ether_addr) == RETURN_TO_MAIN)
		return;

	/*
	 * Next deal with the timezone region and timezone.
	 */
	if(prompt_timezone(timezone, &region_item, &tz_item) == RETURN_TO_MAIN)
		return;

	/*
	 * Now do the clienttype-specific things...
	 */
	switch(client_type) {

	case STANDALONE:
		strcpy(ct,SYS_VAL_CLIENTTYPE_DISKFULL);
		if(prompt_netinstall(&net_install)== RETURN_TO_MAIN)
			return;

		/*
		 * If setting up for remote install, ask for additional info
		 */
		cpu_type[0] = arch[0] = os_name[0] = os_version[0] = NULL;

		if(net_install == INSTALL_REMOTE) {

			if(prompt_remoteinfo(media_server, os_release) ==
				RETURN_TO_MAIN)
				return;
			parse_os_release(os_release, cpu_type, arch, os_name, 
				os_version);
		} else {
			media_server[0] = NULL;
			os_release[0] = NULL;
		}

		file_server[0] = root_path[0] = NULL;
		core_path[0] = swap_path[0] = swap_size[0] = core_size[0] = NULL;
		term_type[0] = NULL;
		
		break;

	case DISKLESS:
		strcpy(ct,SYS_VAL_CLIENTTYPE_DISKLESS);
		if(prompt_diskless(file_server, os_release, tmp_root_path,
			tmp_swap_path, swap_size) == RETURN_TO_MAIN)
			return;
		sprintf(root_path,"%s/%s",tmp_root_path,hostname);
		sprintf(swap_path,"%s/%s",tmp_swap_path,hostname);

		/*
		 * Parse the os release specifed by the user 
		 * into separate fields.
		 */
		cpu_type[0] = arch[0] = os_name[0] = os_version[0] = NULL;
		parse_os_release(os_release, cpu_type, arch, os_name, 
			os_version);

		/*
		 * If this is a 4.x system, ask for terminal type.
		 */
		if((!strcmp(os_name,SUNOS)) && (os_version[0] == SUNOS_4X)) {
			if(prompt_termtype(term_type) == RETURN_TO_MAIN)
				return;
			core_path[0] = core_size[0] = NULL;
		} else {

			/*
		 	 * This is a 5.0 system, ask for core path and size.
		 	 */
			if(prompt_morediskless(core_path, core_size) ==
				RETURN_TO_MAIN)
				return;
			term_type[0] = NULL;
		}

		media_server[0] = NULL;
		break;

	case DATALESS:
		strcpy(ct,SYS_VAL_CLIENTTYPE_DATALESS);
		if(prompt_netinstall(&net_install) ==
			RETURN_TO_MAIN)
			return;

		/*
		 * If setting up for remote install, ask for additional info
		 */
		if(net_install == INSTALL_REMOTE) {

			if(prompt_remoteinfo(media_server, os_release) ==
				RETURN_TO_MAIN)
				return;
		} else
			media_server[0] = NULL;

		if(prompt_dataless(file_server, os_release) == RETURN_TO_MAIN)
			return;
		cpu_type[0] = arch[0] = os_name[0] = os_version[0] = NULL;
		parse_os_release(os_release, cpu_type, arch, os_name, 
			os_version);
		root_path[0] = NULL;
		core_path[0] = swap_path[0] = swap_size[0] = core_size[0] = NULL;
		term_type[0] = NULL;
		break;

	default:
		break;
	}

	/*
	 * Now we have all the information, perform the add.
	 */
	clear();

        print_message(SMSG(TAG(ADD_IN_PROGRESS)), 0, 0, 0);
	
        /* 
         * Set up the input values.
         */
        inargs = adm_args_newh();

        adm_args_puta(inargs, SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
                strlen(media_server), media_server);

        adm_args_puta(inargs, SYS_CLIENTTYPE_PAR, ADM_STRING,
                strlen(ct), ct);

        adm_args_puta(inargs, SYS_RUN_HOSTNAME_PAR, ADM_STRING,
                strlen(file_server), file_server);

        adm_args_puta(inargs, SYS_HOSTNAME_PAR, ADM_STRING,
                strlen(hostname), hostname);

        adm_args_puta(inargs, IPADDR_PAR, ADM_STRING,
                strlen(ip_addr), ip_addr);

        adm_args_puta(inargs, ETHERADDR_PAR, ADM_STRING,
                strlen(ether_addr), ether_addr);

        adm_args_puta(inargs, TIMEZONE_PAR, ADM_STRING,
                strlen(timezone), timezone);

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

        adm_args_puta(inargs, SYS_ROOTPATH_PAR, ADM_STRING,
                strlen(root_path), root_path);

        adm_args_puta(inargs, SYS_SWAPPATH_PAR, ADM_STRING,
                strlen(swap_path), swap_path);

        adm_args_puta(inargs, SYS_SWAPSIZE_PAR, ADM_STRING,
                strlen(swap_size), swap_size);

        adm_args_puta(inargs, SYS_DUMPPATH_PAR, ADM_STRING,
                strlen(core_path), core_path);

        adm_args_puta(inargs, SYS_DUMPSIZE_PAR, ADM_STRING,
                strlen(core_size), core_size);

        adm_args_puta(inargs, SYS_EXECPATH_PAR, ADM_STRING,
                0, NULL);

        adm_args_puta(inargs, SYS_KVMPATH_PAR, ADM_STRING,
                0, NULL);

        adm_args_puta(inargs, SYS_SHAREPATH_PAR, ADM_STRING,
                0, NULL);

        adm_args_puta(inargs, SYS_TERM_PAR, ADM_STRING,
                strlen(term_type), term_type);

        adm_args_puta(inargs, SYS_RUN_HIERARCHY_PAR, ADM_STRING,
                0, NULL);

        adm_args_puta(inargs, SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
                0, NULL);

        adm_args_puta(inargs, SYS_CD_DEVICE_PAR, ADM_STRING,
                0, NULL);

        adm_args_puta(inargs, SYS_IMPLEMENTATION_ARCH_PAR, ADM_STRING,
                strlen(arch), arch);

        adm_args_puta(inargs, SYS_INSTRUCTION_SET_PAR, ADM_STRING,
                strlen(cpu_type), cpu_type);

        adm_args_puta(inargs, SYS_OS_NAME_PAR, ADM_STRING,
                strlen(os_name), os_name);

        adm_args_puta(inargs, SYS_OS_VERSION_PAR, ADM_STRING,
                strlen(os_version), os_version);

        outargs = NULL;
        errbuf = NULL;
        if (adm_perf_method(SYS_ADDCLIENT_MTHD, inargs,
                            &outargs, &errbuf, ADM_CLASS, CL_SYSTEM,
                            ADM_HOST, ADM_LOCALHOST,
                            ADM_ENDOPTS) != ADM_SUCCESS) {
 
                /*
                 * Show error here.
                 */
 
		clear();

                row = 0;
                print_message(SMSG(TAG(ADD_FAILED_HEADER)), row, &numlines, 0);
                row = row + numlines + 2;
 
                sprintf(errmess,SMSG(TAG(ADD_FAILED)),hostname,errbuf->message);       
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
                prompt_error(TAG(ADD_SUCCEEDED),
                        &row, TAG(BLANK_LINE), NULL);
	}

	return;
}

static void
parse_os_release(os_release, cpu_type, arch, os_name, os_version)
	char *os_release, *cpu_type, *arch, *os_name, *os_version;
{
	sscanf(os_release,"%s %s %s %s",cpu_type, arch, os_name,
		os_version);
	return;
}

void
get_localhostname(hostname, buflen)
char *hostname;
int buflen;
{
	*hostname = NULL;
	sysinfo(SI_HOSTNAME, hostname, (long) buflen);

	return;
}

void
get_localdomainname(domainname, buflen)
char *domainname;
int buflen;
{
        *domainname = NULL;
        sysinfo(SI_SRPC_DOMAIN, domainname, (long) buflen);

        return;
}

