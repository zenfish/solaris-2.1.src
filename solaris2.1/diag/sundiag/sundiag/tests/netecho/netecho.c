/*
 * @(#)netecho.c	1.6 9/9/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 * Deyoung Hong
 *
 *	A general network test.
 */

#include <stdio.h>
#include <fcntl.h>
#include <malloc.h>
#include <string.h>
#include <netdb.h>
#include <memory.h>

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <sys/stropts.h>

#ifdef	SVR4
#include <sys/dlpi.h>
#else	SVR4
#include <net/nit.h>
#include <net/nit_if.h>
#include <net/nit_pf.h>
#include <net/packetfilt.h>
#endif	SVR4
#include <net/if.h>

#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>

#include <arpa/inet.h>

#include "net.h"

#ifdef	SVR4
#define	random()	lrand48()
#endif	SVR4


/*
 * Global variables.
 */
char msg_usage[] = "[TARGET=h1+h2+...] [IF=interface] [TEST=0..7] [N=nopkts] [P=pattern] [T=seconds] [R=retries] [W] [S]";

char ifname[MAXNAMELEN] = TESTDEVICE;
int testtype = ALL_TEST;
int nopkts = NOPKTS;
int pattern = ALLPATTERNS;
int mindatalen = 0;
int maxdatalen = 0;
int timeout = MAXTIMEOUT;
int retry = MAXRETRY;
int etherswitch = FALSE;
int printwarning = FALSE;
u_char *txdata = NULL;
u_char *rxdata = NULL;
int notargets = 0;
host_info_t *target = NULL;
int nobroads = 0;
host_info_t *broad = NULL;
int nosources = 0;
host_info_t *source = NULL;
host_info_t *myhost = NULL;


/*
 * Set packet data length per device type.
 */
echo_datalen_t echodatalen[] = {
	"fddi",	4,	MAXFDDIDATA,
	"bf",	4,	MAXFDDIDATA,
	"tr",	4,	MAXTRDATA,
	"le",	4,	MAXETHERDATA,
	"ie",	4,	MAXETHERDATA,
	"",	4,	MAXETHERDATA,			/* default */
	NULL
};


/*
 * Extern variables.
 */
extern int errno;
extern char *device_name;
extern char *versionid;


/*
 * Forward declarations.
 */
int parse_arg();
char *zalloc();
int routine_usage();
void check_if();
int open_socket(), open_device();
void init_var(), init_test();
void map_test_target(), map_target_info();
void find_test_target();
void run_test();
int strioctl();
void random_test(), increment_test(), pattern_test(), echo_test();
void data_cmp();
void map_hosttoin(), map_intohost(), map_intoen();
void print_warning(), print_host();
void get_enaddr();
void bfill_inc(), bfill_rnd();
void clean_up();
void find_any_target(), find_etherswitch_target();
void open_icmp_echo(), close_icmp_echo();
void send_icmp_echo();
int recv_icmp_echo();
void connect_target();
void arp_resolve();
int socket(), close();
int ioctl();
char *ether_ntoa();
long random();
long strtol();
int putmsg(), getmsg();


/*
 * Main entry.
 */
int
main(argc, argv)
register int argc;
register char **argv;
{
	versionid = "1.0";
	device_name = ifname;
	init_var();
	test_init(argc, argv, parse_arg, routine_usage, msg_usage); 
#ifdef	NETDEBUG
	if (verbose || debug) {
		register int k;
		for (k = 0; k < argc; k++)
			send_message(0, CONSOLE, "%s ", argv[k]);
		send_message(0, CONSOLE, "\n");
	}
#endif	NETDEBUG
	init_test();
	map_test_target();
	if (notargets == 0)
		find_test_target();
	run_test();
	clean_up();
	test_end();
	return (0);
}


/*
 * Routine to initialize all variables.
 */
static void
init_var()
{
	register int k;

	/* allocate address info */
	source = (host_info_t *) zalloc(MAXIFS * sizeof (host_info_t));
	broad = (host_info_t *) zalloc(MAXIFS * sizeof (host_info_t));
	target = (host_info_t *) zalloc(MAXTARGET * sizeof (host_info_t));

	/* initialize ethernet port addresses */
	for (k = 0; k < MAXIFS; k++) {
		source[k].etherport = ETHERSW_PORT_TBD;
		broad[k].etherport = ETHERSW_PORT_TBD;
	}
	for (k = 0; k < MAXTARGET; k++)
		target[k].etherport = ETHERSW_PORT_TBD;

	/* allocate transmit and receive data buffers */
	txdata = (u_char *) zalloc(MAXDATAPKT);
	rxdata = (u_char *) zalloc(MAXDATAPKT);
}


