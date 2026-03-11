/*
 *	nis_rpc.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nis_rpc.c	1.11	92/10/13 SMI"

/*
 *	nis_rpc.c
 *
 * This module contains some grungy RPC binding functions that are
 * used by the client library.
 */
#include <syslog.h>
#include <rpc/rpc.h>
#include <rpc/clnt.h>
#include <rpcsvc/nis.h>
#include <string.h>
#include "nis_clnt.h"
#include "nis_local.h"

/*
 * h_mask is used to record various information about host replicas.
 * It is a byte string, with the i'th byte representing the i'th host.
 * The last byte of the string is used to record the number of bytes
 * in the string that are non-zero.
 */
#define	h_mask_clear(x)  memset((char*)(x), 0, NIS_MAXREPLICAS+1)
#define	h_mask_on_p(x, i)  ((i) < NIS_MAXREPLICAS && ((x)[i] == 1))
#define	h_mask_off_p(x, i) ((i) < NIS_MAXREPLICAS && ((x)[i] == 0))
#define	h_mask_on(x, i) if ((i) < NIS_MAXREPLICAS && ((x)[i] == 0 )) \
				{(x)[i] = 1; ++((x)[NIS_MAXREPLICAS]); }
#define	h_mask_off(x, i) if ((i) < NIS_MAXREPLICAS && ((x)[i] == 1)) \
				{(x)[i] = 0; --((x)[NIS_MAXREPLICAS]); }
#define	h_mask_clear_p(x) ((x)[NIS_MAXREPLICAS] == 0)
#define	h_mask_count(x) ((x)[NIS_MAXREPLICAS])

/*
 * This internal structure is used to track the bindings. NOTE
 * the client structure comes first because it is cast to a CLIENT *
 * by other functions. This keeps the private stuff out of our hair
 * in those other functions.
 */
struct server {
	CLIENT		*clnt;		/* RPC Client handle connection  */
	nis_name	mach_name;	/* server's name */
	unsigned int	flags;		/* flags for this */
	int		bpc;		/* Binding policy control */
	int		key_type;	/* Type of authentication to use */
	pid_t		pid;		/* Process creating the handle */
	struct server	*next;		/* linked list of these. */
	struct server	*prev;		/* linked list of these. */
};
typedef struct server server;

extern CLIENT	*__nis_get_server(directory_obj *, u_long);
extern void	 __nis_bad_server(CLIENT *);
extern enum clnt_stat __nis_cast(nis_server*, int, h_mask, int*, int);

extern int __nis_debuglevel;

/*
 * Prototypes for static functions.
 */
static void 		remove_server(server *);
static int		__bind_rpc(directory_obj *, int, server **, u_long);

#define	SRV_LRU_CACHE	8
static server   bindings[SRV_LRU_CACHE]  = {
			{ NULL, NULL, 0, 0, 0, 0, &bindings[1], NULL},
			{ NULL, NULL, 0, 0, 0, 0, &bindings[2], NULL},
			{ NULL, NULL, 0, 0, 0, 0, &bindings[3], NULL},
			{ NULL, NULL, 0, 0, 0, 0, &bindings[4], NULL},
			{ NULL, NULL, 0, 0, 0, 0, &bindings[5], NULL},
			{ NULL, NULL, 0, 0, 0, 0, &bindings[6], NULL},
			{ NULL, NULL, 0, 0, 0, 0, &bindings[7], NULL},
			{ NULL, NULL, 0, 0, 0, 0, NULL, NULL}};

static server	*srv_listhead = NULL;
static server	*srv_listtail = NULL;
static server	*srv_tobefree = NULL;
static server   *srv_isfree =  bindings;
static char *__nis_preferred = NULL;
static char __nis_test_server[NIS_MAXNAMELEN+1];

long __nis_randseed = 0;
/*
 * our own version of rand() so we don't perturb the one in libc
 */
static long __nis_randx = 0;
long
__nis_librand(s)
	long	s;
{
	struct timeval	tp;

	if (__nis_randx == 0) {
		if (s)
			__nis_randx = s;
		else {
			gettimeofday(&tp, 0);
			__nis_randx = tp.tv_usec;
		}
	}

	__nis_randx = ((__nis_randx * 1103515245L + 12345) >> 16) & 0x7fff;
	return (__nis_randx);
}



/*
	Select server from host_array that responses the fastest.
	'tried' is a (pointer to) a mask indication which hosts have
	already been tried.  'favored' is a pointer to a mask
	indicating which hosts should be tried first.
	Set the tried bit to 'on' for the selected host, so that we won't
	try to select it again the next time around.
	If no host responses, the first untried one is returned.
*/

