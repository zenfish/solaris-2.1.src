#pragma ident	"@(#)nis_subr_proc.c	1.11	92/07/17 SMI" 
/*
 *	nis_subr_proc.c
 *
 *	Copyright (c) 1991, 1992 Sun Microsystems Inc
 *	All rights reserved.
 *
 * This module contains subroutines that are used by the NIS service but
 * _not_ the NIS clients.  NIS client routines are in the library module
 * nis_subr.c
 */

#include <stdio.h>
#include <syslog.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <sys/time.h>
#include <pwd.h>
#include <rpc/rpc.h>
#include <rpc/clnt.h>
#include <rpc/svc.h>
#include <rpc/auth.h>
#ifndef TDRPC
#include <rpc/auth_sys.h>
#else
#include <rpc/auth_unix.h>
#endif
#include <rpc/auth_des.h>
#include <rpcsvc/nis.h>
#include <rpcsvc/nis_callback.h>
#include "nis_svc.h"
#include "nis_proc.h"

#ifndef NIS_MAXLINKS
#define NIS_MAXLINKS 16
#endif
extern void __nis_destroy_callback();

extern nis_result *nis_iblist_svc(), *nis_lookup_svc();
extern CLIENT *__nis_get_server(directory_obj *, int);
#define	GETSERVER(o, n) (((o)->DI_data.do_servers.do_servers_val) + n)
#define	MAXSERVER(o)    (o)->DI_data.do_servers.do_servers_len

typedef u_char h_mask[NIS_MAXREPLICAS+1];
#define	h_mask_clear(x)  memset((char*)(x), 0, NIS_MAXREPLICAS+1)

extern nis_server *
__nis_select_replica(nis_server*, int, h_mask, h_mask);

extern FILE *cons;
extern nis_result *__nis_make_binding(nis_result **, nis_name, directory_obj *, int);

static nis_error	apply_update(log_entry *);
nis_result *__nis_core_lookup(ib_request *, u_long, int, void *,
				int (*)(nis_name, nis_object *, void *));

static struct directory_item {
	NIS_HASH_ITEM	dl_item;	/* Generic ITEM tag 	*/
	nis_object	*dl_obj;	/* Directory object	*/
	u_long		dl_expires;	/* Expiration time	*/
	u_long		dl_serve;	/* nonzero if we serve	*/
	u_long		*dl_stamps; 	/* Replica timestamps	*/
};

static NIS_HASH_TABLE *dl = NULL;

void
free_abort(p)
	char *p;
{
	syslog(LOG_CRIT, "Attempting to free a free rag!");
	syslog(LOG_ERR, "Attempting to free a free rag!");
	abort();
}

/*
 * These functions are used to clean up after ourselves when we return
 * a result. The primary client are the svc functions which malloc
 * their data and then put it on the cleanup list when they return.
 * this allows them to be reentrant.
 */
void
do_cleanup(stuff)
	cleanup	*stuff;
{
	cleanup	*this, *nextrag;

	if (verbose)
		syslog(LOG_INFO, "do_cleanup:");
	for (this = stuff; this; this = nextrag) {
		nextrag = this->next;
		if (verbose)
			syslog(LOG_INFO, "Now cleaning tag # %d", this->id);
		if ((this->tag) && verbose)
			syslog(LOG_INFO, "do_cleanup : '%s'", this->tag);
		(*(this->func))(this->data);
		if (verbose)
			syslog(LOG_INFO, "do_cleanup : '%s' Done.", this->tag);
		this->func = free_abort;
		this->data = NULL;
		this->tag = NULL;
		this->next = free_rags;
		free_rags = this;
	}

	return;
}

static int cleanup_tag = 0;
void
add_cleanup(clean_func, clean_data, ragtag)
	void	(*clean_func)();
	void	*clean_data;
	char	*ragtag;
{
	register cleanup *newrag;
	int	i;

	if ((! clean_func) || (! clean_data)) {
		if (cons)
			fprintf(cons, "no func or data : %s\n", ragtag);
		return;
	}

	if (! free_rags) {

		syslog(LOG_INFO, 
			"add_cleanup: Low on rags, allocating some more.");
		newrag = (cleanup *)XCALLOC(1024, sizeof (cleanup));
		if (! newrag) {
			syslog(LOG_CRIT,
				"add_cleanup: Can't allocate more rags.");
			return;
		}
		for (i = 0; i < 1024; i++) {
			newrag[i].next = free_rags;
			free_rags = &(newrag[i]);
		}
	}

	newrag = free_rags;
	free_rags = free_rags->next;

	newrag->func = clean_func;
	newrag->data = clean_data;
	newrag->tag  = ragtag;
	newrag->next = looseends;
	newrag->id = cleanup_tag;
	if (verbose)
		syslog(LOG_INFO, "add_cleanup: tag # %d '%s'",
			cleanup_tag, ragtag);
	cleanup_tag++;
	looseends = newrag;
	return;
}

void
do_xdr_cleanup(data)
	xdr_clean_data *data;
{
	if (! data)
		return;

	xdr_free(data->xdr_func, data->xdr_data);
	XFREE(data->xdr_data);
	XFREE(data);
	return;
}

void
add_xdr_cleanup(func, data, t)
	bool_t	(*func)();
	char	*data;
	char	*t;
{
	xdr_clean_data	*dat = NULL;

	dat = (xdr_clean_data *)XCALLOC(1, sizeof (xdr_clean_data));
	if (! dat)
		return;

	dat->xdr_func = func;
	dat->xdr_data = (void *)data;
	add_cleanup(do_xdr_cleanup, dat, t);
	return;
}

/*
 * nis_isserving()
 *
 * This function returns state indicating whether or not we serve the
 * indicated directory.
 * 0 = we don't serve it
 * n = which server we are (1 == master)
 */
int
nis_isserving(dobj)
	nis_object	*dobj;	/* Directory object */
{
	int			ns, i;	/* number of servers */
	nis_name		me = nis_local_host();

	if (__type_of(dobj) != DIRECTORY_OBJ)
		return (0);

	ns = MAXSERVER(dobj);
	/*
	 * POLICY : Should host names be compared in a case independent
	 *	    mode?
	 * ANSWER : Yes, to support the semantics of DNS and existing
	 *	    software which assume hostnames are case insensitive.
	 */

	if (nis_dir_cmp(me, GETSERVER(dobj, 0)->name) == SAME_NAME)
		return (1);

	/* Not master, check to see if we serve as a replica */
	for (i = 1; i < ns; i++) {
		if (nis_dir_cmp(me, GETSERVER(dobj, i)->name) == SAME_NAME)
			return (i+1);
	}
	return (0);
}

/*
 * free_dlitem()
 *
 * This function will remove a directory_item from the cache and free the
 * memory associated with it.
 */
static void
free_dlitem(dd)
	struct directory_item	*dd;
{
	dd = (struct directory_item *)nis_remove_item(dd->dl_item.name, dl);
	free(dd->dl_item.name);
	free(dd->dl_stamps);
	nis_destroy_object(dd->dl_obj);
	free(dd);
	return;
}

void
flush_dircache(name)
	nis_name	name;
{
	struct directory_item	*dd;

	if (verbose)
		syslog(LOG_INFO, "flush_dircache: name '%s'", name);
	if (! dl)
		return;
	dd = (struct directory_item *) nis_find_item(name, dl);
	if (dd)
		free_dlitem(dd);
	return;
}

void
add_pingitem(dir, ptime, tbl)
	nis_object	*dir;
	u_long		ptime;
	NIS_HASH_TABLE	*tbl;
{
	char		buf[1024];
	ping_item	*pp;

	if (dir == NULL)
		return;

	sprintf(buf, "%s.%s", dir->zo_name, dir->zo_domain);

	pp = (ping_item *)nis_find_item(buf, tbl);
	if (pp) {
		if (verbose)
			syslog(LOG_INFO, "add_pingitem: updated %s", buf);
		pp->mtime = ptime;
		return;
	}

	pp = (ping_item *)XCALLOC(1, sizeof (ping_item));
	if (! pp) {
		if (verbose)
			syslog(LOG_ERR,
		    "add_pingitem: Couldn't add '%s' to pinglist (no memory)",
									buf);
		return;
	}
	pp->item.name = (nis_name) XSTRDUP(buf);
	if (pp->item.name == NULL) {
		if (verbose)
			syslog(LOG_ERR,
		    "add_pingitem: Couldn't add '%s' to pinglist (no memory)",
									buf);
		XFREE(pp);
		return;
	}
	pp->mtime = ptime;
	pp->obj = nis_clone_object(dir, NULL);
	nis_insert_item((NIS_HASH_ITEM *)pp, tbl);
	if (verbose)
		syslog(LOG_INFO, "add_pingitem: added %s", buf);
	return;
}

