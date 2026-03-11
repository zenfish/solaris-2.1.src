#ifndef lint
static  char sccsid[] = "@(#)table.c 2.31 92/07/15 Copyr 1991 Sun Microsystems, Inc.";
#endif   

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <fcntl.h>
#include <pwd.h>
#include <sys/param.h>
#include <rpc/rpc.h>
#ifdef SVR4
#include <netdb.h>   /* define MAXHOSTNAMELEN */
#include <sys/utsname.h> /* SYS_NMLN */
#include <sys/systeminfo.h>
#endif "SVR4"
#include "util.h"
#include "timeops.h"
#include "rtable2.h"
#include "rtable3.h" 
#include "convert3-2.h"
#include "convert2-3.h"
#include "agent.h"
#include "tree.h"
#include "table.h"
#include "abbcache.h"

#define DEFAULT_TIMEOUT	5
#define INITIAL_TIMEOUT 10

extern int errno;
extern int debug;
struct timeval timeout_tv;
struct timeval retry_tv;
static AUTH *unix_credential = NULL;	/* always cache it */

static char *errfmt = "cm: %s() unexpected return status %d.\n";
static char *svcfmt = "Error on server %s\n";

static Client_Info *client_cache=NULL;

/* must add one second here to compensate for the goofy backend
weirdness that requries your range values to surround the actual
lookup range that you are interested in. */
#define MAXDAY_LOOKUP    15
#define MAXDAY_LOOKUP_SECS  ((daysec*MAXDAY_LOOKUP)+1)

/* Minimum Size of abbcache in days.  Default to 3 times
lookup range to optimize the rpc calls and to
handle weeks which cross month bounderies */
static int      abbrev_cache_size = 3*MAXDAY_LOOKUP;

static char *
get_credentials()
{
	char *name, host[MAXHOSTNAMELEN];
	struct passwd *pw;
	static char *login = NULL;

	if (login==NULL)
	{
		if ((pw = getpwuid(geteuid())) == NULL)
			name = "no:body"; 
		else
			name = pw->pw_name;

#ifdef SVR4
		(void)sysinfo(SI_HOSTNAME, host, sizeof(host));
#else
		(void)gethostname(host, sizeof(host));
#endif "SVR4"
		login = (char *) ckalloc (cm_strlen(name) + cm_strlen(host) + 2);
		(void) cm_strcpy (login, name);
		(void) cm_strcat (login, "@");
		(void) cm_strcat (login, host);
	}
	return (login);
}

extern char *
table_get_credentials()
{
	return (cm_strdup (get_credentials()));
}

extern void
table_create_auth(cl)
CLIENT *cl;
{
	/* Always cache the Unix style credentials. */
	if (unix_credential == NULL)
		unix_credential = authunix_create_default ();
	cl->cl_auth = unix_credential;
}

extern void
table_destroy_auth(cl)
CLIENT *cl;
{
	/* It is a no-op for unix-authentication because we always cache it.
	 * But we have to destroy it when secure RPC is used.
	 */
}

extern Client_Info *
table_get_client(host)
	char *host;
{
	Client_Info *ci = client_cache;
	
	if (host==NULL) return(NULL);
	while(ci != NULL) {
		if (strcmp(ci->host, host)==0) 
			return(ci);
		ci = ci->next;
	}
	return(NULL);
}
	
extern Client_Info *
table_create_client(host, timeout)
	char *host; int timeout;
{
	Client_Info *ci;
	u_long vers_out;
	CLIENT *cl=NULL;

	if (host==NULL) return((Client_Info *)NULL);
	if ((ci=table_get_client(host))!=NULL) return(ci);
	cl = clnt_create_vers(host, TABLEPROG, 
		&vers_out, TABLEVERS_2, TABLEVERS, "udp");
	if (cl==NULL) {
		if (debug) {
			clnt_pcreateerror(host);
		}
		return((Client_Info *)NULL);
	}
	table_create_auth((CLIENT *)(cl));

	/* Adjust Timeout */
	if (timeout==0) timeout = DEFAULT_TIMEOUT;
	timeout_tv.tv_sec =  timeout;
	timeout_tv.tv_usec = 0;
	clnt_control(cl, CLSET_TIMEOUT, (char*)&timeout_tv);		

	/*	UDP only!
		time rpc waits for server to reply before retransmission =
		'timeout'. since the retry timeout is set to timeout + 10;
		this guarantees there won't
		be any retransmisssions resulting in duplicate 
		transactions in the database.
	*/

	retry_tv.tv_sec =  timeout + 10;
	retry_tv.tv_usec = 0;
	clnt_control(cl, CLSET_RETRY_TIMEOUT, (char*)&retry_tv);

	ci  = (Client_Info *)ckalloc(sizeof(Client_Info));
	ci->cl = (caddr_t)cl;
	ci->type = udp_transport;
	ci->vers_out = vers_out;
	ci->host = cm_strdup(host);
	ci->last_used = now();
	ci->next=client_cache;
	client_cache=ci;
	return(ci);
}

