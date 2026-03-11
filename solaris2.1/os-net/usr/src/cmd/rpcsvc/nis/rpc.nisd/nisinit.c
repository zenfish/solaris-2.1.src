#pragma ident	"@(#)nisinit.c	1.12	92/09/18 SMI" 
/*
 * Ported from SCCS id :
 *	"@(#)nisinit.c 1.23 91/03/11 Copyright 1991 SunSoft Inc";
 */
/*
 * nisinit.c
 *
 * This module contains the nis initialization code. It is designed to
 * initialize a client or server. The server can be a master server or
 * a slave server (replicate). NOTE: This file defines what the "psuedo"
 * tables look like when defined by the server. This means that this
 * module and the nis_db.c module must track each other. This module
 * gets linked to nis_db.o and the database library. 
 * 
 * This is version 3 of this file, most of it has been taken over
 * by nismkdir and the service itself.
 * This is version 2 of this file, version 1 was a major hack this
 * is more structured but still pretty hackish.
 */

#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <string.h>
#include <rpc/types.h>
#include <rpc/rpc.h>
#include <rpc/xdr.h>
#include <netdb.h>
#ifndef TDRPC
#include <netdir.h>
#include <netconfig.h>
#include <nsswitch.h>
#endif
#include <sys/socket.h>
#include <rpcsvc/nis.h>
#include <netinet/in.h>
#include "nis_svc.h"
#include "nis_proc.h"

#define COLDSTART "/var/nis/NIS_COLD_START"
extern	int	errno;
extern int 	optind;		/* getopt counter	*/
extern char	*optarg;	/* getopt pointer 	*/

int verbose = 1;
int root_server = 0;

/*
 * get_server()
 *
 * This function constructs a local server description of the current
 * server and returns it as a nis_server structure. This is then added
 * to the list of servers who serve this directory.
 */
#ifdef TDRPC
nis_server *
get_server(host)
	char	*host;
{
	static char		uaddr[32], hname[1024];
	static endpoint  	myaddr[2];
	static nis_server 	myself;
	struct sockaddr_in	addr;
	struct in_addr		*ha;
	u_long			a1, a2, a3, a4, p1, p2;
	char			*dir, hostnetname[1024];
	struct hostent		*he;
	
	if (host) {
		he = gethostbyname(host);
		if (! he) {
			fprintf(stderr, 
		    "\nError: Unable to construct an address from name '%s'\n", 
								host);
			fprintf(stderr,
		    "Please check that this hostname exists in /etc/hosts\n");
			exit(1);
		}
		ha = (struct in_addr *)(he->h_addr_list[0]);
		addr.sin_addr = *ha;
	} else
		get_myaddress(&addr);

	a1 = (addr.sin_addr.s_addr >> 24) & 0xff;
	a2 = (addr.sin_addr.s_addr >> 16) & 0xff;
	a3 = (addr.sin_addr.s_addr >>  8) & 0xff;
	a4 = (addr.sin_addr.s_addr      ) & 0xff;
	p1 = 0;
	p2 = 111;
	sprintf(uaddr,"%d.%d.%d.%d.%d.%d", a1, a2, a3, a4, p1, p2);
	myaddr[0].uaddr = &uaddr[0];
	myaddr[0].family = "INET";
	myaddr[0].proto = "TCP";
	myaddr[1].uaddr = &uaddr[0];
	myaddr[1].family = "INET";
	myaddr[1].proto = "UDP";

	myself.name = (host) ? strdup(host) : strdup(nis_local_host());
	myself.ep.ep_len = 2;
	myself.ep.ep_val = myaddr;
	/* 
	 * This will be updated by nisupdkeys.
	 */
	myself.key_type = NIS_PK_NONE;
	myself.pkey.n_bytes = NULL;
	myself.pkey.n_len = 0;
	return &myself;
}
#else
nis_server *
get_server(host)
	char	*host;
{
	static endpoint  	myaddr[20];
	static nis_server 	myself;
	char			hname[256];
	int			num_ep = 0, i;
	struct netconfig	*nc;
	void			*nch;
	struct nd_hostserv	hs;
	struct nd_addrlist	*addrs;
	
	gethostname(hname, 256);
	hs.h_host = (host) ? host : hname;
	hs.h_serv = "rpcbind";
	nch = setnetconfig();
	while (nc = getnetconfig(nch)) {
		if (! netdir_getbyname(nc, &hs, &addrs)) {
			for (i=0; i<addrs->n_cnt; i++, num_ep++) {
				myaddr[num_ep].uaddr = 
				  taddr2uaddr(nc, &(addrs->n_addrs[i]));
				myaddr[num_ep].family = 
					    strdup(nc->nc_protofmly);
				myaddr[num_ep].proto = 
					    strdup(nc->nc_proto);
			}
			netdir_free((char *)addrs, ND_ADDRLIST);
		}
	}
	endnetconfig(nch);
	
	if (! num_ep) {
		fprintf(stderr, 
		    "\nError: Unable to construct an address from name '%s'\n", 
								hs.h_host);
		fprintf(stderr,
		    "Please check that this hostname exists in /etc/hosts\n");
		exit(1);
	}
	myself.name = (host) ? strdup(host) : strdup(nis_local_host());
	myself.ep.ep_len = num_ep;
	myself.ep.ep_val = &myaddr[0];
	myself.key_type = NIS_PK_NONE;
	myself.pkey.n_bytes = NULL;
	myself.pkey.n_len = 0;
	return (&myself);
}
#endif