/*
 * These statistics are used to calculate the effectiveness of the
 * directory object cache. You can retrieve them with a TAG_DIRCACHE
 * in the stats call.
 */
int	dircachecall = 0,
	dircachehit  = 0,
	dircachemiss = 0;

/*
 * __directory_object()
 * This function is used to search for directory objects that describe
 * directories that this server serves. When called it will either
 * return a directory object which describes a directory that is served
 * or NULL if the directory is not served by this server.
 * It takes three parameters, name, ticks and is_master. Name is
 * presumed to be the NIS name of the directory we're looking for, ticks
 * points to a ticks structure that we can fill in with some statistics
 * and is_master indicates that not only should we serve the directory
 * but also we must be the master server for that directory.
 */
nis_error
__directory_object(name, ticks, is_master, obj)
	nis_name	name;
	struct ticks 	*ticks;
	int		is_master;	/* Need we be the master ? */
	nis_object	**obj;
{
	register nis_object		*d_obj = NULL;
	register struct directory_item	*dd;
	nis_db_result			*dbres = NULL;
	nis_result			*zres = NULL;
	int				lookup_flags = 0;
	struct timeval 			tv;
	enum name_pos			p;

	/*
	 * A sanity check, if nis_name_of() returns NULL then either the
	 * name passed is identical to the local directory (in which case
	 * we can't possibly serve it unless we are a root server of a
	 * local root), or the name isn't in our tree at all (shares
	 * no common path). In which case we can't possibly serve it.
	 */
	*obj = NULL;

	if (name == NULL)
		return (NIS_BADNAME); /* illegal name */

	p = nis_dir_cmp(name, nis_local_directory());
	if ((p == HIGHER_NAME) || (p == NOT_SEQUENTIAL) || (p == BAD_NAME))
			return (NIS_BADNAME);

	/*
	 * XXX intermediate workaround, until the next source
	 * crank. The is_master "boolean" gets expanded here to
	 * be a set of bit flags. In particular, the new flag
	 * "NO_CACHE" is used to identify when the function calling
	 * this function wants it to retrieve a new copy of the
	 * directory object from the cache.
	 */
	if ((is_master & NO_CACHE) != 0) {
		is_master = ((is_master & TRUE) != 0) ;
		/* get latest copy of directory object */
		lookup_flags = MASTER_ONLY+NO_CACHE;
	}

	if (! dl) {
		dl = (NIS_HASH_TABLE *)calloc(1, sizeof (NIS_HASH_TABLE));
		if (!dl) {
			syslog(LOG_ERR, "__directory_object: out of memory");
			return (NIS_NOMEMORY);
		}
	}

	/* some statistics stuff ... */
	memset((char *)ticks, 0, sizeof (struct ticks));
	dircachecall++;
	if (verbose)
		syslog(LOG_INFO, "Looking for directory object %s", name);

	/*
	 * Now we check the cache to see if we have it cached locally.
	 */
	(void) gettimeofday(&tv, NULL);
	dd = (struct directory_item *) nis_find_item(name, dl);
	
	/*
	 * If we found it in the cache, and we're asking for the 
	 * "no cache" version, then we flush the cache and
	 * cause it to be re-looked up.
	 */
	if (dd && (lookup_flags & NO_CACHE)) {
		free_dlitem(dd);
		dd = NULL;
	}

	if (dd) {
		if (verbose)
			syslog(LOG_INFO, "__directory_object: Cache hit.\n");
		dircachehit++;
		/*
		 * Found it in the cache. First we check to see if it
		 * has expired, and then we check to see if we are the
		 * master server. (we must serve it, otherwise it wouldn't
		 * be in our cache!)
		 *
		 * Check the expiration date on the object
		 */
		if ((tv.tv_sec < dd->dl_expires) && !(is_master)) {
			if (dd->dl_serve) {
				*obj = dd->dl_obj;
				return (NIS_SUCCESS);	/* Here it is ... */
			} else {
				*obj = NULL;
				return (NIS_NOT_ME);
			}
		} else if ((tv.tv_sec < dd->dl_expires) && is_master) {
			if (dd->dl_serve == 1) {
				*obj = dd->dl_obj;
				return (NIS_SUCCESS);	/* Here it is ... */
			} else
				return (NIS_NOTMASTER);	/* Not master */
		}
		/* Else it is expired so we're refreshing it. */
	}
	if (! dd) {
		if (verbose)
			syslog(LOG_INFO, "__directory_object: Cache miss.\n");
		dircachemiss++;
	}


	/*
	 * At this point we either don't have it in our cache (dd == NULL)
	 * or it is expired (dd != NULL) so we have to go looking for it
	 * from either inside (our database) our outside (our parent).
	 * First, we check to see if we are a root server and they want
	 * the root directory.
	 */

	dbres = db_lookup(name);
	ticks->dticks += dbres->ticks;
	if (dbres->status == NIS_SUCCESS) {
		d_obj = nis_clone_object(dbres->obj, NULL);
	} else if (dbres->status == NIS_SYSTEMERROR) {
		syslog(LOG_ERR,
			"__directory_object: internal database error.");
	} else if (dbres->status != NIS_NOTFOUND) {
		/*
		 * (db result-> no such table )
		 * Ask our "parent" since this should not
		 * recurse to the same server, we don't
		 * worry about screwing up the current
		 * server clock (clock(2)). But we will
		 * get ticks back from the other server
		 * so we return those in the ticks structure.
		 */
		zres = nis_lookup(name, lookup_flags);
		if (zres->status == NIS_SUCCESS) {
			d_obj = nis_clone_object(
					zres->objects.objects_val, 0);
			ticks->zticks += zres->zticks;
			ticks->dticks += zres->dticks;
			ticks->cticks += zres->cticks;
			ticks->aticks += zres->aticks;
		} else if (zres->status == NIS_NOTFOUND) {
			if (dd) {
				/* It no longer exists */
				free_dlitem(dd);
				dd = NULL;
			}
		} else {
			syslog(LOG_WARNING,
	    "__directory_object: Failed parent lookup %s, status %d",
				name, zres->status);
		}
		nis_freeresult(zres);
	} else if (dd) {
		/* It no longer exists */
		free_dlitem(dd);
		dd = NULL;
	}

	/*
	 * At this point, if d_obj is null then we couldn't find
	 * it. We check to see if we have an expired cached version
	 * and if so, log a warning and go ahead and use it. If
	 * we don't have a cached version we just return NOTFOUND.
	 */
	if (! d_obj) {

		if (dd) {
			syslog(LOG_WARNING,
	"__directory_object: Using expired copy of directory object.");
			if ((!(is_master) && (dd->dl_serve)) ||
			    (is_master && (dd->dl_serve == 1))) {
				*obj = dd->dl_obj;
				return (NIS_S_SUCCESS);
			} else {
				*obj = NULL;
				return (NIS_NOT_ME);
			}
		} else
			return (NIS_NOTFOUND);
	}

	/* If we found one, and it isn't a directory abort */
	if (__type_of(d_obj) != DIRECTORY_OBJ) {
		syslog(LOG_WARNING, "Object %s isn't a directory.",
				name);
		/* If the cache had one toss it out */
		if (dd)
			free_dlitem(dd);
		nis_destroy_object(d_obj);
		return (NIS_BADOBJECT);
	}


	/*
	 * Ok we found the directory object, do we really serve it ?
	 * Check to see if this server is supposed to serve this
	 * domain. (Must be master to manipulate the name space)
	 */
	if (dd) {
		dd->dl_serve = nis_isserving(d_obj);
		dd->dl_expires = tv.tv_sec + d_obj->zo_ttl;
		if (MAXSERVER(dd->dl_obj) < MAXSERVER(d_obj)) {
			XFREE(dd->dl_stamps);
			dd->dl_stamps = (u_long *)calloc(MAXSERVER(d_obj),
							sizeof (u_long));
		}
		nis_destroy_object(dd->dl_obj);
		dd->dl_obj = d_obj;
		if (dd->dl_serve == 1)
			dd->dl_stamps[0] = last_update(name);
		else if (dd->dl_serve) {
			dd->dl_stamps[dd->dl_serve-1] =
					    nis_cptime(GETSERVER(d_obj, 0),
									name);
			if (last_update(name) < dd->dl_stamps[dd->dl_serve-1]) {
					add_pingitem(dd->dl_obj,
						dd->dl_stamps[dd->dl_serve-1],
						&upd_list);
			}
		}
	} else {
		dd = (struct directory_item *)calloc(1, sizeof (*dd));
		if (dd) {
			dd->dl_item.name = (nis_name) strdup(name);
			dd->dl_obj = d_obj;
			dd->dl_expires = tv.tv_sec + d_obj->zo_ttl;
			dd->dl_stamps = (u_long *) calloc(MAXSERVER(d_obj),
							sizeof (u_long));
			dd->dl_serve = nis_isserving(d_obj);
			if (dd->dl_serve == 1)
				dd->dl_stamps[0] = last_update(name);
			else if (dd->dl_serve) {
				dd->dl_stamps[dd->dl_serve - 1] =
					nis_cptime(GETSERVER(d_obj, 0), name);
				if (last_update(name) <
				    dd->dl_stamps[dd->dl_serve-1])
					add_pingitem(dd->dl_obj,
						dd->dl_stamps[dd->dl_serve-1],
						&upd_list);
			}
			nis_insert_item((NIS_HASH_ITEM *)dd, dl);
		}
	}

	/* Check the master requirement */
	if (is_master)
		if (dd && (dd->dl_serve != 1))
			return (NIS_NOTMASTER);
		else {
			*obj = d_obj;
			return (NIS_SUCCESS);
		}

	if (dd && dd->dl_serve) {
		*obj = d_obj;
		return (NIS_SUCCESS);
	}

	return (NIS_NOT_ME);
}