/*
 * Creates tcp client handle.  Used for calls that potentially return
 * large amount of data.  If it fails to create a tcp client handle,
 * a udp client handle will be returned.  For tcp handles, the last_used
 * field of the Client_Info structure is set to zero.  Tcp client handles
 * are not cached, the caller should call table_destroy_client() when
 * it's done.  
 */
extern Client_Info *
table_create_tcp_client(host, timeout)
	char *host; int timeout;
{
	Client_Info *ci;
	u_long vers_out;
	CLIENT *cl=NULL;

	/* Get a udp client handle.  This serves two purposes:	       	   */ 
	/* - to get a udp handle for an old server which talks only udp    */
	/* - to invoke a server through inetd since only udp is registered.*/
	ci = table_create_client(host, timeout);

	if (ci != NULL) {
		cl = clnt_create_vers(host, TABLEPROG, &vers_out,
			TABLEVERS_2, TABLEVERS, "tcp");

		/* if can't create tcp connection, use udp */
		if (cl==NULL) {
			if (debug) {
				clnt_pcreateerror(host);
			}
			return(ci);
		}
		table_create_auth((CLIENT *)(cl));

		/* Adjust Timeout */
		if (timeout==0) timeout = DEFAULT_TIMEOUT;
		timeout_tv.tv_sec =  timeout;
		timeout_tv.tv_usec = 0;
		clnt_control(cl, CLSET_TIMEOUT, (char*)&timeout_tv);		

		ci  = (Client_Info *)ckalloc(sizeof(Client_Info));
		ci->cl = (caddr_t)cl;
		ci->type = tcp_transport;
		ci->vers_out = vers_out;
		ci->host = cm_strdup(host);
		ci->last_used = 0;
	}
	return(ci);
}

void
table_destroy_client(ci)
	Client_Info *ci;
{
	if (ci==NULL) return;
	table_destroy_auth((CLIENT *)ci->cl);
	clnt_destroy((CLIENT *)ci->cl);
	if ((ci->host)!=NULL) free(ci->host);
	free(ci); ci=NULL;
}

extern int
pingg(host)
	char *host;
{
	int dead=0;
	Client_Info *ci=NULL;
	enum clnt_stat stat;
	struct timeval tv;

	if (host==NULL) return(dead);
	ci = table_create_client(host, INITIAL_TIMEOUT);
	if (ci==NULL) return(dead);
	tv.tv_sec=3;
	tv.tv_usec=0;
	clnt_control((CLIENT *)(ci->cl), CLSET_TIMEOUT, (char*)&tv);
	stat = clnt_call((CLIENT *)(ci->cl), 0, xdr_void, (char*)NULL, xdr_void, (char *)NULL, tv);

	/* reset timeout */
	tv.tv_sec = INITIAL_TIMEOUT;
	tv.tv_usec = 0;
	clnt_control((CLIENT *)(ci->cl), CLSET_TIMEOUT, (char*)&tv);
/*
	table_destroy_client(ci);
*/
	if (stat != RPC_SUCCESS) return(dead);
	return(!dead);
}

