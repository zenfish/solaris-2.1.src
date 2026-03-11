/* @(#)rac.h	1.9 91/03/11 SMI */

/*
 * rac.h, Copyright (C) 1990, Sun Microsystems, Inc.
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __STDC__
void rac_drop (CLIENT *, void *);
enum clnt_stat	rac_poll (CLIENT *, void *);
enum clnt_stat	rac_recv (CLIENT *, void *);
void *rac_send (CLIENT *, unsigned long, xdrproc_t, void *, xdrproc_t,
		void *, struct timeval);
#else
void rac_drop ();
enum clnt_stat	rac_poll ();
enum clnt_stat	rac_recv ();
void *rac_send ();
#endif

/*
 *	If a rac_send fails, it returns (void *) 0.  The reason for failure
 *	is cached here.
 *	N.B.:  this is a global structure.
 */
extern struct rpc_err	rac_senderr;