/*
 * Returns the NIS principal name of the person making the request
 * XXX This is set up to use Secure RPC only at the moment, it should
 * be possible for any authentication scheme to be incorporated if it
 * has a "full name" that we can return as the principal name.
 */
static const nis_name nobody = "nobody";

#ifdef TDRPC
#define	AUTH_SYS AUTH_UNIX
#define	authsys_parms authunix_parms
#endif

static NIS_HASH_TABLE credtbl;
struct creditem {
	NIS_HASH_ITEM	item;
	char	pname[1024];
};

static void
add_cred_item(char *netname, char *pname)
{
	struct creditem *foo, *old;

	old = (struct creditem *)nis_find_item(netname, &credtbl);
	if (old)
		return;

	foo = (struct creditem *)calloc(1, sizeof(struct creditem));
	foo->item.name = strdup(netname);
	strcpy(foo->pname, pname);
	nis_insert_item((NIS_HASH_ITEM *)foo, &credtbl);
	return;
}

static int
find_cred_item(char *netname, char *pname)
{
	struct creditem	*old;
	
	old = (struct creditem *) nis_find_item(netname, &credtbl);
	if (! old)
		return (0);
	strcpy(pname, old->pname);
	return (1);
}

void
nis_getprincipal(name, flavor, auth)
	char		*name;
	int		flavor;
	caddr_t 	auth;
{
	struct authsys_parms	*au;
	struct authdes_cred	*ad;
	char			*rmtdomain;
	char			srch[2048]; /* search criteria */
	nis_result		*res;
	char			flav[64];

	if (verbose || auth_verbose) {
		switch (flavor) {
			case AUTH_NONE :
				strcpy(flav, "NONE");
				break;
			case AUTH_DES :
				strcpy(flav, "DES");
				break;
			case AUTH_SYS :
				strcpy(flav, "SYS");
				break;
			default :
				sprintf(flav, "UNKNOWN(%d)", flavor);
				break;
		}
		syslog(LOG_INFO, "getprincipal: flavor %s", flav);
	}
	strcpy(name, nobody); /* default is "nobody" */
	if (flavor == AUTH_NONE) {
		if (auth_verbose) {
			syslog(LOG_INFO,
			    "nis_getprincipal : returning '%s'", nobody);
		}
		return;
	} else if (flavor == AUTH_SYS) { /* XXX ifdef this for 4.1 */
		if (secure_level > 1) {
			if (auth_verbose) {
				syslog(LOG_INFO,
				    "nis_getprincipal : returning '%s'",
								nobody);
			}
			return;
		}
		au = (struct authsys_parms *)(auth);
		rmtdomain = nis_domain_of(au->aup_machname);
		if (au->aup_uid == 0) {
			sprintf(name, "%s", au->aup_machname);
			if (! rmtdomain)
				strcat(name, nis_local_directory());
			if (name[strlen(name) - 1] != '.')
				strcat(name, ".");
			if (auth_verbose) {
				syslog(LOG_INFO,
				    "nis_getprincipal : returning '%s'", name);
			}
			return;
		}
		sprintf(srch,
		    "[auth_name=\"%d\", auth_type=LOCAL], cred.org_dir.%s",
				au->aup_uid, (*rmtdomain == '.') ?
				(char *) nis_local_directory() : rmtdomain);
		if (srch[strlen(srch) - 1] != '.') {
			strcat(srch, ".");
		}
	} else if (flavor == AUTH_DES) {
		ad = (struct authdes_cred *)(auth);
		rmtdomain = strchr(ad->adc_fullname.name, '@');
		if (verbose)
			syslog(LOG_INFO, "Got authenticated request from %s",
						ad->adc_fullname.name);
		if (find_cred_item(ad->adc_fullname.name, name))
			return;
		if (rmtdomain) {
			rmtdomain++;
			sprintf(srch,
			    "[auth_name=%s, auth_type=DES], cred.org_dir.%s",
					ad->adc_fullname.name, rmtdomain);
			if (srch[strlen(srch) - 1] != '.') {
				strcat(srch, ".");
			}
		} else {
			if (auth_verbose) {
				syslog(LOG_INFO,
				    "nis_getprincipal: returning '%s'", nobody);
			}
			return;
		}
	} else {
		syslog(LOG_WARNING,
			"nis_getprincipal: Unknown authentication flavor %d.",
							flavor);
		return;
	}
	if (verbose || auth_verbose)
		syslog(LOG_INFO,
			"nis_getprincipal: calling list with name '%s'\n", 
							name);
	res = nis_list(srch, NO_AUTHINFO+USE_DGRAM+FOLLOW_LINKS, NULL, NULL);
	if (res->status != NIS_SUCCESS) {
		if (verbose)
			syslog(LOG_INFO, 
				"nis_getprincipal: error doing list was %s", 
						nis_sperrno(res->status));
	} else {
		strncpy(name, ENTRY_VAL(res->objects.objects_val, 0), 1024);
		if (flavor == AUTH_DES)
			add_cred_item(ad->adc_fullname.name, name);
	}

	nis_freeresult(res);
	if (verbose || auth_verbose)
		syslog(LOG_INFO, "nis_getprincipal returning : '%s'", name);
	return;
}

/*
 * __can_do()
 * This function returns true if the given principal has the right to
 * do the requested function on the given object. It could be a define
 * if that would save time. At the moment it is a function.
 * NOTE: It recursively calls NIS by doing the lookup on the group if
 * the conditional gets that far.
 *
 * N.B. If the principal passed is 'null' then we're recursing and don't
 * need to check it. (we always let ourselves look at the data)
 */
int
__can_do(right, mask, obj, pr)
	unsigned long	right;	/* The Access right we desire 		*/
	unsigned long	mask;	/* The mask for World/Group/Owner 	*/
	nis_object	*obj;	/* A pointer to the object		*/
	nis_name	pr;	/* Principal making the request		*/
{
	if ((secure_level == 0) || (*pr == 0))
		return (1);

	return (NOBODY(mask, right) ||
		(WORLD(mask, right) &&
			(strcmp(pr, "nobody") != 0)) ||
		(OWNER(mask, right) &&
			(nis_dir_cmp(pr, obj->zo_owner) == SAME_NAME)) ||
		(GROUP(mask, right) && 
			(strlen(obj->zo_group) > (size_t)(1)) &&
			__do_ismember(pr, obj->zo_group, nis_lookup)));
}

/*
 * Get an xdr buffer
 */
u_char *
__get_xdr_buf(size)
	int	size;	/* Size in bytes of the buffer */
{
	static struct nis_sdata local_buf;

	return ((u_char *)nis_get_static_storage(&local_buf, 1, size));
}

/*
 * Get a string buffer
 */
char *
__get_string_buf(size)
	int	size;	/* Size in bytes of the buffer */
{
	static struct nis_sdata local_buf;

	return ((char *)nis_get_static_storage(&local_buf, 1, size));
}

/*
 * get an array of entry columns
 */
entry_col *
__get_entry_col(n)
	int	n;	/* required array size */
{
	static struct nis_sdata local_buf;

	return ((entry_col *)nis_get_static_storage(&local_buf,
						sizeof (entry_col), n));
}