extern Stat
table_lookup(target, key, r)
	char *target; Uid *key; Appt **r;
{
	/* must be static! */
	static Table_Res *res;
	Stat stat;
	char buffer[50];
	Client_Info *ci = NULL;
	char *host = NULL;

	if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
		return(status_param);
	*r = NULL;

	ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
		free(host);
		return(status_rpc);
        }

        if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
	switch(ci->vers_out) {
		Table_Args_2 a2;
		Table_Args a3;
                Table_Res_2 *res2;
	case TABLEVERS_2:
		a2.target = target;
        	a2.args.tag = UID_2;
        	a2.args.Args_2_u.key = uid3_to_uid2(key);
        	res2 = rtable_lookup_2(&a2,(CLIENT *)(ci->cl));
		res = tableres2_to_tableres3(res2);
		if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
		break;
	case TABLEVERS:
		a3.target = target;
        	a3.args.tag = UID;
        	a3.args.Args_u.key = key;
		a3.pid = getpid();
        	res = rtable_lookup_3(&a3,(CLIENT *)(ci->cl));
		break;
	default:
		if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
		break;
	}
	
	if (res!=NULL) {
        	switch(res->status) {
        	case access_ok:
		case access_failed:
                	*r = copy_appt(res->res.Table_Res_List_u.a);
			stat = status_ok;
			break;
		case access_other:
			stat = status_param;
			break;
        	default:
                	/* remote system error */
                	if (debug)
                        	fprintf(stderr, errfmt,
					"table_lookup", res->status);
			stat = status_rpc;
			break;
        	}
	}
	else {
		sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
		stat = status_other;
	}

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

	free(host);
	return(stat);
}

extern Stat
table_lookup_next_larger(target, key, r)
	char *target; long key; Appt **r;
{
	/* must be static! */
	static Table_Res *res;
	Stat stat;
	char buffer[50];
	Client_Info *ci = NULL;
	char *host;

	if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
		return(status_param);
	*r = NULL;

	ci = table_create_client(host, INITIAL_TIMEOUT);
	if (ci==NULL) {
		free(host);
		return(status_rpc);
	}

	if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
	switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = TICK_2;
                a2.args.Args_2_u.tick = key;
                res2 = rtable_lookup_next_larger_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = TICK_3;
                a3.args.Args_u.tick = key;
		a3.pid = getpid();
                res = rtable_lookup_next_larger_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_failed:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_lookup_next_larger", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);
}

extern Stat
table_lookup_next_smaller(target, key, r)
	char *target; long key; Appt **r;
{
        /* must be static! */
        static Table_Res *res;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host;

        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);
        *r = NULL;

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }

        if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

/*
        table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = TICK_2;
                a2.args.Args_2_u.tick = key;
                res2 = rtable_lookup_next_smaller_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = TICK_3;
                a3.args.Args_u.tick = key;
		a3.pid = getpid();
                res = rtable_lookup_next_smaller_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_failed:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_lookup_next_smaller", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);
}

extern Stat
table_lookup_range(target, range, r)
	char *target; Range *range; Appt **r;
{
        Table_Res *res=NULL;
        Stat stat=status_ok;
        char buffer[50];
        Client_Info *ci = NULL;
	Range new_range;
        char *host;
        Appt *last_r=NULL, *tmp_r=NULL, *r_ptr=NULL;
 
        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);
        *r = NULL;
 
        ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }
 
	new_range.key1 = range->key1;
        new_range.key2 = range->key2;
        new_range.next = NULL;
        if (ci->type == udp_transport)
                if ((new_range.key1 + MAXDAY_LOOKUP_SECS) < range->key2)
                        new_range.key2 = new_range.key1 + MAXDAY_LOOKUP_SECS;
 
        do {
		switch(ci->vers_out) {
			Table_Args_2 a2;
			Table_Args a3;
			Table_Res_2 *res2;
		case TABLEVERS_2:
			a2.target = target;
			a2.args.tag = RANGE_2;
			a2.args.Args_2_u.range = range3_to_range2(&new_range);
			res2 = rtable_lookup_range_2(&a2,(CLIENT *)(ci->cl));
			res = tableres2_to_tableres3(res2);
			if (res2 != NULL) {
				xdr_free(xdr_Table_Res_2, (char*)res2);
				res2 = NULL;
			}
			break;
		case TABLEVERS:
			a3.target = target;
			a3.args.tag = RANGE;
			a3.args.Args_u.range = &new_range;
			a3.pid = getpid();
			res = rtable_lookup_range_3(&a3,(CLIENT *)(ci->cl));
			break;
		default:
			break;
		}
		if (res!=NULL) {
			switch(res->status) {
			case access_ok:
			case access_failed:
				tmp_r = copy_appt(res->res.Table_Res_List_u.a);
				stat = status_ok;
				if (ci->type == tcp_transport)
                                        *r = tmp_r;
                                else { /* udp transport */
                                        if (*r == NULL)
                                                *r = last_r = tmp_r;
                                        else {
                                                /* traverse from the last res ptr */
                                                for (r_ptr = last_r; r_ptr != NULL &&
                                                        r_ptr->next != NULL; r_ptr = r_ptr->next);
						if (tmp_r != NULL)
                                                	r_ptr->next = last_r = tmp_r;
						else
							last_r = r_ptr;
                                        }
                                }
				break;
			case access_other:
				stat = status_param;
				break;
			default:
				/* remote system error */
				if (debug)
					fprintf(stderr, errfmt,
						"table_lookup_range", res->status);
				stat = status_rpc;
				break;
			}
			xdr_free(xdr_Table_Res, (char*)res); res = NULL;
                        new_range.key1 = new_range.key2;
                        if ((new_range.key2 = (new_range.key1+MAXDAY_LOOKUP_SECS)) >=
                                        range->key2)
                                new_range.key2 = range->key2;
                }
                else { /* res == NULL */
                        sprintf(buffer, svcfmt, host);
                        clnt_perror((CLIENT *)(ci->cl), buffer);
                        stat = status_other;
                }
	}
        while (stat == status_ok && new_range.key1 < range->key2);

	if (stat != status_ok && *r != NULL)
                destroy_abbrev_appt(*r);

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

        free(host);
        return(stat);
}

