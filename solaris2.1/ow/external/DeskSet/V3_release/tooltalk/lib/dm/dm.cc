/*
 *  Tool Talk Database Manager - dm.cc
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *  This file contains the implementation of the _Tt_db_manager member
 *  functions.
 */

#include <dm/dm.h>
#include <util/tt_assert.h>
#include <util/tt_path.h>
#include "util/tt_port.h"     
#include <string.h>
#include <memory.h>
#include <stdio.h>
#include <sys/stat.h>

#if defined(SYSV)
#include <pwd.h>
#endif /* SYSV */

#include <stdlib.h>
#include <osfcn.h>

#if defined(sgi)
extern "C" {
	extern char *realpath(char *, char *);
}
#endif

#if _TT_DBSERVER

#include <util/tt_netdb.h>
#include <sys/socket.h>
#include <memory.h>

extern const char *RPC_PROTO;
const int CRED_EXPIRE = 60;

implement_list_of(_Tt_server)
implement_table_of(_Tt_server)

#else

extern "C" { int iscntl(int, int, int (*) (char *)); }

int 
isamfatalerror(char *msg)
{
	fprintf(stderr,"ERROR: a NetISAM fatal error (%s) has occurred, exiting . . .\n",
	       msg);
	fflush(stdout);
	return 1;
}

#endif /* _TT_DBSERVER */

const int MAXNUMISFDS = 128;	/* max number of fds allowed by NetISAM */
const struct timeval TIMEOUT = { 25, 0 };

#if defined(sun) && defined(SVR4)
const char *MOUNT_TYPE_LOCAL = MNTTYPE_UFS;
#elif defined(sun) && !defined(SVR4)
const char *MOUNT_TYPE_LOCAL = MNTTYPE_42;
#elif defined(sgi)
const char *MOUNT_TYPE_LOCAL = MNTTYPE_EFS;
#endif 
const char *MOUNT_TYPE_NFS = "nfs";

_Tt_db_manager *_tt_dm;

/*
 *  _Tt_buffer class implementation
 */

_Tt_buffer::
_Tt_buffer()
{
	availp = 1;
}

_Tt_buffer::
~_Tt_buffer()
{
}

_Tt_server::
_Tt_server()
{
}

_Tt_server::
_Tt_server(char *h, CLIENT *s)
{
	_host = h;
	_server = s;
}

_Tt_server::
~_Tt_server()
{
}



/*
 *  _Tt_db_manager class implementation
 */

_Tt_db_manager::
_Tt_db_manager()
{
#if !_TT_DBSERVER	
	exports_table = (_Tt_exports_list_ptr *)calloc(_TT_MFS_BUCKETS,
						       sizeof(_Tt_exports_list_ptr));
	for (int i = 0; i < _TT_MFS_BUCKETS; i++) {
		exports_table[i] = new _Tt_exports_list();
	}
#endif !_TT_DBSERVER	
}


_Tt_db_manager::~_Tt_db_manager()
{
#if !_TT_DBSERVER
	for (int i = 0; i < _TT_MFS_BUCKETS; i++) {
		exports_table[i] = (_Tt_exports_list *)0;
	}
	(void)free((char *)exports_table);
#endif !_TT_DBSERVER	
}

_Tt_string
_tt_server_host(_Tt_object_ptr &o)
{
	return(((_Tt_server *)o.c_pointer())->host());
}


