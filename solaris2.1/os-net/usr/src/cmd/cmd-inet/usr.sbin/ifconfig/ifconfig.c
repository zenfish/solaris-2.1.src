/*
 * Copyright (c) 1983 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 *
 * @(#)ifconfig.c 1.26 90/01/03 SMI from UCB 4.18 5/22/86 
 */

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <sys/sockio.h>
#ifdef SYSV
#include <sys/stropts.h>
#endif SYSV

#include <netinet/in.h>
#include <net/if.h>
#include <netinet/if_ether.h>

#ifdef NS
#define	NSIP
#include <netns/ns.h>
#include <netns/ns_if.h>
#endif

#ifdef APPLETALK
#include <netat/atalk.h>
#endif APPLETALK

#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <netdb.h>

#if 	defined(SYSV) && !defined(SIOCGIFCONF_FIXED)
#define MAXIFS	32	/* results in a bufsize of 1024 */
#else
#define MAXIFS	256
#endif

char *malloc();

#define LOOPBACK_IF "lo0"

/*
 * XXX Begin code for a pseudo gethostbyname that goes through
 * netdir_getbyname.
 */

#include <sys/fcntl.h>
#include <ctype.h>
#include <sys/tiuser.h>
#include <netconfig.h>
#include <netdir.h>
#include <string.h>

extern int h_errno;

static struct hostdata {
	char	*host_aliases[MAXALIASES];
#define HOSTADDRSIZE    4   /* assumed == sizeof u_long */
	char    hostaddr[MAXADDRS][HOSTADDRSIZE];
	char    *addr_list[MAXADDRS+1];
	struct	sockaddr_in nbuf;
	struct	hostent host;
	char	hostname[MAXHOSTNAMELEN];
} *hostdata, *_hostdata();

extern struct netconfig *__rpc_getconfip();
extern char *getmaskbyaddr();
static int err_conv(); /* converts _nderror from netdir to h_errno */

/*
 * XXX End code for a pseudo gethostbyname that goes through
 * netdir_getbyname.
 */



char *inet_ntoa();

struct	ifreq ifr;
struct	sockaddr_in sin = { AF_INET };
struct	sockaddr_in broadaddr;
struct	sockaddr_in netmask = { AF_INET };
struct	sockaddr_in ipdst = { AF_INET };
char	name[30];
int	setaddr;
int	setmask;
int	setbroadaddr;
int	setipdst;
int	s;
int	debug = 0;

void	setifflags(), setifaddr(), setifdstaddr(), setifnetmask();
void	setifmetric(), setifbroadaddr(), setifipdst(), setifether();
void	setifmtu(), inetplumb(), inetunplumb();
void	setdebugflag();

extern	void setifrevarp();

#define	NEXTARG		0xffffff
#define	AF_ANY		(-1)

struct	cmd {
	char	*c_name;
	int	c_parameter;		/* NEXTARG means next argv */
	void	(*c_func)();
	int	c_af;			/* address family restrictions */
} cmds[] = {
	{ "up",		IFF_UP,		setifflags,	AF_ANY } ,
	{ "down",	-IFF_UP,	setifflags,	AF_ANY },
	{ "trailers",	-IFF_NOTRAILERS,setifflags,	AF_ANY },
	{ "-trailers",	IFF_NOTRAILERS,	setifflags,	AF_ANY },
	{ "arp",	-IFF_NOARP,	setifflags,	AF_ANY },
	{ "-arp",	IFF_NOARP,	setifflags,	AF_ANY },
	{ "private",	IFF_PRIVATE,	setifflags,	AF_ANY },
	{ "-private",	-IFF_PRIVATE,	setifflags,	AF_ANY },
	{ "netmask",	NEXTARG,	setifnetmask,	AF_INET },
	{ "metric",	NEXTARG,	setifmetric,	AF_ANY },
	{ "mtu",	NEXTARG,	setifmtu,	AF_ANY },
	{ "broadcast",	NEXTARG,	setifbroadaddr,	AF_ANY },
	{ "ipdst",	NEXTARG,	setifipdst,	AF_NS },
	{ "auto-revarp", 0,		setifrevarp,	AF_ANY },
	{ "plumb",	0,		inetplumb,	AF_ANY },
	{ "unplumb",	NEXTARG,	inetunplumb,	AF_ANY },
	{ "debug",	0,		setdebugflag,	AF_ANY }, 
	{ 0,		0,		setifether,	AF_UNSPEC },
	{ 0,		0,		setifaddr,	AF_ANY },
	{ 0,		0,		setifdstaddr,	AF_ANY },
	{ 0,		0,		0,		0 },
};

/*
 * XNS support liberally adapted from
 * code written at the University of Maryland
 * principally by James O'Toole and Chris Torek.
 */

int	in_status(), in_getaddr();
int	xns_status(), xns_getaddr();
int	at_status(), at_getaddr();
int	ether_status(), ether_getaddr();

