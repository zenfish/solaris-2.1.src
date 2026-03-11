#ident "@(#)show_all_clients.c 1.13 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <string.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <regexpr.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "string_op.h"


#define METHOD_NAME SYS_SHOW_ALL_CLIENTS_MTHD

#define TABLE_INCR 100
#define N_HOSTS_LIMIT 10000

typedef char * name_t;
typedef name_t nametable_t[];

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */

static current_table_size = 0;
static next_table_size = TABLE_INCR;
static nametable_t * table_pointer;
static current_entries = 0;

static int
add_to_table(const name_t hostname)
{ 
	if ((current_entries + 1) > current_table_size) { 
		if ((table_pointer = (nametable_t *)realloc(table_pointer,
		    (sizeof(name_t) * next_table_size))) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
			    METHOD_NAME);
			exit(ADM_FAILURE);
		} else {
			current_table_size = next_table_size; 
			next_table_size *= 2; 
		}
#ifdef DEBUG
		printf("hostname table enlarged, now can contain %d entries\n",
		    current_table_size);
		fflush(stdout);
#endif
	}
	(*table_pointer)[current_entries++] = strdup(hostname); 
	return(0);
}
 
static int
compare_entries(const void * const entry1, const void * const entry2)
{
	return(strcmp(*((name_t *)entry1), *((name_t *)entry2)));
}

main()
{
	/* working storage */
	Adm_data *inargs, *outargs;
	Adm_data *inargs_list, *outargs_list;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	int len;
	char *matchstring;
	char workbuffer[SYS_MAXLINELEN];
	int client_deemed_unreachable = 0;
	char *bootparams_files;
	char *bootparams_uniqueservername;
	char *bootparams_sharedservername;
	char *bootparams_rootpath;
	char *bootparams_swappath;
	char *bootparams_dumppath;
	char *bootparams_execpath;
	char *bootparams_kvmpath;
	char *slashp, *maxmatchp, *divisionp;
	int items, errors;
	char *previous_hostname;
	name_t * entry;

	/* input parameters */
	char *namingserv;	/* Nameservice flag */
	int namingserv_flag;	/* Bitmask of nameservices */
	char *domain;		/* NIS domain to search in */
	char *db_hostname;	/* hostname for ufs database */
	char *database_host;		/* local version for use by adm_perf_mthd() */
	char *printable_database_host;	/* local version for use by adm_err_setf() */

	/* output parameters */
	char *hostname;		/* Name of host */
#ifdef IPADDR
	char *ipaddr;
#endif
#ifdef ETHERADDR
	char *etheraddr;
#endif
	char *run_hostname;
	char *install_hostname;
	char *clienttype;

	timestamp("entering show_all_clients", "", TS_NOELAPSED);
	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* all failures during parameter parsing are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* finish initializing working storage */
	if ((table_pointer =
	    (nametable_t *)malloc(sizeof(name_t) * next_table_size)) == NULL) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
		    METHOD_NAME);
		exit(ADM_FAILURE);
	} else {
		current_table_size = next_table_size;
		next_table_size *= 2;
	}
#ifdef DEBUG
	printf("table_pointer initialized with malloc(), initially %d entries\n",
	    current_table_size);
	fflush(stdout);
