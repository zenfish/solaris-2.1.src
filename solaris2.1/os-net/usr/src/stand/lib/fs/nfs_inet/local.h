/*
 * local.h. Contains definitions local to nfs_inet.
 *
 * Copyright (c) 1990, Sun Microsystems, Inc.
 */

#ifndef _LOCAL_H
#define	_LOCAL_H

#ident	"@(#)local.h	1.11	92/07/14 SMI"

#ifdef	__cplusplus
extern "C" {
#endif

#include <in.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/if_ether.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <sys/saio.h>
#include <sys/promcommon.h>
#include <nfs_prot.h>

/*
 * NFS: This structure represents the current open file.
 */
struct nfs_file {
	int status;
	nfs_fh fh;
	int type;
	u_long offset;
};

#define	READ_SIZE	8192	/* NFS readsize */
/*
 * The size of the rcv buffers. Note the long added for alignment.
 */
#define	NFSBUF_SIZE	(READ_SIZE + sizeof (struct ether_header) + \
	sizeof (struct ip) + sizeof (struct udphdr) + \
	sizeof (struct rpc_msg) + sizeof (struct readres) + sizeof (long))

/*
 * Device - this union stores information about our boot device.
 */
typedef	union device {
		ihandle_t handle;	/* OBP machines */
		struct saioreq sa;	/* SUNMON machines */
} bootdev_t;

#ifdef	__cplusplus
}
#endif

#endif /* _LOCAL_H */
