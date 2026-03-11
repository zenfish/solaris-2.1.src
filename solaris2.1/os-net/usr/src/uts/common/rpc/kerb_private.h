#ident	"@(#)kerb_private.h	1.5	92/07/14 SMI"

/*
 * kerb_private.h, Protocol for Kerberos style authentication for RPC
 *
 * Copyright (C) 1990, Sun Microsystems, Inc.
 */

#ifndef _KERB_AUTH_PRIVATE_H
#define	_KERB_AUTH_PRIVATE_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * This struct is pointed to by the ah_private field of an "AUTH *"
 */
struct _ak_private {
	char ak_service[ANAME_SZ];	/* service name */
	char ak_srv_inst[INST_SZ];	/* server instance */
	char ak_realm[REALM_SZ];	/* realm */
	u_int ak_window;		/* client specified window */
	bool_t ak_dosync;		/* synchronize? */
#ifdef _KERNEL
	struct	netbuf ak_syncaddr;	/* remote host to sync with */
	dev_t	ak_synctp;		/* Maj/Min of host transport device */
	int	ak_calltype;		/* use rpc or straight call for sync */
#else /* !_KERNEL */
	char	*ak_timehost;		/* remote host to sync with */
#endif /* _KERNEL */
	struct timeval ak_timediff;	/* server's time - client's time */
	u_long ak_nickname;		/* server's nickname for client */
	struct timeval ak_timestamp;	/* timestamp sent */
	struct authkerb_cred ak_cred;	/* storage for credential */
	struct authkerb_verf ak_verf;	/* storage for verifier */
	KTEXT_ST ak_ticket;		/* kerberos ticket */
};

extern AUTH_STAT kerb_get_session_cred();
extern AUTH_STAT kerb_error();

#ifdef __cplusplus
}
#endif

#endif /* !_KERB_AUTH_PRIVATE_H */