#endif
	/* Parse required argument params from command line */

	/*
	 * get strings that describe which database we should use
	 *
	 * if any of these are not valid the subroutine will issue
	 * an error message and exit(ADM_FAILURE) directly without
	 * ever returning here
	 */
	get_db_strings(METHOD_NAME, &namingserv, &namingserv_flag,
	    &domain, &db_hostname);

	timestamp("done parsing input parameters", "", TS_NOELAPSED);
	/* finished getting parameters from invoker */

	/* initialize local versions of parameters */
	if (db_hostname && *db_hostname &&
	    strcmp(db_hostname, thishost) != 0) {
		database_host = db_hostname;
		printable_database_host = db_hostname;
	} else {
		database_host = ADM_LOCALHOST;
		printable_database_host = thishost;
	}

	/* get all entries from bootparams and loop through them */

	inargs_list = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs_list, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domain))
		adm_args_puta(inargs_list, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domain), domain);
	if (strlen(db_hostname))
		adm_args_puta(inargs_list, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(db_hostname), db_hostname);

	err = adm_perf_method(DB_LIST_BOOTPARAMS_MTHD, inargs_list,
	    &outargs_list, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS);
	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME, DB_LIST_BOOTPARAMS_MTHD,
		    printable_database_host, errbuf->message);
		/* note error but do not give up */
	}
	timestamp("done fetching bootparams list", "", TS_NOELAPSED);

	items = 0;
	errors = 0;
	previous_hostname = "";
	do {
		if (errors > 10)
			break;	/* protect ourselves against looping */
		/* fetch the information from this row */

		if ((adm_args_geta(outargs_list, DB_HOSTNAME_PAR,
		    ADM_STRING, &argp) == ADM_SUCCESS) &&
		    (argp->valuep) &&
		    (strlen(argp->valuep) != 0)) {
			hostname = strdup(argp->valuep);
		} else {
			++errors;
			hostname = UNKNOWN;
			continue;
		}

		if (strcmp(previous_hostname, hostname) == 0) {
			++errors;
			continue;
		} else {
			previous_hostname = hostname;
		}

		if ((adm_args_geta(outargs_list, DB_FS_PAR, ADM_STRING, &argp)
		    == ADM_SUCCESS) && 
		    (argp->valuep) && (strlen(argp->valuep) != 0)) {
			/* retrieved a non-empty datum */
			bootparams_files = strdup(argp->valuep);
			/*
			 * Parse the retrieved information into smaller 
			 * pieces that we can use.
			 */
			err = parse_bootparams_entry(bootparams_files,
			    &bootparams_uniqueservername,
			    &bootparams_sharedservername,
			    &bootparams_rootpath,
			    &bootparams_swappath, &bootparams_dumppath,
			    &bootparams_execpath, &bootparams_kvmpath);

			if (err != 0) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_NO_SERVER),
				    METHOD_NAME, hostname);
			}
		} else {
			/* datum was empty */
			bootparams_files = NONE;
			bootparams_uniqueservername = NONE;
			bootparams_sharedservername = NONE;
			bootparams_rootpath = NONE;
			bootparams_swappath = NONE;
			bootparams_dumppath = NONE;
			bootparams_execpath = NONE;
			bootparams_kvmpath = NONE;
		}

#ifdef IPADDR
#define NEEDARGS	1
#else
#ifdef ETHERADDR
#define NEEDARGS	1
#endif
#endif

#ifdef NEEDARGS
		/*
		 * This same input arg struct will be used 
		 * for several submethod calls
		 */
		inargs = adm_args_newh();
		if (strlen(hostname))
			adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(hostname), hostname);
		if (strlen(namingserv))
			adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
			    strlen(namingserv), namingserv);
		if (strlen(domain))
			adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
			    strlen(domain), domain);
		if (strlen(db_hostname))
			adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(db_hostname), db_hostname);
#endif

