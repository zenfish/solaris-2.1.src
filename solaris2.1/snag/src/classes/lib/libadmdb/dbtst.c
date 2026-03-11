/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)dbtst.c	1.7	92/08/28 SMI"

#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <admin/adm_fw.h>
#include "cl_database_parms.h"
#include "admdb.h"
#include "admdb_impl.h"

#ifndef PERF_DEBUG
#include <sys/time.h>

static struct timeval ts_start, ts_now, ts_elapsed, ts_previous = { 0 };

enum { TS_NOELAPSED, TS_ELAPSED };

#define timestamp(message,variable,totalflag) {				\
		gettimeofday(&ts_now, "");				\
		if (ts_previous.tv_sec == 0) {				\
			/* first time */				\
			ts_start = ts_now;				\
			ts_elapsed = ts_now;				\
		} else {						\
			ts_elapsed.tv_sec =				\
			    (ts_now.tv_sec - ts_previous.tv_sec);	\
			ts_elapsed.tv_usec =				\
			    (ts_now.tv_usec - ts_previous.tv_usec);	\
		}							\
		if (ts_elapsed.tv_usec < 0) {				\
			ts_elapsed.tv_sec -= 1;				\
			ts_elapsed.tv_usec += 1000000L;			\
		} else if (ts_elapsed.tv_usec > 999999L) {		\
			ts_elapsed.tv_sec += 1;				\
			ts_elapsed.tv_usec -= 1000000L;			\
		}							\
		fprintf(stderr, 					\
		    "%9.1d.%03d %.80s %.80s\n", ts_elapsed.tv_sec,	\
		    (ts_elapsed.tv_usec/1000L),				\
		    message ? message : "(null)", variable);		\
		if ((totalflag) == TS_ELAPSED) {			\
			ts_previous = ts_start;				\
			ts_elapsed.tv_sec =				\
			    (ts_now.tv_sec - ts_previous.tv_sec);	\
			ts_elapsed.tv_usec =				\
			    (ts_now.tv_usec - ts_previous.tv_usec);	\
			if (ts_elapsed.tv_usec < 0) {			\
				ts_elapsed.tv_sec -= 1;			\
				ts_elapsed.tv_usec += 1000000L;		\
			} else if (ts_elapsed.tv_usec > 999999L) {	\
				ts_elapsed.tv_sec += 1;			\
				ts_elapsed.tv_usec -= 1000000L;		\
			}						\
			fprintf(stderr, 				\
			    "%9.1d.%03d Total Elapsed Time\n",		\
			    ts_elapsed.tv_sec,				\
			    (ts_elapsed.tv_usec/1000L));		\
		}							\
		ts_previous = ts_now;					\
		fflush(stderr);						\
	}
#endif /* ! PERF_DEBUG */

#define Usage "usage: %s -f <flags-value>] -t <table-index> -n <nameservice>\n\t [-p -o <file> -h <host> -d <domain> -r <repeat-cnt>] list|set|remove <match-args> <replace-args>\n"

