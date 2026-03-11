/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)snoop_capture.c	1.5	92/03/24 SMI"	/* SunOS	*/

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <setjmp.h>
#include <sys/types.h>
#include <sys/signal.h>
#include <sys/time.h>
#include <sys/statvfs.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <net/if.h>
#include <netinet/in_systm.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/pfmod.h>
#include <netinet/if_ether.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/stropts.h>
#include <sys/bufmod.h>
#include <sys/dlpi.h>

#include "snoop.h"

extern char *malloc();
void quit();
void scan();
void convert_to_network();
void convert_from_network();
void convert_old();
int quitting;
extern jmp_buf jmp_env;
int netfd;
char *bufp;	/* pointer to read buffer */

/*
 * Convert a device id to a ppa value
 * e.g. "le0" -> 0
 */
int
device_ppa(device)
	char *device;
{
	char *p;

	p = strpbrk(device, "0123456789");
	if (p == NULL)
		return (0);
	return (atoi(p));
}

/*
 * Convert a device id to a pathname
 * e.g. "le0" -> "/dev/le"
 */
char *
device_path(device)
	char *device;
{
	static char buff[16];
	char *p;

	(void) strcpy(buff, "/dev/");
	(void) strcat(buff, device);
	for (p = buff + (strlen(buff) - 1); p > buff; p--)
		if (isdigit(*p))
			*p = '\0';
	return (buff);
}

/* Do whatever is necessary to initialize the interface
 * for packet capture. Open the device (usually /dev/le),
 * attach and bind the network interface, request raw ethernet
 * packets and set promiscuous mode, push the streams buffer
 * module and packet filter module, set various buffer
 * parameters.
 */
void
initdevice(device, snaplen, chunksize, timeout, fp)
	char *device;
	u_long snaplen, chunksize;
	struct timeval *timeout;
	struct packetfilt *fp;
{
	union DL_primitives dl;
	struct packetfilt pf;
	char *devname;
	int ppa;
	extern int Pflg;

	/*
	 * Determine which network device
	 * to use if none given.
	 * Should get back a value like "le0".
	 */

	if (device == NULL) {
		char cbuf[BUFSIZ];
		struct ifconf ifc;
		struct ifreq *ifr;
		int s;
		int n;

		if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		    pr_err("socket");

		ifc.ifc_len = sizeof cbuf;
		ifc.ifc_buf = cbuf;
		if (ioctl(s, SIOCGIFCONF, (char *)&ifc) < 0)
			pr_err("ioctl SIOCGIFCONF");

		n = ifc.ifc_len / sizeof (struct ifreq);
		ifr = ifc.ifc_req;
		for (; n > 0; n--, ifr++) {
			if (ioctl(s, SIOCGIFFLAGS, (char *)ifr) < 0)
				pr_err("ioctl SIOCGIFFLAGS");
			if ((ifr->ifr_flags &
				(IFF_LOOPBACK|IFF_UP|IFF_RUNNING)) ==
				(IFF_UP|IFF_RUNNING))
				break;
		}

		if (n == 0)
			pr_err("No network interface devices found");

		device = ifr->ifr_name;
		(void) close(s);
	}

	devname = device_path(device);
	if ((netfd = open(devname, O_RDWR)) < 0)
		pr_err("%s: %m", devname);

	ppa = device_ppa(device);

	/*
	 * Check for DLPI Version 2.
	 */
	dlinforeq(netfd, &dl);
	if (dl.info_ack.dl_version != DL_VERSION_2)
		pr_err("DL_INFO_ACK:  incompatible version %d",
		dl.info_ack.dl_version);

	/*
	 * Attach and Bind.
	 */
	dlattachreq(netfd, ppa);
	dlbindreq(netfd, 0, 0, DL_CLDLS, 0);

	(void) fprintf(stderr, "Using device %s ", device);

	/* If Pflg not set - use physical level
	 * promiscuous mode.  Otherwise - just SAP level.
	 */
	if (!Pflg) {
		if (geteuid() != 0)
			pr_err("Must be root to capture in promiscuous mode\n");
		(void) fprintf(stderr, "(promiscuous mode)\n");
		dlpromiscon(netfd, DL_PROMISC_PHYS);
	} else
		(void) fprintf(stderr, "(non promiscuous)\n");

	dlpromiscon(netfd, DL_PROMISC_SAP); 

	if (ioctl(netfd, DLIOCRAW, 0) < 0) {
		close(netfd);
		pr_err("ioctl: DLIOCRAW: %s: %m", devname);
	}