_Tt_dm_status _Tt_db_manager::
init()
{
	char *debug_env_var;
	debug_env_var = getenv("TT_DM_DEBUG");
	if (debug_env_var) {
		debug_flag = atoi(debug_env_var);
	} else {
		debug_flag = 0;
	}
	/* initialize the database table */
	dbtables = new _Tt_dbtables();
	if (dbtables.is_null()) {
		return (errcode = DM_INIT_FAILED);
	}

	/* init database descriptors table */
	dbdescs = new _Tt_dbdescs_table();
	if (dbdescs.is_null()) {
		return (errcode = DM_INIT_FAILED);
	}

#if !_TT_DBSERVER
	/* set NetISAM fatal error handler */
	if (iscntl(ALLISFD, ISCNTL_FATAL, isamfatalerror) == -1) {
		fprintf(stderr,"Error: can't set NetISAM fatal error handler\n");
		return (errcode = DM_INIT_FAILED);
	}
#endif /* _TT_DBSERVER */

	/* init dbrefs table */
	dbrefs = new _Tt_dbrefs_table();

	/* init buffers pool */
	buffers = new _Tt_buffer_list();

	/* setup the key descriptor for the no key case */
	no_key_desc = new _Tt_key_desc(DM_KEY_NONE);
	if (no_key_desc.is_null()) {
		return (errcode = DM_INIT_FAILED);
	}
	no_key_desc->setnumparts(0);	/* signify to ISAM there's no key */

	/* setup authentication & access control information for this process */
	auth_flavor = AUTH_NONE;
	user_id = geteuid();
	_tt_gethostname(host_name, MAXHOSTNAMELEN);

	_hostid = _tt_gethostid();

	lookup_redirection();

	/* determine the namespace of this process */
	char *e = getenv((char *) TT_DB_DIR);
	if  (e != NULL) {
		namespace = DM_NS_STANDALONE;
		_dbref = create_dbref(e, "", "");	/* default dbref */
	} else if ((e = getenv((char *) NSE_ENV)) != NULL) {
		namespace = DM_NS_NFS;	/* should be NSE, this is for testing */
	} else {
		namespace = DM_NS_NFS;
		/* path = default tooltalk database directory */
	}

	/* setup and load the mounted file systems info for this process */
	struct stat mtab_stat;
	if (stat(MOUNTED, &mtab_stat) == 0) {
		mtab_last_mtime = mtab_stat.st_mtime;
	}
	mfs_table = new _Tt_mfs_list();
#if _TT_DBSERVER
	/* init server rpc handles table */
	server_table = new _Tt_server_table(_tt_server_host);
#else
	/* init remote hosts' exported file system table */
	for (int i = 0; i < _TT_MFS_BUCKETS; i++) {
		exports_table[i] = new _Tt_exports_list();
	}
#endif /* _TT_DBSERVER */
	return update_mfs_info();
}


_Tt_dbref_ptr & _Tt_db_manager::
create_dbref(_Tt_string &ns, _Tt_string &env, _Tt_string &path)
{
	return dbrefs->insert(ns, env, path);
}


_Tt_dm_status _Tt_db_manager::
create_dbref(_Tt_string &dbrefstr, _Tt_dbref_ptr &dbref)
{
	return dbrefs->insert(dbrefstr, dbref);
}

/*
 *  _Tt_db_manager_docpath_to_dbref - converts a document's path to a database
 *  reference.  A new dbref is created and returned.  If successful, returns
 *  DM_OK.  Otherwise, error_code is set to DM_PATHMAP_FAILED and returned.
 */

_Tt_dm_status _Tt_db_manager::
docpath_to_dbref(_Tt_string doc_path, _Tt_dbref_ptr &dbref)
{
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::docpath_to_dbref - ns = %d, doc_path = %s\n", namespace, (char *) doc_path);
	}
	if (doc_path.len() <= 0) {
		return (errcode = DM_PATHMAP_FAILED);
	}
	switch (namespace) {
	      case DM_NS_NSE:
		/* env_name = get NSE root env of env_name;
		   path = get NSE directory path containing the LS database
		   associated with doc_path */
		return (errcode = DM_PATHMAP_FAILED);
	      case DM_NS_STANDALONE:
		/* standalone-user, LS databases are in default dbref */
		dbref = _dbref;
		break;
	      case DM_NS_NFS:	/* usual case */
		if (nfs_path_to_dbref(doc_path, dbref) != DM_OK) {
			return (errcode = DM_PATHMAP_FAILED);
		}
		break;
	      case DM_NS_REDIRECT:
	      case DM_NS_LAST:
	      default:
		return (errcode = DM_PATHMAP_FAILED);
	}
	return (errcode = DM_OK);
}

/*
 *  Map the directory path of a document into a database reference that points
 *  to the location where LS databases associated with that document reside.
 *  The mapping algorithm is:
 *
 *	1.  Find the mount entry in /etc/mtab whose 'MNT_PT' component is the
 *      longest prefix of the given document's directory path.  The document's
 *      directory path must first be expanded using 'realpath'.  Note: with the
 *	automounter, the longest prefix may not be in the cache at the time of
 *	cache lookup.  In this case a cache updated is performed and the cache
 *	lookup is re-executed.
 *
 *	2.  If the host for the found mount entry is the local host, then the
 *	'MNT_PT' is the mount point right under some partition.  Otherwise,
 *	lookup the remote host's export lists to find the partition/
 *	relative path information.
 *
 *  A dbref is created and returned.  One of the following codes is returned:
 *	DM_OK		-  successful
 *	DM_NO_MFS	-  no mounted file system for path (not found)
 *	DM_UNKNOWN_FS	-  the path is mounted on an unknown (not handled)
 *			   file system (e.g., TFS).
 */