/*
 * get an array of table columns
 */
table_col *
__get_table_col(n)
	int	n;	/* required array size */
{
	static struct nis_sdata local_buf;

	return ((table_col *)nis_get_static_storage(&local_buf,
						sizeof (table_col), n));
}

/*
 * get an array of nis attributes
 */
nis_attr *
__get_attrs(n)
	int	n;	/* required array size */
{
	static struct nis_sdata local_buf;

	return ((nis_attr *)nis_get_static_storage(&local_buf,
						sizeof (nis_attr), n));
}

/*
 * Stability functions. These functions check to see if a transaction
 * has been propogated to all slaves.
 *
 * nis_isstable()
 * This function checks to see if an update has been propogated to all
 * of the replicates for the given domain. If so, the log code will be
 * free to delete it, otherwise we will continue to hold it until the
 * replicate picks up the change. If we can't figure out if it is stable
 * or not we return 0 and hold onto it.
 */
int
nis_isstable(le, first)
	log_entry	*le;
	int		first;
{
	int			i;
	struct directory_item	*dd;
	nis_object		*dobj;
	struct ticks		t;
	nis_name		dirname;
	nis_error		err;


	if (le->le_type == UPD_STAMP)
		dirname = le->le_name;
	else
		dirname = nis_domain_of(le->le_name);

	/*
	 * get object for the domain, if this is the first time we're
	 * "visitin" this domain then get a fresh copy (NO_CACHE)
	 */
	if (first)
		err = __directory_object(dirname, &t, NO_CACHE+1, &dobj);
	else
		err = __directory_object(dirname, &t, 1, &dobj);
		

	/*
	 * If we aren't the master any more, or the directory doesn't exist
	 * anymore we can toss this update.
	 */
	if ((err == NIS_NOTMASTER) || (err == NIS_NOTFOUND))
		return (TRUE);

	/*
	 * If we encountered a problem trying to get the directory object
	 * we hold on to the update.
	 */
	if ((err != NIS_SUCCESS) && (err != NIS_S_SUCCESS))
		return (FALSE);

	/*
	 * If we look at the object and there is only one server then
	 * the update has by definition propogated.
	 */
	if (MAXSERVER(dobj) == 1)
		return (TRUE);

	/*
	 * Otherwise we go ahead and check to see if it is stable.
	 * Note the find_item will always work if the __directory_object()
	 * call worked.
	 */
	dd = (struct directory_item *)nis_find_item(dirname, dl);
	for (i = 1; i < MAXSERVER(dobj); i++) {
		if (dd->dl_stamps[i] == 0) {
			/* Fetch the time from the replicate */
			dd->dl_stamps[i] = nis_cptime(GETSERVER(dobj, i),
							    dd->dl_item.name);

			if (! dd->dl_stamps[i]) {
				dd->dl_stamps[i] = 1;
			}
		}

		if (dd->dl_stamps[i] < le->le_time)
			return (FALSE);
	}
	return (TRUE);
}

/*
 * add_fenceposts()
 *
 * This function will put "fenceposts" into the log for each directory we
 * serve. This makes the "lastupdate()" function faster and is essential
 * for directories that have been stable long enough that there are no
 * delta's left.
 */
void
add_fenceposts()
{
	int			i;
	struct directory_item	*dd;

	for (dd = (struct directory_item *)dl->first; dd;
			dd = (struct directory_item *)(dd->dl_item.nxt_item)) {
		for (i = 0; i < MAXSERVER(dd->dl_obj); i++) {
			if (nis_dir_cmp(GETSERVER(dd->dl_obj, i)->name,
				nis_local_host()) == SAME_NAME) {
				if (dd->dl_stamps[i] >
					last_update(dd->dl_item.name)) {
					make_stamp(dd->dl_item.name,
							    dd->dl_stamps[i]);
					break;
				}
			}
		}
	}
	return;
}

/*
 * nis_cptime()
 *
 * This function will ask the indicated replicate for the last
 * update it has seen to the given directory.
 */
u_long
nis_cptime(replica, name)
	nis_server	*replica;
	nis_name	name;
{
	CLIENT		*clnt;
	enum clnt_stat 	status;
	struct timeval	tv;
	u_long		res;

	if (verbose)
		syslog(LOG_INFO, "nis_cptime: contacting '%s'.\n",
								replica->name);
	clnt = nis_make_rpchandle(replica, 0, NIS_PROG, NIS_VERSION, ZMH_DG,
									0, 0);
	/* Only wait 30 seconds */
	tv.tv_sec = 30;
	tv.tv_usec = 0;
	/* If we can't contact it, return the safe answer */
	if (! clnt)
		return (0);

	status = clnt_call(clnt, NIS_CPTIME, xdr_nis_name, (char *) &name,
					    xdr_u_long, (char *) &res, tv);
	if (status != RPC_SUCCESS) {
		syslog(LOG_WARNING,
			"nis_cptime: RPC error srv='%s', dir='%s', err='%s'",
				    replica->name, name, clnt_sperrno(status));
		res = 0;
	}
	clnt_destroy(clnt);
	if (verbose)
		syslog(LOG_INFO, "nis_cptime: returning %d", res);
	return (res);
}

/*
 * apply_update()
 *
 * This function applies a log entry that we've received from the master
 * for a given domain to the log and the database.
 */
static nis_error
apply_update(le)
	log_entry	*le;
{
	nis_error	status;
	char		*msg;

	if (cons) {
		fprintf(cons, "update type %d, name %s.%s\n", le->le_type,
				le->le_object.zo_name, le->le_object.zo_domain);
	}

	switch (le->le_type) {
		case ADD_NAME :
			status = __db_add(le->le_name, &(le->le_object), 0);
			msg = "Failed to add object ";
			break;
		case MOD_NAME_NEW :
			status = __db_add(le->le_name, &(le->le_object), 1);
			msg = "Failed to modify object ";
			break;

		case REM_NAME :
			status = __db_remove(le->le_name, &(le->le_object));
			msg = "Failed to remove object ";
			break;

		/* For old modified objects, just add this to the log */
		case MOD_NAME_OLD :
			status = NIS_SUCCESS;
			break;

		case ADD_IBASE :
			status = __db_addib(le->le_name,
						    le->le_attrs.le_attrs_len,
						    le->le_attrs.le_attrs_val,
							    &(le->le_object));
			msg = "Failed to add entry ";
			break;

		case REM_IBASE :
			status = __db_remib(le->le_name,
						    le->le_attrs.le_attrs_len,
						    le->le_attrs.le_attrs_val);
			msg = "Failed to remove entry ";
			break;
		/* ignore these as they are both NOPs */
		case UPD_STAMP :
		case LOG_NOP :
			status = NIS_SUCCESS;
			break;

		default :
			status = NIS_SYSTEMERROR;
			msg = "Illegal transaction type on ";
			break;
	}
	if (status != NIS_SUCCESS) {
		syslog(LOG_ERR, "apply_update : %s %s NIS+ STATUS : %s", 
			msg, __make_name(le), nis_sperrno(status));
		if (cons)
			fprintf(cons, "apply_update : %s %s\n",
				msg, __make_name(le));
	}

	return (status);
}

extern table_obj tbl_prototype;
/*
 * clear_directory()
 *
 * This function will restores a directory to "virgin" status. This is
 * accomplished by deleteing any databases (tables) that are contained in
 * that directory, then destroying and recreating the database for the
 * directory.
 */
int
clear_directory(name)
	nis_name	name;
{
	nis_fn_result	*fnr;
	char		namebuf[1024], *table;

	fnr = db_firstib(name, 0, NULL, FN_NOMANGLE+FN_NORAGS);
	while (fnr->status == NIS_SUCCESS) {
		sprintf(namebuf, "%s.%s", fnr->obj->zo_name,
					    fnr->obj->zo_domain);
		if (__type_of(fnr->obj) == TABLE_OBJ) {
			table = __table_name(namebuf);
			if (! db_destroy_table(__table_name(namebuf)))
				syslog(LOG_WARNING,
					"Could not destroy table %s.", table);
		}
		__db_remove(namebuf, fnr->obj);
		nis_destroy_object(fnr->obj); 	/* free this */
		XFREE(fnr->cookie.n_bytes);	/* and this  */
		XFREE(fnr);			/* and this */
		fnr = db_firstib(name, 0, NULL, FN_NOMANGLE+FN_NORAGS);
	}
	table = __table_name(name);
	db_destroy_table(table);

	/* Make a clean version. */
	db_create_table(table, &tbl_prototype);
	if (verbose)
		syslog(LOG_INFO, "directory '%s' cleared.", name);
	return (1);
}

