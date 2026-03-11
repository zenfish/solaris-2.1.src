/*
 *	nisping.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nisping.c	1.6	92/07/14 SMI"

/*
 *	nisping.c
 *
 * This program will ping a server in an attempt to get it to resynchronize
 * with the master NIS+ server.
 */

#include <stdio.h>
#include <sys/types.h>
#include <rpc/types.h>
#include <rpc/rpc.h>
#include <rpc/clnt.h>
#include <rpcsvc/nis.h>
#include <sys/time.h>

extern void __nis_pingproc(nis_server *, nis_name, u_long);
extern bool_t xdr_nis_name();
extern bool_t xdr_cp_result();

#define NIS_PROG 100300
#define NIS_VERSION 3
#define NIS_CPTIME 18
#define NIS_CHECKPOINT 19

/*
 * nis_checkpoint()
 *
 * This function will ask the indicated replicate to checkpoint itself
 */
nis_error
nis_checkpnt(srv, name)
	nis_server	*srv;
	nis_name	name;
{
	CLIENT		*clnt;
	enum clnt_stat 	status;
	cp_result	res;
	struct timeval	tv;

	clnt = nis_make_rpchandle(srv, 0, NIS_PROG, NIS_VERSION, ZMH_DG, 
				512, 512);
	/* Only wait 30 seconds */
	tv.tv_sec = 30; 
	tv.tv_usec = 0;
	/* If we can't contact it, return the safe answer */
	if (! clnt) {
		printf("nis_checkpnt: Couldn't create client handle.\n");
		return (0);
	}

	status = clnt_call(clnt, NIS_CHECKPOINT, xdr_nis_name, (char *) &name,
					     xdr_cp_result, (char *) &res, tv);
	if (status != RPC_SUCCESS) {
		printf("nis_checkpnt: RPC error on server %s, error %s\n", 
					srv->name, clnt_sperrno(status));
		res.cp_status = NIS_RPCERROR;
	}
	clnt_destroy(clnt);
	return (res.cp_status);
}

/*
 * nis_cptime()
 *
 * This function will ask the indicated replicate for the last
 * update it has seen to the given directory.
 */
nis_error
nis_cptime(srv, name, utime)
	nis_server	*srv;
	nis_name	name;
	u_long		*utime;
{
	CLIENT		*clnt;
	enum clnt_stat 	status;
	struct timeval	tv;
	nis_error	res;

	clnt = nis_make_rpchandle(srv, 0, NIS_PROG, NIS_VERSION, ZMH_DG, 
				512, 512);
	/* Only wait 5 seconds */
	tv.tv_sec = 5; 
	tv.tv_usec = 0;
	/* If we can't contact it, return the safe answer */
	if (! clnt) {
		*utime = 0;
		return (NIS_RPCERROR);
	}

	status = clnt_call(clnt, NIS_CPTIME, xdr_nis_name, (char *) &name,
					     xdr_u_long, (char *) utime, tv);
	res = (status != RPC_SUCCESS) ? NIS_RPCERROR : NIS_SUCCESS;
	clnt_destroy(clnt);
	return (res);
}

void
usage(s)
	char	*s;
{
	fprintf(stderr, "usage: %s [-uf] [-H hostname] [directory]\n", s);
	fprintf(stderr, "       %s -C [-H hostname] [directory]\n", s);
	exit(1);
}

extern int optind;
extern char *optarg;

main(argc, argv)
	int	argc;
	char	*argv[];
{
	nis_server 	*srvs;
	nis_object	*obj;
	char		c;
	int		j, i, ns, force = 0, uponly = 0;
	int		chkpnt = 0, err = 0;
	u_long		updtm, reptm;
	nis_error	status;
	nis_name	domain;
	char		dname[1024];
	char		*host = NULL;
	nis_result	*res;

	while ((c = getopt(argc, argv, "CH:uf")) != -1) {
		switch (c) {
			case 'f':
				force = 1;
				break;
			case 'u':
				uponly = 1;
				break;
			case 'C' :
				chkpnt = 1;
				break;
			case 'H' :
				host = optarg;
				break;
			default :
				usage(argv[0]);
		}
	}
	
	if (optind < argc)
		domain = argv[optind];
	else
		domain = nis_local_directory();

	res = nis_lookup(domain, EXPAND_NAME);
	if (res->status != NIS_SUCCESS) {
		fprintf(stderr, "%s: %s\n", domain, nis_sperrno(res->status));
		exit(1);
	}
	obj = res->objects.objects_val;
	sprintf(dname, "%s.%s", obj->zo_name, obj->zo_domain);
	if (__type_of(obj) != DIRECTORY_OBJ) {
		fprintf(stderr, "%s : not a directory.\n", dname);
		exit(1);
	}
	srvs = obj->DI_data.do_servers.do_servers_val;
	ns = obj->DI_data.do_servers.do_servers_len;
	if (! chkpnt && (ns == 1) && ! uponly) {
		printf("%s : no replicas\n", dname);
		exit(1);
	}

	if (chkpnt)
		printf("Checkpointing %s serving directory %s :\n",
			(host) ? "host" : "replicas", dname );
	else if (uponly)
		printf("Last updates for directory %s : \n", dname);
	else
		printf("Pinging %s serving directory %s :\n",
			(host) ? "host" : "replicas", dname );

	printf("Master server is %s\n", srvs[0].name);
	status = nis_cptime(&srvs[0], dname, &updtm);
	if (status != NIS_SUCCESS)
		printf("\tUnable to fetch update time from master server.\n");
	else
		printf("\tLast update occured at %s\n", 
						ctime((time_t *)&updtm));
	for (i=0; i<ns; i++) {
		if (host && nis_dir_cmp(host, srvs[i].name) != SAME_NAME)
			continue;
		if ((i == 0) && ! chkpnt)
			continue;
		printf("%s server is %s\n", (i) ? "Replica" : "Master", 
							srvs[i].name);
		if (chkpnt) {
			status = nis_checkpnt(&srvs[i], dname);
			if (status != NIS_SUCCESS) {
				printf("checkpoint failed : %s\n", 
					nis_sperrno(status));
				err++;
			} else
				printf("checkpoint succeeded.\n");
		} else {
			status = nis_cptime(&srvs[i], dname, &reptm);
			if (status == NIS_SUCCESS) {
				printf("\tLast Update seen was %s\n", 
						ctime((time_t *)&reptm));
				if (! uponly && updtm && 
				    ((reptm < updtm) || force)) {
					printf("\tPinging ...  %s\n",
							srvs[i].name);
					__nis_pingproc(&srvs[i], dname, updtm);
				}
			} else
				printf("\tUnavailable.\n\n");
		}
	}
	exit(err);
}