/*
 * Parse a specific argument from the command line.
 * Returns true if option specified is a test option, else false.
 * This routine is repeatedly called for each argument by test_init().
 */
static int
parse_arg(argv, index)
register char **argv;
register int  index;
{
	register int valid = TRUE, k;
	register char *targ;
	u_long inaddr;

	if (strncmp(argv[index], "TARGET=", 7) == 0) {
		targ = argv[index]+7;
		do {
			if (k = strcspn(targ, "+")) {
				if ((inaddr = (int) inet_addr(targ)) != -1)
					target[notargets].inaddr.s_addr = inaddr;
				else
					(void) strncpy(target[notargets].hostname, targ, k);
				if (++notargets >= MAXTARGET) break;
				targ += k;
			}
			if (*targ == '+') targ++;
		} while (*targ);
	}
	else if (strncmp(argv[index], "IF=", 3) == 0) {
		if (argv[index][3] == NULL)
			(void) strcpy(ifname, TESTDEVICE);
		else
			(void) strcpy(ifname, argv[index]+3);
	}
	else if (strncmp(argv[index], "TEST=", 5) == 0) {
		testtype = strtol(argv[index]+5, (char **)NULL, 0);
		if (testtype < 0 || testtype > ALL_TEST)
			valid = FALSE;
	}
	else if (strncmp(argv[index], "N=", 2) == 0) {
		nopkts = strtol(argv[index]+2, (char **)NULL, 0);
	}
	else if (strncmp(argv[index], "P=", 2) == 0) {
		pattern = strtol(argv[index]+2, (char **)NULL, 0);
		if (pattern < 0 || pattern > MAXBYTE)
			valid = FALSE;
	}
	else if (strncmp(argv[index], "T=", 2) == 0) {
		timeout = strtol(argv[index]+2, (char **)NULL, 0);
	}
	else if (strncmp(argv[index], "R=", 2) == 0) {
		retry = strtol(argv[index]+2, (char **)NULL, 0);
	}
	else if (strcmp(argv[index], "W") == 0) {
		printwarning = TRUE;
	}
	else if (strcmp(argv[index], "S") == 0) {
		etherswitch = TRUE;
	}
	else {
		valid = FALSE;
	}

	return (valid);
}


/*
 * Routine to display info about the test options.
 */
static int
routine_usage()
{
	send_message(0, CONSOLE, "Network test options (%s):\n\
	TARGET=  List of test targets can be host name, or inet address\n\
	IF=      Network interface name (default %s)\n\
	TEST=    Test type (inclusive or 1=RND, 2=INC, 4=PAT, default 7=ALL)\n",
						"9/9/92", TESTDEVICE);

	send_message(0, CONSOLE, "\
	N=       Number of random/pattern packets (default %d)\n\
	P=       Specific data pattern (default all patterns 0 to 0xFF)\n\
	T=       Number of seconds to wait before time out (default %d)\n\
	R=       Number of test timeout retries (default %d)\n\
	W        Print warning messages\n\
	S        Ethernet switch (SunBox) type test\n\n",
						NOPKTS, MAXTIMEOUT, MAXRETRY);
	return (0);
}


/*
 * Routine to check and initialize all necessary conditions before
 * running tests.
 */
static void
init_test()
{
	register echo_datalen_t *ep;
	register int k, len1, len2;

	func_name = "init_test";
	TRACE_IN
	/* enable verbose if debug */
	if (debug) verbose = TRUE;

	/* check device name, also set up source and broadcast */
	check_if(ifname);
	if (!etherswitch) nobroads = 1;

	/* adjust max echo data length for device */
	for (ep = echodatalen; ep->device; ep++) {
		len1 = strcspn(ifname, "0123456789");
		len2 = strlen(ep->device);
		k = (len2 && len2 < len1) ? len1 : len2;
		if (strncmp(ep->device, ifname, k) == 0) {
			mindatalen = ep->minecholen;
			maxdatalen = ep->maxecholen;
			send_message(0, VERBOSE,
		"Set echo data length for device type '%s' to min %d max %d",
					ep->device, mindatalen, maxdatalen);
			break;
		}
	}

	print_host(myhost, "Source:");
	TRACE_OUT
}


