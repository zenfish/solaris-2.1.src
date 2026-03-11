#ident "@(#)ws_info.c	1.6 91/04/17 OWLOGIN SMI"


#include <sys/types.h>
#include <memory.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/utsname.h>
#include "misc.h"



#define BUFSIZE 1024

static char nullstring[1] = { '\0' };

void WSType_TrySun4();
void WSType_TrySun4c();
void WSType_TrySun3();
void WSType_TrySun3x();


static void
GetHostname()
{
    char buf[BUFSIZE];
    int len;

    if (gethostname(buf, sizeof(buf)) == 0) {
	len = strlen(buf);
	GR.hostname = malloc((len + 1) * sizeof(char));
	memcpy(GR.hostname, buf, len + 1);
    } else {
	GR.hostname = (char *) 0;
    }

    if (getdomainname(buf, sizeof(buf)) == 0) {
	len = strlen(buf);
	GR.domainname = malloc((len + 1) * sizeof(char));
	memcpy(GR.domainname, buf, len + 1);
    } else {
	GR.domainname = (char *) 0;
    }

    return;
}


static void
GetWorkstationType()
{
    long id;

    GR.hostid = id = gethostid();

    WSType_TrySun4(id);
    WSType_TrySun4c(id);
    WSType_TrySun3(id);
    WSType_TrySun3x(id);
    return;
}

static void
GetInetAddr()
{
    char *addr;
    struct ifconf ifc;
    struct ifreq *ifrp, reqbuf[32];
    int fd, n;

    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
	LogWarning("socket (%m)");
	GR.inetaddr = nullstring;
	return;
    }

    ifc.ifc_len = sizeof (reqbuf);
    ifc.ifc_buf = (char *) &reqbuf[0];
    if (ioctl(fd, SIOCGIFCONF, (char *)&ifc) < 0) {
	LogWarning("ioctl SIOCGIFCONF (%m)");
	addr = nullstring;
    } else {
	ifrp = ifc.ifc_req;
	addr = NULL;
	for (n = ifc.ifc_len / sizeof (struct ifreq); n > 0; n--, ifrp++) {
	    struct sockaddr_in *sin;
	    char *inetaddr;

	    /*
	     * we are only interested in INET addresses and only for devices
	     * other than loopback.
	     */
	    if (ifrp->ifr_addr.sa_family == AF_INET
	      && strncmp(ifrp->ifr_name, "lo", 2)) {
		if (ioctl(fd, SIOCGIFADDR, (char *) ifrp) < 0) {
		    LogWarning("ioctl SIOCGIFADDR (%m)");
		    continue;
		}
		sin = (struct sockaddr_in *)&ifrp->ifr_addr;
		inetaddr = inet_ntoa(sin->sin_addr);
		if (strncmp(inetaddr, "lo", 2)) {
		    if (addr) {
			addr = (char *) realloc(addr,
			    strlen(addr) + strlen(inetaddr) + 1);
			sprintf(addr, "%s, %s", addr, inetaddr);
		    } else {
			addr = (char *) malloc(strlen(inetaddr) + 1);
			strcpy(addr, inetaddr);
		    }
		}
	    }
	}
    }
    close(fd);
    GR.inetaddr = addr;
    return;
}

static void
GetMOTD()
{
    int fd;
    struct stat buf;
    char *tmp;

    fd = open("/etc/motd", O_RDONLY);
    if (fd < 0) {
	LogWarning("Couldn't open /etc/motd [%m]");
	GR.motd = (char *) NULL;
    }
    fstat(fd, &buf);

    tmp = (char *) malloc(buf.st_size + 1);
    read(fd, tmp, buf.st_size);
    tmp[buf.st_size] = '\0';
    GR.motd = tmp;
    close(fd);

    return;
}


static void
GetOSRelease()
{
    struct utsname name;

    uname(&name);

    /*
     * enough space for "<Sysname> Release <Release>\0"
     */
    GR.osrelease = malloc(sizeof(name.sysname) + sizeof(name.release)
	+ (10 * sizeof(char)));

    strncpy(GR.osrelease, name.sysname, sizeof(name.sysname));
    strcat(GR.osrelease, " Release ");
    strncat(GR.osrelease, name.release, sizeof(name.release));
}


void
GetWorkstationInfo()
{
    GetHostname();
    GetMOTD();
    GetOSRelease();
    GetWorkstationType();
    GetInetAddr();
    return;
}



/*
 * REMIND: this is bogus.  It just returns "OpenWindows Version FOO" whether
 * we are using OpenWindows or not.
 */
void
GetWindowSystem(dpy)
    Display *dpy;
{
    int version, radix;
    char buf[64];

    version = VendorRelease(dpy);
    sprintf(buf, "OpenWindows Version %d", version / 1000);
    radix = 100;
    version %= 1000;
    while (version > 0) {
	sprintf(buf, "%s.%d", buf, version / radix);
	version %= radix;
	radix /= 10;
    }
    GR.windowsystem = malloc(strlen(buf) + 1);
    strcpy(GR.windowsystem, buf);
    return;
}