extern Stat
table_abbrev_lookup_key_range(target, keyrange, r)
	char *target; Keyrange *keyrange; Abb_Appt **r;
{
        /* must be static! */
        static Table_Res *res;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host;
 
        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);
        *r = NULL;
 
        ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }
 
        if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
 
/*
        table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args a3;
        case TABLEVERS_2:
		return(status_rpc);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = KEYRANGE;
                a3.args.Args_u.keyrange = keyrange;
		a3.pid = getpid();
                res = rtable_abbreviated_lookup_key_range_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }

        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_failed:
                        *r = copy_abbrev_appt(res->res.Table_Res_List_u.b);
                        stat = status_ok;
                        break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_lookup_key_range", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

        free(host);
        return(stat);
}

extern Stat
table_abbrev_lookup_range(target, range, r)
	char *target; Range *range; Abb_Appt **r;
{
        Table_Res *res=NULL;
        Stat stat = status_ok;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host;
	Range	cache_range,	*user_range;
	Range new_range;
	Abb_Cache	*abb_cache = NULL;
	Abb_Appt *last_r=NULL, *tmp_r=NULL, *r_ptr=NULL;

        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);

        *r = NULL;

	/*
	 * Get the cache for this calendar and create it if it doesn't
	 * exist.
	 *
	 * XXX dipol: Currently we never destory a cache once we create it.
	 *	      A typical empty cache consumes around 50 bytes and
	 *	      as the # of caches increase so does the time it
	 *	      takes to look one up (open).
	 *
	 *	      But the number of calendars browsed is typically low
	 *   	      (in the tens) and the default calendar should almost
	 *	      always land at the head of the list since it is usually
	 *            created first.  This shouldn't be a problem, but it is
	 * 	      something to keep in mind.
	 */
	if (abbrev_cache_size > 0 &&
	    (abb_cache = abbcache_open(target, O_CREAT)) != NULL) {

		if (abbcache_fetch_range(abb_cache, range, r) == cacheHit) {
			/* Data was in cache.  Use it */
			return status_ok;
		}

		/*
	 	 * Data not in cache. Fetch data for the month the range is in
	 	 */
		user_range = range;

		/* We have to do this check since first_dom() actually returns
		 * you the last tick of the last day of the previous month
		 * So if the caller computed key1 using first_dom() and we
		 * automatically did first_dom(key1) then we would actually
		 * be getting the first day of the previous month.  Got it?
		 */
		if (dom(range->key1 + 1) == 1) {
			/* Already at start of month */
			cache_range.key1 = range->key1;
		} else {
			cache_range.key1 = first_dom(range->key1);
		}

		cache_range.key2 = next_ndays(cache_range.key1 + 1,
					      abbrev_cache_size);
		cache_range.next = NULL;

		/* 
	 	* Make sure we get enough data to cover user's request
	 	*/
		if (cache_range.key2 < range->key2)
			cache_range.key2 = range->key2;

		range = &cache_range;
	}
	
        ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }

	new_range.key1 = range->key1;
        new_range.key2 = range->key2;
        new_range.next = NULL;
        if (ci->type == udp_transport)
                if ((new_range.key1 + MAXDAY_LOOKUP_SECS) < range->key2)
                        new_range.key2 = new_range.key1 + MAXDAY_LOOKUP_SECS;
 
        do {
		switch(ci->vers_out) {
			Table_Args_2 a2;
			Table_Args a3;
			Table_Res_2 *res2;
		case TABLEVERS_2:
			a2.target = target;
			a2.args.tag = RANGE_2;
			a2.args.Args_2_u.range = range3_to_range2(&new_range);
                	res2 = rtable_abbreviated_lookup_range_2(&a2,(CLIENT *)(ci->cl));
                	res = tableres2_to_tableres3(res2);
                	if (res2 != NULL) {
				xdr_free(xdr_Table_Res_2, (char*)res2);
				res2 = NULL;
			}
		break;
		case TABLEVERS:
			a3.target = target;
			a3.args.tag = RANGE;
			a3.args.Args_u.range = &new_range;
			a3.pid = getpid();
                	res = rtable_abbreviated_lookup_range_3(&a3,(CLIENT *)(ci->cl));
                	break;
        	default:
                	break;
        	}
	
       		if (res!=NULL) {
                	switch(res->status) {
                	case access_ok:
                	case access_failed:
				tmp_r = copy_abbrev_appt(res->res.Table_Res_List_u.b);
                        	stat = status_ok;
				if (ci->type == tcp_transport)
                                        *r = tmp_r;
                                else { /* udp transport */
                                        if (*r == NULL)
                                                *r = last_r = tmp_r;
                                        else {
                                                /* traverse from the last res ptr */
                                                for (r_ptr = last_r; r_ptr != NULL &&
                                                        r_ptr->next != NULL; r_ptr = r_ptr->next);
						if (tmp_r != NULL)
                                                	r_ptr->next = last_r = tmp_r;
						else
							last_r =  r_ptr;
                                        }
                                }
                        	break;
                	case access_other:
                       		stat = status_param;
                        	break;
                	default:
                       	 /* remote system error */
				if (debug)
                                fprintf(stderr, errfmt,
                                        "table_abbrev_lookup_range", res->status);
                        	stat = status_rpc;
                        	break;
                	}
			xdr_free(xdr_Table_Res, (char*)res); res = NULL;
                        new_range.key1 = new_range.key2;
			if ((new_range.key2 = (new_range.key1+MAXDAY_LOOKUP_SECS)) >=
                                        range->key2)
                                new_range.key2 = range->key2;
        	}
        	else { /* res == NULL */
                        sprintf(buffer, svcfmt, host);
                        clnt_perror((CLIENT *)(ci->cl), buffer);
                        stat = status_other;
		}
        }
	while (stat == status_ok && new_range.key1 < range->key2);
 
        if (stat != status_ok && *r != NULL)
                destroy_abbrev_appt(*r);

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

        free(host);

	/* Insert data into cache and retrieve a copy to return to user */
	if (abb_cache != NULL) {
		if (stat == status_ok) {
			abbcache_store_range(abb_cache, range, *r);
			abbcache_fetch_range(abb_cache, user_range, r);
		}
		abbcache_close(abb_cache);
	}

        return(stat);
}

