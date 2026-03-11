/** Copyright (c) 1990  Mentat Inc.
 ** smallup.c 2.1, last change 4/14/91
 **/

#pragma ident	"@(#)inetplumb.c	1.3	92/07/20 SMI" 

#include <stdio.h>
#include <sys/stropts.h>
#include <sys/errno.h>

#ifndef	ARP_MOD_NAME
#define	ARP_MOD_NAME	"arp"
#endif

#ifndef	IP_DEV_NAME
#define	IP_DEV_NAME	"/dev/ip"
#endif

#ifndef	IP_MOD_NAME
#define	IP_MOD_NAME	"ip"
#endif

#ifndef	TCP_DEV_NAME
#define	TCP_DEV_NAME	"/dev/tcp"
#endif

#ifndef	TCP_IOC_DEFAULT_Q
#define	TCP_IOC_DEFAULT_Q	(('T' << 8) + 51)
#endif

extern	int	errno;

static	char	* plumb_one_arpable_device(   char * dev_name, int mux_fd   );

main (argc, argv)
	int	argc;
	char	** argv;
{
	char	* err_str;
	int	mux_fd;
	int 	c;
	char *cmdname = argv[0];
	extern char *optarg;
	extern int optind;
	
	while ((c = getopt(argc, argv, "pi:")) != -1) {
		switch ((char) c) {
		case 'p':
			plumb_transport();
			break;
			
		case 'i':
			mux_fd = open(IP_DEV_NAME, 2);
			if (mux_fd == -1) {
				perror(IP_DEV_NAME);
				exit(1);
			}
			err_str = plumb_one_arpable_device (optarg, mux_fd);
			if (err_str) {
				perror(err_str);
				exit(1);
			}
			(void) close(mux_fd);
			break;

		default:
		case '?':
			usage(cmdname);
			exit(1);
		}
	}
}


usage(cmdname)
char *cmdname;
{
	fprintf(stderr, "usage: %s [-p] [-i interface]\n", cmdname);
	fflush(stderr);
}


plumb_transport()
{
	int mux_fd;
	int tcp_fd;

	mux_fd = open(IP_DEV_NAME, 2);
	if (mux_fd == -1) {
		perror(IP_DEV_NAME);
		exit(1);
	}

	tcp_fd = open(TCP_DEV_NAME, 0);
	if (tcp_fd == -1) {
		perror(TCP_DEV_NAME);
		exit(1);
	}

	if (ioctl(tcp_fd, TCP_IOC_DEFAULT_Q, 0) != 0) {
		if ( errno != EALREADY ) {
			perror("ioctl TCP_IOC_DEFAULT_Q");
			exit(1);
		}
	} else if (ioctl(mux_fd, I_PLINK, tcp_fd) == -1) {
		perror("ioctl I_PLINK");
		exit(1);
	}
	close(tcp_fd);
	close(mux_fd);
}


static char *
plumb_one_arpable_device (dev_name, mux_fd)
	char	* dev_name;
	int	mux_fd;
{
	int	arp_fd = -1;
	char	* err_str;
	int	ip_fd = -1;

	if ((arp_fd = open(dev_name, 0)) == -1
	||  (ip_fd = open(dev_name, 0)) == -1) {
		err_str = dev_name;
		goto done;
	}

	if (ioctl(arp_fd, I_PUSH, ARP_MOD_NAME) == -1
	||  ioctl(ip_fd, I_PUSH, IP_MOD_NAME) == -1
	||  ioctl(ip_fd, I_PUSH, ARP_MOD_NAME) == -1) {
		err_str = "ioctl I_PUSH";
		goto done;
	}

	if (ioctl(mux_fd, I_PLINK, ip_fd) == -1
	||  ioctl(mux_fd, I_PLINK, arp_fd) == -1) {
		(void)ioctl(mux_fd, I_PUNLINK, -1);
		err_str = "ioctl I_PLINK";
		goto done;
	}
	err_str = (char *)0;
done:
	close(arp_fd);
	close(ip_fd);
	return err_str;
}