/* Known address families */
struct afswtch {
	char *af_name;
	short af_af;
	int (*af_status)();
	int (*af_getaddr)();
} afs[] = {
	{ "inet",	AF_INET,	in_status,	in_getaddr },
	{ "ns",		AF_NS,		xns_status,	xns_getaddr },
	{ "appletalk",	AF_APPLETALK,	at_status,	at_getaddr },
	{ "ether",	AF_UNSPEC,	ether_status,	ether_getaddr},
	{ 0,		0,		0,		0 }
};

#define SOCKET_AF(af) 	(((af) == AF_UNSPEC) ? AF_INET : (af))

struct afswtch *afp;	/*the address family being set or asked about*/

#ifdef SYSV
#define bzero(s,n)	memset((s), 0, (n))
#define bcopy(a,b,c)	memcpy((b),(a),(c))
#endif SYSV

main(argc, argv)
	int argc;
	char *argv[];
{
	int af = AF_INET;	/* default address family */
	void foreachinterface(), ifconfig();

	if (argc < 2) {
		fprintf(stderr, "usage: ifconfig interface\n%s%s%s%s%s%s%s%s\n",
		    "\t[ <af> ] [ <address> [ <dest_addr> ] ] [ up ] [ down ]\n",
		    "\t[ auto-revarp ] \n",
		    "\t[ netmask <mask> ] [ broadcast <broad_addr> ]\n",
		    "\t[ metric <n> ]\n",
		    "\t[ mtu <n> ]\n",
		    "\t[ trailers | -trailers ] [private | -private]\n",
		    "\t[ arp | -arp ] \n",
		    "\t[ plumb ] \n");
		exit(1);
	}
	argc--, argv++;
	strncpy(name, *argv, sizeof(name));
	argc--, argv++;
	if (argc > 0) {
		struct afswtch *myafp;
		
		for (myafp = afp = afs; myafp->af_name; myafp++)
			if (strcmp(myafp->af_name, *argv) == 0) {
				afp = myafp; argc--; argv++;
				break;
			}
		af = ifr.ifr_addr.sa_family = afp->af_af;
	}
	s = socket(SOCKET_AF(af), SOCK_DGRAM, 0);
	if (s < 0) {
		perror("ifconfig: socket");
		exit(1);
	}
	/*
	 * Special interface names:
	 *	-a	All interfaces
	 *	-au	All "up" interfaces
	 *	-ad	All "down" interfaces
	 */
	if (strcmp(name, "-a") == 0)
		foreachinterface(ifconfig, argc, argv, af, 0, 0);
	else if (strcmp(name, "-au") == 0)
		foreachinterface(ifconfig, argc, argv, af, IFF_UP, 0);
	else if (strcmp(name, "-ad") == 0)
		foreachinterface(ifconfig, argc, argv, af, 0, IFF_UP);
	else
		ifconfig(argc, argv, af, (struct ifnet *) NULL);

	exit(0);
	/* NOTREACHED */
}

/*
 * For each interface, call (*func)(argc, argv, af, ifrp).
 * Only call function if onflags and offflags are set or clear, respectively,
 * in the interfaces flags field.
 */
void
foreachinterface(func, argc, argv, af, onflags, offflags)
	void (*func)();
	int argc;
	char **argv;
	int af;
	int onflags;
	int offflags;
{
	int n;
	char *buf;
	struct ifconf ifc;
	register struct ifreq *ifrp;
	struct ifreq ifr;
	int numifs;
	unsigned bufsize;
	
	if (ioctl(s, SIOCGIFNUM, (char *)&numifs) < 0) {
		perror("ioctl (get number of interfaces)");
		numifs = MAXIFS;
	} 
	bufsize = numifs * sizeof(struct ifreq);
	buf = malloc(bufsize);
	if (buf == NULL) {
		fprintf(stderr, "out of memory\n");
		close(s);
		return;
	}
	ifc.ifc_len = bufsize;
	ifc.ifc_buf = buf;
	if (ioctl(s, SIOCGIFCONF, (char *)&ifc) < 0) {
		perror("ioctl (get interface configuration)");
		close(s);
		(void) free(buf);
		return;
	}

	ifrp = ifc.ifc_req;
	for (n = ifc.ifc_len / sizeof (struct ifreq); n > 0; n--, ifrp++) {
		/*
		 *	We must close and recreate the socket each time
		 *	since we don't know what type of socket it is now
		 *	(each status function may change it).
		 */
		(void) close(s);

		s = socket(SOCKET_AF(af), SOCK_DGRAM, 0);

		if (s == -1) {
			perror("ifconfig: socket");
			exit(1);
		}

		/* 
		 * Only service interfaces that match the on and off
		 * flags masks.
		 */
		if (onflags || offflags) {
			bzero ((char *) &ifr, sizeof(ifr));
			strncpy(ifr.ifr_name, ifrp->ifr_name, 
				sizeof(ifr.ifr_name));
			if (ioctl(s, SIOCGIFFLAGS, (caddr_t)&ifr) < 0){
				Perror("foreachinterface: ioctl (SIOCGIFFLAGS)");
			}
			if ((ifr.ifr_flags & onflags) != onflags) 
				continue;
			if ((~ifr.ifr_flags & offflags) != offflags)
				continue;
		}

		/*
		 *	Reset global state variables to known values.
		 */
		setaddr = setbroadaddr = setipdst = setmask = 0;
		(void) strncpy(name, ifrp->ifr_name, sizeof(name));

		(*func)(argc, argv, af, ifrp);
	}
	(void) free(buf);
}