nis_server *
__nis_select_replica(host_array, num_hosts, favored, tried)
	nis_server *host_array;
	int num_hosts;
	h_mask favored, tried;
{
	enum clnt_stat stat;
	int answer = 0;
	int i, start, curr;

	if (num_hosts <= 1) {
		if( h_mask_off_p(tried, 0) ) {
			h_mask_on(tried, 0);
			return (host_array);  /* no need to choose */
		} else
			return(NULL);  /* none left */
	}

	if(num_hosts >= NIS_MAXREPLICAS)
		syslog(LOG_INFO, 
       "__nis_select_replica: selection is based on first %d replicas only",
		       NIS_MAXREPLICAS);

	if (__nis_debuglevel)
		syslog(LOG_INFO, 
		       "__nis_select_replica: favored = %d; tried = %d",
		       h_mask_count(favored), h_mask_count(tried));

	/* First, randomly try list of favored machines first */
	if (!h_mask_clear_p(favored)) {
		if( h_mask_count(favored) > 1 )
			start = __nis_librand(__nis_randseed) % num_hosts;
		else
			start = 0;
		for (i = 0; i < num_hosts; i++) {
			curr = (start+i) % num_hosts;
			if (h_mask_on_p(favored, curr)) {
				h_mask_off(favored, curr);  /* remove */
				h_mask_on(tried, curr);   /* add to tried */
				if (__nis_debuglevel)
					syslog(LOG_INFO, 
		       "__nis_select_replica: selected favored host %s",
					       host_array[curr].name);
				return (&host_array[curr]);
			}
		}
	}

	/* We've exhausted those, so try pinging to see who responds */
	stat = __nis_cast(host_array, num_hosts, tried, &answer,
			  NIS_PING_TIMEOUT);

	if (stat == RPC_SUCCESS) {
		h_mask_on(tried, answer);
		if (__nis_debuglevel)
			syslog(LOG_INFO, 
		       "__nis_select_replica: selected nis_cast host %s",
			       host_array[answer].name);
		return (&host_array[answer]);
	}

	/* No responses.  Randomly select one that we haven't tried yet. */
	start = __nis_librand(__nis_randseed) % num_hosts;
	for (i = 0; i < num_hosts; i++) {
		curr = (start+i) % num_hosts;
		if (h_mask_off_p(tried, curr)) {
			h_mask_on(tried, curr);
			if (__nis_debuglevel)
				syslog(LOG_INFO, 
		       "__nis_select_replica: selected untried host %s",
				       host_array[curr].name);
			return (&host_array[curr]);
		}
	}

	return (NULL);  /* we've tried everything */
}



void
__nis_set_preference(s)
	nis_name	s;
{
	strcpy(__nis_test_server, s);
	__nis_preferred = &__nis_test_server[0];
	return;
}

void
__nis_no_preference()
{
	__nis_preferred = NULL;
}

static void
remove_server(srv)
	server	*srv;
{
	if (srv->prev)
		srv->prev->next = srv->next;
	if (srv->next)
		srv->next->prev = srv->prev;
	if (srv_listhead == srv)
		srv_listhead = srv->next;
	if (srv_listtail == srv)
		srv_listtail = srv->prev;
	srv->next = NULL;
	srv->prev = NULL;
}

/*
 * This STUPID function is provided TEMPORARILY to get around a csh BUG.
 */
extern int __nis_destroy_callback();

int
__nis_reset_state()
{
	server	*cur, *nextsrv;
	int	i;

	__nis_destroy_callback();
	if (! srv_listhead && ! srv_tobefree)
		return (0);

	/* Free all connections in the binding cache */
	for (i = 0; i < SRV_LRU_CACHE; i++) {
		if (bindings[i].flags == SRV_IN_USE) {
			auth_destroy(bindings[i].clnt->cl_auth);
			clnt_destroy(bindings[i].clnt);
			free(bindings[i].mach_name);
		}
		memset((char *)&bindings[i], 0, sizeof (server));
		bindings[i].flags = SRV_IS_FREE;
		if (i < (SRV_LRU_CACHE - 1))
			bindings[i].next = &bindings[i+1];
	}
	srv_listhead = NULL;
	srv_listtail = NULL;
	srv_tobefree = NULL;
	srv_isfree =  bindings;
}

