#include "copyright.h"

/* $XConsortium: XHost.c,v 11.10 88/09/06 16:07:54 jim Exp $ */
/* Copyright    Massachusetts Institute of Technology    1986	*/
/* this might be rightly reguarded an os dependent file */

#include "Xlibint.h"

#ifdef DNETCONN
typedef unsigned char Utiny;
typedef unsigned short Ushort;
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <X11/nodename.h>
#include <X11/comstats.h>
#include <X11/nmdefs.h>
#endif /* DNETCONN */

XAddHost (dpy, host)
    register Display *dpy;
    XHostAddress *host;
    {
    register xChangeHostsReq *req;
    register int length = (host->length + 3) & ~0x3;	/* round up */

    LockDisplay(dpy);
    GetReqExtra (ChangeHosts, length, req);
    req->mode = HostInsert;
    req->hostFamily = host->family;
    req->hostLength = host->length;
    bcopy (host->address, (char *) NEXTPTR(req,xChangeHostsReq), host->length);
    UnlockDisplay(dpy);
    SyncHandle();
    }

XRemoveHost (dpy, host)
    register Display *dpy;
    XHostAddress *host;
    {
    register xChangeHostsReq *req;
    register int length = (host->length + 3) & ~0x3;	/* round up */

    LockDisplay(dpy);
    GetReqExtra (ChangeHosts, length, req);
    req->mode = HostDelete;
    req->hostFamily = host->family;
    req->hostLength = host->length;
    bcopy (host->address, (char *) NEXTPTR(req,xChangeHostsReq), host->length);
    UnlockDisplay(dpy);
    SyncHandle();
    }


XAddHosts (dpy, hosts, n)
    register Display *dpy;
    XHostAddress *hosts;
    int n;
{
    register int i;
    for (i = 0; i < n; i++) {
	XAddHost(dpy, &hosts[i]);
      }
}

XRemoveHosts (dpy, hosts, n)
    register Display *dpy;
    XHostAddress *hosts;
    int n;
{
    register int i;
    for (i = 0; i < n; i++) {
	XRemoveHost(dpy, &hosts[i]);
      }
}


#ifdef DNETCONN
/* input: char pointer to the bytes containing the DECnet */
/* node address in ( area * 1024 + node ) format  */
/* returns the DECnet nodename */

char *getnodebyaddr(nodeaddr)
        char *nodeaddr;
{
    int ll, ret;
    M_Snt data;
    char *nodename;
    unsigned char b1;
    unsigned char b2;

    nodename = (char *)malloc(10);
    if ((ll = open("/dev/dninm", O_RDWR)) == -1) {
        perror("open of /dev/dninm failed");
        return(0);
    }

    b1 = *nodeaddr;
    b2 = *++nodeaddr;
    data.m_snt_c.mc_nn = b1 << 8 | b2;
    data.m_snt_c.mc_en[0] = 0;

    if ((ret = ioctl((int)ll, NMARS_READ_SNT, (char *)&data)) != 0) {
        perror("ioctl failed");
        return (0);
    }

    if (!data.m_snt_c.mc_en[0])
        return(0);
    strcpy(nodename, data.m_snt_c.mc_en);
    close (ll);
    return(nodename);
}

/* input:  DECnet node name or node address in ascii format  */
/* returns: pointer to bytes containing DECnet address */
/*  in (area * 1024 +node) format  */
/* ex.  8.31    ( 8 * 1024 + 31 ) = 8223 */

char *getnodebyname(nodename)
        char *nodename;
{
    int ll, ret;
    M_Snt data;
    static char *nodeaddr;

    nodeaddr = (char *)malloc(2);
    if ((ll = open("/dev/dninm", O_RDWR)) == -1) {
        perror("open of /dev/dninm failed");
        return(0);
    }

     if (isalpha(nodename[0]) && strlen(nodename) < 7){
            strcpy(&data.m_snt_c.mc_en[0], nodename);
            data.m_snt_c.mc_nn = 0;
     }
     else if (isdigit(nodename[0])) {
            data.m_snt_c.mc_nn = atoi(nodename);
            data.m_snt_c.mc_en[0] = 0;
     }
     else
        return(0);

    if ((ret = ioctl((int)ll, NMARS_READ_SNT, (char *)&data)) != 0) {
        perror("ioctl failed");
        return (0);
    }

    if (data.m_snt_c.mc_nn == 0)
        return(0);
    bcopy(&data.m_snt_c.mc_nn, nodeaddr, 2);
    close (ll);
    return(nodeaddr);
}


#endif /* DNETCONN */