/*
 * This routine searches through all the network interfaces to validate the
 * specified device name.  It will also set up the local device address info.
 */
static void
check_if(ifname)
register char *ifname;
{
	struct ifconf ifc;
	struct ifreq reqbuf[MAXIFS];
	register struct ifreq *ifr;
	register struct sockaddr_in *sin;
	register host_info_t *local, *broadp;
	register int s, k;

	func_name = "check_if";
	TRACE_IN
	send_message(0, VERBOSE, "Probing for network interface %s", ifname);
	s = open_socket(SOCK_DGRAM, 0);
	bzero((char *)&ifc, sizeof (struct ifconf));
	ifc.ifc_buf = (char *)&reqbuf[0];
	ifc.ifc_len = sizeof (reqbuf);

	/* search thru all the network interfaces for specified device name */
	if (ioctl(s, SIOCGIFCONF, (char *)&ifc) < 0)
		send_message(ER_SYS, FATAL, er_ioctl, "SIOCGIFCONF",
								errmsg(errno));
	ifr = ifc.ifc_req;
	for (k = ifc.ifc_len / sizeof (struct ifreq); k > 0; k--, ifr++) {
		/* search for valid flags */
		if (ioctl(s, SIOCGIFFLAGS, (char *)ifr) < 0)
			send_message(ER_SYS, FATAL, er_ioctl, "SIOCGIFFLAGS",
								errmsg(errno));
		if (!(ifr->ifr_flags & IFF_UP) ||
		    !(ifr->ifr_flags & IFF_BROADCAST) ||
		     (ifr->ifr_flags & IFF_LOOPBACK) ||
		     (ifr->ifr_flags & IFF_POINTOPOINT) ||
		     (ifr->ifr_flags & IFF_NOARP))
			continue;

		local = &source[nosources++];
		broadp = &broad[nobroads];

		/* get ethernet address */
		if (etherswitch)
			get_enaddr(ifname, &local->enaddr);

		/* get internet address */
		sin = (struct sockaddr_in *)&ifr->ifr_addr;
		bzero((char *)sin, sizeof (struct sockaddr_in));
		if (ioctl(s, SIOCGIFADDR, (char *)ifr) < 0)
			send_message(ER_SYS, FATAL, er_ioctl, "SIOCGIFADDR",
								errmsg(errno));
		local->inaddr.s_addr = sin->sin_addr.s_addr;
		map_intohost(&local->inaddr, local->hostname);
		print_host(local, "Found %s", ifr->ifr_name);

		/* get broadcast address */
		sin = (struct sockaddr_in *)&ifr->ifr_addr;
		bzero((char *)sin, sizeof (struct sockaddr_in));
		if (ioctl(s, SIOCGIFBRDADDR, (char *)ifr) < 0)
			send_message(ER_SYS, FATAL, er_ioctl, "SIOCGIFBRDADDR",
								errmsg(errno));
		broadp->inaddr.s_addr = sin->sin_addr.s_addr;

		/* get interface netmask */
		sin = (struct sockaddr_in *)&ifr->ifr_addr;
		if (ioctl(s, SIOCGIFNETMASK, (char *)ifr) < 0)
			send_message(ER_SYS, FATAL, er_ioctl, "SIOCGIFNETMASK",
								errmsg(errno));
		map_intohost(&broadp->inaddr, broadp->hostname);
		print_host(broadp, "netmask %s broadcast",
						inet_ntoa(sin->sin_addr));

		/* check if device is test interface */
		if (strcmp(ifr->ifr_name, ifname) == 0) {
			myhost = local;
			/*
			 * For SunBox, nobroads should be incremented if
			 * physical device matches ifname. This is TBD.
			 */
			nobroads++;
		}
		else bzero((char *)broadp, sizeof (host_info_t));
	}

	if (!myhost)
		send_message(ER_TEST, ERROR, er_device, ifname);
	TRACE_OUT
}


/*
 * Routine map all the specified test targets.
 */
static void
map_test_target()
{
	register int k;

	func_name = "map_test_target";
	TRACE_IN
	/* remove source host from target list */
	for (k = 0; k < notargets; ) {
		if (target[k].inaddr.s_addr == myhost->inaddr.s_addr ||
		    strcmp(target[k].hostname, myhost->hostname) == 0) {
			(void) bcopy((char *)&target[k+1], (char *)&target[k], 
					(notargets-k-1) * sizeof (host_info_t));
			notargets--;
		}
		else k++;
	}

	/* print target info */
	for (k = 0; k < notargets; k++) {
		map_target_info(&target[k]);
		print_host(&target[k], "Target #%d specified:", k+1);
	}
	TRACE_OUT
}