void
ifconfig(argc, argv, af, ifrp)
	int argc;
	char **argv;
	int af;
	register struct ifreq *ifrp;
{
	if (argc == 0) {
		status();
		return;
	}
	while (argc > 0) {
		register struct cmd *p;

		for (p = cmds; p->c_func; p++)
			if (p->c_name) {
				if (strcmp(*argv, p->c_name) == 0)
					break;
			} else {
				if (p->c_af == AF_ANY || 
				    af == p->c_af)
					break;
			}
		if (p->c_name == 0 && setaddr)
			p++;	/* got src, do dst */
		if (p->c_func) {
			if (p->c_parameter == NEXTARG) {
				argc--, argv++;
				if (argc == 0) {
					(void) fprintf(stderr, 
					    "ifconfig: no argument for %s\n",
					    p->c_name);
					exit(1);
				}
				/*
				 *	Call the function if:
				 *
				 *		there's no address family
				 *		restriction
				 *	OR
				 *		we don't know the address yet
				 *		(because we were called from
				 *		main)
				 *	OR
				 *		there is a restriction and
				 *		the address families match
				 */
				if ((p->c_af == AF_ANY)			||
				    (ifrp == (struct ifreq *) NULL)	||
				    (ifrp->ifr_addr.sa_family == p->c_af)
				   )
					(*p->c_func)(*argv);
			} else
				if ((p->c_af == AF_ANY)			||
				    (ifrp == (struct ifreq *) NULL)	||
				    (ifrp->ifr_addr.sa_family == p->c_af)
				   )
					(*p->c_func)(*argv, p->c_parameter);
		}
		argc--, argv++;
	}
	if ((setmask || setaddr) && (af == AF_INET) && 
	     netmask.sin_addr.s_addr != INADDR_ANY) {
		/*
		 * If setting the address and not the mask,
		 * clear any existing mask and the kernel will then
		 * assign the default.  If setting both,
		 * set the mask first, so the address will be
		 * interpreted correctly.
		 */
		strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
		ifr.ifr_addr = *(struct sockaddr *)&netmask;
		if (ioctl(s, SIOCSIFNETMASK, (caddr_t)&ifr) < 0)
			Perror("ioctl (SIOCSIFNETMASK)");
	}
#ifdef NS
	if (setipdst && af == AF_NS) {
		struct nsip_req rq;
		int size = sizeof(rq);

		rq.rq_ns = *(struct sockaddr *) &sin;
		rq.rq_ip = *(struct sockaddr *) &ipdst;

		if (setsockopt(s, 0, SO_NSIP_ROUTE, &rq, size) < 0)
			Perror("Encapsulation Routing");
		setaddr = 0;
	}
#endif
	if (setaddr) {
		ifr.ifr_addr = *(struct sockaddr *) &sin;
		strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
		if (ioctl(s, SIOCSIFADDR, (caddr_t)&ifr) < 0)
			Perror("ioctl (SIOCSIFADDR)");
	}
	if (setbroadaddr) {
		ifr.ifr_addr = *(struct sockaddr *)&broadaddr;
		strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
		if (ioctl(s, SIOCSIFBRDADDR, (caddr_t)&ifr) < 0)
			Perror("ioctl (SIOCSIFBRDADDR)");
	}
}

void
setdebugflag(val, arg)
	char *val;
	int arg;
{
	debug++;
}

/*ARGSUSED*/
void
setifaddr(addr, param)
	char *addr;
	short param;
{
	/*
	 * Delay the ioctl to set the interface addr until flags are all set.
	 * The address interpretation may depend on the flags,
	 * and the flags may change when the address is set.
	 */
	setaddr++;
	(*afp->af_getaddr)(addr, &sin);
}

void
setifnetmask(addr)
	char *addr;
{
	if (strcmp(addr, "+") == 0) {
		setmask = in_getmask( &netmask);
		return;
	}
	in_getaddr(addr, &netmask);
	setmask++;
}

