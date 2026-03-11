/*
 *	nisctl.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nisctl.c	1.5	92/07/14 SMI"

/*
 * nisctl.c
 * 
 * This program is used to control the operation of NIS servers.
 * It may be used to turn debugging on and off, and to flush 
 * various caches and print statistics.
 */

#include <stdio.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>

extern int optind;
extern char *optarg;

nis_tag	mytags[64];

usage(s)
	char	*s;
{
	fprintf(stderr, 
		"usage : %s [-M] [-v 1|0] [-f ogd] [-H hostname] domain\n", s);
	exit(1);
}

main(argc, argv)
	int	argc;
	char	*argv[];
{
	char		c;
	int		i;
	nis_error 	error;
	nis_tag		*res;
	nis_result	*lres;
	nis_object	*obj;
	nis_server	**srvs, **x;
	nis_name	domain;
	char		dname[1024], *s;
	nis_name	server = NULL;

	i = 0;
	while ((c = getopt(argc, argv, "Mv:f:H:")) != -1) {
		switch (c) {
			case 'M' :
				mytags[0].tag_val = "";
				mytags[0].tag_type = TAG_HEAP;
				i = 1;
				break;
			case 'f' :
				for (s=optarg; *s; s++) {
					if (*s == 'g') {
						mytags[i].tag_val = "flush";
						mytags[i].tag_type = TAG_GCACHE;
						i++;
					} else if (*s == 'd') {
						mytags[i].tag_val = "flush";
						mytags[i].tag_type = TAG_DCACHE;
						i++;
					} else if (*s == 'o') {
						mytags[i].tag_val = "flush";
						mytags[i].tag_type = TAG_DCACHE;
						i++;
					} else {
						fprintf(stderr,
	"Unrecognized cache to flush '%c' should be in set {d,o,g}\n", *s);
						usage(argv[0]);
						exit(1);
					}
				}
				break;
			case 'v' : 
				mytags[i].tag_val = optarg;
				mytags[i++].tag_type = TAG_DEBUG;
				break;
			case 's' :
				mytags[i].tag_val = optarg;
				mytags[i++].tag_type = TAG_STATS;
				break;
			case 'H' :
				server = optarg;
				break;
			default : 
				usage(argv[0]);
				exit(1);
		}
	}
	if (optind < argc)
		domain = argv[optind];
	else
		domain = nis_local_directory();
	
	lres = nis_lookup(domain, EXPAND_NAME);
	if (lres->status != NIS_SUCCESS) {
		fprintf(stderr, "%s : %s\n", domain, nis_sperrno(lres->status));
		exit(1);
	}
	obj = lres->objects.objects_val;
	sprintf(dname, "%s.%s", obj->zo_name, obj->zo_domain);

	printf("Getting server list for domain %s\n", dname);
	srvs = (nis_server **)nis_getservlist(dname);
	if (! srvs) {
		fprintf(stderr,"Unable to get list of servers serving %s\n",
				dname);
		exit(1);
	}
	
	for (x = srvs; *x; x++) {

		if (server && nis_dir_cmp(server, (*x)->name) != SAME_NAME)
			continue;
		printf("Setting State on : '%s'\n", (*x)->name);
		error = nis_servstate(*x, mytags, i, &res);
		if (error != NIS_SUCCESS) {
			fprintf(stderr, "Set server state failed : %s\n",
				nis_sperrno(error));
			nis_freeservlist(srvs);
			exit (1);
		}
	}
	nis_freeservlist(srvs);
	exit(0);
}
