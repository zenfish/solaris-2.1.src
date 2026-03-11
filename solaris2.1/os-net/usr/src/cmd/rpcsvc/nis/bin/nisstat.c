/*
 *	nisstat.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nisstat.c	1.6	92/07/14 SMI"

/*
 *	nisstat.c
 *
 * This program will print out the various statistics being maintained by
 * the NIS+ server.
 */

#include <stdio.h>
#include <rpcsvc/nis.h>

struct statlist {
	int	stat_type;
	char	*stat_name;
	char	stat_data[80];
} statlist[] = {
	{ TAG_OPSTATS, "Operation Statistics", },
	{ TAG_S_DCACHE, "directory cache", },
	{ TAG_S_GCACHE, "group cache", },
	{ TAG_S_STORAGE, "static storage", },
	{ TAG_HEAP,      "dynamic storage", },
	{ TAG_UPTIME,    "up since", },
	{ 0, NULL, }};

extern int optind;
extern char *optarg;

void
usage(s)
	char	*s;
{
	fprintf(stderr, "usage: %s [-H host] [directory]\n", s);
	exit(1);
}

main(argc, argv)
	int	argc;
	char	*argv[];
{
	nis_server	*servers;
	nis_error	status;
	nis_tag	tags[50], *res;
	int	j, i, maxtag, ns;
	nis_name	domain;
	char		dname[1024], c, *host = NULL;
	nis_result	*lres;
	nis_object	*obj;


	while ((c = getopt(argc, argv, "H:")) != -1) {
		switch(c) {
			case 'H' :
				host = optarg;
				break;
			default :
				usage(argv[0]);
				break;
		}
	}
	if (argc - optind)
		domain = argv[optind];
	else
		domain = nis_local_directory();

	/* expand the name if not fully qualified */
	if (domain[strlen(domain) - 1] != '.') 
		lres = nis_lookup(domain, EXPAND_NAME);
	else
		lres = nis_lookup(domain, 0);

	if (lres->status != NIS_SUCCESS) {
		fprintf(stderr, "%s: %s\n", domain, nis_sperrno(lres->status));
		exit(1);
	}
	obj = lres->objects.objects_val;
	sprintf(dname, "%s.%s", obj->zo_name, obj->zo_domain);
	if (__type_of(obj) != DIRECTORY_OBJ) {
		fprintf(stderr, "%s: Not a directory.\n", dname);
		exit(1);
	}
	ns = obj->DI_data.do_servers.do_servers_len;
	servers = obj->DI_data.do_servers.do_servers_val;

	printf("Statistics for domain %s :\n", dname);
	memset(tags, 0, sizeof(nis_tag) * 50);
	for (i=0; i<50 && statlist[i].stat_type; i++) {
		tags[i].tag_type = statlist[i].stat_type;
		tags[i].tag_val = statlist[i].stat_data;
		if (tags[i].tag_type == TAG_OPSTATS)
			strcpy(tags[i].tag_val, "all");
	}
	maxtag = i;

	for (i = 0; i < ns; i++) {
		if (host &&
		   (nis_dir_cmp(host, servers[i].name) != SAME_NAME))
			continue;
		status = nis_stats(&servers[i], tags, maxtag, &res);
		if (status != NIS_SUCCESS) {
			fprintf(stderr, 
			    "nisstat: Error talking to host %s, error was %s\n",
				servers[i].name, nis_sperrno(status));
			continue;
		}
		printf("Statistics from server : %s\n", servers[i].name);
		for (j=0; j<maxtag; j++) {
			printf("Stat '%s' = '%s'\n", statlist[j].stat_name,
					res[j].tag_val);
		}
	}
	nis_freeresult(lres);
	exit(0);
}