/*
 * Routine to map the target host and address info.
 */
void
map_target_info(host)
register host_info_t *host;
{
	func_name = "map_target_info";
	TRACE_IN
	if (*host->hostname) {
		map_hosttoin(host->hostname, &host->inaddr);
		if (etherswitch)
			map_intoen(&host->inaddr, &host->enaddr);
	}
	else if (host->inaddr.s_addr) {
		map_intohost(&host->inaddr, host->hostname);
		if (etherswitch)
			map_intoen(&host->inaddr, &host->enaddr);
	}
	TRACE_OUT
}


/*
 * Find the necessary test targets.
 */
static void
find_test_target()
{
	register int k;

	func_name = "find_test_target";
	TRACE_IN
	if (etherswitch) {
		find_etherswitch_target();
		for (k = 0; k < notargets; k++) {
			print_host(&target[k], "Target #%d found:", k+1);
		}
	}
	else {
		find_any_target();
		print_host(&target[0], "Target found:");
	}
	TRACE_OUT
}


/*
 * Execute network test.
 */
static void
run_test()
{
	func_name = "run_test";
	TRACE_IN
	/* set up for quick test */
	if (quick_test) {
		testtype = RND_TEST;
		nopkts = NOPKTS / 4;
	}

	if (notargets) {
		open_icmp_echo();
		if (notargets == 1)
			connect_target(&target[0].inaddr);
		if (testtype & RND_TEST)
			random_test();
		if (testtype & INC_TEST)
			increment_test();
		if (testtype & PAT_TEST)
			pattern_test();
		close_icmp_echo();
	}
	TRACE_OUT
}


/*
 * Network random test.
 */
static void
random_test()
{
	register int k, len;

	func_name = "random_test";
	TRACE_IN
	send_message(0, VERBOSE,
"Random test: %d packets of random datalen and random pattern",
							nopkts);
	for (k = 0; k < nopkts; k++) {
		len = random() % (maxdatalen - mindatalen + 1) + mindatalen;
		bfill_rnd(txdata, len);
		echo_test(len);
	}
	(void) sleep((u_int) (timeout * 2));
	TRACE_OUT
}


/*
 * Network increment test.
 */
static void
increment_test()
{
	register int len;

	func_name = "increment_test";
	TRACE_IN
	send_message(0, VERBOSE,
"Increment test: %d packets of datalen %d to %d using incremental pattern",
		maxdatalen - mindatalen + 1, mindatalen, maxdatalen);

	for (len = mindatalen; len <= maxdatalen; len++) {
		bfill_inc(txdata, len, len, 1);
		echo_test(len);
	}
	(void) sleep((u_int) (timeout * 2));
	TRACE_OUT
}


/*
 * Network pattern test.
 */
static void
pattern_test()
{
	register int pat, len, k;

	func_name = "pattern_test";
	TRACE_IN
	len = maxdatalen;
	if (pattern == ALLPATTERNS) {
		pat = 0;
		send_message(0, VERBOSE,
"Pattern test: %d packets of datalen %d using patterns 0 to 0xFF", nopkts, len);
	}
	else {
		pat = pattern;
		send_message(0, VERBOSE,
"Pattern test: %d packets of datalen %d using pattern 0x%X", nopkts, len, pat);
	}

	for (k = 0; k < nopkts; k++) {
		(void) memset((char *)txdata, pat, len);
		echo_test(len);
		if (pattern == ALLPATTERNS)
			pat = (pat + 1) & MAXBYTE;
	}
	(void) sleep((u_int) (timeout * 2));
	TRACE_OUT
}


/*
 * Perform echo test on all targets.
 */