void
setifbroadaddr(addr)
	char *addr;
{
	/*
	 *	This doesn't set the broadcast address at all.  Rather, it
	 *	gets, then sets the interface's address, relying on the fact
	 *	that resetting the address will reset the broadcast address.
	 */
	if (strcmp(addr, "+") == 0) {
		if (!setaddr) {
			/*
			 * If we do not already have an address to set,
			 * then we just read the interface to see if it
			 * is already set.
			 */
			strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
			if (ioctl(s, SIOCGIFADDR, (caddr_t)&ifr) < 0) {
				if (errno != EADDRNOTAVAIL)
					perror("SIOCGIFADDR failed - cannot reset broadcast address");
				return;
			}
			sin = * ( (struct sockaddr_in *)&ifr.ifr_addr);
			setaddr++;

		}
		/*
		 *	Turn off setbraodcast to allow for the (rare)
		 *	case of a user saying
		 *	ifconfig ... broadcast <number> ... broadcast +
		 */
		setbroadaddr = 0;
		return;
	}
	(*afp->af_getaddr)(addr, &broadaddr);
	setbroadaddr++;
}

void
setifipdst(addr)
	char *addr;
{
	in_getaddr(addr, &ipdst);
	setipdst++;
}

/*ARGSUSED*/
void
setifdstaddr(addr, param)
	char *addr;
	int param;
{

	(*afp->af_getaddr)(addr, &ifr.ifr_addr);
	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	if (ioctl(s, SIOCSIFDSTADDR, (caddr_t)&ifr) < 0)
		Perror("ioctl (SIOCSIFDSTADDR)");
}

void
setifflags(vname, value)
	char *vname;
	int value;
{

	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	if (ioctl(s, SIOCGIFFLAGS, (caddr_t)&ifr) < 0)
		Perror("setifflags: ioctl (SIOCGIFFLAGS)");
	if (value < 0) {
		value = -value;
		ifr.ifr_flags &= ~value;
	} else
		ifr.ifr_flags |= value;
	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	if (ioctl(s, SIOCSIFFLAGS, (caddr_t)&ifr) < 0)
		Perror(vname);
}

void
setifmetric(val)
	char *val;
{
	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	ifr.ifr_metric = atoi(val);
	if (ioctl(s, SIOCSIFMETRIC, (caddr_t)&ifr) < 0)
		perror("ioctl (set metric)");
}

void
setifmtu(val)
	char *val;
{
	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	ifr.ifr_metric = atoi(val);
	if (ioctl(s, SIOCSIFMTU, (caddr_t)&ifr) < 0)
		perror("ioctl (set mtu)");
}

void
setifether(addr)
	char *addr;
{
#ifdef SYSV
	int	savedflags;
	int	ip_interface;	/* Used by IP? */

	ether_addr_t *ea, *ether_aton();

	ea = ether_aton(addr);
	if (ea == NULL) {
		fprintf(stderr, "ifconfig: %s: bad address\n", addr);
		exit(1);
	}

	/*
	 * If IP/ARP are using this interface then bring the interface down
	 * and up again after the physical address has been changed. 
	 */
	if (dlpi_set_address(name, ea) == -1) {
		fprintf(stderr, "ifconfig: failed setting mac address on %s\n",
			name);
	}

	strncpy(ifr.ifr_name, name, sizeof(ifr.ifr_name));
	if (ioctl(s, SIOCGIFFLAGS, (caddr_t)&ifr) < 0) 
		ip_interface = 0;
	else
		ip_interface = 1;

	if (ip_interface) {
		/*
		 * Make arp aware of the new Ethernet address by bringing 
		 * the interface down and up again.
		 */
		savedflags = ifr.ifr_flags;
		ifr.ifr_flags &= ~IFF_UP;

		if (ioctl(s, SIOCSIFFLAGS, (caddr_t)&ifr) < 0) {
			Perror("setetheraddr: ioctl (SIOCSIFFLAGS)");
			exit(1);
		}

		ifr.ifr_flags = savedflags;
		if (ioctl(s, SIOCSIFFLAGS, (caddr_t)&ifr) < 0) {
			Perror("setetheraddr: ioctl (SIOCSIFFLAGS)");
			exit(1);
		}
	}
#else
	printf("setifether option not yet supported.\n");
#endif	/* SYSV */
}

#define	IFFBITS \
"\020\1UP\2BROADCAST\3DEBUG\4LOOPBACK\5POINTOPOINT\6NOTRAILERS\7RUNNING\10NOARP\11PROMISC\12ALLMULTI\13INTELLIGENT\14MULTICAST\15MULTI_BCAST\16UNNUMBERED\020PRIVATE"

/*
 * Print the status of the interface.  If an address family was
 * specified, show it and it only; otherwise, show them all.
 */