/*
 * This function initializes a directory object. It is used when
 * creating the object for master servers, and for creating a 
 * prototype coldstart file which is then used to build the 
 * real coldstart file. It returns false if it couldn't get
 * a nis_server structure for the passed hostname. If this
 * name is a null pointer it builds the directory object for
 * the local host and cannot fail.
 */
void
init_data(dd, host)
	directory_obj	*dd;	/* Directory data. 	*/
	char		*host;	/* Optional host	*/
{
	dd->do_type = NIS;
	dd->do_name = strdup(nis_local_directory());
	dd->do_servers.do_servers_len = 1;
	dd->do_servers.do_servers_val = get_server(host);
	dd->do_ttl = 12*60*60; /* this should track the object */
	dd->do_armask.do_armask_len = 0;
	dd->do_armask.do_armask_val = NULL;
	return;
}
	
directory_obj	bc_dir;

#ifdef TDRPC
bool_t
bc_init_data(x, addr)
	char 			*x;
	struct sockaddr_in	*addr;
{
	fd_result	*res = (fd_result *) x;
	int		stat;
	XDR		mem;

	memset((char *) &bc_dir, 0, sizeof (bc_dir));
	if (res->status != NIS_SUCCESS) {
		return (0);
	} else {
		xdrmem_create(&mem, res->dir_data.dir_data_val,
				    res->dir_data.dir_data_len, XDR_DECODE);
		stat = xdr_directory_obj(&mem, &bc_dir);
		if (! stat) {
			fprintf(stderr, "\nError: Couldn't decode returned object.\n");
			return(0);
		}
		return (1);
	}
}
#else
bool_t
bc_init_data(x, haddr, nc)
	caddr_t			x;
	struct netbuf		*haddr;	/* host that answered */
	struct netconfig	*nc; /* its endpoint	*/
{
	fd_result	*res = (fd_result *) x;
	int		stat;
	XDR		mem;

	memset((char *) &bc_dir, 0, sizeof (bc_dir));
	if (res->status != NIS_SUCCESS) {
		return (0);
	} else {
		xdrmem_create(&mem, res->dir_data.dir_data_val,
				    res->dir_data.dir_data_len, XDR_DECODE);
		stat = xdr_directory_obj(&mem, &bc_dir);
		if (! stat) {
			fprintf(stderr, "\nError: Couldn't decode returned object.\n");
			return(0);
		}
		return (1);
	}
}
#endif

void
usage(s)
	char	*s;
{
	fprintf(stderr, "usage: \t%s -c -H host|-B|-C coldstart\n", s);
	fprintf(stderr, "\t%s -r\n", s);
	fprintf(stderr, "\t%s -p Y|D|N parent_domain host ...\n", s);
	exit(1);
}

enum make_op {MAKE_NONE, MAKE_ROOT, MAKE_PARENT, MAKE_CLIENT };
enum obj_src {SRC_NONE, SRC_BCAST, SRC_MCAST, SRC_CSTART, SRC_HNAME };