static void
echo_test(tlen)
register int tlen;
{
	struct in_addr from;
	register int rlen, r, k;

	func_name = "echo_test";
	TRACE_IN
	/* test each targets */
	for (k = 0; k < notargets; k++) {
		for (r = 0; r < retry; r++) {
			send_icmp_echo(&target[k].inaddr, txdata, tlen);
			(void) memset((char *)rxdata, (int) ~(*txdata), tlen);
			while ((rlen = recv_icmp_echo(&from, rxdata, 
						tlen, timeout)) >= 0) {
				if (from.s_addr == target[k].inaddr.s_addr) {
					data_cmp(txdata, rxdata, tlen, rlen);
					break;
				}
			}
			if (rlen >= 0) break;
			else print_warning(er_rcvicmp, target[k].hostname);
		}
		if (r >= retry)
			send_message(ER_TEST, ERROR, er_rcvicmp,
						target[k].hostname);
	}
	TRACE_OUT
}


/*
 * Compare transmit and receive data buffer.
 */
static void
data_cmp(tbuf, rbuf, tlen, rlen)
register u_char *tbuf, *rbuf;
register int tlen, rlen;
{
	register int k;

	if (tlen != rlen) {
#ifdef	NETDEBUG
		NETDEBUG_LOG(tlen, rlen);
#endif	NETDEBUG
		send_message(ER_TEST, ERROR, er_rcvlen, tlen, rlen);
	}

	for (k = 0; k < tlen; k++) {
		if (tbuf[k] != rbuf[k]) {
#ifdef	NETDEBUG
			NETDEBUG_LOG(tlen, rlen);
#endif	NETDEBUG
			send_message(ER_TEST, ERROR, er_rcvdata,
						tlen, k, tbuf[k], rbuf[k]);
		}
	}
}


/*
 * Get host internet address based on the given name.
 */
void
map_hosttoin(hostname, inaddr)
register char *hostname;
register struct in_addr *inaddr;
{
	struct hostent *hp;

	/* must be able to map host name to internet */
	hp = gethostbyname(hostname);
	if (hp == NULL)
		send_message(ER_SYS, FATAL, er_netent, hostname, errmsg(errno));
	bcopy(hp->h_addr_list[0], (char *)inaddr, sizeof (struct in_addr));
}


/*
 * Get host name based on the given internet address.
 */
void
map_intohost(inaddr, hostname)
register struct in_addr *inaddr;
register char *hostname;
{
	struct hostent *hp;

	/* it's ok if address can't be mapped to a host name */
	hp = gethostbyaddr((char *)inaddr, sizeof (struct in_addr), AF_INET);
	if (hp) (void) strcpy(hostname, hp->h_name);
}


/*
 * Get the ethernet address based on the given internet address.
 */
void
map_intoen(inaddr, enaddr)
register struct in_addr *inaddr;
register struct ether_addr *enaddr;
{
	arp_resolve(inaddr, enaddr);
}


/*
 * Routine returns a string of format "host addr" based on the given addr.
 */
char *
hostaddr(inaddr)
struct in_addr *inaddr;
{
	static char s[MAXSTRLEN];
	register struct hostent *hp;
	register char *host;

	hp = gethostbyaddr((char *)inaddr, sizeof (struct in_addr), AF_INET);
	host = hp ? hp->h_name : "inet";
	(void) sprintf(s, "%s %s", host, inet_ntoa(*inaddr));
	return (s);
}


/*
 * Print host address info structure.
 */
/*VARARGS2*/
void
print_host(host, msg, arg)
register host_info_t *host;
register char *msg;
register int arg;
{
	char s[MAXSTRLEN];

	(void) sprintf(s, msg, arg);
	if (*host->hostname) {
		(void) strcat(s, " host ");
		(void) strcat(s, host->hostname);
	}
	if (host->inaddr.s_addr) {
		(void) strcat(s, " inet ");
		(void) strcat(s, inet_ntoa(host->inaddr));
	}
	if (host->enaddr.ether_addr_octet[0]) {
		(void) strcat(s, " ether ");
		(void) strcat(s, ether_ntoa(&host->enaddr));
	}
	if (host->etherport >= 0)
		(void) sprintf(strchr(s, NULL), " port %d", host->etherport);

	send_message(0, VERBOSE, s);
}


/*
 * I_STR ioctl function.
 */
int
strioctl(s, cmd, arg, len)
register int s, cmd;
register char *arg;
register int len;
{
	struct strioctl si;

	si.ic_timout = INFTIM;
	si.ic_cmd = cmd;
	si.ic_len = len;
	si.ic_dp = arg;
	return (ioctl(s, I_STR, &si));
}


/*
 * Fill a memory block with an incremented pattern begins with start value.
 */
