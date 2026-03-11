/*
 *	nisupdkeys.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nisupdkeys.c	1.7	92/07/14 SMI"

/*
 * updkeys.c
 *
 * This function will read the list of servers from a directory object,
 * update them with the proper public keys and write the directory object
 * back.
 *
 */

#include <stdio.h>
#include <netdb.h>
#include <rpc/key_prot.h>
#include <rpcsvc/nis.h>

void
usage(cmd)
	char	*cmd;
{
	fprintf(stderr, "usage: %s [-C] [-a] [-H host] [directory]\n", cmd);
	exit(1);
}

extern int optind;
extern char *optarg;

int
clearkeydata(h, ns, srvs)
	char		*h;	/* host to act on 	*/
	int		ns;	/* number of servers	*/
	nis_server	*srvs;	/* array of servers	*/
{
	int		i, is_modified;

	for (i=0, is_modified = 0; i< ns; i++) {
		if (h && (strncasecmp(h, srvs[i].name, strlen(h) != 0)))
				/* skip this one */
				continue;
		printf("Clearing server %s's key\n", srvs[i].name);
		if (srvs[i].key_type != NIS_PK_NONE) {
			srvs[i].key_type = NIS_PK_NONE;
			srvs[i].pkey.n_bytes = 0;
			srvs[i].pkey.n_len = 0;
			is_modified++;
		}
	}
	return (is_modified);
}

int
updkeydata(h, ns, srvs)
	char		*h;	/* host to act on 	*/
	int		ns;	/* number of servers	*/
	nis_server	*srvs;	/* array of servers	*/
{
	int		i, is_modified, hlen;
	char		netname[MAXNETNAMELEN];
	char		pkey[HEXKEYBYTES+1];

	if (h)
		hlen = strlen(h);
	for (i=0, is_modified = 0; i< ns; i++) {
		if (h && (strncasecmp(h, srvs[i].name, hlen) != 0))
				/* skip this one */
				continue;
		if (! host2netname(netname, srvs[i].name, NULL)) {
			fprintf(stderr, "No netname for %s.\n", srvs[i].name);
			continue;
		}
		printf("Fetch Public key for server %s\n", srvs[i].name);
		printf("   netname = '%s'\n", netname);

		if (! getpublickey(netname, pkey)) {
			if (srvs[i].key_type == NIS_PK_DH) {
				srvs[i].key_type = NIS_PK_NONE;
				srvs[i].pkey.n_bytes = NULL;
				srvs[i].pkey.n_len = 0;
				is_modified++;
			} else if (srvs[i].key_type != NIS_PK_NONE) {
				fprintf(stderr, "Unknown key type!\n");
			}
			continue;
		} else {
			if ((srvs[i].key_type == NIS_PK_NONE) || 
			    ((srvs[i].key_type == NIS_PK_DH) && 
			     (strcmp(srvs[i].pkey.n_bytes, pkey) != 0))) {
				printf("Updating %s's public key.\n", 
								srvs[i].name);
				printf("    Public key : %s\n", pkey);
				srvs[i].pkey.n_bytes = (char *)strdup(pkey);
				srvs[i].pkey.n_len = strlen(pkey)+1;
				srvs[i].key_type = NIS_PK_DH;
				is_modified++;
			} else
				printf("Server %s's public key unchanged.\n", 
							srvs[i].name);
		}
	}
	return (is_modified);
}

/*
 * updaddrdata()
 * 
 * For each server in the list, update its address information to be
 * current. If h is non-null only update information for that host.
 */