status()
{
	register struct afswtch *p = afp;
	short af = ifr.ifr_addr.sa_family;
	register int flags;

	strncpy(ifr.ifr_name, name, sizeof(ifr.ifr_name));
	if (ioctl(s, SIOCGIFFLAGS, (caddr_t)&ifr) < 0) {
		Perror("status: ioctl (SIOCGIFFLAGS)");
		exit(1);
	}
	flags = ifr.ifr_flags;
	printf("%s: ", name);
	printb("flags", flags, IFFBITS);
	strncpy(ifr.ifr_name, name, sizeof ifr.ifr_name);
	if (ioctl(s, SIOCGIFMETRIC, (caddr_t)&ifr) < 0)
		perror("ioctl (SIOCGIFMETRIC)");
	else {
		if (ifr.ifr_metric)
			printf(" metric %d", ifr.ifr_metric);
	}
	if (ioctl(s, SIOCGIFMTU, (caddr_t)&ifr) >= 0)
		printf(" mtu %d", ifr.ifr_metric);
	putchar('\n');
	if ((p = afp) != NULL) {
		(*p->af_status)(1, flags);
	} else for (p = afs; p->af_name; p++) {
		ifr.ifr_addr.sa_family = p->af_af;
		(*p->af_status)(0, flags);
	}
	return (0);
}

in_status(force, flags)
	int force;
	int flags;
{
	struct sockaddr_in *sin;
	char *inet_ntoa();

	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	if (ioctl(s, SIOCGIFADDR, (caddr_t)&ifr) < 0) {
		if (errno == EADDRNOTAVAIL || errno == EAFNOSUPPORT) {
			if (!force)
				return (0);
			bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
		} else
			Perror("ioctl (SIOCGIFADDR)");
	}
	sin = (struct sockaddr_in *)&ifr.ifr_addr;
	printf("\tinet %s ", inet_ntoa(sin->sin_addr));
	strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
	if (ioctl(s, SIOCGIFNETMASK, (caddr_t)&ifr) < 0) {
		if (errno != EADDRNOTAVAIL)
			perror("ioctl (SIOCGIFNETMASK)");
		bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
	} else
		netmask.sin_addr =
		    ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr;
	if (flags & IFF_POINTOPOINT) {
		strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
		if (ioctl(s, SIOCGIFDSTADDR, (caddr_t)&ifr) < 0) {
			if (errno == EADDRNOTAVAIL)
			    bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
			else
			    perror("ioctl (SIOCGIFDSTADDR)");
		}
		sin = (struct sockaddr_in *)&ifr.ifr_dstaddr;
		printf("--> %s ", inet_ntoa(sin->sin_addr));
	}
	printf("netmask %x ", ntohl(netmask.sin_addr.s_addr));
	if (flags & IFF_BROADCAST) {
		strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
		if (ioctl(s, SIOCGIFBRDADDR, (caddr_t)&ifr) < 0) {
			if (errno == EADDRNOTAVAIL)
			    bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
			else
			    perror("ioctl (SIOCGIFADDR)");
		}
		sin = (struct sockaddr_in *)&ifr.ifr_addr;
		if (sin->sin_addr.s_addr != 0)
			printf("broadcast %s", inet_ntoa(sin->sin_addr));
	}
	putchar('\n');
	return (0);
}


xns_status(force, flags)
	int force;
	int flags;
{
#ifdef NS
	struct sockaddr_ns *sns;

	close(s);
	s = socket(AF_NS, SOCK_DGRAM, 0);
	if (s < 0) {
		if (errno == EAFNOSUPPORT || errno == EPROTONOSUPPORT)
			return (0);
		perror("ifconfig: ns socket");
		exit(1);
	}
	strncpy(ifr.ifr_name, name, sizeof ifr.ifr_name);
	if (ioctl(s, SIOCGIFADDR, (caddr_t)&ifr) < 0) {
		if (errno == EADDRNOTAVAIL || errno == EAFNOSUPPORT) {
			if (!force)
				return;
			bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
		} else
			perror("ioctl (SIOCGIFADDR)");
	}
	sns = (struct sockaddr_ns *)&ifr.ifr_addr;
	printf("\tns %s ", ns_ntoa(sns->sns_addr));
	if (flags & IFF_POINTOPOINT) { /* by W. Nesheim@Cornell */
		strncpy(ifr.ifr_name, name, sizeof ifr.ifr_name);
		if (ioctl(s, SIOCGIFDSTADDR, (caddr_t)&ifr) < 0) {
			if (errno == EADDRNOTAVAIL)
			    bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
			else
			    Perror("ioctl (SIOCGIFDSTADDR)");
		}
		sns = (struct sockaddr_ns *)&ifr.ifr_dstaddr;
		printf("--> %s ", ns_ntoa(sns->sns_addr));
	}
	putchar('\n');
	return (0);
#endif 
}

#ifdef APPLETALK
char *
at_ntoa(sad)
	struct a_addr sad;
{
	static char buf[256];
	(void) sprintf( buf, "%d.%d", sad.at_Net, sad.at_Node);
	return(buf);
}
#endif AAPLETALK