extern Stat
table_insert(target, ap, r)
	char *target; Appt *ap; Appt **r;
{
        /* must be static! */
        static Table_Res *res;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host = NULL;

        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);
        *r = NULL;

        ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }


	if (res != NULL) xdr_free(xdr_Table_Res, (char*)res); 

	/* Nuke contents of cache since we are modifing data */
	abbcache_cflush(target);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = APPT_2;
                a2.args.Args_2_u.appt = appt3_to_appt2(ap);
                res2 = rtable_insert_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = APPT;
                a3.args.Args_u.appt = ap;
		a3.pid = getpid();
                res = rtable_insert_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_partial:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
		case access_failed:
			stat = status_denied;
			break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_insert", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

        free(host);
        return(stat);
}

extern Stat
table_delete(target, key, r)
	char *target; Uid *key; Appt **r;
{
        /* must be static! */
        static Table_Res *res;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host = NULL;
 
        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);
        *r = NULL;
 
        ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }
 
	if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

	/* Nuke contents of cache since we are modifing data */
	abbcache_cflush(target);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = UID_2;
                a2.args.Args_2_u.key = uid3_to_uid2(key);
                res2 = rtable_delete_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = UID;
                a3.args.Args_u.key = key;
		a3.pid = getpid();
                res = rtable_delete_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }

        if (res!=NULL) {
              switch(res->status) {
                case access_ok:
                case access_partial:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
		case access_failed:
			stat = status_denied;
			break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_delete", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

        free(host);
        return(stat);
}

extern Stat
table_delete_instance(target, key, r)
	char *target; Uid *key; Appt **r;
{
        /* must be static! */
        static Table_Res *res;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host = NULL;

        if ((r==NULL) || (target==NULL) || (host = str_to_host(target))==NULL)
                return(status_param);
        *r = NULL;

        ci = table_create_tcp_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }

        if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

	/* Nuke contents of cache since we are modifing data */
	abbcache_cflush(target);

/*
        table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = UID_2;
                a2.args.Args_2_u.key = uid3_to_uid2(key);
                res2 = rtable_delete_instance_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = UID;
                a3.args.Args_u.key = key;
		a3.pid = getpid();
                res = rtable_delete_instance_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
 
        if (res!=NULL) {
              switch(res->status) {
                case access_ok:
                case access_partial:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
                case access_failed:
                        stat = status_denied;
                        break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_delete_instance", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }

	/* destroy tcp connection */
	if (ci->last_used == 0)
		table_destroy_client(ci);

        free(host);
        return(stat);
}