_Tt_dm_status _Tt_db_manager::
nfs_path_to_dbref(_Tt_string path, _Tt_dbref_ptr &dbref)
{
	/* get the real path of given path */
	set_real_path(path);

	/* lookup the mounted file system entry for the real path */
	MNTENT *e = lookup_mfs(1, real_path);
	/* e->MNT_FSNAME = <hostname>:<reldir> */
	if (!e) {
		return (errcode = DM_NO_MFS);
	}
	const char *namespace = 0;
	/* determine the partition (and host if remote) */
	_Tt_string partition_dir;
	char *remote_host = 0;
	_Tt_redirect_ptr rpath;
	if (strcmp(e->MNT_TYPE, MOUNT_TYPE_LOCAL) == 0) {  /* local mount */
		rpath = redirect_table->lookup(host_name);
		if (rpath.is_null()) {
			partition_dir = e->MNT_PT;
#if defined(SVR4)
			if (strstr(e->MNT_OPTS, "ro") != 0) {
#else
			if (hasmntopt(e, "ro")) {
#endif /* SVR4 */
				sprintf(real_path, "/etc/TT_DB%s", (char *)partition_dir);
				partition_dir = real_path;
				if (DM_DEBUG(5)) {
					fprintf(stderr,"_Tt_db_manager::nfs_path_to_dbref - read-only filesystem: %s mount opts: %s\n", e->MNT_FSNAME, e->MNT_OPTS);
				}
			}
		} else {
			remote_host = rpath->host2();
			partition_dir = rpath->path2();
			namespace = namespace_str[DM_NS_REDIRECT];
		}
	} else if (strcmp(e->MNT_TYPE, MOUNT_TYPE_NFS) == 0) { /* remote mount */
		int len = 0;
		while (e->MNT_FSNAME[len] != ':') {
			len++;
		}
		memcpy(rhost, e->MNT_FSNAME, len);
		rhost[len] = '\0';
		if (DM_DEBUG(5)) {
			fprintf(stderr,"_Tt_db_manager::nfs_path_to_dbref - e->MNT_FSNAME = %s, len = %d, rhost = %s\n", e->MNT_FSNAME, len, rhost);
		}
		rpath = redirect_table->lookup(rhost);
		if (rpath.is_null()) {
			char *pd = lookup_export(rhost, e->MNT_FSNAME+len+1);
			partition_dir = pd;
			if (pd) {
				remote_host = rhost;
				xdr_free((xdrproc_t)xdr_wrapstring, (char *)&pd);
			}
#if defined(SVR4)
			if (strstr(e->MNT_OPTS, "ro") != 0) {
#else
			if (hasmntopt(e, "ro")) {
#endif /* SVR4 */
				sprintf(real_path, "/etc/TT_DB%s", (char *)partition_dir);
				partition_dir = real_path;
			}
		} else {
			remote_host = rpath->host2();
			partition_dir = rpath->path2();
			namespace = namespace_str[DM_NS_REDIRECT];
		}
	} else {
		return (errcode = DM_UNKNOWN_FS);
	}

	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::nfs_path_to_dbref - insert rhost = %s, partition_dir = %s\n", rhost, (char *)partition_dir);
	}
	if (partition_dir.len() <= 0) {
		return (errcode = DM_UNKNOWN_FS);
	}
	dbref = create_dbref(namespace, remote_host, partition_dir);
	return (errcode = DM_OK);
}

// XXX We should derive a Tt_path_string class from Tt_string that
//     has path manipulation member functions built in.
void _Tt_db_manager::
set_real_path(_Tt_string path)
{
	if (path[0] != '/') {
		// a relative path, make it absolute
		char wd[MAXPATHLEN];
		if (getcwd(wd,MAXPATHLEN+1) != 0) {
			path = _Tt_string(wd).cat("/").cat(path);
		}
	}

	_Tt_string right, left, dir, base;

	left = path;

	char *p = realpath((char *) path, real_path);
	
	while ((p == 0) && (left.len() > 0)) {
		// realpath failed; drop right components until it
		// works.
		base = left.rsplit('/', dir);

		// Takes care of special case of "/file" where
		// file does not exist.
		if ((dir.len() <= 0) && (left[0]=='/')) {
			dir = "/";
		}
		left = dir;

		if (right.len() > 0) {
			right = base.cat("/").cat(right);
		} else {
			right = base;
		}
		if (DM_DEBUG(6)) {
			fprintf(stderr,"_Tt_db_manager::set_real_path "
				"dropping a component:\n"
				"dir = %s, base = %s\n"
				"left = %s, right = %s \n",
				(char *)dir, (char *)base,
				(char *)left, (char *)right);
		}
		p = realpath((char *)left, real_path);
	}
		

	if (p == 0) {
		// Give up, use original path.
		strcpy(real_path, (char *)path);
	} else if (right.len() > 0) {
		strcat(real_path, "/");
		strcat(real_path, (char *)right);
	}
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::set_real_path done: "
			"path = %s, real_path = %s, p = %s\n",
			(char *)path, real_path, p);
	}

}