at_status(force, flags)
	int force;
	int flags;
{
#ifdef APPLETALK
	struct sockaddr_at *sat;

	close(s);
	s = socket(AF_APPLETALK, SOCK_DGRAM, 0);
	if (s < 0) {
		if (errno == EAFNOSUPPORT || errno == EPROTONOSUPPORT)
			return;
		perror("ifconfig: appletalk socket");
		exit(1);
	}
	strncpy(ifr.ifr_name, name, sizeof ifr.ifr_name);
	if (ioctl(s, SIOCGIFADDR, (caddr_t)&ifr) < 0) {
		if (errno == EADDRNOTAVAIL || errno == EAFNOSUPPORT) {
			if (!force)
				return;
			bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
		} else
			perror("ioctl (SIOCGIFADDR)");
	}
	sat = (struct sockaddr_at *)&ifr.ifr_addr;
	printf("\tappletalk %s ", at_ntoa(sat->at_addr));
	if (flags & IFF_POINTOPOINT) {
		strncpy(ifr.ifr_name, name, sizeof ifr.ifr_name);
		if (ioctl(s, SIOCGIFDSTADDR, (caddr_t)&ifr) < 0) {
			if (errno == EADDRNOTAVAIL)
			    bzero((char *)&ifr.ifr_addr, sizeof(ifr.ifr_addr));
			else
			    Perror("ioctl (SIOCGIFDSTADDR)");
		}
		sat = (struct sockaddr_at *)&ifr.ifr_dstaddr;
		printf("--> %s ", at_ntoa(sat->at_addr));
	}
	putchar('\n');
#endif APPLETALK
}

/*ARGSUSED*/
ether_status(force, flags)
	int force;
	int flags;
{
#ifdef SYSV
	char *ether_ntoa();
	ether_addr_t	*eas;

	/* Gross hack to avoid getting errors from /dev/lo0" */
	if (strcmp(name, LOOPBACK_IF) == 0)
		return (0);

	if (dlpi_get_address(name, &eas) == 0) {
		printf("\tether %s ", ether_ntoa(&eas));
		putchar('\n');
	}
	return (0);
#endif /* SYSV */
}

/* TODO fix include files so that they can be included here! */
#ifdef notdef
#include <inet/common.h>
#include <inet/ip.h>
#include <inet/arp.h>
#endif

#ifndef	ARP_MOD_NAME
#define	ARP_MOD_NAME	"arp"
#endif

#ifndef	IP_DEV_NAME
#define	IP_DEV_NAME	"/dev/ip"
#endif

#ifndef	IP_MOD_NAME
#define	IP_MOD_NAME	"ip"
#endif

#define	MAXPATHL	128


static char *
plumb_one_device (dev_name, ppa, mux_fd)
	char	* dev_name;
	int	ppa;
	int	mux_fd;
{
	int	arp_fd = -1;
	char	* err_str;
	int	ip_fd = -1;
	int	arp_muxid, ip_muxid;

	/* Open the device and push IP */

	if ((ip_fd = open(dev_name, 0)) == -1) {
		err_str = dev_name;
		goto done;
	}

	if (ioctl(ip_fd, I_PUSH, IP_MOD_NAME) == -1) {
		err_str = "ioctl I_PUSH";
		goto done;
	}

	if (ioctl(ip_fd, IF_UNITSEL, (char *)&ppa) == -1) {
		err_str = "ioctl IF_UNITSEL (ip)";
		goto done;
	}

	/* Check if IFF_NOARP is set */
	strncpy(ifr.ifr_name, name, sizeof ifr.ifr_name);
	if (ioctl(ip_fd, SIOCGIFFLAGS, (caddr_t)&ifr) < 0) {
		Perror("plumb: ioctl (SIOCGIFFLAGS)");
		exit(1);
	}
	if (!(ifr.ifr_flags & IFF_NOARP)) {
		if ((arp_fd = open(dev_name, 0)) == -1) {
			err_str = dev_name;
			goto done;
		}

		if (ioctl(arp_fd, I_PUSH, ARP_MOD_NAME) == -1) {
			err_str = "ioctl I_PUSH";
			goto done;
		}
		if (ioctl(ip_fd, I_PUSH, ARP_MOD_NAME) == -1) {
			err_str = "ioctl I_PUSH";
			goto done;
		}
		/* Note that arp has no support for transparent ioctls */
		if (strioctl(arp_fd, IF_UNITSEL, (char *)&ppa, 
			     sizeof(ppa)) == -1) {
			err_str = "ioctl IF_UNITSEL (arp)";
			goto done;
		}
		if ((arp_muxid = ioctl(mux_fd, I_PLINK, arp_fd)) == -1) {
			err_str = "ioctl I_PLINK";
			goto done;
		}
		if (debug)
			printf("arp muxid = %d\n", arp_muxid);
	}
	if ((ip_muxid = ioctl(mux_fd, I_PLINK, ip_fd)) == -1) {
		if (!(ifr.ifr_flags & IFF_NOARP))
			(void)ioctl(mux_fd, I_PUNLINK, arp_muxid);
		err_str = "ioctl I_PLINK";
		goto done;
	}
	if (debug)
		printf("ip muxid = %d\n", ip_muxid);

	err_str = (char *)0;
done:
	close(arp_fd);
	close(ip_fd);
	return err_str;
}