	if (fp) {
		/*
		 * push and configure the packet filtering module
		 */
		if (ioctl(netfd, I_PUSH, "pfmod") < 0) {
			close(netfd);
			pr_err("ioctl: I_PUSH pfmod: %s: %m", devname);
		}

		if (strioctl(netfd, PFIOCSETF, -1, sizeof (*fp), fp) < 0) {
			close(netfd);
			pr_err("PFIOCSETF: %s: %m", devname);
		}
	}

	if (ioctl(netfd, I_PUSH, "bufmod") < 0) {
		close(netfd);
		pr_err("push bufmod: %s: %m", devname);
	}

	if (strioctl(netfd, SBIOCSTIME, -1, sizeof (struct timeval),
		timeout) < 0) {
		close(netfd);
		pr_err("SBIOCSTIME: %s: %m", devname);
	}

	if (strioctl(netfd, SBIOCSCHUNK, -1, sizeof (u_int),
		&chunksize) < 0) {
		close(netfd);
		pr_err("SBIOCGCHUNK: %s: %m", devname);
	}

	if (strioctl(netfd, SBIOCSSNAP, -1, sizeof (u_int),
		&snaplen) < 0) {
		close(netfd);
		pr_err("SBIOCSSNAP: %s: %m", devname);
	}

	/*
	 * Flush the read queue, to get rid of anything that
	 * accumulated before the device reached its final configuration.
	 */
	if (ioctl(netfd, I_FLUSH, FLUSHR) < 0) {
		close (netfd);
		pr_err("I_FLUSH: %s: %m", devname);
	}
}

/* Read packets from the network.  Initdevice is called in
 * here to set up the network interface for reading of
 * raw ethernet packets in promiscuous mode into a buffer.
 * Packets are read and either written directly to a file
 * or interpreted for display on the fly.
 */
net_read(chunksize, filter, proc, flags)
	int chunksize, filter;
	void (*proc)();
	int flags;
{
	int r = 0;
	struct strbuf data;
	int flgs;
	extern int count;

	signal(SIGINT , quit);
	signal(SIGTERM, quit);
	signal(SIGHUP , quit);

	data.len = 0;
	count = 0;

	/* allocate a read buffer */

	bufp = malloc(chunksize);
	if (bufp == NULL)
		pr_err("no memory for %dk buffer", chunksize);

	/*
	 *	read frames
	 */
	for (;;) {
		data.maxlen = chunksize;
		data.len = 0;
		data.buf = bufp;
		flgs = 0;

		r = getmsg(netfd, NULL, &data, &flgs);

		if (r < 0 || quitting)
			break;

		if (data.len <= 0)
			continue;
	
		scan(bufp, data.len, filter, 0, 0, proc, 0, 0, flags);
	}

	free(bufp);
	close(netfd);

	if (!quitting) {
		if (r < 0)
			pr_err("network read failed: %m");
		else
			pr_err("network read returned %d", r);
	}
}

void
scan(buf, len, filter, cap, old, proc, first, last, flags)
	char *buf;
	int len, filter, cap, old;
	void (*proc)();
	int first, last;
	int flags;
{
	char *bp, *bufstop;
	struct sb_hdr *hdrp;
	extern int count, maxcount;

	proc(0, 0, 0);
	bufstop = buf + len;

	/*
	 * Loop through each packet in the buffer
	 */
	for (bp = buf ; bp < bufstop ; bp += hdrp->sbh_totlen) {
		hdrp = (struct sb_hdr *) bp;

		/* If the packets come from an old capture
		 * file, convert the header.
		 */
		if (old)
			convert_old(hdrp);

		/* Check for valid header */

		if (hdrp->sbh_totlen > 1550) {
			(void) fprintf(stderr, "offset %d: totlen=%d\n",
				buf - bp, hdrp->sbh_totlen);
			if (cap)
				pr_err("bad packet header in capture file");
			else
				pr_err("bad packet header in buffer");
		}

		if (!filter ||
			want_packet(bp + sizeof(*hdrp),
				hdrp->sbh_msglen,
				hdrp->sbh_origlen)) {
			count++;
			if (!cap || count >= first)
				proc(hdrp, count, flags);

			if (cap && count >= last)
				break;

			if (maxcount && count >= maxcount)
				pr_err("%d packets captured", count);
		}
	}
	proc(0, -1, 0);
}

/* Longjmp here if a keyboard ^C is received
 */
void
quit ()
{
	quitting++;
}


/* Routines for opening,closing,reading and writing
 * a capture file of packets saved with the -o option.
 */
int capfile_in;
int capfile_out;
int spaceavail;