/*
 *  resolve_path - resolve a NFS-relative path to an absolute path. For example,
 *  from "/home3/dynamo/tan/text" to "dynamo:/home3/dynamo/tan/text".  Returns
 *  the full absolute path.
 */

_Tt_string _Tt_db_manager::
resolve_path(_Tt_string path)
{
	/* resolve to the full NFS-relative path */
	set_real_path(path);

	int longest_index;
	MNTENT *e = lookup_mfs(1, real_path, &longest_index);
	/* e->MNT_FSNAME = <hostname>:<reldir> */
	if (!e) {
		if (DM_DEBUG(5)) {
			fprintf(stderr,"_Tt_db_manager::resolve_path - mntent not found\n");
		}
		return (char *) 0;
	}
	if (strcmp(e->MNT_TYPE, MOUNT_TYPE_LOCAL) == 0) {  /* local mount */
		sprintf(resolved_path, "%s:%s", host_name, real_path);
	} else if (strcmp(e->MNT_TYPE, MOUNT_TYPE_NFS) == 0) { /* remote mount */
		if (DM_DEBUG(5)) {
			fprintf(stderr,"_Tt_db_manager::resolve_path - e->MNT_FSNAME = %s, longest_index = %d\n", e->MNT_FSNAME, longest_index);
		}
		strcpy(resolved_path, e->MNT_FSNAME); /* remote host:mnt_fs */
		/*
		 * Make sure that a slash separates the FSNAME and
		 * the sub-mountpoint part of the real_path.
		 */
		if (  (resolved_path[strlen(resolved_path)-1] != '/')
		    &&(*(real_path + longest_index + 1) != '/'))
		{
			strcat(resolved_path, "/");
		}
		strcat(resolved_path, real_path + longest_index + 1);
	}
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::resolve_path - result = %s\n",
		       resolved_path);
	}
	return resolved_path;
}

/*
 *  resolve_abspath - resolve an absolute path to a NFS relative path for this local
 *  machine. For example, from "dynamo:/home3/dynamo/tan/text" to
 *  "/home3/dynamo/tan/text".  Returns the relative path.
 */

_Tt_string _Tt_db_manager::
resolve_abspath(_Tt_string abspath)
{
	_Tt_string result;
	_Tt_string relpath;
	_Tt_string pathhost;

	int longest_index;
	if (DM_DEBUG(5)) {
		fprintf(stderr,"\n\n_Tt_db_manager::resolve_abspath - abspath = %s\n",
		       (char *)abspath);
	}
	relpath = abspath.split(':',pathhost);
	if (pathhost=="") {
		return (char *)0;
	}
	if (pathhost==host_name) {	/* local absolute path */
		/* find the mounted directory */
		result = resolve_path(relpath);
		if (result.len() != 0) {	/* mounted directory matched */
			result = result.split(':',pathhost);
			if (pathhost=="") {
				result = default_relpath(abspath);	
			}
		}
		return result;
	}

	MNTENT *e = lookup_mfs(0, abspath, &longest_index);
	/* e->MNT_PT = <reldir> */
	if (!e) {
		if (DM_DEBUG(5)) {
			fprintf(stderr,"_Tt_db_manager::resolve_abspath - mntent not found\n");
		}
		return default_relpath(abspath);
	}
	if ((strcmp(e->MNT_TYPE, MOUNT_TYPE_LOCAL) == 0) ||
	    (strcmp(e->MNT_TYPE, MOUNT_TYPE_NFS) == 0)) {  /* local mount */
		strcpy(resolved_path, e->MNT_PT); /* remote host:mnt_fs */
		/*
		 * If the mountpoint ends in slash, then we don't
		 * need any slash that's at the beginning of the
		 * sub-mountpoint part of the abspath.
		 */
		if (  (resolved_path[strlen(resolved_path)-1] == '/')
		    &&(*(abspath + longest_index + 1) == '/'))
		{
			longest_index++;
		}
		strcat(resolved_path, abspath + longest_index + 1);
	} else {
		return default_relpath(abspath);
	}
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::resolve_abspath - result = %s\n",
		       resolved_path);
	}
	return resolved_path;
}