static struct {
	int	successes;
	int	errors;
	int	ticks;
	u_long	utime;
} repl_stats;


/*
 * nis_makename()
 *
 * This function prints out a nice name for a objects.
 */
void
nis_makename(obj, tobj, str)
	nis_object	*obj;
	nis_object	*tobj;
	char		*str;
{
	int		i;
	table_col	*tcols;
	entry_col	*ecols;
	int		ncols;

	if (tobj == NULL) {
		sprintf(str, "%s.%s", obj->zo_name, obj->zo_domain);
		return;
	}

	strcpy(str, "[");
	tcols = tobj->TA_data.ta_cols.ta_cols_val;
	ncols = tobj->TA_data.ta_cols.ta_cols_len;
	ecols = obj->EN_data.en_cols.en_cols_val;

	for (i = 0; i < ncols; i++) {
		if (tcols[i].tc_flags & TA_SEARCHABLE) {
			strcat(str, tcols[i].tc_name);
			strcat(str, " = \"");
			strncat(str, ecols[i].ENVAL, ecols[i].ENLEN);
			strcat(str, "\", ");
		}
	}

	str[strlen(str) - 2] = '\0';
	strcat(str, "],");
	strcat(str, obj->zo_name);
	strcat(str, ".");
	if (strlen(obj->zo_domain)) {
		strcat(str, obj->zo_domain);
	}
	return;
}

static NIS_HASH_TABLE repl_objs;

int
update_directory(name, obj, x)
	nis_name	name;
	nis_object	*obj;
	void		*x;
{
	nis_db_result	*dbres;
	nis_error	status;
	nis_object	*tobj;
	char		namebuf[2045];
	int		err, i, na, mc;
	entry_col	*ec;
	table_col	*tc;
	nis_attr	*attr_list;
	ping_item	*pp;

	if (obj->zo_oid.mtime > repl_stats.utime) {
		repl_stats.utime = obj->zo_oid.mtime;
	}

	/*
	 * Note :
	 *	Once entered this if block returns to the caller.
	 */
	if (__type_of(obj) == ENTRY_OBJ) {
		
		pp = (ping_item *)nis_find_item(name, &repl_objs);
		if (! pp) {
			dbres = db_lookup(name);
			repl_stats.ticks += dbres->ticks;
			if (dbres->status == NIS_SUCCESS)
				add_pingitem(dbres->obj, 1, &repl_objs);
			tobj = dbres->obj;
		} else
			tobj = pp->obj;

		if (tobj) {
			if (verbose) {
				nis_makename(obj, tobj, namebuf);
				syslog(LOG_INFO, "update_dir: %s", namebuf);
			}
			/* Build a fully specified name from the entry */
			mc = tobj->TA_data.ta_cols.ta_cols_len;
			tc = tobj->TA_data.ta_cols.ta_cols_val;
			ec = obj->EN_data.en_cols.en_cols_val;
			attr_list = __get_attrs(mc);
			if (attr_list == NULL) {
				syslog(LOG_WARNING,
			"update_directory: out of memory resync aborted.");
				repl_stats.errors++;
				return (1);
			}
			for (i = 0, na = 0; i < mc; i++) {
				if ((tc[i].tc_flags & TA_SEARCHABLE) != 0) {
					attr_list[na].zattr_ndx = tc[i].tc_name;
					attr_list[na].ZAVAL = ec[i].ENVAL;
					attr_list[na].ZALEN = ec[i].ENLEN;
					na++;
				}
			}
			status = __db_addib(name, na, attr_list, obj);
			if (status == NIS_SUCCESS) {
				repl_stats.successes++;
				if ((repl_stats.successes % 1000) == 0)
					syslog(LOG_INFO, 
			       "update_directory : %d objects, still running.",
						repl_stats.successes);
				return (0);
			} else {
				nis_makename(obj, tobj, namebuf);
				syslog(LOG_ERR,
		"replica_update (update_directory) : adding %s returned %s",
						namebuf, nis_sperrno(status));
				repl_stats.errors++;
				return (1);
			}
		}
	}

	/*
	 * At this point it isn't an ENTRY object so we're not adding
	 * it to a table.
	 */
	if (verbose) {
		nis_makename(obj, NULL, namebuf);
		syslog(LOG_INFO, "update_dir: %s", namebuf);
	}
	status = __db_add(name, obj, 0);
	if (status == NIS_SUCCESS) {
		repl_stats.successes++;
		return (0);
	} else {
		/* 
		 * xxx sometimes clear_directory doesn't successfully
		 * clear out tables (bug), this tries again before 
		 * giving up on the table object.
		 */
		if (__type_of(obj) == TABLE_OBJ) {
			err = db_destroy_table(__table_name(name));
			if (err) {
				status = __db_add(name, obj, 0);
				if (status == NIS_SUCCESS) {
					repl_stats.successes++;
					return (0);
				}
			}
		}
		repl_stats.errors++;
		return (1);
	}
}

/*
 * make_stamp()
 *
 * This function adds a "null" entry into the log that indicates either
 * the directory is stable or gone. When a directory is deleted, a tombstone
 * (entry with a timestamp of 0) is written to the log. This prevents prior
 * activity on the log from being confused with current activity. When a
 * directory is resynchronized with a full dump, timestamp information is
 * lost so this is used to mark the directory as being stable up to that point.
 */
void
make_stamp(name, stime)
	nis_name	name;
	u_long		stime;
{
	log_entry	le;
	u_long		xid;

	memset((char *)&le, 0, sizeof (le));
	le.le_princp = nis_local_principal();
	le.le_time = stime;
	le.le_type = UPD_STAMP;
	le.le_name = name;
	__type_of(&(le.le_object)) = NO_OBJ;
	le.le_object.zo_name = "";
	le.le_object.zo_owner = "";
	le.le_object.zo_group = "";
	le.le_object.zo_domain = name;
	xid = begin_transaction(le.le_princp);
	add_update(&le);
	end_transaction(xid);
}

/*
 * replica_update();
 *
 * This function is used by the replicas to keep themselves up to date
 * with the master server. When called, it iteratively removes the names
 * of directories that have changed from it's list.
 */