static void
__nis_modify_dirobj(s, dl)
	char		*s;
	directory_obj	*dl;
{
	int		i, ns, ndx = 0;
	nis_server	*nlist, *olist;

	ns = dl->do_servers.do_servers_len;
	if (ns == 1)
		return;

	olist = dl->do_servers.do_servers_val;
	nlist = (nis_server *) calloc(ns-1, sizeof (nis_server));
	
	for (i = 0; i < ns ; i++ ) {
		if (nis_dir_cmp(olist[i].name, s) != SAME_NAME) {
			nlist[ndx++] = olist[i];
		}
	}
	
	/* if we found this machine name in the list */
	if (ndx != i) {
		dl->do_servers.do_servers_val = nlist;
		dl->do_servers.do_servers_len--;
		free(olist);
	}
	return;
}


/*
 * __bind_rpc()
 *
 * This function creates the binding handle that the client RPC's will use.
 *
 * This function maintains a short (8 entry) LRU cache of bindings to various
 * machines. When the client decides to talk to directory D, the list of
 * servers that serve that directory are compared to the entries in the cache
 * and if a match is found that binding is returned. If no match is found
 * then an attempt is made to bind to each machine in the list until
 * one responds.
 */
static int
__bind_rpc(dl, ns, srv, flags)
	directory_obj	*dl;
	int		ns;
	server		**srv;
	u_long		flags;
{
	register server	*cur,*nextsrv;	/* some pointers to play with    */
	register nis_server *s;
	nis_server	*m = dl->do_servers.do_servers_val;
	register int	i;		/* index into the server list    */
	int		dead_master;	/* Flag indicating master is dead */
	struct timeval	tv;		/* For setting the default timeo */
	u_char		bpc;		/* binding policy control	*/
	CLIENT		*clnt;		/* Our client handle		 */
	h_mask   	tried;		/* list of machines  tried */
	h_mask		favored;	/* list of favored machines */
	pid_t		mypid;		/* current process pid */

	h_mask_clear(favored);
	h_mask_clear(tried);

	/*
	 * Determine the binding policy :
	 *	0 - authenticated virtual circuit
	 * 	1 - authenticated datagram
	 *	2 - unauthenticated virtual circuit;
	 *	3 - unauthenticated datagram;
	 */
	bpc = ((flags & USE_DGRAM) != 0) ? 1 : 0;
	bpc += ((flags & NO_AUTHINFO) != 0) ? 2 : 0;

	if (__nis_debuglevel)
		syslog(LOG_INFO, 
		       "__bind_rpc: wants handle (%s, %s())",
		       (bpc == 2 || bpc == 0)? "VC" : "DG" ,
		       (bpc == 0 || bpc == 1)? "auth" : "no auth" );

	/* Look for the binding in our *short* 8 entry LRU cache */
	*srv = NULL;
	mypid = getpid();
	for (cur = srv_listhead; cur; cur = nextsrv) {
		/* First save the next pointer in case we delete this one */
		nextsrv = cur->next;

		/*
		 * Two things can cause us to throw out a cached handle :
		 * 	a) someone has called "bad_server()" on it.
		 *	b) Some other process created it (we're a forked
		 *	   child process, or a vforked process.)
		 */
		if ((cur->flags == SRV_INVALID) || (cur->pid != mypid)) {
			if ((cur->flags == SRV_INVALID) &&
					    ((flags & MASTER_ONLY) == 0)) {
				/* remove known bad server from dl */
				__nis_modify_dirobj(cur->mach_name, dl);
				m = dl->do_servers.do_servers_val;
				ns = dl->do_servers.do_servers_len;
			}
			remove_server(cur);
			cur->flags = SRV_TO_BE_FREED;
			cur->next = srv_tobefree;
			cur->bpc = 0;
			srv_tobefree = cur;
			continue;
		}

		/* see if our binding is to one of the machines on their list */
		for (i = 0; i < ns; i++) {
			if ((nis_dir_cmp(m[i].name, cur->mach_name) ==
								SAME_NAME)){
				/* a bound machine is valued */
				h_mask_on(favored, i);

				if ((cur->bpc == bpc) &&
				    (cur->key_type == m[i].key_type))
					break;
				/* sometimes non-exact matches can be reused */

				/* 
				 * DG+UNAUTH: do not worry about key_type.
				 * VC+UNAUTH and DG+UNAUTH can be reused.
				 */
				if((bpc == 3) &&
				   ((cur->bpc == 3) || (cur->bpc == 2)) )
					break;

				/*
				 * DG+AUTH: match key_types
				 * VC+AUTH can be reused.
				 */
				if((cur->bpc == 0) &&
				   (bpc == 1) && 
				   (cur->key_type == m[i].key_type))
					break;

#ifdef NIS_NON_EXACT
				/* 
				 * These may be too ambitious.
				 * authenticated handles may not work
				 * sometimes when unauthenticated ones would.
				 * (e.g. if caller cannot be authenticated).
				 */
				   

				/* DG+unauth can reuse any existing binding */
				if (bpc == 3)
					break;

				/*
				 * VC+auth can be used for
				 * VC+unauth
				 * DG+auth if key_types are the same
				*/
				if (cur->bpc == 0 &&
				    (bpc == 2 ||
				    (bpc == 1 &&
					    (cur->key_type == m[i].key_type))))
					break;
#endif NIS_NON_EXACT
			}
		}
		if (i < ns) {
			/*
			 * It is, prepare to return it and move the
			 * binding to the head of the list.
			 */
			*srv = cur;
			if (srv_listhead != cur) {
				remove_server(cur);
				cur->next = srv_listhead;
				srv_listhead->prev = cur;
				srv_listhead = cur;
			}
			/* If nothing left to do then return */
			if (! srv_tobefree) {
				if (__nis_debuglevel) {
					syslog(LOG_INFO, 
		       "__bind_rpc: reusing handle to %s (%s, %s(%d))",
					       (*srv)->mach_name,
	       ((*srv)->bpc == 2 || (*srv)->bpc == 0)? "VC" : "DG",
	       ((*srv)->bpc == 0 || (*srv)->bpc == 1)? "auth" : "no auth",
					       (*srv)->key_type);
				}
				return (TRUE);
			}
			else
				break;
		}
	}

	/* Free any machines we found to be invalid */
	dead_master = 0; /* master requested and it is known to be dead */
	for (cur = srv_tobefree; cur; cur = srv_tobefree) {
		auth_destroy(cur->clnt->cl_auth);
		clnt_destroy(cur->clnt);
		if (((flags & MASTER_ONLY) != 0) &&
			(nis_dir_cmp(cur->mach_name, m[0].name) == SAME_NAME))
			dead_master = 1;
		free(cur->mach_name);
		srv_tobefree = srv_tobefree->next;
		memset((char *)cur, 0, sizeof (server));
		cur->flags = SRV_IS_FREE;
		cur->next = srv_isfree;
		srv_isfree = cur;
	}

	if (dead_master)
		return (FALSE);

	/* If we have an answer, return. (just cleaning invalid servers) */
	if (*srv != NULL) {
		if (__nis_debuglevel)
			syslog(LOG_INFO, 
		       "__bind_rpc: reusing handle to %s (%s, %s(%d))",
			       (*srv)->mach_name,
		((*srv)->bpc == 2 || (*srv)->bpc == 0)? "VC" : "DG",
		((*srv)->bpc == 0 || (*srv)->bpc == 1)? "auth" : "no auth",
				(*srv)->key_type);

		return (TRUE);
	}

	/*
	 * Not in the cache so we make a new binding.
	 * If there are no server structures available, we
	 * free up the least recently used one
	 */
	if (! srv_isfree) {
		cur = srv_listtail;
		remove_server(cur);
		auth_destroy(cur->clnt->cl_auth);
		clnt_destroy(cur->clnt);
		free(cur->mach_name);
		cur->bpc = 0;
		cur->flags = SRV_IS_FREE;
		srv_isfree = cur;
	}

	/*
	 * POLICY : Where to start binding?
	 * ANSWER :
	 *   First, try hosts to which we already have bindings (albeit with
	 *   different connection requirements).
	 *   If that list has been exhausted, then
	 *   use a many-cast ping to select the most responsive server.
	 *   If that fails, randomly select next untried one.
	 */
	for (i = 0; i < ns; i++) {
		s = __nis_select_replica( m, ns, favored, tried );
		if( s == NULL )
			break;

		switch (bpc) {
			case 0 : /* auth + circuit */
				clnt = nis_make_rpchandle(s, 0,
							NIS_PROG, NIS_VERSION,
							ZMH_VC+ZMH_AUTH,
							  NIS_SEND_SIZE,
							  NIS_RECV_SIZE);
				tv.tv_sec = NIS_TCP_TIMEOUT;
				break;
			case 1 : /* auth + datagram */
				clnt = nis_make_rpchandle(s, 0,
							NIS_PROG, NIS_VERSION,
							ZMH_DG+ZMH_AUTH, 0, 0);
				tv.tv_sec = NIS_UDP_TIMEOUT;
				break;
			case 2 : /* circuit */
				clnt = nis_make_rpchandle(s, 0,
							NIS_PROG, NIS_VERSION,
							ZMH_VC, 
							  NIS_SEND_SIZE,
							  NIS_RECV_SIZE );
				tv.tv_sec = NIS_TCP_TIMEOUT;
				break;
			case 3 :  /* datagram */
				clnt = nis_make_rpchandle(s, 0,
							NIS_PROG, NIS_VERSION,
							ZMH_DG, 0, 0);
				tv.tv_sec = NIS_UDP_TIMEOUT;
				break;
			default : /* error */
				clnt = NULL;
				break;
		}
		if (clnt == NULL) {
			if(__nis_debuglevel) {
				syslog(LOG_INFO, 
	       "__bind_rpc: could not create handle to %s (%s, %s(%d))",
				s->name,
				(bpc == 2 || bpc == 0)? "VC" : "DG",
				(bpc == 0 || bpc == 1)? "auth" : "no auth",
				s->key_type);
			}
			continue;
		}

		if (__nis_debuglevel)
			syslog(LOG_INFO, 
	       "__bind_rpc: created handle to %s (%s, %s(%d))",
			       s->name,
			       (bpc == 2 || bpc == 0)? "VC" : "DG",
			       (bpc == 0 || bpc == 1)? "auth" : "no auth",
			       s->key_type);

		/* Got one, get next available structure and cache it */
		*srv = srv_isfree;
		srv_isfree = srv_isfree->next;
		(*srv)->mach_name = strdup(s->name);
		(*srv)->clnt	= clnt;
		(*srv)->flags	= SRV_IN_USE;
		(*srv)->next	= srv_listhead;
		(*srv)->bpc	= bpc;
		(*srv)->pid	= mypid;
		(*srv)->key_type = s->key_type;
		if (srv_listhead)
			srv_listhead->prev = (*srv);
		if (! srv_listtail)
			srv_listtail = (*srv);
		srv_listhead = (*srv);

		tv.tv_usec = 0;
		clnt_control(clnt, CLSET_TIMEOUT, (char*) &tv);
		return (TRUE);
	}

	if(__nis_debuglevel) {
		printf( "could not bind to any server for (%s,%s)",
		       (bpc == 2 || bpc == 0)? "VC" : "DG",
		       (bpc == 0 || bpc == 1)? "auth" : "no auth"
		       );
	}
	/* Unable to bind to any server in the list (name is unreachable) */
	return (FALSE);
}