static foundif;
static char savedname[30];

void
matchif(argc, argv, af, ifrp)
	int argc;
	char **argv;
	int af;
	register struct ifreq *ifrp;
{
	if (strcmp(savedname, name) == 0)
		foundif = 1;
}

void 
inetunplumb(arg)
	char *arg;
{
	int muxid;
	int mux_fd;

	muxid = atoi(arg);
	if (muxid == 0) {
		fprintf(stderr, "ifconfig: bad muxid <%s>\n", arg);
		exit (1);
	}
	mux_fd = open(IP_DEV_NAME, 2);
	if (mux_fd == -1) {
		perror(IP_DEV_NAME);
		exit(1);
	}
	if (ioctl(mux_fd, I_PUNLINK, muxid) < 0) {
		perror("ioctl (I_PUNLINK)");
		exit (1);
	}
	(void) close(mux_fd);
}

void
inetplumb()
{
	char		path[MAXPATHL];
	int		ppa;
	char 		mux_fd;
	char 		*err_str;

	/* Gross hack to avoid "/dev/sle0:: no such file or directory" */
	if (strchr(name, ':'))
		return;

	/* Check if the interface already exists */
	foundif = 0;
	strcpy(savedname, name);
	foreachinterface(matchif, 0, (char **)0, AF_INET, 0, 0);
	/* Restore */
	strcpy(name, savedname);

	if (foundif) {
		return;
	}
	ppa = ifname2device_ppa(name, path);
	if (ppa == -2) {
		/* Not found */
		fprintf(stderr, "ifconfig: %s - ", name);
		perror(path);
		return;
	}
	if (ppa == -1) {
		/* Attach not needed - ip will figure this out */
		ppa = 0;
	}
	mux_fd = open(IP_DEV_NAME, 2);
	if (mux_fd == -1) {
		perror(IP_DEV_NAME);
		exit(1);
	}
	err_str = plumb_one_device(path, ppa, mux_fd);
	if (err_str) {
		perror(err_str);
		exit(1);
	}
	(void) close(mux_fd);
}

Perror(cmd)
	char *cmd;
{
	extern int errno;

	fprintf(stderr, "ifconfig: ");
	switch (errno) {

	case ENXIO:
		fprintf(stderr, "%s: no such interface\n", cmd);
		break;

	case EPERM:
		fprintf(stderr, "%s: permission denied\n", cmd);
		break;

	default:
		perror(cmd);
	}
	exit(1);
	/* NOTREACHED */
}

struct	in_addr inet_makeaddr();

in_getaddr(s, saddr)
	char *s;
	struct sockaddr *saddr;
{
	register struct sockaddr_in *sin = (struct sockaddr_in *)saddr;
	struct hostent *hp;
	struct netent *np;
	int val;

	bzero((char *)saddr, sizeof *saddr);
	sin->sin_family = AF_INET;

	/*
	 *	Try to catch attempts to set the broadcast address to all 1's.
	 */
	if (strcmp(s,"255.255.255.255") == 0 || 
	    ((u_int) strtol(s, (char **) NULL, 0) == (u_int) 0xffffffff)) {
		sin->sin_addr.s_addr = 0xffffffff;
		return;
	}

	val = inet_addr(s);
	if (val != -1) {
		sin->sin_addr.s_addr = val;
		return;
	}
	hp = gethostbyname(s);
	if (hp) {
		sin->sin_family = hp->h_addrtype;
		bcopy(hp->h_addr, (char *)&sin->sin_addr, hp->h_length);
		return;
	}
	np = getnetbyname(s);
	if (np) {
		sin->sin_family = np->n_addrtype;
		sin->sin_addr = inet_makeaddr(np->n_net, INADDR_ANY);
		return;
	}
	fprintf(stderr, "ifconfig: %s: bad address\n", s);
	exit(1);
}

/*
 * Print a value a la the %b format of the kernel's printf
 */
printb(s, v, bits)
	char *s;
	register char *bits;
	register unsigned short v;
{
	register int i, any = 0;
	register char c;

	if (bits && *bits == 8)
		printf("%s=%o", s, v);
	else
		printf("%s=%x", s, v);
	bits++;
	if (bits) {
		putchar('<');
		while (i = *bits++) {
			if (v & (1 << (i-1))) {
				if (any)
					putchar(',');
				any = 1;
				for (; (c = *bits) > 32; bits++)
					putchar(c);
			} else
				for (; *bits > 32; bits++)
					;
		}
		putchar('>');
	}
}

