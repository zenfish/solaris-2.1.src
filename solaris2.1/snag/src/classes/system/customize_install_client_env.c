#ident "@(#)customize_install_client_env.c 1.12 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * customize_install_client_env
 *
 * Administrative method to completely tailor the setup
 * of the install client's system for later booting from
 * install media such as a CD.  
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "string_op.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "cl_install_parms.h"


#define EXECUTABLE_NAME SYS_CUSTOMIZE_INSTALL_CLIENT_ENV_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *clientname;
	char *clientipaddr;
	char *clientaliases = "";
	char *clientcomment = "";
	char *clientnet = "";
	char *clientnetmask= "";
	char *clientnetmaskcomment = "";
	char *servername;
	char *serveripaddr;
	char *serveraliases = "";
	char *servercomment = "";
	char *servernet = "";
	char *servernetmask = "";
	char *servernetmaskcomment = "";
	char *hierarchy;
	char *namingserv;
	int namingserv_flag;
	char *domain;
	char *db_hostname;	/* hostname for ufs database */
	char *database_host;		/* local version for use by adm_perf_mthd() */
	char *printable_database_host;	/* local version for use by adm_err_setf() */
	char *instruction_set;
	char *implementation_arch;
	char *os_name;
	char *os_version;
	char *clienttype;
	char configfilename[SYS_MAXLINELEN];
	FILE *config;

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

	/* Get the client's hostname - no default */

	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientname = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the client's ip address - no default */

	if (adm_args_geti(SYS_IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientipaddr = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the server's hostname - no default */

	if (adm_args_geti(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		servername = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the server's IP address if it's available
	 * (if not, we'll look it up ourselves
	 */
	if ((adm_args_geti(SYS_INSTALL_IPADDR_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
	    && (argp->valuep) && (*(argp->valuep)))
		serveripaddr = argp->valuep;
	else
		serveripaddr = "";

	/*
	 * get strings that describe which database we should use
	 *
	 * if any of these are not valid the subroutine will issue
	 * an error message and exit(ADM_FAILURE) directly without
	 * ever returning here
	 */
	get_db_strings(METHOD_NAME, &namingserv, &namingserv_flag,
	    &domain, &db_hostname);

	/* Get the client's architecture - no default */

	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
		exit(ADM_FAILURE);
	}

	/* Get the mount point for the CD - default to standard place */

	if (adm_args_geti(SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
	    &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_INSTALL_HIERARCHY_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		hierarchy = argp->valuep;
	else
		hierarchy = "";

	/* 
	 * call subroutine to check value of hierarchy and
	 * to set a default if needed
	 */

	default_install_paths(METHOD_NAME, NULL,
	    instruction_set, implementation_arch, os_name, os_version,
	    &hierarchy, NULL, NULL);

	/* set up locally usable versions of parameters */
	if (db_hostname && *db_hostname &&
	    strcmp(db_hostname, thishost) != 0) {
		database_host = db_hostname;
		printable_database_host = db_hostname;
	} else {
		database_host = ADM_LOCALHOST;
		printable_database_host = thishost;
	}

	/*
	 * Get any necessary info that wasn't supplied as an input parameter.
	 * This includes the server's ip address, relevant netmasks, 
	 */

	inargs = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domain))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domain), domain);
	if (strlen(db_hostname))
		adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(db_hostname), db_hostname);

	/* /*
	/*  * trial code disabled
	/*  *
	/*  * we shouldn't expect NIS map to be up to date yet,
	/*  * and should make do with the info passed in to us
	/*  * (e.g. client's IPADDR)
	/*  * also, since we offer no easy interface to add
	/*  * aliases or comments, propagating them from existing
	/*  * databases into new files seems silly
	/*  */
	/* clientaliases = "";
	/* clientcomment = "";
	/* adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
	/*     strlen(clientname), clientname);
	/* if (adm_perf_method(DB_GET_HOSTS_MTHD, inargs, &outargs, &errbuf,
	/*     ADM_CLASS, DB_CLASS,
	/*     ADM_HOST, database_host,
	/*     ADM_ENDOPTS)
	/*     == ADM_SUCCESS) {
	/* 	if ((adm_args_geta(outargs, DB_ALIASES_PAR, ADM_STRING, &argp)
	/* 	    == ADM_SUCCESS)
	/* 	    && argp->valuep && *(argp->valuep)
	/* 	    && strcmp(argp->valuep, " ") != 0)
	/* 		clientaliases = strdup(argp->valuep);
	/* 	if ((adm_args_geta(outargs, DB_COMMENT_PAR, ADM_STRING, &argp)
	/* 	    == ADM_SUCCESS)
	/* 	    && argp->valuep && *(argp->valuep))
	/* 		clientcomment = struncomment(argp->valuep);
	/* }
	 */

	if (strlen(serveripaddr) == 0) {
		/*
		 * none was passed in, so we have to look one up
		 */
		adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(servername), servername);
		if (adm_perf_method(DB_GET_HOSTS_MTHD, inargs, &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, database_host,
		    ADM_ENDOPTS)
		    == ADM_SUCCESS) {
			if ((adm_args_geta(outargs, DB_IPADDR_PAR,
			    ADM_STRING, &argp) == ADM_SUCCESS)
			    && argp->valuep && *(argp->valuep))
				serveripaddr = strdup(argp->valuep);
			if ((adm_args_geta(outargs, DB_ALIASES_PAR,
			    ADM_STRING, &argp) == ADM_SUCCESS)
			    && argp->valuep && *(argp->valuep)
			    && strcmp(argp->valuep, " ") != 0)
				serveraliases = strdup(argp->valuep);
			if ((adm_args_geta(outargs, DB_COMMENT_PAR,
			    ADM_STRING, &argp) == ADM_SUCCESS)
			    && argp->valuep && *(argp->valuep))
				servercomment = struncomment(argp->valuep);
		}
	}
	if (! (serveripaddr && strlen(serveripaddr))) {
		/* couldn't find server's ip addr, give up */
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
		    METHOD_NAME, servername);
		exit(ADM_FAILURE);
	}

	servernet = "";
	servernet = ip_addr_2_netnum(serveripaddr);
	/* crash-proof ourselves */
	if (servernet == NULL)
		servernet = "";
	adm_args_puta(inargs, DB_NETNUM_PAR, ADM_STRING,
	    strlen(servernet), servernet);
	servernetmask = "";
	servernetmaskcomment = "";
	if (adm_perf_method(DB_GET_NETMASKS_MTHD, inargs, &outargs, &errbuf,
	    ADM_CLASS, SYS_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS)
	    == ADM_SUCCESS) {
		if ((adm_args_geta(outargs, DB_NETMASK_PAR, ADM_STRING, &argp)
		    == ADM_SUCCESS)
		    && argp->valuep && *(argp->valuep)) {
			servernetmask = strdup(argp->valuep);
		}
		if ((adm_args_geta(outargs, DB_COMMENT_PAR, ADM_STRING, &argp)
		    == ADM_SUCCESS)
		    && argp->valuep && *(argp->valuep)) {
			servernetmaskcomment = struncomment(argp->valuep);
		}
	}

	/* /*
	/*  * trial code disabled
	/*  *
	/*  * server and client should always be on the same (sub)net
	/*  */
	/* clientnet = "";
	/* adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
	/*     strlen(clientname), clientname);
	/* clientnet = ip_addr_2_netnum(clientipaddr);
	/* /* crash-proof ourselves */
	/* if (clientnet == NULL)
	/*	clientnet = "";
	/* adm_args_puta(inargs, DB_NETNUM_PAR, ADM_STRING,
	/*     strlen(clientnet), clientnet);
	/* clientnetmask = "";
	/* clientnetmaskcomment = "";
	/* if (adm_perf_method(DB_GET_NETMASKS_MTHD, inargs, &outargs, &errbuf,
	/*     ADM_CLASS, DB_CLASS,
	/*     ADM_HOST, ADM_LOCALHOST,
	/*     ADM_ENDOPTS)
	/*     == ADM_SUCCESS) {
	/* 	if ((adm_args_geta(outargs, DB_NETMASK_PAR, ADM_STRING, &argp)
	/* 	    == ADM_SUCCESS)
	/* 	    && argp->valuep && *(argp->valuep))
	/* 		clientnetmask = strdup(argp->valuep);
	/* 	if ((adm_args_geta(outargs, DB_COMMENT_PAR, ADM_STRING, &argp)
	/* 	    == ADM_SUCCESS)
	/* 	    && argp->valuep && *(argp->valuep))
	/* 		clientcomment = struncomment(argp->valuep);
	/* }
	 */

	/*
	 * create and fill in the config file
	 *
	 * this file will be sourced by bcheckrc when the install
	 * client boots off the net
	 *
	 * it contains enough commands to get the client running
	 *
	 * all the files written to are really in tmpfs via
	 * symlinks on the CD
	 */
	sprintf(configfilename, "%s/config.%s",
	    SYS_TFTPBOOT_FULLPATH, clientipaddr);
	if ((config = fopen(configfilename, "w")) == NULL) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILEACCESS_FAILED),
		    METHOD_NAME, configfilename);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	fprintf(config, "## next lines contain enough info to get /usr mounted if /sbin/bpgetfile does not work\n");
	fprintf(config, "#Usrfs=\"%s:%s\"\n", servername, hierarchy);
	fprintf(config, "#echo \"%s %s %s # %s\" >> /etc/hosts\n",
	    serveripaddr, servername, serveraliases, servercomment);
	fprintf(config, "## following should be provided by sysIDtool\n");
	fprintf(config, "#echo \"%s %s\" >> /etc/hosts\n",
	    clientipaddr, clientname);
	fprintf(config, "#echo \"%s %s\" >> /etc/net/ticots/hosts\n",
	    clientname, clientname);
	fprintf(config, "#echo \"%s %s\" >> /etc/net/ticlts/hosts\n",
	    clientname, clientname);
	fprintf(config, "#echo \"%s %s\" >> /etc/net/ticotsord/hosts\n",
	    clientname, clientname);
	fprintf(config, "#echo \"%s\" > /etc/nodename\n", clientname);
	fprintf(config, "#echo \"%s\" > /etc/defaultrouter\n", servername);
	/*
	/* following code was never completed or thoroughly tested
	/* it shouldn't be needed anyway
	/* but we'll leave it here just in case
	/* if it turns out to be needed, then a) un-comment it,
	/* and b) complete it (e.g. the NIS+ part)
	/* [note that the NIS+ part _may_ not be needed; the
	/* NIS+ information may be available to the client via NIS
	/*
	/* if (namingserv_flag & SYS_NS_UFS_BIT) {
	/* 	/* do nothing */
	/* 	;
	/* }
	/* if (namingserv_flag & SYS_NS_NIS_BIT) {
	/* 	fprintf(config, "mkdir /var/yp/binding/%s\n", domain);
	/* 	fprintf(config, "echo \"%s\" >> /var/yp/binding/%s/ypservers\n",
	/* 	    servername, domain);
	/* }
	/* if (namingserv_flag & SYS_NS_NIS_PLUS_BIT) {
	/* 	/* need code here - Gary Owens?  Chuck McManis? */
	/* 	;
	/* }
	/* if (domain && (strlen(domain) > (size_t)0))
	/* 	fprintf(config, "echo \"%s\" > /etc/defaultdomain\n", domain);
	 */
	fprintf(config, "## following should not be needed since server is on same (sub)net\n");
	if (*servernet & *servernetmask)
		fprintf(config, "#echo \"%s %s %s\" >> /etc/netmasks\n", 
		    servernet, servernetmask,
		    strcomment(servernetmaskcomment));
	/* if (*clientnet & *clientnetmask & (strcmp(servernet, clientnet) != 0))
	/* 	fprintf(config, "#echo \"%s %s %s\" >> /etc/netmasks\n", 
	/* 	    clientnet, clientnetmask,
	/* 	    strcomment(clientnetmaskcomment));
	 */
	if (fclose(config) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILEACCESS_FAILED),
		    METHOD_NAME, configfilename);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	exit(ADM_SUCCESS);
}