static void
bfill_inc(mem, size, start, inc)
register u_char *mem;
register int size, start, inc;
{
	while (size--) {
		*mem++ = (u_char) start;
		start += inc;
	}
}


/*
 * Fill a memory block with random data.
 */
static void
bfill_rnd(mem, size)
register u_char *mem;
register int size;
{
	register int sz;
	register int k;
	register long rnd;

	/* for each random() call we can fill up 25 bytes of random data */
	sz = size / 25;
	while (sz--) {
		rnd = random();
		for (k =0; k < 25; k++)
			*mem++ = rnd >> k;
	}
	/* and fill in the rest of the memory block with random data */
	sz = size % 25;
	rnd = random();
	while (sz--) *mem++ = rnd >> sz;
}


/*
 * Routine to open a socket.
 */
int
open_device(device, flags)
register char *device; 
register int flags;
{
	register int d;

	if ((d = open(device, flags)) < 0)
		send_message(ER_SYS, FATAL, er_open, device, errmsg(errno));
	return (d);
}


/*
 * Routine to open a socket.
 */
int
open_socket(type, proto)
register int type, proto;
{
	register int s;

	if ((s = socket(AF_INET, type, proto)) < 0)
		send_message(ER_SYS, FATAL, er_open, "socket", errmsg(errno));
	return (s);
}


#ifdef	SVR4
/*
 * Open Data Link Provider device and bind to the given type.
 * Return the resulting descriptor.
 */
int
dlpi_open(ifname, enaddr)
register char *ifname;
register struct ether_addr *enaddr;
{
	char dev[MAXNAMELEN];
	union DL_primitives dlp;
	struct strbuf ctl;
	int flags;
	register int fd, err;

	/* open device */
	(void) sprintf(dev, "/dev/%s", ifname);
	dev[strlen(dev)-1] = NULL;
	fd = open_device(dev, O_RDWR);

	/* attach req */
	dlp.attach_req.dl_primitive = DL_ATTACH_REQ;
	dlp.attach_req.dl_ppa = ifname[strlen(ifname) - 1] - '0';
	ctl.maxlen = 0;
	ctl.len = sizeof (dl_attach_req_t);
	ctl.buf = (char *) &dlp;
	if ((err = putmsg(fd, &ctl, NULL, 0)) < 0)
		send_message(ER_SYS, FATAL, er_syscall, "putmsg", err,
							errmsg(errno));
	/* attach ack */
        ctl.buf = (char *) &dlp;
        ctl.maxlen = sizeof (dlp);
        ctl.len = 0;
        flags = 0; 
        if ((err = getmsg(fd, &ctl, NULL, &flags)) < 0)
		send_message(ER_SYS, FATAL, er_syscall, "getmsg", err,
							errmsg(errno));
        if (dlp.dl_primitive != DL_OK_ACK)
                send_message(ER_SYS, FATAL, "dl_primitive response = %d",
						        dlp.dl_primitive);
        if (ctl.len < DL_OK_ACK_SIZE)
                send_message(ER_SYS, FATAL, "dl_ok_ack: short response");
 
	/* phys address req */
	dlp.physaddr_req.dl_primitive = DL_PHYS_ADDR_REQ;
	dlp.physaddr_req.dl_addr_type = DL_CURR_PHYS_ADDR;
	ctl.maxlen = 0;
	ctl.len = sizeof (dl_phys_addr_req_t);
	ctl.buf = (char *) &dlp;
	if ((err = putmsg(fd, &ctl, NULL, 0)) < 0)
		send_message(ER_SYS, FATAL, er_syscall, "putmsg", err,
							errmsg(errno));
	/* phys address ack */
        ctl.buf = (char *) &dlp;
        ctl.maxlen = sizeof (dlp);
        ctl.len = 0;
        flags = 0; 
        if ((err = getmsg(fd, &ctl, NULL, &flags)) < 0)
	send_message(ER_SYS, FATAL, er_syscall, "getmsg", err,
						errmsg(errno));
        if (dlp.dl_primitive != DL_PHYS_ADDR_ACK)
                send_message(ER_SYS, FATAL, "dl_primitive response = %d",
						        dlp.dl_primitive);
        if (ctl.len < DL_PHYS_ADDR_ACK_SIZE)
                send_message(ER_SYS, FATAL, "dl_phys_addr_ack: short response");
 
	/* copy phys address */
	bcopy(ctl.buf + dlp.physaddr_ack.dl_addr_offset, (char *)enaddr,
					dlp.physaddr_ack.dl_addr_length);
	return (fd);
}
#else	SVR4
/*
 * Open the NIT device, and establish the following characteristics.
 * 1)	Set it into message-discard mode.
 * 2)	Push an instance of the packet-filtering module on it that passes
 *	through only packets whose ethernet type is of specified type.
 * 3)	Bind it to the device.
 *
 * Return the resulting descriptor.
 */