extern Stat
table_change(target, key, appt, r)
	char *target; Id *key; Appt *appt; Appt **r;
{
	/* must be static! */
	static Table_Res *res = NULL;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host = NULL;

	if ((r==NULL) || (target==NULL) || ((host = str_to_host(target))==NULL))
		return(status_param);
	*r = NULL;

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }

	if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

	/* Nuke contents of cache since we are modifing data */
	abbcache_cflush(target);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = APPTID_2;
		a2.args.Args_2_u.apptid.oid = (Id_2 *)ckalloc(sizeof(Id_2));
                id3_to_id2(key, a2.args.Args_2_u.apptid.oid);
		a2.args.Args_2_u.apptid.new_appt = appt3_to_appt2(appt);
                res2 = rtable_change_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
		free(a2.args.Args_2_u.apptid.oid);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = APPTID;
                a3.args.Args_u.apptid.oid = key;
		a3.args.Args_u.apptid.new_appt = appt;
		a3.pid = getpid();
                res = rtable_change_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_partial:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
		case access_failed:
			stat = status_denied;
			break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_change", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);
}

extern Stat
table_change_instance(target, key, appt, r)
	char *target; Id *key; Appt *appt; Appt **r;
{
	/* must be static! */
	static Table_Res *res = NULL;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host = NULL;

	if ((r==NULL) || (target==NULL) || ((host = str_to_host(target))==NULL))
		return(status_param);
	*r = NULL;

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }

	if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

	/* Nuke contents of cache since we are modifing data */
	abbcache_cflush(target);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = APPTID_2;
		a2.args.Args_2_u.apptid.oid = (Id_2 *)ckalloc(sizeof(Id_2));
                id3_to_id2(key, a2.args.Args_2_u.apptid.oid);
		a2.args.Args_2_u.apptid.new_appt = appt3_to_appt2(appt);
                res2 = rtable_change_instance_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
		free(a2.args.Args_2_u.apptid.oid);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = APPTID;
                a3.args.Args_u.apptid.oid = key;
		a3.args.Args_u.apptid.new_appt = appt;
		a3.pid = getpid();
                res = rtable_change_instance_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_partial:
                        *r = copy_appt(res->res.Table_Res_List_u.a);
                        stat = status_ok;
                        break;
		case access_failed:
			stat = status_denied;
			break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_change", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);
}

