/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 * 
 */

#ifndef _PWD_H
#include <pwd.h>
#endif

#ifndef _RPCSVC_YPPASSWD_H
#define _RPCSVC_YPPASSWD_H

#define YPPASSWDPROG ((u_long)100009)
#define YPPASSWDVERS ((u_long)1)
#define YPPASSWDPROC_UPDATE ((u_long)1)

struct yppasswd {
	char *oldpass;		/* old (unencrypted) password */
	struct passwd newpw;	/* new pw structure */
};
int xdr_yppasswd();

#endif /*!_RPCSVC_YPPASSWD_H*/