/* The snoop capture file has a header to identify
 * it as a capture file and record its version.
 *
 *   0   1   2   3   4   5   6   7   8   9  10  11
 * +---+---+---+---+---+---+---+---+---+---+---+---+---+
 * | s | n | o | o | p | \0| \0| \0|    version    | 
 * +---+---+---+---+---+---+---+---+---+---+---+---+---+
 * |     word 0    |     word 1    |     word 2    |
 *
 * A file without this header is assumed to be an
 * old format snoop file.
 */
const char *snoop_id = "snoop\0\0\0";
const int snoop_idlen = 8;
const int snoop_version = 1;

cap_open(name)
	char *name;
{
	struct statvfs fs;

	capfile_out = open(name, O_CREAT | O_TRUNC | O_RDWR, 0666);
	if (capfile_out < 0)
		pr_err("%s: %m", name);

	if (fstatvfs(capfile_out, &fs) < 0)
		pr_err("statvfs: %m");

	write (capfile_out, snoop_id, snoop_idlen);
	write (capfile_out, &snoop_version, sizeof(int));

	spaceavail = fs.f_bavail * fs.f_bsize;
}

cap_close()
{
	close(capfile_out);
}

cap_read(first, last, name, filter, proc, flags)
	int first, last; 
	char *name;
	int filter;
	void (*proc)();
	int flags;
{
	static char *buffp = NULL;
	static int len = 0;
	struct stat st;
	extern int count;
	int cap_vers;
	int new;
	int *word;

	capfile_in = open(name, O_RDONLY);
	if (capfile_in < 0)
		pr_err("couldn't open %s: %m", name);

	if (fstat(capfile_in, &st) < 0)
		pr_err("couldn't stat %s: %m", name);
	len = st.st_size;

	buffp = mmap(0, len, PROT_READ, MAP_PRIVATE, capfile_in, 0);
	close(capfile_in);
	if (buffp == NULL)
		pr_err("couldn't mmap %s: %m", name);

	/* Check if new snoop capture file format */

	new = strncmp(buffp, snoop_id, snoop_idlen) == 0;

	/* If new file - check version and
	 * set buffer pointer to point at first packet
	 */
	if (new) {
		cap_vers = *(int *) (buffp + snoop_idlen);
		if (cap_vers != snoop_version)
			pr_err("capture file: %s: version mismatch: have %d need %d",
				name, cap_vers, snoop_version);
		buffp += snoop_idlen + sizeof(int); /* skip file header */
		len -= snoop_idlen + sizeof(int);
	} else {
		/* Use heuristic to check if it's an old-style file */

		word = (int *) buffp;

		if (!((word[0] < 1600 && word[1] < 1600) &&
		    (word[0] < word[1]) &&
		    (word[2] > 610000000 && word[2] < 770000000)))
			pr_err("not a capture file: %s", name);

		/* Change protection so's we can fix the headers */

		if (mprotect(buffp, len, PROT_READ | PROT_WRITE) < 0)
			pr_err("mprotect: %s: %m", name);
	}

	count = 0;

	scan(buffp, len, filter, 1, !new, proc, first, last, flags);

	munmap(buffp, len);
}

void
cap_write(hdrp, num, flags)
	struct sb_hdr *hdrp;
	int num, flags;
{
	int len;

	if (hdrp == NULL)
		return;

	if ((spaceavail -= hdrp->sbh_totlen) < 0)
		pr_err("out of disk space");

	len = hdrp->sbh_totlen;

	write(capfile_out, hdrp, len);

	show_count();
}

/* old header format.
 * Actually two concatenated structs:  nit_bufhdr + nit_head 
 */
struct ohdr {
	/* nit_bufhdr */
	int	o_msglen;
	int	o_totlen;
	/* nit_head */
	struct timeval o_time;
	int	o_drops;
	int	o_len;
};

/*
 * Convert a packet header from
 * old to new format.
 */
void
convert_old(ohdrp)
	struct ohdr *ohdrp;
{
	struct sb_hdr nhdr;

	nhdr.sbh_origlen = ohdrp->o_len;
	nhdr.sbh_msglen  = ohdrp->o_msglen;
	nhdr.sbh_totlen  = ohdrp->o_totlen;
	nhdr.sbh_drops   = ohdrp->o_drops;
	nhdr.sbh_timestamp = ohdrp->o_time;

	*(struct sb_hdr *) ohdrp = nhdr;
}

strioctl(fd, cmd, timout, len, dp)
int	fd;
int	cmd;
int	timout;
int	len;
char	*dp;
{
	struct	strioctl	sioc;
	int	rc;

	sioc.ic_cmd = cmd;
	sioc.ic_timout = timout;
	sioc.ic_len = len;
	sioc.ic_dp = dp;
	rc = ioctl(fd, I_STR, &sioc);

	if (rc < 0)
		return (rc);
	else
		return (sioc.ic_len);
}