/*
 * __nis_bad_server()
 *
 * This function marks the server indicated as "bad". This means that
 * the server either did not respond to the rpc request or returned.
 * an error of some sort.
 */
void
__nis_bad_server(c)
	CLIENT	*c;
{
	int	i;

	for (i = 0; i < SRV_LRU_CACHE; i++) {
		if (bindings[i].clnt == c) {
			bindings[i].flags = SRV_INVALID;
		}
	}
}

/*
 * __nis_get_server()
 *
 * This function will attempt to contact one of the servers
 * in the list of servers provided. It calls __bind_rpc to intialize
 * a nis_server structure which includes within it a client handle
 * that can be passed to the RPC stubs. If this function returns NULL
 * none of the servers in the list of possible servers could be contacted.
 */
CLIENT *
__nis_get_server(slist, flags)
	directory_obj	*slist;
	u_long		flags;
{
	nis_server	*m;
	server 		*srv;
	int		i, ns;

	ns = slist->do_servers.do_servers_len;
	m = slist->do_servers.do_servers_val;
	/* For testing, we bind to the preferred server */
	if (__nis_preferred) {
		for (i = 0; i < ns; i++)
			if (nis_dir_cmp(__nis_preferred, m[i].name)
					== SAME_NAME) {
				__bind_rpc(slist, 1, &srv, flags);
				if (srv) {
					return (srv->clnt);
				}
				return (NULL);
			}
		syslog(LOG_ERR, 
		       "__nis_get_server: %s doesn't serve domain %s!",
		       __nis_preferred, slist->do_name);
		return (NULL);
	}

	if ((flags & MASTER_ONLY) != 0)
		__bind_rpc(slist, 1, &srv, flags);
	else
		__bind_rpc(slist, ns, &srv, flags);

	/* If all of the machines were marked as BAD, we're hosed */
	if (!srv) {
		__nis_CacheRemoveEntry(slist);
		return (NULL);
	}

	/* return what ever the result was */
	return (srv->clnt);
}