main(argc, argv) 
	int	argc;
	char	*argv[];
{
	char		c;	/* Option character */
	struct stat	s;
	char		buf[1024];
	char		*directory = nis_local_directory(),
			*hostname = nis_local_host(),
			*coldstart = NULL;
	enum make_op 	op = MAKE_NONE;
	enum obj_src	src = SRC_NONE;
	nstype		ns_type = SUNYP;
	nis_object	d_obj, *n_obj;
	int		sfd, dfd, i, status, nhosts = 1;
	directory_obj	*d_data;
	nis_server	*srvs;
	unsigned char	a1, a2, a3, a4;
	struct hostent	*he;
	struct sockaddr_in addr;
	nis_result	*res;
	fd_args		fdarg;
	fd_result	fdres;
	int		ss;
	char 		*tmpp;
#ifndef TDRPC
	struct __nsw_switchconfig *conf;
	enum __nsw_parse_err perr;
	int print_warn = 0;
#endif

	memset((char *)(&d_obj), 0, sizeof(nis_object));
	if (geteuid() != 0) {
		fprintf(stderr, "This program must be run as root.\n");
		exit(1);
	}

#ifndef TDRPC
	/*
	 * By default Solaris2.0/SunOS 5.0 is setup as an NIS (YP) client.
	 * In order to use NIS+, publickeys must be gotten from NIS+ if
	 * NIS+ is running in secure mode.
	 */
	conf = __nsw_getconfig("publickey", &perr);
	if ((conf == NULL) || (conf->lookups == NULL)) {
		fprintf(stderr,
		  "Warning: There is no publickey entry in %s.\n",
							__NSW_CONFIG_FILE);
		fprintf(stderr,
		  "The default publickey policy is \"publickey: nis\".\n");
		print_warn = 1;
	} else if ((strcmp(conf->lookups->service_name, "nisplus") != 0) ||
	        (conf->lookups->next != NULL)) {
		struct __nsw_lookup *look;
		
		fprintf(stderr,
			"Warning: The publickey entry in %s is \"publickey: ",
			__NSW_CONFIG_FILE);
		for (look = conf->lookups; look; look = look->next) {
			fprintf(stderr, "%s", look->service_name);
			if (look->next)
				fprintf(stderr, " ");
		}
		fprintf(stderr, "\"\n");
		print_warn = 1;
	}

	if (print_warn == 1) {
		fprintf(stderr, 
	"In order to use NIS+, it should be \"publickey: nisplus\".\n" );
		fprintf(stderr,
			"For more information, see secure_rpc(3N), publickey(3N), and nisaddcred(1).\n\n");
	}
#endif

	op = MAKE_NONE;
	src = SRC_NONE;
	while ((c = getopt(argc, argv, "rcp:C:BMH:")) != -1) {
		switch (c) {
			case 'r' : 
				if (op != MAKE_NONE)
					usage(argv[0]);
				op = MAKE_ROOT; 
				break;
			case 'c':
				if (op != MAKE_NONE)
					usage(argv[0]);
				op = MAKE_CLIENT; 
				break;
			case 'p' :
				if (op != MAKE_NONE)
					usage(argv[0]);
				if (*optarg == '-')	/* skip '-' character */
					optarg++;
				switch (*optarg) {
				case 'Y' :
					ns_type = SUNYP;
					break;
				case 'D' :
					ns_type = DNS;
					break;
				case 'N' :
					ns_type = NIS;
					break;
				default :
					fprintf(stderr, 
			"unrecognized name service type, use one of:\n");
					fprintf(stderr,
			" Y = Sun YP\n D = Domain Name Service\n");
					fprintf(stderr,
			" N = Sun NIS+\n");
					usage(argv[0]);
				}
				op = MAKE_PARENT; 
				break;
			case 'C' :
				if (src != SRC_NONE)
					usage(argv[0]);
				src = SRC_CSTART;
				coldstart = optarg;
				break;
			case 'H' : 
				if (src != SRC_NONE)
					usage(argv[0]);
				src = SRC_HNAME;
				hostname = optarg;
				break;
			case 'B' : 
				if (src != SRC_NONE)
					usage(argv[0]);
				src = SRC_BCAST;
				break;
#ifdef NIS_MCAST_SUPPORT
			case 'M' : 
				if (src != SRC_NONE)
					usage(argv[0]);
				src = SRC_MCAST;
				break;
#endif
			case '?' :
			default :
				usage(argv[0]);
				break;
		}
	}

	if (op == MAKE_NONE) {
		fprintf(stderr, "One of -c, -r or -p must be specified.\n");
		usage(argv[0]);
	}

	/* Only making the parent requires extra data (host name) */
	if ((optind < argc) && (op != MAKE_PARENT)) {
		fprintf(stderr, "Error: Extra input at the end of the command.\n");
		usage(argv[0]);
	} else if ((optind <= argc) && (op == MAKE_PARENT)) {
		if ((argc - optind) < 2) {
			fprintf(stderr, 
		"Error: Make parent (-p) requires parent domain and at least one host.\n");
			usage(argv[0]);
		}
		directory = argv[optind++];
		nhosts = argc - optind;
	}

	/* /var/nis directory should exist.  If not, create it. */
	strcpy(buf, nis_data(NULL));
	tmpp = strrchr(buf, '/');
	*tmpp = NULL;
	ss = stat(buf, &s);
	if (ss == -1 && errno == ENOENT) {
		if (mkdir(buf, 0755)) {
			perror("mkdir");
			fprintf(stderr, "Error: Unable to create %s\n", buf);
			exit(1);
		}
	} else if (ss == -1) {
		perror("stat");
		fprintf(stderr, "Error: Unable to stat %s\n", buf);
		exit(1);
	}

	/*
	 * For root and parent operations, the /var/nis directory should
	 * exist with the correct permissions.
	 */
	switch (op) {
	case MAKE_ROOT:
	case MAKE_PARENT:
		strcpy(buf, nis_data(NULL));
		ss = stat(buf, &s);
		if (ss == -1 && errno == ENOENT) {
			if (op == MAKE_PARENT) {
				fprintf(stderr,
	       "Error: Parent object cannot be created before creating a root object.\n");
				exit(1);
			}
			if (mkdir(buf, 0744)) {
				perror("mkdir");
				fprintf(stderr, "Error: Unable to create %s\n", buf);
				exit(1);
			}
		} else if (ss == -1) {
			perror("stat");
			fprintf(stderr, "Error: Unable to stat %s\n", buf);
			exit(1);
		} else {
			if ((s.st_mode & 0777) != 0744) {
				fprintf(stderr, 
		"Warning: Bad permissions (%o) on the %s directory.\n",
					s.st_mode & 0777, buf);
				fprintf(stderr, "Should have been 744\n\n");
			}
			if (op == MAKE_ROOT)
				/* Some data is already there in this directory */
				fprintf(stderr,
			"Warning: Old data exists under the %s directory.\n\n",
					buf);
			else {
				/* make sure that the root_object is there */
				ss = stat(nis_data("root.object"), &s);
				if (ss == -1 && errno == ENOENT) {
					fprintf(stderr,
       "Error: Parent object cannot be created before creating a root object.\n");
					exit(1);
				} else if (ss == -1) {
					perror("stat");
					fprintf(stderr,
               "Error: Unable to stat %s\n", nis_data("root.object"));
					exit(1);
				}
			}
		}
	}
	
	printf("This machine is in the %s NIS+ domain.\n", nis_local_directory());
	switch (op) {
		case MAKE_ROOT :
			printf("Setting up root server ...\n");
			/*
			 * Step 0. See if we have the info we need.
			 */

			/*
			 * Step 1. Create Directory object
			 * Since we are the master server, the d_obj should
			 * not pre-exist. 
			 */
			d_obj.zo_name   = strdup(nis_leaf_of(directory));
			d_obj.zo_domain = nis_domain_of(directory);
			d_obj.zo_owner  = nis_local_principal();
			d_obj.zo_group  = "";
			/* Make this object readable by nobody */
			d_obj.zo_access = DEFAULT_RIGHTS | (NIS_READ_ACC << 24) ;
			d_obj.zo_ttl    = 24 * 60 * 60 ;
			d_obj.zo_data.zo_type = DIRECTORY_OBJ;
			d_data = &(d_obj.DI_data);
			init_data(d_data, (char *)NULL);
			strcpy(buf, nis_data("root.object"));
			status = nis_write_obj(buf, &d_obj);
			if (! status) {
				fprintf(stderr, 
				  	      "\nError: Unable to write root object.\n");
				exit(1);
			}
			break;
		case MAKE_PARENT :
			printf("Setting up parent object ...\n");
			/*
			 * Step 1. Create Directory object
			 * Since we are the master server, the d_obj should
			 * not pre-exist. 
			 */
			strcpy(buf, nis_domain_of(nis_local_directory()));
			d_obj.zo_name   = strdup(nis_leaf_of(buf));
			d_obj.zo_domain = strdup(nis_domain_of(buf));
			d_obj.zo_owner  = strdup(nis_local_principal());
			d_obj.zo_group  = "";
			d_obj.zo_access = 0x01010101; /* r---r---r---r--- */
			d_obj.zo_ttl    = 7*24*3600;
			d_obj.zo_data.zo_type = DIRECTORY_OBJ;
			d_data = &(d_obj.DI_data);
			d_data->do_type = ns_type;
			d_data->do_name = directory;
			d_data->do_servers.do_servers_len = nhosts;
			d_data->do_servers.do_servers_val = (nis_server *)
					    calloc(nhosts, sizeof(nis_server));
			srvs = d_data->do_servers.do_servers_val;
			for (i=0; i<nhosts; i++) {
				srvs[i].name = strdup(argv[optind + i]);
				srvs[i].key_type = NIS_PK_NONE;
				srvs[i].ep.ep_len = 1;
				srvs[i].ep.ep_val = (endpoint *)
						calloc(1, sizeof(endpoint));
				he = gethostbyname(srvs[i].name);
				if (! he) {
					fprintf(stderr, 
		"\nError: Couldn't locate address information for %s.\n", srvs[i].name);
					exit(1);
				}
				addr.sin_addr = 
				    *((struct in_addr *)(he->h_addr_list[0]));
				a1 = (addr.sin_addr.s_addr >> 24) & 0xff;
				a2 = (addr.sin_addr.s_addr >> 16) & 0xff;
				a3 = (addr.sin_addr.s_addr >>  8) & 0xff;
				a4 = (addr.sin_addr.s_addr      ) & 0xff;
				sprintf(buf,"%d.%d.%d.%d", a1, a2, a3, a4);
				switch(d_data->do_type) {
				case NIS:
				case SUNYP:
					strcat(buf, ".0.111");
					break;
				case DNS:
					strcat(buf, ".0.42");
					break;
				}
				srvs[i].ep.ep_val->uaddr = strdup(buf);
				srvs[i].ep.ep_val->family = "INET";
				if (d_data->do_type != NIS)
					srvs[i].ep.ep_val->proto = "UDP";
				else
					srvs[i].ep.ep_val->proto = "TCP";
			}
			d_data->do_ttl = d_obj.zo_ttl;
			d_data->do_armask.do_armask_len = 0;
			d_data->do_armask.do_armask_val = NULL;
			strcpy(buf, nis_data("parent.object"));
			status = nis_write_obj(buf, &d_obj);
			if (! status) {
				fprintf(stderr, 
				    "\nError: Unable to write parent object.\n");
				exit(1);
			}
			break;
		case MAKE_CLIENT : 
			printf("Setting up NIS+ client ...\n");
			(void) unlink(COLDSTART); /* just in case */
			switch (src) {
			case SRC_NONE :
				fprintf(stderr, 
					"\nError: Missing source for client setup.\n");
				usage(argv[0]);
				break; 
			case SRC_HNAME :
				d_data = &(d_obj.DI_data);
				init_data(d_data, hostname);
				writeColdStartFile(d_data);
				break;
			case SRC_CSTART :
				sfd = open(coldstart, O_RDONLY, 0);
				if (sfd == -1) {
					fprintf(stderr,
					    "\nError: Can't open file %s for reading.\n",
								coldstart);
					exit(1);
				}
				dfd = open(COLDSTART, O_WRONLY+O_CREAT, 0644);
				if (dfd == -1) {
					fprintf(stderr,
					    "\nError: Can't open file %s for writing.\n",
								COLDSTART);
					exit(1);
				}
				while ((i = read(sfd, buf, 1024)) > 0)
					write(dfd, buf, i);
				close(dfd);
				close(sfd);
				break;
			case SRC_BCAST :
				fdarg.dir_name = nis_local_directory();
				fdarg.requester = "broadcast";
				memset((char *)&fdres, 0, sizeof (fdres));
#ifndef TDRPC
				rpc_broadcast(NIS_PROG, NIS_VERSION, 
						NIS_FINDDIRECTORY, 
						xdr_fd_args, (char *) &fdarg,
						xdr_fd_result, (char *) &fdres, 
						bc_init_data, NULL);
#else
				clnt_broadcast(NIS_PROG, NIS_VERSION, 
						NIS_FINDDIRECTORY, 
						(char *) &fdarg, xdr_fd_args,
						(char *) &fdres, xdr_fd_result,
						bc_init_data);
#endif
				if (fdres.status == NIS_SUCCESS)
					writeColdStartFile(&bc_dir);
				else {
					fprintf(stderr, 
				"\nError: No servers responding, use -H option \n");
					exit(1);
				}
				break;
			case SRC_MCAST :
				break;
			default :
				break;
			}

			/*
			 * At this point there should be something of a
			 * coldstart file in the /var/nis directory. If
			 * not then we're hosed.
			 */
			__nis_CacheRestart();
			unlink(COLDSTART);
			res = nis_lookup(directory, NO_AUTHINFO);
			if (res->status != NIS_SUCCESS) {
				fprintf(stderr,
				"\nError: Could not create a valid NIS+ coldstart file\n");
				nis_perror(res->status, "lookup");
				exit(1);
			} 
			n_obj = res->objects.objects_val;
			writeColdStartFile(&(n_obj->DI_data));
			__nis_CacheRestart();
			printf("All done.\n");
			exit(0);
		default : 
			printf("\n");
			usage(argv[0]);
	}
	printf("All done.\n");
	exit(0);
}
