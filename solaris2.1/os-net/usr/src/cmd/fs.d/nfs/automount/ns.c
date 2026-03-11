
/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#ident	"@(#)ns.c	1.7	92/07/14 SMI"	/* SVr4.0 1.6	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *	PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *	Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *  (c) 1986,1987,1988.1989  Sun Microsystems, Inc
 *  (c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *	All rights reserved.
 *
 */

#include <stdio.h>
#include <syslog.h>
#include <string.h>
#include <nsswitch.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/mnttab.h>
#include <sys/systeminfo.h>
#include <rpc/types.h>
#include <rpc/auth.h>
#include <rpc/auth_unix.h>
#include <rpc/xdr.h>
#include <sys/tiuser.h>
#include <rpc/clnt.h>
#include <netinet/in.h>

#include <rpcsvc/nfs_prot.h>
#define	NFSCLIENT
typedef nfs_fh fhandle_t;
#include <nfs/mount.h>
#include "automount.h"


#ifdef NISOLD
#include <rpcsvc/ypclnt.h>
#endif NISOLD

#ifdef NISPLUS
#include <rpcsvc/nis.h>
#endif NISPLUS

#define	KEY			0
#define	CONTENTS		1
#define	NAME_SVC_IS_FILES	1
#define	NAME_SVC_IS_NIS		2
#define	NAME_SVC_IS_NISPLUS	3
#define	STR_FILES		"files"
#define	STR_NIS			"nis"
#define	STR_NISPLUS		"nisplus"
#define	NIS_MASTER_MAPNAME	"auto.master"
#define	NISPLUS_MASTER_MAPNAME	"auto_master"
#define	NETMASKS_FILE		"/etc/netmasks"
#define	MASK_SIZE		1024
#define	DEF_ACTION		{1, 0, 0, 0}
#define	R_OK			4
#define	STACKSIZ		30
/* the following macro is for making the values returned
 * from name services switch compatible. Earlier when a
 * name service returned 0 it meant it could not find
 * the requested stuff and a ret val of > 0 implied
 * success. This is opposite of what switch expects
 */

extern int verbose;
nis_result *__nis_list_localcb(nis_name, u_long,
		      int (*)(nis_name, nis_object *, void *), void *);


void macro_expand();
void dirinit();
char *get_line();
int replace_undscr_by_dot();
int unquote();
int getword();
struct mapent *do_mapent();
struct mapent *getmapent_hosts();
struct mapent *getmapent_passwd();
void loadmaster_map();
void loaddirect_map();

static char *nisplus_subdomain = NULL;
static char yp_mydomain[64];

struct cbdata {
	char *ptr1;
	char *ptr2;
};

void
ns_setup()
{
#ifdef NISPLUS
	nisplus_setup();
#endif NISPLUS

#ifdef NISOLD
	(void) sysinfo(SI_SRPC_DOMAIN, yp_mydomain, sizeof (yp_mydomain));
#endif NISOLD
}

get_next_ns(curr_ns, curr_nserr)
	struct __nsw_lookup **curr_ns;
	int curr_nserr;
{
	static struct __nsw_lookup lkp3 =
		{ STR_NISPLUS, DEF_ACTION, NULL, NULL};
	static struct __nsw_lookup lkp2 =
		{ STR_NIS, DEF_ACTION, NULL, &lkp3};
	static struct __nsw_lookup lkp1 =
		{ STR_FILES, DEF_ACTION, NULL, &lkp2};
	static struct __nsw_switchconfig automount_default =
		{ 0, "automount", 3, &lkp1};
	static struct __nsw_switchconfig *conf = NULL;
	enum __nsw_parse_err pserr;
	struct __nsw_lookup *lkp;

	if (!conf) {
		if ((conf = __nsw_getconfig("automount", &pserr)) == NULL)
			conf = &automount_default;
		if (conf->lookups == NULL)
			conf = &automount_default;
	}
	if (*curr_ns == NULL)
		/* first time */
		lkp = conf->lookups;
	else {
		lkp = *curr_ns;
		if (__NSW_ACTION(lkp, curr_nserr) == __NSW_RETURN)
			return (0);
		lkp = lkp->next;
	}

	for (; lkp; lkp = lkp->next) {
		if (strcmp(lkp->service_name, STR_NISPLUS) == 0) {
#ifdef NISPLUS
			*curr_ns = lkp;
			return (NAME_SVC_IS_NISPLUS);
#endif NISPLUS
		} else if (strcmp(lkp->service_name, STR_NIS) == 0) {
#ifdef NISOLD
				*curr_ns = lkp;
				return (NAME_SVC_IS_NIS);
#endif NISOLD
		} else if (strcmp(lkp->service_name, STR_FILES) == 0) {
			*curr_ns = lkp;
			return (NAME_SVC_IS_FILES);
		}
	}
	return (0);
}

void
getmapbyname(map, opts, map_type)
	char *map;
	char *opts;
	int map_type;
{
	if (map_type == 0)
		/* master map */
		(void) loadmaster_map(map, opts);
	else
		/* direct map */
		(void) loaddirect_map(map, map, opts);

}

struct mapent *
getmapent(mapname, mapopts, key, cred)
	char *mapname;
	char *mapopts;
	char *key;
	struct authunix_parms *cred;
{
	struct __nsw_lookup *curr_ns = NULL;
	struct mapent *me = NULL;
	int ns;
	int curr_nserr = __NSW_SUCCESS;
	struct mapent *getmapent_bykey_files();
	struct mapent *getmapent_bykey_nis();
	struct mapent *getmapent_bykey_nisplus();

	if (strcmp(mapname, "-hosts") == 0)
		return (getmapent_hosts(mapname, mapopts, key));
	if (strcmp(mapname, "-passwd") == 0)
		return (getmapent_passwd(mapname, mapopts, key, cred));

	if (*mapname == '/') {
		/* has to be a file, so the only name svc we can use
		 * is files. So we can short circuit and not go thru
		 * the song and dance of picking a name svc and falling
		 * back to the next ....
		 */
		return (getmapent_bykey_files(mapname, mapopts,
						 key, cred, &curr_nserr));
	}
	while (ns = get_next_ns(&curr_ns, curr_nserr)) {
		switch (ns) {
		case NAME_SVC_IS_FILES:
			if ((me = getmapent_bykey_files(mapname, mapopts, key,
						    cred, &curr_nserr)) != NULL)
				return (me);
			break;
#ifdef NISOLD
		case NAME_SVC_IS_NIS:
			if ((me = getmapent_bykey_nis(mapname, mapopts, key,
						      &curr_nserr)) != NULL)
				return (me);
			break;
#endif NISOLD
#ifdef NISPLUS
		case NAME_SVC_IS_NISPLUS:
			if ((me = getmapent_bykey_nisplus(mapname, mapopts, key,
							  &curr_nserr)) != NULL)
				return (me);
			break;
#endif NISPLUS
		default:
			return ((struct mapent *) NULL);
		}
	}
	return ((struct mapent *) NULL);
}

/* does the map exist in any name service ? */
map_exists(map)
char *map;
{
	int ns, nserr = 0;
	struct __nsw_lookup *curr_ns = NULL;

	if (*map == '/') {
		nserr = access(map, R_OK);
		if (nserr == 0)
			return (__NSW_SUCCESS);
	}
	while (ns = get_next_ns(&curr_ns, nserr)) {
		switch (ns) {
		case NAME_SVC_IS_FILES:
			if (*map != '/') {
				char buff[MAXFILENAMELEN];
				strcpy(buff, "/etc/");
				strcat(buff, map);
				nserr = access(buff, R_OK);
			} else
				nserr = access(map, R_OK);
			if (nserr  == 0)
				return (__NSW_SUCCESS);
			else
				nserr = __NSW_UNAVAIL;
			break;
#ifdef NISOLD
		case NAME_SVC_IS_NIS:
			if ((nserr = map_exists_yp(map)) == __NSW_SUCCESS)
					return (__NSW_SUCCESS);
			break;
#endif NISOLD
#ifdef NISPLUS
		case NAME_SVC_IS_NISPLUS:
			if ((nserr = map_exists_nisplus(map)) == __NSW_SUCCESS)
				return (__NSW_SUCCESS);
			break;
#endif NISPLUS

		default:
			return (__NSW_UNAVAIL);
		}
	}
	return (__NSW_UNAVAIL);
}

getnetmask_byaddr(netname, mask)
	char *netname;
	char **mask;
{
	FILE *f;
	char line[MASK_SIZE];
	int keylen, outsize, ns, nserr;
	struct __nsw_lookup *curr_ns = NULL;
	char *out, *strtok(), *strdup();

	nserr = __NSW_SUCCESS;
	while (ns = get_next_ns(&curr_ns, nserr)) {
		switch (ns) {
		case NAME_SVC_IS_FILES:
			f = fopen(NETMASKS_FILE, "r");
			if (f != NULL) {
				while (fgets(line, MASK_SIZE -  1, f)) {
					out = strtok(line, " \t\n");
					if (strcmp(out, netname) == 0) {
						out = strtok(NULL, " \t\n");
						*mask = strdup(out);
						fclose(f);
						return (__NSW_SUCCESS);
					}
				}
				nserr = __NSW_NOTFOUND;
				fclose(f);
			} else
				nserr = __NSW_UNAVAIL;
			break;
#ifdef NISOLD
		case NAME_SVC_IS_NIS:
			keylen = strlen(netname);
			if ((nserr = yp_match(yp_mydomain, "netmasks.byaddr",
					      netname, keylen, mask,
					      &outsize)) == __NSW_SUCCESS)
				return (__NSW_SUCCESS);
			nserr = yp_err(nserr);
			break;
#endif NISOLD
#ifdef NISPLUS
		case NAME_SVC_IS_NISPLUS:
			if ((nserr = nisplus_match("netmask", "number",
						   netname,  mask,
						   &outsize)) == __NSW_SUCCESS)
				return (__NSW_SUCCESS);
			break;
#endif NISPLUS
		default:
			return (__NSW_NOTFOUND);
		}
	}
	return (__NSW_NOTFOUND);
}

void
loadmaster_map(mapname, defopts)
	char *mapname;
	char *defopts;
{

	struct __nsw_lookup *curr_ns = NULL;
	int curr_nserr = __NSW_SUCCESS;
	int ns;

	if (*mapname == '/') {
		/* we know it is a file, so we can short circuit
		 */
		loadmaster_file(mapname, defopts);
		return;
	}
	while (ns = get_next_ns(&curr_ns, curr_nserr)) {
		switch (ns) {
		case NAME_SVC_IS_FILES:
			curr_nserr = loadmaster_file(mapname, defopts);
			break;
#ifdef NISOLD
		case NAME_SVC_IS_NIS:
			curr_nserr = loadmaster_yp(mapname, defopts);
			break;
#endif NISOLD
#ifdef NISPLUS
		case NAME_SVC_IS_NISPLUS:
			curr_nserr = loadmaster_nisplus(mapname, defopts);
			break;
#endif NISPLUS
		default:
			return;
		}
		if (curr_nserr == __NSW_SUCCESS)
			return;
	}
	return;
}

void
loaddirect_map(mapname, localmap, defopts)
	char *mapname;
	char *localmap;
	char *defopts;
{

	struct __nsw_lookup *curr_ns = NULL;
	int curr_nserr = __NSW_SUCCESS;
	int ns;

	if (*mapname == '/') {
		/* we know it is a file, so we can short circuit
		 */
		loaddirect_file(mapname, localmap, defopts);
		return;
	}
	while (ns = get_next_ns(&curr_ns, curr_nserr)) {
		switch (ns) {
		case NAME_SVC_IS_FILES:
			curr_nserr = loaddirect_file(mapname, localmap,
						     defopts);
			break;
#ifdef NISOLD
		case NAME_SVC_IS_NIS:
			curr_nserr = loaddirect_yp(mapname, localmap, defopts);
			break;
#endif NISOLD
#ifdef NISPLUS
		case NAME_SVC_IS_NISPLUS:
			curr_nserr = loaddirect_nisplus(mapname,
							localmap, defopts);
			break;
#endif NISPLUS
		default:
			return;
		}
		if (curr_nserr == __NSW_SUCCESS)
			return;
	}
	return;
}

replace_undscr_by_dot(map)
char *map;
{
	int ret_val = 0;

	while (*map) {
		if (*map == '_') {
			ret_val = 1;
			*map = '.';
		}
		map++;
	}
	return (ret_val);
}


#ifdef NISPLUS

nisplus_setup()
{
	char *nisplus_mydomain;
	
	nisplus_mydomain = strdup(nis_local_directory());
	if (nisplus_mydomain != NULL) {
		nisplus_subdomain =
			(char *) malloc(strlen("org_dir.") +
					strlen(nisplus_mydomain) + 1);
		if (nisplus_subdomain == NULL)
			syslog(LOG_ERR,
			       "nisplus_available(): no memory");
		else
			(void) sprintf(nisplus_subdomain, "%s.%s",
				       "org_dir", nisplus_mydomain);
		free(nisplus_mydomain);
	}
}

nisplus_err(err)
	int err;
{
	switch (err) {

	case NIS_SUCCESS:
	case NIS_S_SUCCESS:
		return (__NSW_SUCCESS);

	case NIS_NOTFOUND:
	case NIS_S_NOTFOUND:
		return (__NSW_NOTFOUND);

	case NIS_TRYAGAIN:
		return (__NSW_TRYAGAIN);

	default:
		return (__NSW_UNAVAIL);
	}
}


mastermap_callback(tab, ent, udata)
	/* the first param is not used, but it is reqd
	 * because this function is called by nisplus
	 * library functions
	 */
	char *tab;
	nis_object *ent;
	void *udata;
{
	char *key, *contents, *p, *opts;
	char dir[256], map[256], qbuff[256];
	int  key_len, contents_len;
	register entry_col *ec = ent->EN_data.en_cols.en_cols_val;
	char *defopts = (char *)udata;

	key_len = ec[KEY].ec_value.ec_value_len;
	contents_len = ec[CONTENTS].ec_value.ec_value_len;

	if (key_len >= 256 || contents_len >= 256)
		return (1);
	if (key_len < 2 || contents_len < 2)
		return (1);

	key = ec[KEY].ec_value.ec_value_val;
	contents = ec[CONTENTS].ec_value.ec_value_val;
	if (isspace(*key) || *key == '#')
		return (1);
	(void) strncpy(dir, key, key_len);
	dir[key_len] = '\0';
	macro_expand("", dir, qbuff);
	(void) strncpy(map, contents, contents_len);
	map[contents_len] = '\0';
	macro_expand("", map, qbuff);
	p = map;
	while (*p && !isspace(*p))
		p++;
	opts = defopts;
	if (*p) {
		*p++ = '\0';
		while (*p && isspace(*p))
			p++;
		if (*p == '-')
			opts = p+1;
	}
	dirinit(dir, map, opts, 0);

	return (0);
}

directmap_callback(tab, ent, udata)
	/* the first param is not used, but it is reqd
	 * because this function is called by nisplus
	 * library functions
	 */
	char *tab;
	nis_object *ent;
	void *udata;
{
	char *key;
	char dir[256];
	int  key_len;
	struct cbdata *temp = (struct cbdata *)udata;
	char *opts = temp->ptr1;
	char *localmap = temp->ptr2;
	register entry_col *ec = ent->EN_data.en_cols.en_cols_val;

	key_len = ec[KEY].ec_value.ec_value_len;
	if (key_len >= 100 || key_len < 2)
		return (0);

	key = ec[KEY].ec_value.ec_value_val;
	if (isspace(*key) || *key == '#')
		return (0);
	(void) strncpy(dir, key, key_len);
	dir[key_len] = '\0';

	dirinit(dir, localmap, opts, 1);

	return (0);
}

loadmaster_nisplus(mapname, defopts)
	char *mapname;
	char *defopts;
{
	char indexedname[NIS_MAXNAMELEN];
	nis_result *res = NULL;
	int err;

	if (nisplus_subdomain == NULL)
		return (__NSW_UNAVAIL);
	
	if (mapname[strlen(mapname) - 1] == '.')
		(void) strcpy(indexedname, mapname);
	else
		(void) sprintf(indexedname, "%s.%s",
			       mapname, nisplus_subdomain);

	res = __nis_list_localcb(indexedname, 0L, mastermap_callback, 
			       (void *) defopts);
	if (res == NULL) 
		return (__NSW_UNAVAIL);
	
	if (res->status != NIS_CBRESULTS) {
		if (verbose)
			syslog(LOG_ERR, "Nisplus can't list map, %s: %s",
			       mapname, nis_sperror(res->status,
						    "nis_list failed"));
		err = res->status;
		nis_freeresult(res);
		return (nisplus_err(err));
	}
	nis_freeresult(res);
	return (__NSW_SUCCESS);
}


loaddirect_nisplus(nsmap, localmap, opts)
	char *nsmap;
	char *localmap;
	char *opts;
{
	char indexedname[NIS_MAXNAMELEN];
	struct cbdata direct_cbdata;
	nis_result *res = NULL;
	int err;

	if (nisplus_subdomain == NULL)
		return (__NSW_UNAVAIL);
	
	if (nsmap[strlen(nsmap) - 1] == '.')
		(void) strcpy(indexedname, nsmap);
	else
		(void) sprintf(indexedname, "%s.%s", nsmap, nisplus_subdomain);
	direct_cbdata.ptr1 = opts;
	direct_cbdata.ptr2 = localmap;
	res = __nis_list_localcb(indexedname, 0L, directmap_callback,
		       (void *)&direct_cbdata);
	if (res == NULL)
		return (__NSW_UNAVAIL);

	if (res->status != NIS_CBRESULTS) {
		if (verbose)
			syslog(LOG_ERR, "Nisplus can't list map, %s: %s",
			       nsmap, nis_sperror(res->status, 
						  "nis_list failed"));
		err = res->status;
		nis_freeresult(res);
		return (nisplus_err(err));
	}
	nis_freeresult(res);
	return (__NSW_SUCCESS);
}

nisplus_match(map, colm_name, key, nis_line, nis_len)
	char *map, *colm_name, *key;
	char **nis_line;
	int  *nis_len;
{
	char *ptr;
	nis_result *res = NULL;
	int err;
	entry_col *ent;
	char indexed_name[NIS_MAXNAMELEN];

	if (nisplus_subdomain == NULL)
		return (__NSW_UNAVAIL);
	
	if (*map != '[')
		(void) sprintf(indexed_name, "[%s=%s],%s",
			       colm_name, key, map);
	else
		(void) strcpy(indexed_name, map);

	ptr = (char *) &indexed_name[strlen(indexed_name) - 1];
	if (*ptr != '.')
		(void) sprintf(++ptr, ".%s", nisplus_subdomain);
	res = nis_list(indexed_name, USE_DGRAM, NULL, NULL);
	if (res == NULL)
		return (__NSW_UNAVAIL);

	if (res->status != NIS_SUCCESS) {
		if (verbose && res->status != NIS_NOTFOUND)
			syslog(LOG_ERR, "Nisplus can't list map, %s: %s", map,
			       nis_sperror(res->status, "nis_list failed"));
		err = res->status;
		nis_freeresult(res);
		return (nisplus_err(err));
	}

	ent = res->objects.objects_val->EN_data.en_cols.en_cols_val;
	if (strcmp(ent[KEY].ec_value.ec_value_val, key) != 0) {
		nis_freeresult(res);
		return (__NSW_NOTFOUND);
	}
	*nis_len = ent[CONTENTS].ec_value.ec_value_len +
		ent[KEY].ec_value.ec_value_len;
	*nis_line = (char *)malloc(*nis_len + 2);
	if (*nis_line == NULL) {
		syslog(LOG_ERR, "nisplus_match: malloc failed");
		nis_freeresult(res);
		return (__NSW_UNAVAIL);
	}

	(void) sprintf(*nis_line, "%s", ent[CONTENTS].ec_value.ec_value_val);
	nis_freeresult(res);
	return (__NSW_SUCCESS);
}

struct mapent *
getmapent_bykey_nisplus(map, mapopts, key, nserr)
	char *map;
	char *mapopts;
	char *key;
	int  *nserr;
{
	char *nis_line = NULL;
	struct mapent *me = NULL;
	char linebuf[2048], linebufq[2048];
	char *lp, *lq;
	int nis_len, len;

	if ((*nserr = nisplus_match(map, "key", key, &nis_line, &nis_len))) {
		if (*nserr == __NSW_NOTFOUND) {
			/* Try the default entry "*" */
			if ((*nserr = nisplus_match(map, "key", "*", &nis_line,
						    &nis_len)))
				goto done;
		} else
			goto done;
	}
	/*
	 * at this point we are sure that nisplus_match succeeded
	 * so massage the entry by
	 * 1. ignoring # and beyond
	 * 2. trim the trailing whitespace
	 */
	if (lp = strchr(nis_line, '#'))
		*lp = '\0';
	len = strlen(nis_line);
	if (len == 0)
		goto done;
	lp = &nis_line[len - 1];
	while (lp > nis_line && isspace(*lp))
		*lp-- = '\0';
	if (lp == nis_line)
		goto done;
	(void) strcpy(linebuf, nis_line);
	lp = linebuf;
	lq = linebufq;
	unquote(lp, lq);
	/* now we have the correct line */

	me = do_mapent(lp, lq, map, mapopts, key);
done:
	if (nis_line)
		free((char *) nis_line);
	return (me);
}

			
map_exists_nisplus(map)
char *map;
{
	nis_result *res = NULL;
	char nis_name[NIS_MAXNAMELEN];
	int nserr;
	
	if (nisplus_subdomain == NULL)
		return (__NSW_UNAVAIL);
	
	if (map[strlen(map) - 1] == '.')
		(void) strcpy(nis_name, map);
	else
		(void) sprintf(nis_name, "%s.%s",
			       map, nisplus_subdomain);
	if (*nis_name == '[')
		res = nis_list(nis_name, 0L, NULL, NULL);
	else
		res = nis_lookup(nis_name, 0L);
	if (res == NULL) 
		return (__NSW_UNAVAIL);
	else {
		nserr = nisplus_err(res->status);
		nis_freeresult(res);
		return (nserr);
	}
}	

#endif NISPLUS


#ifdef NISOLD

yp_err(err)
	int err;
{
	switch (err) {
	case 0:
		return (__NSW_SUCCESS);
	case YPERR_KEY:
		return (__NSW_NOTFOUND);
	case YPERR_MAP:
		return (__NSW_UNAVAIL);
	default:
		return (__NSW_UNAVAIL);
	}
}

loadmaster_yp(mapname, defopts)
	char *mapname;
	char *defopts;
{
	int first, err;
	char *key, *nkey, *val;
	int kl, nkl, vl;
	char dir[256], map[256], qbuff[256];
	char *p, *opts, *my_mapname;
	char *strdup();
	int count = 0;


	first = 1;
	key  = NULL; kl  = 0;
	nkey = NULL; nkl = 0;
	val  = NULL; vl  = 0;

	/* need a private copy of mapname, because we may change
	 * the underscores by dots. We however do not want the
	 * orignal to be changed, as we may want to use the
	 * original name in some other name service
	 */
	my_mapname = strdup(mapname);
	if (my_mapname == NULL) {
		syslog(LOG_ERR, "loadmaster_yp: memory alloc failed: %m");
		/* not the name svc's fault but ... */
		return (__NSW_UNAVAIL);
	}
	for (;;) {
		if (first) {
			first = 0;
			err = yp_first(yp_mydomain, my_mapname,
				       &nkey, &nkl, &val, &vl);
			if ((err == YPERR_MAP) &&
			    (replace_undscr_by_dot(my_mapname)))
					err = yp_first(yp_mydomain, my_mapname,
						       &nkey, &nkl, &val, &vl);
		} else {
			err = yp_next(yp_mydomain, my_mapname, key, kl,
				      &nkey, &nkl, &val, &vl);
		}
		if (err) {
			if (err != YPERR_NOMORE && err != YPERR_MAP)
				if (verbose)
					syslog(LOG_ERR, "%s: %s",
					       my_mapname, yperr_string(err));
			break;
		}
		if (key)
			free(key);
		key = nkey;
		kl = nkl;

		if (kl >= 256 || vl >= 256)
			break;
		if (kl < 2 || vl < 1)
			break;
		if (isspace(*key) || *key == '#')
			break;
		(void) strncpy(dir, key, kl);
		dir[kl] = '\0';
		macro_expand("", dir, qbuff);
		(void) strncpy(map, val, vl);
		map[vl] = '\0';
		macro_expand(dir, map, qbuff);
		p = map;
		while (*p && !isspace(*p))
			p++;
		opts = defopts;
		if (*p) {
			*p++ = '\0';
			while (*p && isspace(*p))
				p++;
			if (*p == '-')

		opts = p+1;
		}

		dirinit(dir, map, opts, 0);
		count++;
		free(val);
	}
	if (my_mapname)
		free(my_mapname);

	/* in the context of a master map, if no entry is
	 *  found, it is like NOTFOUND
	 */
	if (count > 0 && err == YPERR_NOMORE)
		return (__NSW_SUCCESS);
	else {
		if (err)
			return (yp_err(err));
		else
			/* this case will happen if map is empty
			 *  or none of the entries is valid
			 */
			return (__NSW_NOTFOUND);
	}
}

loaddirect_yp(ypmap, localmap, opts)
	char *ypmap, *localmap, *opts;
{
	int first, err, count;
	char *key, *nkey, *val, *my_ypmap;
	int kl, nkl, vl;
	char dir[100];
	char *strdup();

	first = 1;
	key  = NULL; kl  = 0;
	nkey = NULL; nkl = 0;
	val  = NULL; vl  = 0;
	count = 0;
	my_ypmap = NULL;

	my_ypmap = strdup(ypmap);
	if (my_ypmap == NULL) {
		syslog(LOG_ERR, "loadmaster_yp: memory alloc failed: %m");
		return (__NSW_UNAVAIL);
	}
	for (;;) {
		if (first) {
			first = 0;
			err = yp_first(yp_mydomain, my_ypmap, &nkey, &nkl,
				       &val, &vl);
			if ((err == YPERR_MAP) &&
			    (replace_undscr_by_dot(my_ypmap)))
				err = yp_first(yp_mydomain, my_ypmap,
					       &nkey, &nkl, &val, &vl);

		} else {
			err = yp_next(yp_mydomain, my_ypmap, key, kl,
				      &nkey, &nkl, &val, &vl);
		}
		if (err) {
			if (err != YPERR_NOMORE && err != YPERR_MAP)
				syslog(LOG_ERR, "%s: %s",
					my_ypmap, yperr_string(err));
			break;
		}
		if (key)
			free(key);
		key = nkey;
		kl = nkl;

		if (kl < 2 || kl >= 100)
			continue;
		if (isspace(*key) || *key == '#')
			continue;
		(void) strncpy(dir, key, kl);
		dir[kl] = '\0';

		dirinit(dir, localmap, opts, 1);
		count++;
		free(val);
	}

	if (my_ypmap)
		free(my_ypmap);

	if (count > 0 && err == YPERR_NOMORE)
			return (__NSW_SUCCESS);
	else
		return (yp_err(err));

}

struct mapent *
getmapent_bykey_nis(map, mapopts, key, nserr)
	char *map;
	char *mapopts;
	char *key;
	int  *nserr;
{
	char *ypline = NULL;
	char *my_map = NULL;
	struct mapent *me = NULL;
	char linebuf[2048], linebufq[2048];
	char *lp, *lq;
	int yplen, len;
	int reason;
	char *strdup();

	reason = yp_match(yp_mydomain, map, key, strlen(key), &ypline, &yplen);
	if (reason == YPERR_MAP) {
		my_map = strdup(map);
		if (my_map == NULL) {
			syslog(LOG_ERR,
			       "getmap_bykey_nis: memory alloc failed: %m");
			*nserr = __NSW_UNAVAIL;
			return ((struct mapent *) NULL);
		}
		if (replace_undscr_by_dot(my_map))
			 reason = yp_match(yp_mydomain, my_map, key,
					   strlen(key), &ypline, &yplen);
	}

	if (reason) {
		if (reason == YPERR_KEY) {
			/* Try the default entry "*"
			 */
			if (my_map == NULL)
				reason = yp_match(yp_mydomain, map, "*", 1,
					       &ypline, &yplen);
			else
				reason = yp_match(yp_mydomain, my_map, "*", 1,
					       &ypline, &yplen);
		} else {
			if (verbose)
				syslog(LOG_ERR, "%s: %s",
				       map, yperr_string(reason));
			reason = 1;
		}
	}
	if (my_map != NULL)
		free(my_map);

	*nserr = yp_err(reason);
	if (reason) {
		me = NULL;
		goto done;
	}

	/*
	 * at this point we are sure that yp_match succeeded
	 * so massage the entry by
	 * 1. ignoring # and beyond
	 * 2. trim the trailing whitespace
	 */
	if (lp = strchr(ypline, '#'))
		*lp = '\0';
	len = strlen(ypline);
	if (len == 0)
		goto done;
	lp = &ypline[len - 1];
	while (lp > ypline && isspace(*lp))
		*lp-- = '\0';
	if (lp == ypline)
		goto done;
	(void) strcpy(linebuf, ypline);
	lp = linebuf;
	lq = linebufq;
	unquote(lp, lq);
	/* now we have the correct line */

	me = do_mapent(lp, lq, map, mapopts, key);
done:
	if (ypline)
		free((char *) ypline);
	return (me);

}

map_exists_yp(map)
	char *map;
{
	int nserr, len;
	char *val, *test_map;
	char *strdup();

	test_map = NULL;
	if ((nserr = yp_match(yp_mydomain, map,
			     "x", 1, &val, &len)) == YPERR_MAP) {
		/* map name not found. If map name contains "_"
		 * flip them to "." and try again.
		 */
		test_map = strdup(map);
		if (test_map == NULL) {
			syslog(LOG_ERR,
			       "map_exists_yp: memory alloc failed: %m");
			return (__NSW_UNAVAIL);
		}
		if (replace_undscr_by_dot(test_map))
			nserr = yp_match(yp_mydomain,
					     test_map, "x", 1, &val, &len);

		free(test_map);
	}
	if (nserr == 0 || nserr == YPERR_KEY)
		return (__NSW_SUCCESS);
	else
		return (__NSW_UNAVAIL);
}

#endif NISOLD


stack_op(op, name)
	int op;
	char *name;
{
	static char *stack[STACKSIZ];
	static char **stkptr = stack;
	char **ptr = NULL;
	char **stk_top = &stack[STACKSIZ - 1];
	
	/* the stackptr points to the next empty slot
	 * for PUSH: put the element and increment stkptr
	 * for POP: decrement stkptr and free
	 */
	switch (op) {
	case INIT:
		for (ptr = stack; ptr != stk_top; ptr++)
			*ptr = (char *) NULL;
		stkptr = stack;
	case ERASE:
		for (ptr = stack; ptr != stk_top; ptr++)
			if (*ptr) {
				if (verbose)
					fprintf(stderr, "ERASE %s\n", *ptr);
				free (*ptr);
				*ptr = (char *) NULL;
			}
		stkptr = stack;
		return (1);
	case PUSH:
		if (stkptr == stk_top)
			return (0);
		for (ptr = stack; ptr != stkptr; ptr++)
			if ( *ptr && (strcmp(*ptr, name) == 0))
				return (0);
		if (verbose)
			fprintf(stderr, "PUSH %s\n", name);
		*stkptr++ = strdup(name);
		return (1);
	case POP:
		if (stkptr != stack)
			stkptr--;
		else
			fprintf(stderr, "FATAL ERROR IN STACK POP\n");

		if (stkptr && *stkptr) {
			if (verbose)
				fprintf(stderr, "POP %s\n", *stkptr);
			free (*stkptr);
			*stkptr = (char *) NULL;
		}
		return (1);
	default:
		return (0);
	}
}


FILE *
file_open(fname)
	char *fname;
{
	FILE *fp;
	char buff[MAXFILENAMELEN];

	if (*fname != '/') {
		/* prepend an "/etc" */
		(void) strcpy(buff, "/etc/");
		(void) strcat(buff, fname);
	}  else
		(void) strcpy(buff, fname);

	if (!stack_op(PUSH, buff))
		return (NULL);

	fp = fopen(buff, "r");
	if ((fp == NULL) && (replace_undscr_by_dot(buff))) {
		/* could not open file and name service is
		 * based on files and filename has an
		 * underscore : then replace underscore '_'
		 * by dot '.' and try to open again
		 */
		(void) stack_op(POP, (char *) NULL);
		if (!stack_op(PUSH, buff))
			return (NULL);
		fp = fopen(buff, "r");
		if (fp == NULL)
			(void) stack_op(POP, (char *) NULL);
	}
	return (fp);
}

loadmaster_file(mastermap, defopts)
	char *mastermap;
	char *defopts;
{
	FILE *fp;
	int done = 0;
	char *line, *dir, *map, *opts;
	char linebuf[1024];
	char lineq[1024];


	if ((fp = file_open(mastermap)) == NULL)
		return (__NSW_UNAVAIL);

	while ((line = get_line(fp, linebuf, sizeof (linebuf))) != NULL) {
		macro_expand("", line, lineq);
		dir = line;
		while (*dir && isspace(*dir)) dir++;
		if (*dir == '\0')
			continue;
		map = dir;
		while (*map && !isspace(*map)) map++;
		if (*map)
			*map++ = '\0';
		if (*dir == '+') {
			opts = map;
			while (*opts && isspace(*opts)) opts++;
			if (*opts != '-')
				opts = defopts;
			else
				opts++;

			dir++;
			(void) loadmaster_map(dir, opts);
		} else {
			while (*map && isspace(*map)) map++;
			if (*map == '\0')
				continue;
			opts = map;
			while (*opts && !isspace(*opts)) opts++;
			if (*opts) {
				*opts++ = '\0';
				while (*opts && isspace(*opts)) opts++;
			}
			if (*opts != '-')
				opts = defopts;
			else
				opts++;

			dirinit(dir, map, opts, 0);
		}
		done++;
	}
	stack_op(POP, (char *) NULL);
	(void) fclose(fp);
	if (done > 0)
		return (__NSW_SUCCESS);
	else
		return (__NSW_NOTFOUND);
}

loaddirect_file(map, local_map, opts)
	char *map, *local_map, *opts;
{
	FILE *fp;
	int done = 0;
	char *line, *p1, *p2;
	char linebuf[1024];

	if ((fp = file_open(map)) == NULL)
		return (__NSW_UNAVAIL);

	while ((line = get_line(fp, linebuf, sizeof (linebuf))) != NULL) {
		p1 = line;
		while (*p1 && isspace(*p1)) p1++;
		if (*p1 == '\0')
			continue;
		p2 = p1;
		while (*p2 && !isspace(*p2)) p2++;
		*p2 = '\0';
		if (*p1 == '+') {
			p1++;
			(void) loaddirect_map(p1, local_map, opts);
		} else {
			dirinit(p1, local_map, opts, 1);
		}
		done++;
	}

	(void) stack_op(POP, (char *) NULL);
	(void) fclose(fp);
	if (done > 0)
		return (__NSW_SUCCESS);
	else
		return (__NSW_NOTFOUND);
}

struct mapent *
getmapent_bykey_files(mapname, mapopts, key, cred, nserr)
	char *mapname;
	char *mapopts;
	char *key;
	struct authunix_parms *cred;
	int  *nserr;
{
	extern int verbose, syntaxok;
	FILE *fp = NULL;
	struct mapent *me = NULL;
	char word[128], wordq[128], obuff[128];
	char *lp, *lq, linebuf[2048], linebufq[2048];
	
	*nserr = __NSW_SUCCESS;
	if ((fp = file_open(mapname)) == NULL) {
		*nserr = __NSW_UNAVAIL;
		return ((struct mapent *) NULL);
	}
	for (;;) {
		lp = get_line(fp, linebuf, sizeof (linebuf));
		if (lp == NULL) {
			(void) stack_op(POP, (char *) NULL);
			(void) fclose(fp);
			*nserr = __NSW_NOTFOUND;
			return ((struct mapent *) NULL);
		}
		if (verbose && syntaxok && isspace(*(u_char *)lp)) {
			syntaxok = 0;
			syslog(LOG_ERR,
			       "leading space in map entry \"%s\" in %s",
			       lp, mapname);
		}
		lq = linebufq;
		unquote(lp, lq);
		getword(word, wordq, &lp, &lq, ' ');
		if (strcmp(word, key) == 0)
			break;
		if (word[0] == '*' && word[1] == '\0')
			break;
		if (word[0] == '+') {
			getword(obuff, wordq, &lp, &lq, ' ');
			if (obuff[0] == '-')
				mapopts = obuff;
			me = getmapent(word+1, mapopts, key, cred);
			if (me != NULL) {
				(void) stack_op(POP, (char *) NULL);
				(void) fclose(fp);
				return (me);
			}
			continue;
		}
		/*
		 * sanity check each map entry key against
		 * the lookup key as the map is searched.
		 */
		if (verbose && syntaxok) { /* sanity check entry */
			if (*key == '/') {
				if (*word != '/') {
					syntaxok = 0;
					syslog(LOG_ERR,
					    "bad key \"%s\" in direct map %s\n",
					       word, mapname);
				}
			} else {
				if (strchr(word, '/')) {
					syntaxok = 0;
					syslog(LOG_ERR,
					  "bad key \"%s\" in indirect map %s\n",
					       word, mapname);
				}
			}
		}
	}
	(void) stack_op(POP, (char *) NULL);
	(void) fclose(fp);

	/* if we fall thru here => we have the entry */
	me = do_mapent(lp, lq, mapname, mapopts, key);
	return (me);
}