int
replica_update(upd)
	ping_item	*upd;
{
	nis_name	name;	/* Directory name		*/
	nis_server	*srv;	/* Endpoint for the server	*/
	nis_fn_result	*fnr;
	log_result	*lres;
	log_entry	*le;
	u_long		ttime;
	int		i, xid, nument;
	ping_item	*pp, *nxt;

	if (verbose)
		syslog(LOG_INFO, "replica_update:");

	memset((char *)(&repl_stats), 0, sizeof (repl_stats));

	if (cons)
		fprintf(cons, "replica_update : %s\n", upd->item.name);
	name = upd->item.name;

	if (CHILDPROC) {
		syslog(LOG_INFO,
		"replica_update: Child process attempting update, aborted.");
		return(1);
	}

	/* check to see if we're replicating the root object */
	if (strcmp(name, "root.object") == 0) {
		nis_result	*res;
		nis_object	*obj;

		res = nis_lookup(nis_local_directory(), MASTER_ONLY);
		if (res->status != NIS_SUCCESS) {
			syslog(LOG_WARNING, 
	"replica_update : update failed (%s) : could fetch object from master.",
				name);
			nis_freeresult(res);
			return (0);
		}
		obj = res->objects.objects_val;
		nis_write_obj(nis_data("root.object"), obj);
		writeColdStartFile(&(obj->DI_data));
		__nis_CacheRestart();
		nis_freeresult(res);
		if (! root_server)
			root_server = 1;
		return(1);
	}

	srv = GETSERVER(upd->obj, 0); /* master server for directory */
	if (nis_dir_cmp(srv->name, nis_local_host()) == SAME_NAME) {
		syslog(LOG_WARNING, "bogus ping to ourselves.\n");
		return (1);
	}

	if (verbose)
		syslog(LOG_INFO, "replica_update: updating '%s'", name);

	/*
	 * Make sure the directory exists, if it doesn't then we've
	 * missed a create somewhere or we were just added as a replica
	 * of the directory. In either event we'll create it and mark
	 * as needing a full dump.
	 */
	fnr = db_firstib(name, 0, NULL, FN_NORAGS);
	if ((fnr->status == NIS_NOSUCHTABLE) &&
	    (db_create_table(__table_name(name), &tbl_prototype) == 0)) {
		syslog(LOG_ERR, "replica_update: cannot create table %s.",
								name);
			XFREE(fnr);
			return (0); /* failed, try again later. */
	} else if (fnr->status == NIS_SUCCESS) {
		nis_destroy_object(fnr->obj);
		XFREE(fnr->cookie.n_bytes);
		XFREE(fnr);
	}

	if (cons)
		fprintf(cons, "replica_update: dumping master's log.\n");
	lres = nis_dumplog(srv, name, last_update(name));
	if ((lres->lr_status != NIS_SUCCESS) && cons)
		fprintf(cons, "replica_update: error result was %s\n",
			nis_sperrno(lres->lr_status));
	if (lres->lr_status == NIS_SYSTEMERROR) {
		syslog(LOG_WARNING,
	"replica_update: Couldn't contact '%s' serving '%s' for an update.",
						srv->name, name);
		return (1);
	}

	if (lres->lr_status == NIS_DUMPLATER) {
		syslog(LOG_INFO,
		    "replica_update: master server is busy, will try later.");
		return (1);
	}

	if (lres->lr_status == NIS_SUCCESS) {
		if (verbose)
			syslog(LOG_INFO,
				"replica_update: %d updates from '%s'",
				lres->lr_entries.lr_entries_len, srv->name);
		if (cons)
			fprintf(cons,
				"replica_update: %d updates from '%s'\n",
				lres->lr_entries.lr_entries_len, srv->name);
		nument = lres->lr_entries.lr_entries_len;
		le = lres->lr_entries.lr_entries_val;
		xid = begin_transaction(nis_local_principal());
		for (i = 0; i < nument; i++) {
			if (cons)
				fprintf(cons,
					"apply update #%d\n", i+1);
			if (add_update(&(le[i])) == 0) {
				repl_stats.errors++;
				break;
			}
			if (cons)
				fprintf(cons, "added update to log.\n");
			if (apply_update(&(le[i])) != NIS_SUCCESS) {
				if (cons)
					fprintf(cons,
						"Failed to apply update.\n");
				syslog(LOG_ERR,
			    "replica_update: Unable to apply update.");
				repl_stats.errors++;
				break;
			} else {
				if (cons)
					fprintf(cons, "applied update.\n");
				repl_stats.successes++;
			}
		}
		if (repl_stats.errors == 0) {
			if (cons)
				fprintf(cons, "Successfully updated.\n");
			end_transaction(xid);
			ttime = last_update(name);
			if (! ttime)
				syslog(LOG_INFO,
		"replica_update: WARNING: last_update(%s) returned 0!", name);
			make_stamp(name, ttime);
			return (1);
		} else {
			if (cons)
				fprintf(cons, "Aborted the update.\n");
			abort_transaction(xid);
			return (0);
		}
	}

	if (lres->lr_status != NIS_RESYNC) {
		syslog(LOG_WARNING,
	"replica_update: nis_dumplog failed: srv='%s', dir='%s', err='%s'",
				    srv->name, name,
					    nis_sperrno(lres->lr_status));
		if (cons)
			fprintf(cons,
	"replica_update: nis_dumplog failed: srv='%s', dir='%s', err='%s'",
				    srv->name, name,
					    nis_sperrno(lres->lr_status));
		return (0);
	}

	/*
	 * Our log and the masters are sufficently out of date that we
	 * need to completely resync.
	 */
	if (verbose) {
		if (cons)
			fprintf(cons, "replica_update: Full dump required.\n");
		syslog(LOG_INFO, "replica_update: Full dump required.");
	}

	/* Do a full dump */
	syslog(LOG_INFO, "replica_update : Full dump of %s", name);
	clear_directory(name);
	/*
	 * Note we *don't* transact this because if we fail we'll simply
	 * restart from the beginning.
	 */
	memset((char *)&repl_objs, 0, sizeof(NIS_HASH_TABLE));
	__nis_destroy_callback();
	lres = nis_dump(srv, name, update_directory);
	syslog(LOG_INFO, "replica_update : nis_dump result %s",
					nis_sperrno(lres->lr_status));
	syslog(LOG_INFO, "replica_update : %d updates, %d errors.",
				repl_stats.successes, repl_stats.errors);
	/*
	 * Free up the cache of table objects
	 */
	for (pp = (ping_item *)(repl_objs.first); pp; pp = nxt) {
		nxt = (ping_item *)(pp->item.nxt_item);
		(void) nis_remove_item(pp->item.name, &repl_objs);
		XFREE(pp->item.name);
		nis_destroy_object(pp->obj);
		XFREE(pp);
	}

	if (lres->lr_status == NIS_DUMPLATER) {
		syslog(LOG_INFO, 
	"replica_update: master server busy, resheduling the resync.");
		ttime = 0;
		make_stamp(name, ttime);
		return (1);
	}

	if (lres->lr_status != NIS_CBRESULTS) {
		syslog(LOG_WARNING,
	"replica_update: nis_dump failed: srv='%s', dir='%s', err='%s'",
			    srv->name, name, nis_sperrno(lres->lr_status));
		ttime = 0;
	} else if (repl_stats.errors)  {
		syslog(LOG_WARNING,
		"replica_update: errors during resync : srv='%s', dir='%s'",
				    srv->name, name);
		ttime = 0;
	} else {
		/*
		 * Mark the now resync'd directory as stable
		 * This is done by comparing the latest timestamp of
		 * all the objects we've seen with the latest timestamp
		 * from the master. This is required because the master
		 * stamps "remove" operations but they won't show up
		 * on a full resync.
		 */
		if (lres->lr_entries.lr_entries_len) {
			ttime = lres->lr_entries.lr_entries_val[0].le_time;
		} else {
			syslog(LOG_INFO,
  "replica_update: downrev version of NIS+ service serving dir %s as master.",
				name);
			ttime = nis_cptime(srv, name);
			ttime = (ttime < repl_stats.utime) ? repl_stats.utime : ttime;
		}
		if (cons)
			fprintf(cons,
				"Latest update was '%s'\n",
					ctime((time_t *)&repl_stats.utime));
		if (verbose)
			syslog(LOG_INFO,
				"replica_update : directory %s updated", name);
	}
	make_stamp(name, ttime);
	return (ttime != 0);
}

/*
 * ping_replicas()
 *
 * This function will send a "ping" to the replicas for a given directory
 * indicating that they should be ready to get updates to the database.
 *
 * XXX it should create a thread, instead it forks.
 *
 * Once the fork is successful the operation is presumed to complete.
 *
 */
int
ping_replicas(pung)
	ping_item	*pung;
{
	pid_t	pid;
	nis_object	*robj; /* root object */

	pid = fork();
	if (pid == -1)
		return (0);
	else if (pid)
		return (1);

	if (verbose)
		syslog(LOG_INFO, "ping_replicas: Pinging %s", pung->item.name);

	if (strcmp(pung->item.name, "root.object") == 0) {
		robj = nis_read_obj(nis_data("root.object"));
		nis_ping(pung->item.name, pung->mtime, robj);
	} else
		nis_ping(pung->item.name, pung->mtime, pung->obj);
	
	if (verbose)
		syslog(LOG_INFO, "ping_replicas: done.");
	exit(0); /* child simply exits */
}

/*
 * Recursion Safe versions of the lookup internals.
 *
 * These functions are the internal functions that are used by the
 * lookup and list functions in the library. When the server is linked
 * against libnsl, these functions replace those in the library and make
 * it safe for use to call nis_lookup() or nis_list().
 */

/*
 * nis_local_lookup()
 *
 * Lookup the requested information by calling the services listsvc or
 * lookup_svc entry points.
 */
nis_result *
nis_local_lookup(req, list_op, res, flags, slist)
	ib_request	*req;
	int		list_op;
	nis_result	*res;
	u_long		flags;
	directory_obj	*slist;
{
	ns_request	nsr;
	nis_result	*local_res;
	int		i;

	if (verbose)
		syslog(LOG_INFO, "nis_local_lookup: making local call.\n");
	/*
	 * Depending on name or list_op either
	 * list it or look it up in the namespace.
	 */
	if ((req->ibr_srch.ibr_srch_len > 0) || (list_op)) {
		if (verbose)
			syslog(LOG_INFO, "local LIST\n");
		local_res = nis_iblist_svc(req, NULL);
	} else {
		if (verbose)
			syslog(LOG_INFO, "local LOOKUP\n");
		nsr.ns_name = req->ibr_name;
		nsr.ns_object.ns_object_len = 0;
		nsr.ns_object.ns_object_val = NULL;
		local_res = nis_lookup_svc(&nsr, NULL);
	}

	/*
	 * Now duplicate the result for the client so that the
	 * client can call nis_freeresutl() with impunity.
	 */
	*res = *local_res;
	if (res->objects.objects_len) {
		res->objects.objects_val = (nis_object *)
		    calloc (res->objects.objects_len,
				sizeof (nis_object));
		for (i = 0; i < res->objects.objects_len; i++)
			(void) nis_clone_object(
				local_res->objects.objects_val+i,
				res->objects.objects_val+i);
	}
	if (res->cookie.n_len) {
		res->cookie.n_bytes = (char *)
				malloc(res->cookie.n_len);
		memcpy(res->cookie.n_bytes, local_res->cookie.n_bytes,
					    local_res->cookie.n_len);
	}
	return (res);
}