/*
 * If no mounted file system matches the host:/relpath, try turning it
 * into /net/host/relpath to tickle the automounter.
 */
_Tt_string _Tt_db_manager::
default_relpath(_Tt_string abspath)
{
	_Tt_string relpath;
	_Tt_string pathhost;
	_Tt_string result;

	relpath = abspath.split(':',pathhost);
	if (pathhost=="") {
		return (char *)0;
	}
	result = "/net/";
	result = result.cat(pathhost).cat(relpath);
	return result;
}

/* 
 * Find a mount entry whose mounted directory/file system is the longest
 * match of the given directory/absolute path.  For example, the mount entry
 * "/home3" matches "/home3/dynamo" better than the mount entry "/".  If
 * msfp == 1, then match using directory.  Otherwise, match using absolute
 * path.
 */
MNTENT * _Tt_db_manager::
lookup_mfs(int dirp, const char *dir, int *longest_index)
{
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::lookup_mfs - dir = %s\n", dir);
	}
	struct stat mtab_stat;
	if ((stat(MOUNTED, &mtab_stat) == 0) &&
	    (mtab_stat.st_mtime > mtab_last_mtime)) {
			update_mfs_info();
			mtab_last_mtime = mtab_stat.st_mtime;
#if !_TT_DBSERVER
			flush_exports_cache();
#endif /* _TT_DBSERVER */
	}
	return cache_lookup_mfs(dirp, dir, longest_index);
}

MNTENT * _Tt_db_manager::
cache_lookup_mfs(int dirp, const char *path, int *longest_index) const
{
	MNTENT *longest_match = 0;
	MNTENT *e;
	int maxpath_index = strlen(path) - 1;
	if (DM_DEBUG(6)) {
		fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - path = %s, max_pathindex = %d\n", path, maxpath_index);
	}
	_Tt_mfs_list_cursor l;
	while (maxpath_index >= 0) {
		l.reset(mfs_table);
		while (l.next()) {
			e = l->mntentry();
			if (DM_DEBUG(10)) {
				if (dirp) {
					fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - e->MNT_PT = %s, maxdir_index = %d\n", e->MNT_PT, maxpath_index);
				} else {
					fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - e->MNT_FSNAME = %s, maxpath_index = %d\n", e->MNT_FSNAME, maxpath_index);
				}
			}
			if (dirp == 1) {
				if ((memcmp(e->MNT_PT, path, maxpath_index+1)
				     == 0) && (e->MNT_PT[maxpath_index+1] == '\0')) {
					if (!longest_match ||
					    (strlen(longest_match->MNT_PT) <
					     strlen(e->MNT_PT))) {
						longest_match = e;
						if (longest_index) {
							*longest_index = maxpath_index;
						}
						if (DM_DEBUG(10)) {
							fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - longest_match->MNT_PT = %s, maxpath_index = %d\n", e->MNT_PT, maxpath_index);
						}
					}
				}
			} else {
				if ((memcmp(e->MNT_FSNAME, path, maxpath_index+1)
				     == 0) && (e->MNT_FSNAME[maxpath_index+1] == '\0')) {
					if (!longest_match || (strlen(longest_match->MNT_FSNAME) <
							       strlen(e->MNT_FSNAME))) {
						longest_match = e;
						if (longest_index) {
							*longest_index = maxpath_index;
						}
						if (DM_DEBUG(10)) {
							fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - longest_match->MNT_FSNAME = %s, maxpath_index = %d\n", e->MNT_FSNAME, maxpath_index);
						}
					}
				}
			}
		}
		if (maxpath_index == 0) {   /* tried all matches including "/" */
			break;
		}
		/* discard suffix directory */
		while ((maxpath_index >= 0) && (path[maxpath_index] != '/')) {
			--maxpath_index;
		}
		if (maxpath_index > 0) {
			--maxpath_index;	/* discard the suffix '/' except root */
		}
		if (DM_DEBUG(10)) {
			fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - new maxpath_index = %d\n", maxpath_index);
		}
	}
	if (DM_DEBUG(6) && longest_match) {
		if (dirp) {
			fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - longest match dir = %s\n", longest_match->MNT_PT);
		} else {
			fprintf(stderr,"_Tt_db_manager::cache_lookup_mfs - longest match fsname = %s, longest_index = %d\n", longest_match->MNT_FSNAME, *longest_index);
		}
	}
	return longest_match;
}