#ifdef IPADDR
		/*
		 * Get client's IP address
		 */
		ipaddr = UNKNOWN;
		err = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, database_host,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_GET_HOSTS_MTHD,
			    printable_database_host, errbuf->message);
		} else if (adm_args_geta(outargs, DB_IPADDR_PAR,
		    ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
		} else {
			ipaddr = strdup(argp->valuep);
		}
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
#endif

#ifdef ETHERADDR
		/*
		 * Get client's Ethernet address
		 */
		etheraddr = UNKNOWN;
		err = adm_perf_method(DB_GET_ETHERS_MTHD, inargs,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, database_host,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_GET_ETHERS_MTHD,
			    printable_database_host, errbuf->message);
		} else if (adm_args_geta(outargs, DB_ETHERADDR_PAR,
		    ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
		} else {
			etheraddr = strdup(argp->valuep);
		}
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
#endif

#ifdef NEEDARGS
		adm_args_freeh(inargs);
#endif

		/* done obtaining and parsing additional info from bootparams database */

		/* now process it into something meaningful */

#ifdef DEBUG
		printf("values obtained for host %s: "
		    "bootparams_uniqueservername = \"%s\", "
		    "bootparams_sharedservername = \"%s\", \n",
		    hostname,
		    bootparams_uniqueservername, bootparams_sharedservername);
		fflush(stdout);
		printf("bootparams_rootpath = \"%s\", "
		    "bootparams_swappath = \"%s\", "
		    "bootparams_dumppath = \"%s\", "
		    "bootparams_execpath = \"%s\", "
		    "bootparams_kvmpath = \"%s\"\n",
		    bootparams_rootpath,
		    bootparams_swappath, bootparams_dumppath,
		    bootparams_execpath, bootparams_kvmpath);
		fflush(stdout);
#endif
		run_hostname = UNKNOWN;
		install_hostname = NONE;
		clienttype = UNKNOWN;
		matchstring = compile("../export/exec/kvm/..", NULL, NULL);
		if (step(bootparams_rootpath, matchstring) &&
		    (strcmp(bootparams_swappath, NONE) == 0) &&
		    (strcmp(bootparams_dumppath, NONE) == 0)) {
			/* judging from pathname this is an "install" client */
			install_hostname = bootparams_uniqueservername;
			clienttype = SYS_VAL_CLIENTTYPE_DATALESS_OR_DISKFULL;
#ifdef DEBUG
			printf("matched test a, install_hostname set\n");
			fflush(stdout);
#endif
		} else {
			install_hostname = NONE;
#ifdef DEBUG
			printf("did not match test a, install_hostname NONE\n");
			fflush(stdout);
#endif
		}
		if (matchstring)
			free(matchstring);

		if ((strcmp(install_hostname, NONE) == 0) &&
		    (strcmp(bootparams_rootpath, NONE) != 0) &&
		    (strcmp(bootparams_rootpath, UNKNOWN) != 0) &&
		    (strcmp(bootparams_rootpath, LOCAL) != 0)) {
			run_hostname = bootparams_uniqueservername;
			clienttype = SYS_VAL_CLIENTTYPE_DISKLESS;
#ifdef DEBUG
			printf("matched test 1, DISKLESS\n");
			fflush(stdout);
#endif
		} else if ((strcmp(bootparams_execpath, NONE) != 0) &&
		    (strcmp(bootparams_execpath, UNKNOWN) != 0) &&
		    (strcmp(bootparams_execpath, LOCAL) != 0)) {
			run_hostname = bootparams_sharedservername;
			clienttype = SYS_VAL_CLIENTTYPE_DATALESS;
#ifdef DEBUG
			printf("matched test 2, set to DATALESS\n");
			fflush(stdout);
#endif
		} else if ((strcmp(bootparams_execpath, LOCAL) == 0) &&
		    ((strcmp(bootparams_swappath, NONE) == 0) ||
		    (strcmp(bootparams_swappath, UNKNOWN) == 0) ||
		    (strcmp(bootparams_swappath, LOCAL) == 0)) &&
		    ((strcmp(bootparams_rootpath, NONE) == 0) ||
		    (strcmp(bootparams_rootpath, UNKNOWN) == 0) ||
		    (strcmp(bootparams_rootpath, LOCAL) == 0))) {
			run_hostname = NONE;
			clienttype = SYS_VAL_CLIENTTYPE_DISKFULL;
#ifdef DEBUG
			printf("matched test 3, set to DISKFULL\n");
			fflush(stdout);
#endif
		} else if (((strcmp(bootparams_rootpath, NONE) == 0) ||
		    (strcmp(bootparams_rootpath, LOCAL) == 0)) ||
		    ((strcmp(install_hostname, NONE) != 0) &&
		    (strcmp(install_hostname, UNKNOWN) != 0))) {
			clienttype = SYS_VAL_CLIENTTYPE_DATALESS_OR_DISKFULL;
#ifdef DEBUG
			printf("matched test 4, set to DATALESS/DISKFULL\n");
			fflush(stdout);
#endif
		}
#ifdef DEBUG
		printf("\n");
		fflush(stdout);
#endif

		/* done munging information */

		/* remember what we've done */
		add_to_table(hostname);

		/* finally pass all this info back to our invoker */

		adm_args_set(SYS_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
#ifdef IPADDR
		adm_args_set(SYS_IPADDR_PAR, ADM_STRING,
		    strlen(ipaddr), ipaddr);
#endif
#ifdef ETHERADDR
		adm_args_set(SYS_ETHERADDR_PAR, ADM_STRING,
		    strlen(etheraddr), etheraddr);
#endif
		adm_args_set(SYS_RUN_HOSTNAME_PAR, ADM_STRING,
		    strlen(run_hostname), run_hostname);
		adm_args_set(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
		    strlen(install_hostname), install_hostname);
		adm_args_set(SYS_CLIENTTYPE_PAR, ADM_STRING,
		    strlen(clienttype), clienttype);

		adm_args_markr();

	} while ((++items < N_HOSTS_LIMIT) &&
	    ((err = adm_args_nextr(outargs_list)) == ADM_SUCCESS));

	sprintf(workbuffer, "totalitems=%d, "
	    "erritems=%d, last adm_args_nextr()= %d, "
	    "lastname=\"%s\"\n",
	    items, errors, err, previous_hostname);
	timestamp("finished parsing host info from bootparams", workbuffer, TS_NOELAPSED);

	/* sort list so we can search it quickly using bsearch() */
	qsort(*table_pointer, current_entries, sizeof(name_t), compare_entries);

	timestamp("finished sorting list of hosts from bootparams", "", TS_NOELAPSED);

	/* get all entries from hosts and loop through them */

	inargs_list = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs_list, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domain))
		adm_args_puta(inargs_list, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domain), domain);
	if (strlen(db_hostname))
		adm_args_puta(inargs_list, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(db_hostname), db_hostname);

	err = adm_perf_method(DB_LIST_HOSTS_MTHD, inargs_list,
	    &outargs_list, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS);
	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME, DB_LIST_HOSTS_MTHD,
		    printable_database_host, errbuf->message);
		/* note error but do not give up */
	}
	timestamp("done fetching hosts list", "", TS_NOELAPSED);

	items = 0;
	errors = 0;
	previous_hostname = "";
	do {
		if (errors > 10)
			break;	/* protect ourselves against looping */
		/* fetch the information from this row */

		if ((adm_args_geta(outargs_list, DB_HOSTNAME_PAR,
		    ADM_STRING, &argp) == ADM_SUCCESS) &&
		    (argp->valuep) &&
		    (strlen(argp->valuep) != 0)) {
			hostname = strdup(argp->valuep);
		} else {
			++errors;
			hostname = UNKNOWN;
			continue;
		}

		if (strcmp(previous_hostname, hostname) == 0) {
			++errors;
			continue;
		} else {
			previous_hostname = hostname;
		}

#ifdef DEBUG
		printf("going to call bsearch(\"%s\", ...)\n", hostname);
		fflush(stdout);
#endif
		entry = &hostname;
		if (bsearch(entry, *table_pointer, current_entries,
		    sizeof(name_t), compare_entries) != NULL)
			continue;	/* this host was in bootparams */
#ifdef IPADDR
		/*
		 * Get client's IP address
		 */
		if (adm_args_geta(outargs_list, DB_IPADDR_PAR,
		    ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
		} else {
			ipaddr = strdup(argp->valuep);
		}
#endif

#ifdef ETHERADDR
		/*
		 * Get client's Ethernet address
		 */
		inargs = adm_args_newh();
		if (strlen(hostname))
			adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(hostname), hostname);
		if (strlen(namingserv))
			adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
			    strlen(namingserv), namingserv);
		if (strlen(domain))
			adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
			    strlen(domain), domain);
		if (strlen(db_hostname))
			adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(db_hostname), db_hostname);
		etheraddr = UNKNOWN;
		err = adm_perf_method(DB_GET_ETHERS_MTHD, inargs,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, database_host,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_GET_ETHERS_MTHD,
			    printable_database_host, errbuf->message);
		} else if (adm_args_geta(outargs, DB_ETHERADDR_PAR,
		    ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
		} else {
			etheraddr = strdup(argp->valuep);
		}
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
#endif
		/* done obtaining and parsing additional info from host database */

		run_hostname = UNKNOWN;
		install_hostname = UNKNOWN;
		clienttype = UNKNOWN;

		/* finally pass all this info back to our invoker */

		adm_args_set(SYS_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
#ifdef IPADDR
		adm_args_set(SYS_IPADDR_PAR, ADM_STRING,
		    strlen(ipaddr), ipaddr);
#endif
#ifdef ETHERADDR
		adm_args_set(SYS_ETHERADDR_PAR, ADM_STRING,
		    strlen(etheraddr), etheraddr);
#endif
		adm_args_set(SYS_RUN_HOSTNAME_PAR, ADM_STRING,
		    strlen(run_hostname), run_hostname);
		adm_args_set(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
		    strlen(install_hostname), install_hostname);
		adm_args_set(SYS_CLIENTTYPE_PAR, ADM_STRING,
		    strlen(clienttype), clienttype);

		adm_args_markr();

	} while ((++items < N_HOSTS_LIMIT) &&
	    ((err = adm_args_nextr(outargs_list)) == ADM_SUCCESS));

	sprintf(workbuffer, "totalitems=%d, "
	    "erritems=%d, last adm_args_nextr()= %d, "
	    "lastname=\"%s\"\n",
	    items, errors, err, previous_hostname);
	timestamp("finished parsing host info from hosts", workbuffer, TS_NOELAPSED);

	timestamp("exiting show_all_clients", "", TS_ELAPSED);
	exit(ADM_SUCCESS);
}