xns_getaddr(addr, saddr)
char *addr;
struct sockaddr *saddr;
{
#ifdef NS
	struct sockaddr_ns *sns = (struct sockaddr_ns *)saddr;
	struct ns_addr ns_addr();

	bzero((char *)saddr, sizeof *saddr);
	sns->sns_family = AF_NS;
	sns->sns_addr = ns_addr(addr);
#endif
}

at_getaddr(addr, saddr)
char *addr;
struct sockaddr *saddr;
{
# ifdef APPLETALK
	struct sockaddr_at *sat = (struct sockaddr_at *)saddr;

	bzero((char *)saddr, sizeof *saddr);
	sat->at_family = AF_APPLETALK;
	sat->at_addr.at_Net = atoi(addr);
# endif APPLETALK
}

#ifdef SYSV
extern ether_addr_t *ether_aton();
#else
extern struct ether_addr *ether_aton();
#endif SYSV

ether_getaddr(addr, saddr)
char *addr;
struct sockaddr *saddr;
{
#ifdef SYSV
	ether_addr_t *eaddr;
#else
	struct ether_addr *eaddr;
#endif SYSV

	bzero((char *)saddr, sizeof *saddr);
	saddr->sa_family = AF_UNSPEC;
	/*
	 * call the library routine to do the conversion.
	 */
	eaddr = ether_aton(addr);
	if (eaddr == NULL) {
		fprintf(stderr, "ifconfig: %s: bad address\n", addr);
		exit(1);
	}
	bcopy(eaddr, saddr->sa_data, sizeof(*eaddr));
}

/*
 * Look in the NIS for the network mask.
 * returns true if we found one to set.
 */
in_getmask(saddr)
	struct sockaddr_in *saddr;
{
	char *out;
	u_char *bytes;
	int val;
	char key[128];
	struct in_addr net;
	u_long i;
#define OUTBUFLEN 1024
	char outbuf[OUTBUFLEN];	/* buffer for getmaskbyaddr() */

	if (!setaddr) {
		/*
		 * If we do not already have an address to set, then we just
		 * read the interface to see if it is already set.
		 */
		strncpy(ifr.ifr_name, name, sizeof (ifr.ifr_name));
		if (ioctl(s, SIOCGIFADDR, (caddr_t)&ifr) < 0) {
			if (errno != EADDRNOTAVAIL)
				printf("Need net number for mask\n");
			return(0);
		}
		sin = * ( (struct sockaddr_in *)&ifr.ifr_addr);
	}
	i = ntohl(sin.sin_addr.s_addr);
	bytes = (u_char *)(&net);
	if (IN_CLASSA(i)) {
		net.s_addr = htonl(i & IN_CLASSA_NET);
		sprintf(key, "%d", bytes[0]);
	}
	else if (IN_CLASSB(i)) {
		net.s_addr = htonl(i & IN_CLASSB_NET);
		sprintf(key, "%d.%d", bytes[0], bytes[1]);
	}
	else {
		net.s_addr = htonl(i & IN_CLASSC_NET);
		sprintf(key, "%d.%d.%d", bytes[0], bytes[1], bytes[2]);
	}
	out = getmaskbyaddr(key,outbuf,OUTBUFLEN);
	if (out == NULL) {
		  /*
		   * If at first not found, try unshifted too
		   */
		strcpy( key, inet_ntoa(net));
		out = getmaskbyaddr(key, outbuf, OUTBUFLEN);
		if (out == NULL) {
			saddr->sin_addr.s_addr = INADDR_ANY;
			return(0);
		}
	}
	val = (int)inet_addr(out);
	if (val == -1) {
		printf("Invalid netmask for %s: %s\n", key, out);
		return(0);
	}
	saddr->sin_family = AF_INET;
	saddr->sin_addr.s_addr = val;
	printf("Setting netmask of %s to %s\n", name,
				inet_ntoa(saddr->sin_addr) );
	return(1);
}
	
#ifdef SYSV
strioctl(s, cmd, buf, buflen)
	int s;
	int cmd;
	char *buf;
	int buflen;
{
	struct strioctl ioc;

	memset((char *)&ioc, 0, sizeof(ioc));
	ioc.ic_cmd = cmd;
	ioc.ic_timout = 0;
	ioc.ic_len = buflen;
	ioc.ic_dp = buf;
	return (ioctl(s, I_STR, (char *)&ioc));
}
#else
strioctl(s, cmd, buf, buflen)
	int s;
	int cmd;
	char *buf;
	int buflen;
{
	return (ioctl(s, cmd, buf));
}
#endif