nis_result *
nis_remote_lookup(req, list_op, res, flags, slist)
	ib_request	*req;
	int		list_op;
	nis_result	*res;
	directory_obj	*slist;
	u_long          *flags;
{
	ns_request	nsr;
	CLIENT		*cur_server;
	enum clnt_stat	stat;
	struct timeval	tv;

	if (verbose)
		syslog(LOG_INFO, "nis_remote_lookup.\n");
	/* 
	 * select a server, from the list that serve dir
	 * note: No way to get authenication error back from
	 * this function call.
	 */
	cur_server = __nis_get_server(slist, *flags);

	if (! cur_server) {
		/* may in fact be an auth error */
		res->status = NIS_NAMEUNREACHABLE;
		return (res);
	}

	/*
	 * Depending on name or list_op either list it or 
	 * look it up in the namespace.
	 */
	memset((char *)res, 0, sizeof (nis_result));
	tv.tv_sec = 30;
	tv.tv_usec = 0;
	if (list_op) {
		stat = clnt_call(cur_server, NIS_IBLIST,
					xdr_ib_request, (char *) req,
					xdr_nis_result, (char *) res, tv);
	} else {
		memset((char *)&nsr, 0, sizeof (nsr));
		nsr.ns_name = req->ibr_name;
		stat = clnt_call(cur_server, NIS_LOOKUP,
					xdr_ns_request, (char *) &nsr,
					xdr_nis_result, (char *) res, tv);
	}
	/*
	 * If the RPC failed coerce the status into an NIS_RPCERROR
	 * and try the next server in the list. 
	 * If there are no more servers, above code will return a
	 * NIS_NAMEUNREACHABLE error when __nis_get_server() returns
	 * NULL.
	 */
	if (stat == RPC_AUTHERROR) {
		res->status = NIS_SRVAUTH;
	} else if (stat != RPC_SUCCESS) {
		res->status = NIS_RPCERROR;
		/* if we had problems using DG, try VC */
		if( stat == RPC_TIMEDOUT && ((*flags)&USE_DGRAM) != 0)
			(*flags) &= ~(USE_DGRAM);
	}
	if ((res->status == NIS_RPCERROR) || (res->status == NIS_NOT_ME)) {
			/*
			 * NOT_ME means the replica hasn't had a chance
			 * to create a directory yet. So ignore it as
			 * though it didn't answer.
			 */
			__nis_bad_server(cur_server);
	}
	return (res);
}

/*
 * we_server()
 *
 * return TRUE if an RPC call to this directory might call us
 * back.
 */
int
we_serve(srv, flags)
	directory_obj	*srv;
	u_long		flags;
{
	nis_server	*servers;
	int		ns, i;
	
	if (flags & MASTER_ONLY)
		ns = 1;
	else
		ns = srv->do_servers.do_servers_len;
	servers = srv->do_servers.do_servers_val;
	/*
	 * XXX NB: if the server name doesn't match but the
	 * address does, then we'll miss this check and recurse
	 * anyway. Sigh.
	 */
	for (i = 0; i < ns; i++) 
		if (nis_dir_cmp(servers[i].name, nis_local_host()) 
				== SAME_NAME)
			return (1);
	return (0);
}

/*
 * nis_core_lookup()
 *
 * The bones of the lookup and list function, this function binds to, then
 * calls the appropriate NIS+ server for the given name. If the HARD_LOOKUP
 * flag is set it blocks until it gets an answer, otherwise it just returns
 * whatever it gets.
 *
 * NB: This function now follows links if flags is set up correctly. THis
 * localized this policy to this function and eliminated about 4 
 * implementations of the same code in other modules.
 */