/* update the mounted file systems info cache */

_Tt_dm_status _Tt_db_manager::
update_mfs_info()
{
	FILE *mtab = setmntent(MOUNTED, "r");
	if (mtab) {
#if defined(SVR4)
		struct MNTENT e;
		int err = getmntent(mtab, &e);
		while (err == 0) {
			insert_mfs(&e);
			err = getmntent(mtab, &e);
		}
#else
		struct MNTENT *e = getmntent(mtab);
		while (e) {
			insert_mfs(e);
			e = getmntent(mtab);
		}
#endif /* SVR4 */
		endmntent(mtab);
		return DM_OK;
	} else {
		return (errcode = DM_UPDATE_MFS_INFO_FAILED);
	}
}

int _Tt_db_manager::
hash_mfs(const char *s) const
{
	int hash_value = 0;
	while (*s != '\0') {
		hash_value += *s;
		s++;
	}
	return (hash_value %= _TT_MFS_BUCKETS);
}

int _Tt_db_manager::
hash_mfs(const char *s, int max_index) const
{
	int hash_value = 0;
	for (int i = 0; i <= max_index; i++) {
		hash_value += s[i];
	}
	return (hash_value %= _TT_MFS_BUCKETS);
}

void _Tt_db_manager::
insert_mfs(const MNTENT *e)
{
	if (DM_DEBUG(10)) {
		fprintf(stderr,"_Tt_db_manager::insert_mfs - e->MNT_FSNAME = %s, e->MNT_PT = %s\n",
		       e->MNT_FSNAME, e->MNT_PT);
	}
	delete_mfs(e);	/* delete old entry if it existed */
	mfs_table->push(new _Tt_mfs(e));
}

/* delete the specified mount entry if it exists */

void _Tt_db_manager::
delete_mfs(const MNTENT *e)
{
	_Tt_mfs_list_cursor c(mfs_table);
	while (c.next()) {
		if (strcmp(e->MNT_PT, (*c)->mntentry()->MNT_PT) == 0) {
			c.remove();
			return;
		}
	}
}

#if _TT_DBSERVER

/*
 *  Find the remote disk partition that is the longest prefix of the
 *  given path.  If the return value is non-null, the caller has
 *  to free it via xdr_free((xdrproc_t)xdr_wrapstring, <return_val>).
 */

char * _Tt_db_manager::
lookup_export(const char *host, const char *path)
{
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::lookup_export - path = %s\n", path);
	}
	CLIENT *server = 0;
	_Tt_string h = host;
	_Tt_server_ptr s = server_table->lookup(h);
	if (s.is_null()) {
		if (DM_DEBUG(5)) {
			fprintf(stderr,"_Tt_db_manager::lookup_export - clnt_create server . . .\n");
		}
		/* rpc call remote host to get the disk partition */
		server = clnt_create((char *)host, TT_DBSERVER_PROG,
				     TT_DBSERVER_VERS, (char *)RPC_PROTO);
		if (!server) {
			fprintf(stderr,"Error: Tool Talk database server on %s is not running\n", host);
			return 0;
		}
		server_table->insert(new _Tt_server((char *)host, server));
	} else {
		server = s->server();
	}

	char **partition = _tt_mfs_1((char **)&path, server);
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::lookup_export - partition = %s\n",
		       *partition);
	}
	return (partition ? *partition : 0);
}

#else

/*
 *  Find the export path of the given remote host that is the longest prefix of
 *  the given mount directory.  The export path is the point right under some
 *  partition on the remote host. The export paths hash table's buckets are
 *  organized based on the hash value of the remote host name.
 */

char * _Tt_db_manager::
lookup_export(const char *host, const char *MNT_PT)
{
	char *export_path = cache_lookup_export(host, MNT_PT);
	if (!export_path) {	/* first time see remote host */
		cache_exports_info(host);
		export_path = cache_lookup_export(host, MNT_PT);
	}
	return export_path;
}