int
updaddrdata(h, ns, srvs)
	char		*h;	/* host to act on 	*/
	int		ns;	/* number of servers	*/
	nis_server	*srvs;	/* array of servers	*/
{
	int		i, j, is_modified, hlen;
	struct hostent	*he;
	endpoint	*eps;	/* endpoints	*/
	int		nep;	/* num of eps	*/
	char		uaddr[32]; /* Max TCP uaddr 111.222.333.444.555.666 */

	/* XXX only update TCP/IP addresses at present */
	if (h)
		hlen = strlen(h);
	for (i=0, is_modified = 0; i< ns; i++) {
		if (h && (strncasecmp(h, srvs[i].name, hlen) != 0))
				/* skip this one */
				continue;
		eps = srvs[i].ep.ep_val;
		nep = srvs[i].ep.ep_len;
		he = gethostbyname(srvs[i].name);
		if (! he)
			continue;

		sprintf(uaddr,"%s.0.111", inet_ntoa(he->h_addr_list[0]));
		for (j = 0; j < nep; j++) {
			if (strcasecmp(eps[i].family, "inet"))
				continue;
			if (strcmp(eps[i].uaddr, uaddr) == 0)
				continue;
			free(eps[i].uaddr);
			eps[i].uaddr = (char *) strdup(uaddr);
			is_modified++;
		}
	}
	return (is_modified);
}

#define UPD_KEYS	0
#define CLR_KEYS	1
#define UPD_ADDR	2

main(argc, argv)
	int	argc;
	char	*argv[];
{
	char	pkey[HEXKEYBYTES+1], 
		netname[MAXNETNAMELEN], 
		dname[NIS_MAXNAMELEN];
	char	*directory = nis_local_directory();
	char		*server = NULL;
	nis_server	*srvlist;
	char		*dirlist[NIS_MAXREPLICAS], **curdir;
	int		ns, is_modified;
	nis_object	*obj;
	nis_result	*res, *mres;
	char		c;
	int		op = UPD_KEYS, i;
	
	while ((c=getopt(argc, argv, "CaH:")) != -1) {
		switch (c) {
			case 'C' :
				op = CLR_KEYS;
				break;
			case 'a' :
				op = UPD_ADDR;
				break;
			case 'H' :
				server = optarg;
				break;
			case '?' :
			default : 
				fprintf(stderr, "Unrecognized option.\n");
				usage(argv[0]);
				break;
		}
	}
	i = 0;
	while ((argc - optind) > 0) {
		dirlist[i++] = argv[optind++];
	}
	if (i == 0) {
		dirlist[0] = nis_local_directory();
		i++;
	}
	dirlist[i] = NULL;

	res = NULL;
	for (curdir = dirlist; *curdir; curdir++) {
		is_modified = 0;

		/* if res != NULL its been used before */
		if (res)
			nis_freeresult(res);

		res = nis_lookup(*curdir, MASTER_ONLY+EXPAND_NAME);

		if (res->status != NIS_SUCCESS) {
			fprintf(stderr, "Unable to retrieve object.\n");
			nis_perror(res->status, *curdir);
			continue;
		}
		obj = res->objects.objects_val;
		sprintf(dname, "%s.%s", obj->zo_name, obj->zo_domain);
		if (__type_of(obj) != DIRECTORY_OBJ) {
			fprintf(stderr, "%s : is not a directory.\n", dname);
			nis_freeresult(res);
			continue;
		}
		ns = obj->DI_data.do_servers.do_servers_len;
		srvlist = obj->DI_data.do_servers.do_servers_val;
		switch (op) {
			case CLR_KEYS :
				is_modified = clearkeydata(server, ns, srvlist);
				break;
			case UPD_KEYS :
				is_modified = updkeydata(server, ns, srvlist);
				break;
			case UPD_ADDR :
				is_modified = updaddrdata(server, ns, srvlist);

		}
		if (is_modified) {
			mres = nis_modify(dname, obj);
			if (mres->status != NIS_SUCCESS) {
				fprintf(stderr, 
					"Unable to modify directory object.\n");
				nis_perror(mres->status, dname);
			}
			nis_freeresult(mres);
		}
	}
	if (res)
		nis_freeresult(res);
	exit(0);
}