nis_result *
__nis_core_lookup(req, flags, list_op, cbdata, cback)
	ib_request	*req;		/* name parameters		*/
	u_long		flags;		/* user flags			*/
	int		list_op;	/* list semantics 		*/
	void		*cbdata;	/* Callback data		*/
	int		(*cback)();	/* Callback (for list calls) 	*/
{
	nis_result	*res;		/* the result we return */
	ns_request 	nsr;		/* for lookup calls	*/
	directory_obj	slist;		/* to hold binding info	*/
	enum clnt_stat	stat;		/* rpc lib status	*/
	CLIENT		*cur_server;	/* server handle	*/
	struct timeval	tv;		/* timeout		*/
	int		error, linknum,	/* state vars		*/
			binding_policy;	/* true for name_first binding */
	char		curname[NIS_MAXNAMELEN]; /* name used	*/
	ib_request	local_req;	/* local version of request */
	nis_object	link_obj;	/* used when following links */
	unsigned long	aticks = 0,	/* profiling variables	*/
			cticks = 0,
			dticks = 0,
			zticks = 0;

	if (verbose)
		syslog(LOG_INFO, "__nis_core_lookup: (safe) called on %s",
							req->ibr_name);
	res = (nis_result *)calloc(1, sizeof (nis_result));
	if (! res)
		return (NULL);	/* Crash and burn */

	/* set up timeout, used by clnt_call below */
	tv.tv_sec = 30;
	tv.tv_usec = 0;

	/*
	 * AS THE SERVICE, we don't support callbacks
	 */
	if (cbdata || cback) {
		res->status = NIS_NOCALLBACK;
		return (res);
	}

	/* 
	 * start out using the request as passed to us, we clone it
	 * to prevent damage to the user's version. Then we use a local
	 * name buffer that we can update when we're following links.
	 */
	strcpy(curname, req->ibr_name);
	local_req = *req;
	local_req.ibr_name = &(curname[0]);
	binding_policy = 0; /* never do lists on directories */

	memset((char *)&link_obj, 0, sizeof (nis_object));

	/*
	 * NOTE : Binding bug : due to the implementation of the
	 *	NIS+ service, when you want to list a directory you
	 *	need to bind not to a server that serves the directory
	 *	object, but to a server that serves the directory itself.
	 *	This will often be different machines.
	 *
	 *	However, we can mitigate the impact of always trying to
	 *	bind to the table if we're searching a table by checking
	 *	for search criteria. (listing directories can't have a
	 *	search criteria). So if we're a list, and we don't have
	 *	a search criteria, bind to the "name" passed first. Otherwise
	 *	attempt to bind to domain_of(name) first.
	 *
	 *	NIS_S_SUCCESS means the cache knew about the directory but
	 *	the directory object has expired.
	 */
	linknum = 0;
	while (1) {
		/* get a directory obj describing the desired dir */
		res = __nis_make_binding(&res, curname, &slist, binding_policy);

		/*
		 * special handling for root replicas.
		 *
		 * If the following conditions are met :
		 * 1) the directory we're going to query == our domain name
		 * 2) we allegedly serve it.
		 * 3) we don't have the "root_server" flag set
		 * Then we are a root_replica and we need to shunt this
		 * request to the master root server who will read the
		 * root.object and return it to us.
		 */
		if ((nis_dir_cmp(slist.do_name, nis_local_directory())
							== SAME_NAME) &&
				! root_server && we_serve(&slist, flags)) {
			flags |= MASTER_ONLY;
			if (we_serve(&slist, flags)) {
				res->status = NIS_FAIL;
				return (res);
			}
		}

		/* if no such binding, return error we received */
		if ((res->status != NIS_SUCCESS) && 
		    (res->status != NIS_S_SUCCESS)) {
			/* check to see if we were following a link */
			if (__type_of(&link_obj) == LINK_OBJ) {
				res->objects.objects_val = 
					    nis_clone_object(&link_obj, NULL);
				if (! res->objects.objects_val) {
					res->status = NIS_NOMEMORY;
					return (res);
				}
				res->objects.objects_len = 1;
				res->status = NIS_LINKNAMEERROR;
				/* free our copy */
				xdr_free(xdr_nis_object, (char *) &link_obj);
			}
			/* xxx free slist? */
			return (res);
		}

		aticks += res->aticks;

		/*
		 * As a server, we may serve the indicated directory, if we
		 * do then we *DON'T* do an RPC, rather we just call our
		 * selves. Note this *can* recurse.
		 */
		if (we_serve(&slist, flags)) {
			nis_local_lookup(&local_req, list_op, res, flags, 
									&slist);
		} else {
			nis_remote_lookup(&local_req, list_op, res, &flags, 
									&slist);
		}
		/* free old binding information */
		xdr_free(xdr_directory_obj, (char *) &slist);

		/* 
		 * note even if link_obj was never used this works because
		 * the xdr_free becomes a no-op. If we were following links
		 * then this cleans up the last object we followed and possibly
		 * invalidates the search attribute pointers in local_req
		 */
		xdr_free(xdr_nis_object, (char *) &link_obj);
		memset((char *) &link_obj, 0, sizeof (nis_object));

		/* note the statistics from the result */
		zticks += res->zticks;
		dticks += res->dticks;
		cticks += res->cticks;
		aticks += res->aticks;

		/* be prepared to return the totals in res */
		res->zticks = zticks;
		res->dticks = dticks;
		res->cticks = cticks;
		res->aticks = aticks;

		/*
		 * now process the result of the call to the service.
		 * We either return to the caller from this switch
		 * statement or go around again.
		 */
		switch (res->status) {
		case NIS_NAMEUNREACHABLE :
			if (flags & HARD_LOOKUP)
				continue;
		case NIS_RPCERROR :
		case NIS_NOT_ME :
			/*
			 * NOT_ME means the replica hasn't had a chance
			 * to create a directory yet. So ignore it as
			 * though it didn't answer.
			 */
			break;
		case NIS_CBRESULTS :
			/*
			 * Callback calling, start the callback service
			 * running and collect results.
			 */
			error = __nis_run_callback(&(NIS_RES_COOKIE(res)),
				    NIS_CALLBACK, 0, cur_server);
			if (error < 0)
				res->status = -error;
			return (res);
		case NIS_SUCCESS :
			/*
			 * We actually found something, if it is a link
			 * and we are "following" links, then we set that
			 * up. Otherwise we can just return it.
			 */
			if ((flags & FOLLOW_LINKS) == 0)
				return (res);
			linknum++;
			if (linknum > NIS_MAXLINKS) {
				res->status = NIS_LINKNAMEERROR;
				return(res);
			}

			if (__type_of(res->objects.objects_val) != LINK_OBJ)
				return (res);

			/* clone the link, freed after the clnt_call */
			(void) nis_clone_object(res->objects.objects_val, 
								&link_obj);
			
			strcpy(curname, link_obj.LI_data.li_name);
			/* check to see if it points at entries */
			if (link_obj.LI_data.li_attrs.li_attrs_len) {
				/* can only happen once */
				local_req.ibr_srch.ibr_srch_len =
					link_obj.LI_data.li_attrs.li_attrs_len;
				local_req.ibr_srch.ibr_srch_val =
					link_obj.LI_data.li_attrs.li_attrs_val;
				list_op = TRUE;
				/* must be a table w/ searchable columns */
				binding_policy = 0;
			}

			/* free result but keep the pointer */
			xdr_free(xdr_nis_result, (char *) res);
			memset((char *) res, 0, sizeof (nis_result));
			break;
		case NIS_PARTIAL :
			/*
			 * This is what the list call will return when
			 * it hits a link so check for that. note tables
			 * don't care about search criteria in the link
			 * (its an error) so the link object cloning isn't
			 * needed.
			 */
			if ((flags & FOLLOW_LINKS) == 0)
				return (res);
			linknum++;
			if (linknum > NIS_MAXLINKS) {
				res->status = NIS_LINKNAMEERROR;
				return(res);
			}

			if (__type_of(res->objects.objects_val) != LINK_OBJ)
				return (res);

			if (
	    res->objects.objects_val[0].LI_data.li_attrs.li_attrs_len != 0) {
				res->status = NIS_LINKNAMEERROR;
				return (res);
			}

			strcpy(curname, link_obj.LI_data.li_name);
			/* free result but keep the pointer */
			xdr_free(xdr_nis_result, (char *) res);
			memset((char *) res, 0, sizeof (nis_result));
			break;

		default:
			/* All other cases, return the result */
			return (res);
		} /* switch res->status */
	} /* the "forever" loop */
}

fd_result *
dup_fdres(o, n)
	fd_result	*o;	/* The result to duplicate 	*/
	fd_result	*n;	/* Where to put the data	*/
{

	if (verbose)
		syslog(LOG_INFO, "dup_fdres: cloning the FD result.");
	*n = *o;

	if (o->source)
		n->source = strdup(o->source);

	if (o->dir_data.dir_data_val) {
		n->dir_data.dir_data_val = (char *)
					    malloc(o->dir_data.dir_data_len);
		if (! n->dir_data.dir_data_val) {
			syslog(LOG_ERR, "dup_fdres: Out of memory!");
			return (NULL);
		}
		memcpy(n->dir_data.dir_data_val, o->dir_data.dir_data_val,
						o->dir_data.dir_data_len);
	}
	if (o->signature.signature_val) {
		n->signature.signature_val = (char *)
					    malloc(o->signature.signature_len);
		if (! n->signature.signature_val) {
			syslog(LOG_ERR, "dup_fdres: Out of memory!");
			if (n->dir_data.dir_data_val)
				free(n->dir_data.dir_data_val);
			return (NULL);
		}
		memcpy(n->signature.signature_val, o->signature.signature_val,
						o->signature.signature_len);
	}
	return (n);
}


/*
 * nis_finddirectory()
 *
 * This function will ask one of the servers of the given directory
 * where some unknown directory "name" is. This function is called
 * from within the __nis_CacheBind() code so is generally not needed by
 * the client. If the directory cannot be found it returns NULL.
 */

fd_result *
nis_finddirectory(slist, name)
	directory_obj		*slist;
	nis_name		name;
{
	fd_result	*res;
	fd_result	*svc_res;
	fd_args		argp;
	int		i, ns;
	enum clnt_stat	stat;
	CLIENT		*clnt;
	nis_server	*srv;
	nis_server	*srvlist;
	struct timeval	tv;
	enum name_pos	p;
	h_mask		tried;		/* list of machines tried */
	h_mask		favored;	/* list of machines favored */


	if (verbose)
		syslog(LOG_INFO, "nis_finddirectory (safe) : called.");
	memset((char *)&argp, 0, sizeof (argp));
	res = (fd_result *) XCALLOC(1, sizeof (fd_result));
	add_cleanup((void (*)())XFREE, (char *) res, "fd_result (safe) result");
	argp.dir_name = name;
	argp.requester = nis_local_host();
	p = nis_dir_cmp(name, nis_local_directory());

	ns = slist->do_servers.do_servers_len;
	/*
	 * special case the root replica servers.
	 */
	if (we_serve(slist, 0) && (p != LOWER_NAME) && ! root_server)
		ns = 1; /* effectively "master only" */

	srvlist = slist->do_servers.do_servers_val;

	/* If this server is on the list, just call the svc routine */
	for (i = 0; i < ns; i++) {
		if (nis_dir_cmp(srvlist[i].name, argp.requester) ==
		    SAME_NAME) {
			svc_res = nis_finddirectory_svc(&argp, NULL);
			/*
			 * Note, we "clone" the find directory result because
			 * the cache client code will free it.
			 */
			if (svc_res && dup_fdres(svc_res, res))
				return (res);
			return (NULL);
		}
	}

	if (verbose)
		syslog(LOG_INFO, "nis_finddirectory (safe) : using rpc.");
	/* Make an RPC call to locate the directory. */
	h_mask_clear(tried);
	h_mask_clear(favored);
	for (i = 0; i < ns; i++) {	/* do atmost ns times */
		srv = __nis_select_replica(srvlist, ns, favored, tried);
		if (srv == NULL) /* couldn't find one */
			break;

		tv.tv_sec = 10;
		tv.tv_usec = 0;
		clnt = nis_make_rpchandle(srv, 0, NIS_PROG, NIS_VERSION,
		    ZMH_DG, 2048, 2048);
		if (clnt) {
			stat = clnt_call(clnt, NIS_FINDDIRECTORY,
					    xdr_fd_args, (char *) &argp,
					    xdr_fd_result, (char *) res, tv);
			auth_destroy(clnt->cl_auth);
			clnt_destroy(clnt);
			if (stat == RPC_SUCCESS)
				return (res);
		}
	}
	res->status = NIS_NAMEUNREACHABLE;
	return (res);
}