char * _Tt_db_manager::
cache_lookup_export(const char *host, const char *MNT_PT) const
{
	if (DM_DEBUG(6)) {
		fprintf(stderr,"_Tt_db_manager::cache_lookup_export - host = %s, MNT_PT = %s\n", host, MNT_PT);
	}
	_Tt_exports_list_cursor c(exports_table[hash_exports(host)]);
	while (c.next()) {
		/* there's an export list entry for the remote host */
		if (strcmp(c->host(), host) == 0) {
			int dir_len = strlen(MNT_PT);
			exports *exl = 0;
			while (dir_len > 0) {
				exl = c->exports();
				while (exl &&
				       ((memcmp(exl->ex_name, MNT_PT, dir_len)
					 != 0) ||
					(exl->ex_name[dir_len] != '\0'))) {
					if (DM_DEBUG(6)) {
						fprintf(stderr,"_Tt_db_manager::cache_lookup_export - exl->ex_dir = %s, dir_len = %d\n", exl->ex_name, dir_len);
					}
					exl = exl->ex_next;
				}
				if (exl) {
					if (DM_DEBUG(6)) {
						fprintf(stderr,"_Tt_db_manager::cache_lookup_export - return exl->ex_dir = %s, MNT_PT = %s, dir_len = %d\n", exl->ex_name, MNT_PT, dir_len);
					}
					return exl->ex_name;
				} else {
					/* discard suffix dir */
					while (MNT_PT[dir_len] != '/') {
						ASSERT(dir_len >= 0,
						       "Invalid path");
						--dir_len;
					}
				}
			}
		}
	}
	return 0;
}

/* Update the remote host export lists cache */

void _Tt_db_manager::
cache_exports_info(const char *host)
{
	/* set 'exl_out' to 0 to make XDR do the memory allocation */
	struct exports *exl_out = 0;
	CLIENT *client = clnt_create((char *)host, MOUNTPROG, MOUNTVERS, "tcp");
	if (client) {
		if (clnt_call(client, MOUNTPROC_EXPORT, xdr_void, 0,
			      xdr_exports_list, &exl_out, TIMEOUT)
		    == RPC_SUCCESS) {
			insert_exports(host, exl_out);
		}
		clnt_destroy(client);
	}
}

void _Tt_db_manager::
insert_exports(const char *host, exports *exl)
{
	if (DM_DEBUG(6)) {
		fprintf(stderr,"_Tt_db_manager::insert_exports - exports for host %s\n",
		       host);
		exports *exps = exl;
		while (exps) {
			fprintf(stderr,"  ex_name = %s\n", exps->ex_name);
			exps = exps->ex_next;
		}
	}
	delete_exports(host);	/* delete old entry if it existed */
	exports_table[hash_exports(host)]->push(new _Tt_exports(host, exl));
}

int _Tt_db_manager::
hash_exports(const char *host) const
{
	return hash_mfs(host);
}

void _Tt_db_manager::
delete_exports(const char *host)
{
	_Tt_exports_list_cursor c(exports_table[hash_exports(host)]);
	while (c.next()) {
		if (strcmp(host, (*c)->host()) == 0) {
			c.remove();
			return;
		}
	}
}

void _Tt_db_manager::
flush_exports_cache()
{
	for (int i = 0; i < _TT_MFS_BUCKETS; i++) {
		exports_table[i]->flush();
	}
}

#endif /* _TT_DBSERVER */

uid_t _Tt_db_manager::
uid()
{
	return user_id;
}


/*
 *  Buffers management routines
 *  get_buffer - gets a buffer from the buffer pool.  If no available buffer,
 *  then create one.  Marks the buffer as unavailable.
 *  free_buffer - returns the buffer to the buffer pool.  Marks the buffer
 *  as available.
 */

char * _Tt_db_manager::
get_buffer()
{
	_Tt_buffer_ptr buf;
	_Tt_buffer_list_cursor bc(buffers);
	while (bc.next()) {
		if (bc->availp) {
			buf = *bc;
		}
	}
	if (buf.is_null()) {
		buf = new _Tt_buffer();
		buffers->append(buf);
	}
	buf->availp = 0;
	return buf->_buffer;
}	