extern Table_Status
table_check(target)
	char *target; 
{
        Table_Status s = other;
	Table_Status *res;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host;

	if (target==NULL || (host = str_to_host(target))==NULL)
		return(other);

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(other);
        }

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
	switch(ci->vers_out) {
        	Table_Args_2 a2;
        	Table_Args a3;
        	Table_Status_2 *s2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = TICK_2;
                a2.args.Args_2_u.tick = 0;
                s2 = rtable_check_2(&a2,(CLIENT *)(ci->cl));
		if (s2 != NULL)
                	s = tablestat2_to_tablestat3(*s2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = TICK_3;
                a3.args.Args_u.tick = 0;
		a3.pid = getpid();
                res = rtable_check_3(&a3,(CLIENT *)(ci->cl));
		if (res != NULL)
			s = *res;
                break;
        default:
		s = other;
                break;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
	return(s);
}


extern Stat
table_set_access(target, accesslist)
	char *target; Access_Entry *accesslist;
{
	Access_Status s = access_other;
	Access_Status *res;
	Stat stat;
	char *host = NULL;
	Client_Info *ci;

	if (target==NULL || (host = str_to_host(target))==NULL)
		return(status_param);

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }
		
/*
	table_create_auth((CLIENT *)(ci->cl));
*/
	switch(ci->vers_out) {
		Access_Args_2 a2;
		Access_Args a3;
		Access_Status_2 *s2;
	case TABLEVERS_2:
		a2.target = target;
		a2.access_list = acclist3_to_acclist2(accesslist);
		s2 = rtable_set_access_2(&a2, (CLIENT *)(ci->cl));
		if (s2 != NULL)
			s =  accstat2_to_accstat3(*s2);
		break;
	case TABLEVERS:
		a3.target = target;
		a3.access_list = accesslist;
		res = rtable_set_access_3(&a3,(CLIENT *)(ci->cl));
		if (res != NULL)
			s = *res;
		break;
	default:
		s = access_failed;
		break;
	}
	switch(s) {
	case access_ok:
		stat = status_ok;
		break;
	case access_failed:
		stat = status_denied;
		break;
	default:
		stat = status_other;
		if (debug)
                        fprintf(stderr, errfmt, "table_set_access", s);
	}
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);
}

/*      Next 2 functions are in appt.c
static Access_Entry *
make_access_entry(who, perms)
        char *who;
        int     perms;
{
        Access_Entry *e;
 
        if (who==NULL) return((Access_Entry *)NULL);
        e = (Access_Entry *) ckalloc(sizeof(Access_Entry));
        e->who = cm_strdup(who);
        e->access_type = perms;
        e->next = NULL;
        return(e);
}
static Access_Entry *
copy_access_list(l)
        Access_Entry *l;
{
        Access_Entry *e;
 
        if (l==NULL) return(NULL);
        e = make_access_entry(l->who, l->access_type);
        e->next = copy_access_list(l->next);
        return(e);
}
*/

extern Stat
table_get_access(target, accesslist)
	char *target; Access_Entry **accesslist;
{
	static Access_Args *res;
	char *host;
	Client_Info *ci;
	Stat stat = status_ok;

	if ((accesslist==NULL) || (target==NULL) ||
	    ((host = str_to_host(target))==NULL))
		return(status_param);
	*accesslist = NULL;

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }
       
	if (res != NULL) xdr_free (xdr_Access_Args, (char*)res);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Access_Args_2 a2;
                Access_Args a3;
                Access_Args_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.access_list = NULL;
                res2 = rtable_get_access_2(&a2, (CLIENT *)(ci->cl));
		res = accargs2_to_accargs3(res2);
		if (res != NULL)
			*accesslist = acclist2_to_acclist3(res->access_list);
		if (res2 != NULL) xdr_free(xdr_Access_Args_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.access_list = NULL;
		res = rtable_get_access_3(&a3, (CLIENT *)(ci->cl));
		if (res != NULL)
			*accesslist = copy_access_list(res->access_list);
                break;
        default:
                stat = status_rpc;
                break;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);
}