int
nit_open(ifname, type)
register char *ifname;
register int type;
{
	register int fd;
	register u_short *fwp;
	struct packetfilt pf;
	struct ifreq ifr;
	struct ether_header eh;

	/* open nit */
	fd = open_device("/dev/nit", O_RDWR);

	/* message discard mode */
	if (ioctl(fd, I_SRDOPT, (char *) RMSGD) < 0)
		send_message(ER_SYS, FATAL, er_ioctl, "I_SRDOPT RMSGD", errmsg(errno));

	/* push the packet filtering module */
	if (ioctl(fd, I_PUSH, "pf") < 0)
		send_message(ER_SYS, FATAL, er_ioctl, "I_PUSH pf", errmsg(errno));

	/* set up the packet filter */
	fwp = &pf.Pf_Filter[0];
	*fwp++ = ENF_PUSHWORD +
		((u_int)&eh.ether_type - (u_int)&eh.ether_dhost) /
		sizeof (short);
	*fwp++ = ENF_PUSHLIT | ENF_EQ;
	*fwp++ = htons(type);
	pf.Pf_FilterLen = fwp - &pf.Pf_Filter[0];
	pf.Pf_Priority = 5;
	if (strioctl(fd, NIOCSETF, (char *) &pf, sizeof (pf)) < 0)
		send_message(ER_SYS, FATAL, er_ioctl, "I_STR NIOCSETF",
								errmsg(errno));

	/* bind to the interface */
	(void) strcpy(ifr.ifr_name, ifname);
	if (strioctl(fd, NIOCBIND, (char *) &ifr, sizeof (ifr)) < 0)
		send_message(ER_SYS, FATAL, er_ioctl, "I_STR NIOCBIND",
								errmsg(errno));
	return (fd);
}
#endif	SVR4


/*
 * Get ethernet address.
 */
void
get_enaddr(ifname, enaddr)
register char *ifname;
register struct ether_addr *enaddr;
{
	register int fd;
#ifdef	SVR4
	func_name = "get_enaddr";
	TRACE_IN
	fd = dlpi_open(ifname, enaddr);
	(void) close(fd);
#else	SVR4
	struct ifreq ifr;

	func_name = "get_enaddr";
	TRACE_IN
	fd = nit_open(ifname, 0);
	(void) strcpy(ifr.ifr_name, ifname);
	if (strioctl(fd, SIOCGIFADDR, (char *) &ifr, sizeof (ifr)) < 0)
		send_message(ER_SYS, FATAL, er_ioctl, "I_STR SIOCGIFADDR",
								errmsg(errno));
	bcopy(ifr.ifr_addr.sa_data, (char *)enaddr, sizeof (struct ether_addr));
	(void) close(fd);
#endif	SVR4
	TRACE_OUT
}


/*
 * Routine to allocate memory and terminate if any error occurred.
 */
char *
zalloc(size)
register u_int size;
{
	register char *p;

	if ((p = calloc(1, size)) == NULL)
		send_message(ER_SYS, FATAL, er_mem, size, errmsg(errno));
	return (p);
}


/*
 * Routine to print a warning message if the printwarning flag is set.
 */
/*VARARGS1*/
void
print_warning(msg, arg1, arg2, arg3, arg4)
register char *msg;
{
	if (printwarning || debug)
		send_message(0, WARNING, msg, arg1, arg2, arg3, arg4);
}


/*
 * This routines contains necessary code to clean up resources before exiting.
 * Note: this function is always required in order to link with sdrtns.c
 * successfully.
 */
void
clean_up()
{
	if (source) {
		(void) free((char *)source);
		source = NULL;
	}
	if (broad) {
		(void) free((char *)broad);
		broad = NULL;
	}
	if (target) {
		(void) free((char *)target);
		target = NULL;
	}
	if (txdata) {
		(void) free((char *)txdata);
		txdata = NULL;
	}
	if (rxdata) {
		(void) free((char *)rxdata);
		rxdata = NULL;
	}
	close_icmp_echo();
}