void _Tt_db_manager::
free_buffer(const char *buf)
{
	_Tt_buffer_list_cursor bc(buffers);
	while (bc.next()) {
		if (bc->_buffer == buf) {
			bc->availp = 1;
			break;
		}
	}
}

/*
 *  _Tt_db_manager_create_dbdesc - this function takes a database specification
 *  (database reference & table id), creates and returns a pointer to a
 *  descriptor that uniquely identifies the given database.  It also creates
 *  the database.  Error code:
 *	DM_OK  - success
 *	DM_DB_EXISTS - the database is existent and its descriptor is returned
 *		       in dbdesc.
 *	DM_CREATE_FAILED -  failed to create the database.
 */

_Tt_dm_status _Tt_db_manager::
create_dbdesc(_Tt_dbref_ptr dbref, _Tt_dbtable_id table_id,
			      _Tt_db_desc_ptr &dbdesc)
{
	char db_name[64];
	switch (table_id) {
	      case DM_TABLE_OID_PROP:
		strcpy(db_name, "oid_prop");
		break;
	      case DM_TABLE_OID_CONTAINER:
		strcpy(db_name, "oid_container");
		break;
	      case DM_TABLE_OID_ACCESS:
		strcpy(db_name, "oid_access");
		break;
	      case DM_TABLE_DOCOID_PATH:
		strcpy(db_name, "docoid_path");
		break;
	      case DM_TABLE_MSG_QUEUE:
		strcpy(db_name, "msg_queue");
		break;
	      case DM_TABLE_LINK_ENDS:
		strcpy(db_name, "link_ends");
		break;
	      case DM_TABLE_LINK_PROP:
		strcpy(db_name, "link_prop");
		break;
	      case DM_TABLE_LINK_ACCESS:
		strcpy(db_name, "link_access");
		break;
	      case DM_TABLE_LAST:
		ASSERT(0, "Invalid table id");
		break;
	}
	dbdesc = dbdescs->insert(dbref, db_name);
	ASSERT(dbdesc, "NULL dbdesc");
	if (DM_DEBUG(5)) {
		fprintf(stderr,"_Tt_db_manager::create_dbdesc - dbdesc _dbname = %s, ",
		       (char *)dbdesc->_dbname);
		dbdesc->_dbref->print();
	}
	dbdesc->settable(dbtables->lookup(table_id));
	if (dbdesc->create() != DM_OK) {
		return (errcode = dbdesc->error_code());
	}
	return (errcode = DM_OK);
}

void _Tt_db_manager::
delete_dbdesc(_Tt_db_desc *dbdesc)
{
	dbdescs->remove(dbdesc);
}

void _Tt_db_manager::
lookup_redirection()
{
	redirect_table = new _Tt_redirect_table(_tt_redirect_host1);
	/* determine the home directory */
	struct passwd *pw = getpwuid(user_id);
	if (!pw) {
		return;
	}
	char hp[MAXPATHLEN];
	sprintf(hp, "%s/%s", pw->pw_dir, ".tt_host_db");
	if (DM_DEBUG(6)) {
		fprintf(stderr,"_Tt_db_manager::lookup_redirection - hp = %s\n", hp);
	}
	FILE *f = fopen(hp, "r");
	if (!f) {
		fclose(f);
		return;
	}

	/* process redirection entries */
	char h1[MAXHOSTNAMELEN];
	char h2p2[MAXPATHLEN+MAXHOSTNAMELEN+1];
	int result;
	while ((result = fscanf(f, "%s%s", h1, h2p2)) == 2) {
		char *p2 = strchr(h2p2, ':');
		if (!p2) {
			fprintf(stderr,"Error: invalid entry (%s   %s) in ~/.tt_host_db file\n", h1, h2p2);
			fclose(f);
			return;
		}
		*p2 = '\0';
		if (DM_DEBUG(6)) {
			fprintf(stderr,"h1 = %s, h2p2 = %s, p2 = %s\n",
			       h1, h2p2, p2+1);
		}
		redirect_table->insert(new _Tt_redirect(h1, h2p2, p2+1));
	}
	if (result != EOF) {
		fprintf(stderr,"Error: invalid entry (%s   %s) in ~/.tt_host_db file\n",
		       h1, h2p2);
		fclose(f);
		return;
	}
	fclose(f);
}

_Tt_dm_status _tt_dm_init()
{
	_tt_dm = new _Tt_db_manager();
	return _tt_dm->init();
}

void _tt_dm_close()
{
	delete _tt_dm;
}
