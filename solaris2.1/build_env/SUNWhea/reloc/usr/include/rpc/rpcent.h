/*
 * Copyright (c) 1986 - 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)rpcent.h	1.8	92/07/14 SMI"

/*	@(#)rpcent.h 1.1 88/12/06 SMI	*/

/*
 * rpcent.h,
 * For converting rpc program numbers to names etc.
 *
 */

#ifndef _RPC_RPCENT_H
#define	_RPC_RPCENT_H

#ifdef __cplusplus
extern "C" {
#endif

struct rpcent {
	char	*r_name;	/* name of server for this rpc program */
	char	**r_aliases;	/* alias list */
	int	r_number;	/* rpc program number */
};

#ifdef __STDC__
extern struct rpcent *getrpcbyname (char *);
extern struct rpcent *getrpcbynumber (int);
extern struct rpcent *getrpcent (void);
extern int setrpcent (int);
extern void endrpcent (void);
#else
extern struct rpcent *getrpcbyname ();
extern struct rpcent *getrpcbynumber ();
extern struct rpcent *getrpcent ();
extern int setrpcent ();
extern void endrpcent ();
#endif

#ifdef __cplusplus
}
#endif

#endif /* _RPC_RPCENT_H */