extern int 
table_size(target)
	char *target;
{
	Table_Args a;
	int size = 0;
	int *res;
	char *host;
	Client_Info *ci;

	if (target==NULL || (host = str_to_host(target))==NULL)
		return(0);

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(0);
        }

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
        switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = TICK_2;
                a2.args.Args_2_u.tick = 0;
                res = rtable_size_2(&a2, (CLIENT *)(ci->cl));
		if (res != NULL)
			size = *res;
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = TICK_3;
                a3.args.Args_u.tick = 0;
		a3.pid = getpid();
                res = rtable_size_3(&a3, (CLIENT *)(ci->cl));
		if (res != NULL)
			size = *res;
                break;
        default:
		size = 0;
                break;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(size);
}


extern Stat
table_lookup_next_reminder(target, key, r)
	char *target; long key; Reminder **r;
{
        /* must be static! */
        static Table_Res *res;
        Stat stat;
        char buffer[50];
        Client_Info *ci = NULL;
        char *host;

	if ((r==NULL) || (target==NULL) || ((host = str_to_host(target))==NULL))
		return(status_param);

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) {
                free(host);
                return(status_rpc);
        }

	if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);

/*
	table_create_auth((CLIENT *)(ci->cl));
*/
	switch(ci->vers_out) {
                Table_Args_2 a2;
                Table_Args a3;
                Table_Res_2 *res2;
        case TABLEVERS_2:
                a2.target = target;
                a2.args.tag = TICK_2;
                a2.args.Args_2_u.tick = key;
                res2 = rtable_lookup_next_reminder_2(&a2,(CLIENT *)(ci->cl));
                res = tableres2_to_tableres3(res2);
                if (res2 != NULL) xdr_free(xdr_Table_Res_2, (char*)res2);
                break;
        case TABLEVERS:
                a3.target = target;
                a3.args.tag = TICK_3;
                a3.args.Args_u.tick = key;
		a3.pid = getpid();
                res = rtable_lookup_next_reminder_3(&a3,(CLIENT *)(ci->cl));
                break;
        default:
                if (res != NULL) xdr_free(xdr_Table_Res, (char*)res);
                break;
        }
        if (res!=NULL) {
                switch(res->status) {
                case access_ok:
                case access_failed:
                        *r = copy_reminder(res->res.Table_Res_List_u.r);
                        stat = status_ok;
                        break;
                case access_other:
                        stat = status_param;
                        break;
                default:
                        /* remote system error */
                        if (debug)
                                fprintf(stderr, errfmt,
                                        "table_lookup_next_reminder", res->status);
                        stat = status_rpc;
                        break;
                }
        }
        else {
                sprintf(buffer, svcfmt, host);
                clnt_perror((CLIENT *)(ci->cl), buffer);
                stat = status_other;
        }
/*
	table_destroy_client(ci);
*/
        free(host);
        return(stat);

}

extern long
table_gmtoff(host)
	char *host;
{
	long gmtoff = -1;
	long *res;
	Client_Info *ci;

	if (host==NULL)
		return(gmtoff);

        ci = table_create_client(host, INITIAL_TIMEOUT);
        if (ci==NULL) 
                return(gmtoff);
	
/*
	table_create_auth((CLIENT *)(ci->cl));
*/
	switch(ci->vers_out) {
	case TABLEVERS:
		res = rtable_gmtoff_3((void *)NULL, (CLIENT *)(ci->cl));
		if (res != NULL)
			gmtoff = *res;
		break;
	case TABLEVERS_2:
	default:
		break;
	}
/*
	table_destroy_client(ci);
*/
        return(gmtoff);
}

u_long
table_version(target)
	char *target;
{
	u_long vers = 0;
	Client_Info *ci = table_create_client(target, INITIAL_TIMEOUT);
	if (ci!=NULL) vers = ci->vers_out;
	return(vers);
}

/*
 * Get and set the abbreviated appointment cache size (in number of days)
 * For now this is both the size of the cache and how much data we fetch
 * when we want to fill the cache.
 *
 * To turn the cache off set the size to 0.
 *
 * By default the cache is 38 days.
 */
extern int
table_abbrev_get_cache_size()

{
	return	abbrev_cache_size;
}

extern void
table_abbrev_set_cache_size(size)

	int	size;

{
	abbrev_cache_size = size;
	return;
}