main(int argc, char *argv[])
{

	int i;
	ulong_t ns;
	int status;
	Db_error *db_err;
	Table *tbl;
	int rows;
	extern char *optarg;
	extern int optind;
	int c;
	int dflg = 0;
	int fflg = 0;
	int hflg = 0;
	int nflg = 0;
	int oflg = 0;
	int pflg = 0;
	int tflg = 0;
	int rflg = 0;
	char *ofile = NULL;
	char *host = NULL;
	char *domain = NULL;
	char *nameservice = NULL;
	char *function;
	int table = -1;
	int flags = 0;
	int (*fn)(ulong_t, char *, char *, ulong_t, Db_error **, Table *, ...);
	struct tbl_trans_data *ttp;
	FILE *ofp;
	char **oa;
	char *args[MAX_ARGS];
	
	while ((c = getopt(argc, argv, "d:f:h:n:o:pr:t:")) != EOF)
		switch (c) {
		case 'd':
			++dflg;
			domain = optarg;
			break;
		case 'f':
			++fflg;
			flags = atoi(optarg);
			break;
		case 'h':
			++hflg;
			host = optarg;
			break;
		case 'n':
			++nflg;
			nameservice = optarg;
			break;
		case 'o':
			++oflg;
			ofile = optarg;
			break;
		case 'p':
			++pflg;
			break;
		case 'r':
			rflg = atoi(optarg);
			break;
		case 't':
			++tflg;
			table = atoi(optarg);
			break;
		case '?':
			fprintf(stderr, Usage, argv[0]);
			exit(2);
		}

	if (!nflg || !tflg) {
		fprintf(stderr, Usage, argv[0]);
		exit(2);
	}

	if (oflg) {
		if ((ofp = freopen(ofile, "w", stdout)) == NULL) {
			fprintf(stderr, "Unable to open %s\n", ofile);
			exit(1);
		}
	}

	if (!strcmp(nameservice, DB_VAL_NS_UFS))
		ns = DB_NS_UFS;
	else if (!strcmp(nameservice, DB_VAL_NS_NIS))
		ns = DB_NS_NIS;
	else if (!strcmp(nameservice, DB_VAL_NS_NIS_PLUS))
		ns = DB_NS_NISPLUS;
	else if (!strcmp(nameservice, DB_VAL_NS_ALL))
		ns = DB_NS_ALL;
	else {
		fprintf(stderr, "Illegal nameservice: %s\n", nameservice);
		exit(2);
	}

	if ((tbl = table_of_type(table)) == NULL) {
		fprintf(stderr, "Unable to create table structure.");
		exit(1);
	}
	ttp = adm_tbl_trans[table];
	
	function = argv[optind++];
	if (function == NULL) {
		fprintf(stderr, Usage , argv[0]);
		exit(2);
	}
	for (i = 0; i < MAX_ARGS; ++i)
		args[i] = NULL;
	i = 0;
	while (argv[optind] != NULL)
		args[i++] = argv[optind++];
	oa = &args[ttp->match_args.cnt];

do {	
	if (!pflg || oflg)
		timestamp("Starting", function, TS_NOELAPSED);
	if (!strcmp(function, "list") && !(flags & DB_LIST_SINGLE)) {
		status = list_table(ns, host, domain, flags, &db_err, tbl);
	} else if (!strcmp(function, "list") || !strcmp(function, "set")) {
		if (!strcmp(function, "set")) {
			fn = set_table_entry;
		} else {
			fn = list_table;
		}
		switch (table) {
		case DB_AUTO_HOME_TBL:
		case DB_BOOTPARAMS_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], &oa[0], &oa[1]);
			break;
		case DB_CRED_TBL:
		case DB_SERVICES_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], args[1], args[2], 
			    &oa[0], &oa[1], &oa[2], &oa[3], &oa[4]);
			break;
		case DB_ETHERS_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], args[1], &oa[0], &oa[1], 
			    &oa[2]);
			break;
		case DB_MAIL_ALIASES_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], &oa[0], &oa[1], &oa[2], &oa[3]);
			break;
		case DB_GROUP_TBL:
		case DB_HOSTS_TBL:
		case DB_NETWORKS_TBL:
		case DB_PROTOCOLS_TBL:
		case DB_RPC_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], args[1], &oa[0], &oa[1], 
			    &oa[2], &oa[3]);
			break;
		case DB_LOCALE_TBL:
		case DB_NETGROUP_TBL:
		case DB_NETMASKS_TBL:
		case DB_TIMEZONE_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], &oa[0], &oa[1], &oa[2]);
			break;
		case DB_PASSWD_TBL:
			status = (*fn)(ns, host, domain, flags, &db_err,
			    tbl, args[0], args[1], &oa[0], &oa[1], 
			    &oa[2], &oa[3], &oa[4], &oa[5], &oa[6], &oa[7],
			    &oa[8], &oa[9], &oa[10], &oa[11], &oa[12], &oa[13]);
			break;
		}
	} else if (!strcmp(function, "remove"))
		switch (ttp->match_args.cnt) {
		case 1:
			status = remove_table_entry(ns, host, domain, flags,
			    &db_err, tbl, args[0]);
			break;
		case 2:
			status = remove_table_entry(ns, host, domain, flags,
			    &db_err, tbl, args[0], args[1]);
			break;
		case 3:
			status = remove_table_entry(ns, host, domain, flags,
			    &db_err, tbl, args[0], args[1], 
			    args[2]);
			break;
		}
	else
		fprintf(stderr, "Illegal function: %s\n", function);

	if (!pflg || oflg)
		timestamp("Completed", function, TS_NOELAPSED);
	if (status < 0) {
		fprintf(stderr, "%s: %s\n", function, db_err->msg);
		exit (1);
	}

	if (!strcmp(function, "list") && (pflg || oflg)){
		if ((flags & DB_LIST_SINGLE)) {
			for (i = 0; i < ttp->io_args.cnt; ++i) {
				if (i != 0)
					putchar(ttp->tn.column_sep[0]); 
				if (oa[i] != NULL) {
					if ((ttp->tn.comment_sep != 
					    NULL) && 
					    (!strcmp(ttp->io_args.at[i].name, 
					    DB_COMMENT_PAR)))
						printf("%s", 
							ttp->tn.comment_sep);

					printf("%s", oa[i]);
				}
			}
			putchar('\n');
		} else {
			fprintf(stderr, "Claimed number of rows = %d\n", 
			    status);
			for (rows = status; rows > 0; --rows) {
				switch(ttp->io_args.cnt) {
				case 2:
					status = get_next_entry(&db_err, tbl,
					    &oa[0], &oa[1]);
					break;
				case 3:
					status = get_next_entry(&db_err, tbl,
					    &oa[0], &oa[1], &oa[2]);
					break;
				case 4:
					status = get_next_entry(&db_err, tbl,
					    &oa[0], &oa[1], &oa[2], &oa[3]);
					break;
				case 5:
					status = get_next_entry(&db_err, tbl,
					    &oa[0], &oa[1], &oa[2], &oa[3], 
					    &oa[4]);
					break;
				case 14:
					status = get_next_entry(&db_err, tbl,
					    &oa[0], &oa[1], &oa[2], &oa[3], 
					    &oa[4], &oa[5], &oa[6], &oa[7],
					    &oa[8], &oa[9], &oa[10], &oa[11],
					    &oa[12], &oa[13]);
					break;
				}
				if (status < 0) {
					fprintf(stderr, "%s: %s\n", function,
					    db_err->msg);
					exit(1);
				} else if (status == 0)
					break;
				for (i = 0; i < ttp->io_args.cnt; ++i) {
					if (i != 0)
						putchar(ttp->tn.column_sep[0]); 
					if (oa[i] != NULL) {
						if ((ttp->tn.comment_sep != 
						    NULL) && 
						    (!strcmp(ttp->io_args.at[i].name, 
						    DB_COMMENT_PAR)))
							printf("%s", 
						    	    ttp->tn.comment_sep);

						printf("%s", oa[i]);
					}
				}
				putchar('\n');
			}
		}
		if (!pflg || oflg)
			timestamp("Retrieved all data", "", TS_ELAPSED);
	}

} while (--rflg > 0);

	exit (0);
}
