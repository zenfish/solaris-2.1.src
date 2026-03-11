/*
 *  Tool Talk Database Server - dm_server.cc
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *
 * This file contains the db server wrappers for the following NetISAM
 * functions:
 *
 * isaddindex, isbuild, isclose, iscntl, isdelrec, iserase, isopen, isread,
 * isrewrec, isstart, iswrite.
 *
 * Each wrapper is an rpc procedure that calls the actual NetISAM function
 * that it wraps on behalf of the client.
 *
 * The file also contains functions for implementing access control and
 * cacheing isopens.
 */

#include "dm_access_cache.h"
#include <dm/dm_server.h>
#include <dm/dm_enums.h>
#include <dm/dm_mfs.h>
#include <dm/dm.h>
#include <dm/dm_oid_prop_record.h>
#include <util/tt_string.h>
#include <util/tt_path.h>
#include <util/tt_log.h>
#include <memory.h>
#include <string.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>

#if defined(sgi)
extern "C" {
	extern char *realpath(char *, char *);
}
#endif

#if _TT_DBSERVER

extern "C" { int isaddindex(int, struct keydesc*); }
extern "C" { int isbuild(const char*, int, struct keydesc*, int); }
extern "C" { int isclose(int); }
extern "C" { int iscntl(int, int, ...); }
extern "C" { int isdelcurr(int); }
extern "C" { int isdelrec(int, long); }
extern "C" { int iserase(const char*); }
extern "C" { int isfsync(int); }
extern "C" { int isopen(const char*, int); }
extern "C" { int isread(int, char*, int); }
extern "C" { int isrewcurr(int, char*); }
extern "C" { int isrewrec(int, long, char*); }
extern "C" { int isstart(int, struct keydesc*, int, char*, int); }
extern "C" { int iswrite(int, char*); }
extern "C" { int isunlock(int); }

extern int _tt_auth_level;
extern int _tt_uid, _tt_gid, _tt_gidlen, _tt_gidlist[NGROUPS];
extern keydesc _tt_oid_keydesc;
extern _Tt_oid_access_queue_ptr _tt_oa_cache;
extern _Tt_link_access_queue_ptr _tt_la_cache;
extern char _tt_log_file[];
extern _Tt_db_info _tt_db_table[_TT_MAX_ISFD];	/* table of NetISAM db opened */
extern int _tt_refclock;
extern _Tt_mfs_list_ptr _tt_mfs_table;
extern time_t _tt_mtab_last_mtime;
extern int access_checking;
extern void _tt_process_transaction();

// HACK??? Why do some of these have slashes and some not?

const char *_TT_DOCOID_PATH = "/docoid_path";
const char *_TT_LINK_ACCESS = "/link_access";
const char *_TT_LINK_PROP = "link_prop";
const char *_TT_LINK_ENDS = "link_ends";
const char *_TT_OID_ACCESS = "/oid_access";
const char *_TT_OID_CONTAINER = "/oid_container";
const char *_TT_OID_PROP = "oid_prop";
const char *_TT_LOG_FILE = "/log_file";
const int _TT_ROOT_UID = 0;

static _Tt_isam_results res;
static char _tt_record[ISMAXRECLEN];

enum _Tt_dm_access_category { DM_USER, DM_GROUP, DM_OTHER};

#define DM_TEST_CRASH 0

// XXX We should derive a Tt_path_string class from Tt_string that
//     has path manipulation member functions built in.
void
set_real_path (char *path, char *real_path)
{       if (path[0] != '/') {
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
                        fprintf(stderr,"set_real_path "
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
                fprintf(stderr,"set_real_path done: "
                        "path = %s, real_path = %s, p = %s\n",
                        (char *)path, real_path, p);
        }
}
 
/*
 *  _tt_get_record - read a record from the database with the given directory
 *  prefix and db_name.  The input record 'rec' contains the key for searching.
 *  The result of the read is returned in _tt_record.  If succeeds returns 1.
 *  If fails returns 0.
 */

int
_tt_get_record(int prefix_len, const char *prefix, const char *db_name, char *rec)
{
	if (!rec) {	/* rec must contain key, even when reading by recnum */
		return 0;
	}
	char *db = (char *)malloc(prefix_len + strlen(db_name) + 2);
	memcpy(db, prefix, prefix_len+1);
	strcpy(db + prefix_len +1, db_name);
	/*
	 * HACK:  Somehow, isopening non-existent ISAM data bases seems
	 * to burn isfds.  I can't see in the NetISAM code where this happens,
	 * but it sure is happening.  Bypass this by statting the .rec
	 * file before trying to do isopen.
	 */

	char *dblong = (char *)malloc(strlen(db)+1+4);
	int isfd;
	struct stat statbuf;
	strcpy(dblong,db);
	strcat(dblong,".rec");
	isfd = stat(dblong,&statbuf);
	if (-1==isfd) {
		if (DM_DEBUG(1)) {
			int save_errno = errno;
			char buf[200];
			sprintf(buf,
				"stat of \"%.150s\" failed",
				dblong);
			LOG_ERR(save_errno,buf);
		}
		free(dblong);
		return 0;
	}
	free(dblong);

	isfd = cached_isopen(db, ISINOUT+ISFIXLEN+ISMANULOCK);
	free(db);
	if (isfd == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isopen failed");
		}
		return 0;
	}
	if (isstart(isfd, &_tt_oid_keydesc, OID_KEY_LENGTH, rec, ISEQUAL) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isstart failed");
		}
		cached_isclose(isfd);
		return 0;
	}
	memcpy(_tt_record, rec, OID_KEY_LENGTH);
	if (isread(isfd, _tt_record, ISNEXT) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isread failed");
		}
		cached_isclose(isfd);
		return 0;
	}
	if (cached_isclose(isfd) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isclose failed");
		}
		return 0;
	}
	return 1;
}

/*
 *  _tt_write_record - write a record to the database with the given directory
 *  prefix and db_name.  The input record 'rec' contains record for writing.
 *  If succeeds returns 1.  If fails returns 0.
 */

int
_tt_write_record(int prefix_len, const char *prefix, const char *db_name,
		 char *rec, int reclen)
{
	if (!rec) {
		return 0;
	}
	char *db = (char *)malloc(prefix_len + strlen(db_name) + 2);
	memcpy(db, prefix, prefix_len+1);
	strcpy(db + prefix_len +1, db_name);
	/*
	 * HACK:  Somehow, isopening non-existent ISAM data bases seems
	 * to burn isfds.  I can't see in the NetISAM code where this happens,
	 * but it sure is happening.  Bypass this by statting the .rec
	 * file before trying to do isopen.
	 */

	char *dblong = (char *)malloc(strlen(db)+1+4);
	int isfd;
	struct stat statbuf;
	strcpy(dblong,db);
	strcat(dblong,".rec");
	isfd = stat(dblong,&statbuf);
	if (-1==isfd) {
		if (DM_DEBUG(1)) {
			int save_errno = errno;
			char buf[200];
			sprintf(buf,
				"stat of \"%.150s\" failed",
				dblong);
			LOG_ERR(save_errno,buf);
		}
		free(dblong);
		return 0;
	}
	free(dblong);

	isfd = cached_isopen(db, ISINOUT+ISFIXLEN+ISMANULOCK);
	free(db);
	if (isfd == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isopen failed");
		}
		return 0;
	}
	memcpy(_tt_record, rec, OID_KEY_LENGTH);
	isreclen = reclen;
	if (iswrite(isfd, rec) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "iswrite failed");
		}
		cached_isclose(isfd);
		return 0;
	}
	if (cached_isclose(isfd) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isclose failed");
		}
		return 0;
	}
	return 1;
}

/*
 *  _tt_get_oid_access - get the input oid's owner, group, and mode
 */

int
_tt_get_oid_access(char *key, int prefix_len, char *db_path,
		    uid_t &uid, gid_t &group, mode_t &mode)
{
	/* lookup in LRU cache */
	_Tt_oid_access_ptr oa = _tt_oa_cache->lookup(key);
	if (oa.is_null()) {
		/* if not in cache, get from OID-ACCESS database */
		if (_tt_get_record(prefix_len, db_path, _TT_OID_ACCESS, key)) {
			oa = new _Tt_oid_access(_tt_record);
			if (!oa.is_null()) {
				_tt_oa_cache->enqueue(oa);   /* put in LRU cache */
			}
		} else {
			// no oid record in access table
			return 1;
		}
	} else {
		_tt_oa_cache->promote(oa);	/* update the LRU cache */
	}
	uid = oa->user();
	group = oa->group();
	mode = oa->mode();
	return 0;
}

/*
 *  _tt_get_link_permissions - get the link's permissions, user, and groups.
 *  Returns 0 if the link has no access info, 1 if succeeds.
 */

int
_tt_get_link_permissions(char *key, int prefix_len, char *db_path,
			 uid_t &uid, gid_t &group, mode_t &mode)
{
	/* lookup in LRU cache */
	_Tt_link_access_ptr la = _tt_la_cache->lookup(key);
	if (la.is_null()) {
		/* if not in cache, get from LINK-ACCESS database */
		if (_tt_get_record(prefix_len, db_path,
				   _TT_LINK_ACCESS, key)) {
			la = new _Tt_link_access(_tt_record);
			if (!la.is_null()) {
				_tt_la_cache->enqueue(la);	/* put in LRU cache */
			}
		} else {
			return 1;
		}
	} else {
		_tt_la_cache->promote(la);	/* update the LRU cache */
	}
	uid = la->user();
	group = la->group();
	mode = la->mode();
	return 0;
}

/*
 *  Check for stale NetISAM file descriptor.  Returns 1 if client's uid matches
 *  database opener's uid.  Otherwise returns 0.
 */

int
_tt_check_stale_isfd(int isfd)
{
	if (_tt_uid != _tt_db_table[isfd].opener_uid) {
		return 0;
	}
	return 1;
}

/*
 *  _tt_oid_accessp - this function determines whether the client with the
 *  extracted uid and gids have read or write permissions as specified by the
 *  input mode to the OID-PROP or LINK-PROP records.  If no access property
 *  is found, an error has occurred and no permission is given.
 *  If the client has the access permission, returns 1.  Otherwise, returns 0.
 */

int
_tt_oid_accessp(int _isfd, char *rec, int mode)
{
	int prefix_len;
	mode_t request_mask = 0;
	_Tt_dm_access_category category = DM_OTHER;
	uid_t oid_uid, file_uid;
	gid_t oid_group, file_group;
	mode_t oid_mode, file_mode;

	if (! access_checking) {
		// access checking turned off
		return 1;
	}
	if (_tt_uid == _TT_ROOT_UID) {
		// The superuser always has access
		return 1;
	}
	if (!_tt_check_stale_isfd(_isfd)) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
		return 0;
	}
	char *db_path = _tt_db_table[_isfd].db_path;
	if (!db_path) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "no db_path in oid_accessp");
		}
		return 0;
	}
	prefix_len = _Tt_dirname(db_path);
	if (prefix_len < 0) {
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "no prefix to db_path in oid_accessp");
		}
		return 0;
	}
	int basename_len = _Tt_basename(db_path);
	char *db_basename = db_path + basename_len;
	if (strcmp(db_basename, _TT_OID_PROP) == 0) {
		/* get the OID-ACCESS info */
		if (_tt_get_oid_access(rec, prefix_len, db_path,
				       oid_uid, oid_group, oid_mode)) {
			// no record, error
			if (DM_DEBUG(1)) {
				LOG_ERR(-1, "no record for oid in access table");
			}
			return 0;
		}
		/* get the document oid */
		if (!_tt_get_record(prefix_len, db_path, _TT_OID_CONTAINER,
				    rec)) {
			// only a doc oid has no mapping, allow access
			return 1;
		}
		/* get the document path */
		if (!_tt_get_record(prefix_len, db_path, _TT_DOCOID_PATH,
				    _tt_record + OID_KEY_LENGTH)) {
			if (DM_DEBUG(1)) {
				LOG_ERR(-1, "fetch of doc path failed");
			}
			return 0;
		}
		char *path = _tt_record + OID_KEY_LENGTH;
		char *p = strchr(path, ':');
		if (!p) {
			if (DM_DEBUG(1)) {
				LOG_ERR(-1, "oid path has a `:`");
			}
			return 0;
		}
		/* get the document's permissions */
		struct stat buf;
		if (stat(p+1, &buf) != -1) {
			file_uid = buf.st_uid;
			file_group = buf.st_gid;
			file_mode = buf.st_mode;
		} else {
			file_uid = oid_uid;
			file_group = oid_group;
			file_mode = oid_mode;
		}
		if (_tt_uid == file_uid || _tt_uid == oid_uid) {
			category = DM_USER;
		} else {
			for (int i = 0; i < _tt_gidlen; i++) {
				if (_tt_gidlist[i] == file_group) {
					category = DM_GROUP;
					break;
				}
			}
		}
		if (file_mode == (mode_t)-1) {
			// no mode, assume OK
			return 1;
		}
		/* check access request against permissions */
		switch (category) {
		      case DM_USER:
			// The owner is allowed all priviledges
			return 1;
/*			this left here in case we want to check someday
 *			switch (mode) {
 *      		      case 'r':
 *      			request_mask = S_IRUSR;
 *      			break;
 *      		      case 'w':
 *      			request_mask = S_IWUSR;
 *      			break;
 *      		      case ('r' + 'w'):
 *      			request_mask = S_IRUSR + S_IWUSR;
 *      			break;
 *      		}
 *      		break;
 */
        	      case DM_GROUP:
			switch (mode) {
			      case 'r':
				request_mask = S_IRGRP;
				break;
			      case 'w':
				request_mask = S_IWGRP;
				break;
			      case ('r' + 'w'):
				request_mask = S_IRGRP + S_IWGRP;
				break;
			}
			break;
		      case DM_OTHER:
			switch (mode) {
			      case 'r':
				request_mask = S_IROTH;
				break;
			      case 'w':
				request_mask = S_IWOTH;
				break;
			      case ('r' + 'w'):
				request_mask = S_IROTH + S_IWOTH;
				break;
			}
			break;
		}
		if ((request_mask & file_mode) == 0 &&
		    (oid_mode == (mode_t)-1 || (request_mask & oid_mode) == 0)) {
			return 0;
		}
	} else if (strcmp(db_basename, _TT_LINK_PROP) == 0 ||
		   strcmp(db_basename, _TT_LINK_ENDS) == 0) {
		/* get the LINK access permissions */
		if (_tt_get_link_permissions(rec, prefix_len, db_path,
					     oid_uid, oid_group, oid_mode)) {
			// no link permissions, error
			if (DM_DEBUG(1) > 1) {
				LOG_ERR(-1, "No link permissions found");
			}
			return 0;
		}
		if (_tt_uid == oid_uid) {
			category = DM_USER;
		} else {
			for (int i = 0; i < _tt_gidlen; i++) {
				if (_tt_gidlist[i] == oid_group) {
					category = DM_GROUP;
					break;
				}
			}
		}
		if (oid_mode == (mode_t)-1) {
			// no mode, assume OK
			return 1;
		}
		/* check LINK access request against permissions */
		switch (category) {
		      case DM_USER:
			switch (mode) {
			      case 'r':
				// everything fails if the owner can't read
				// the link, so just let him.
				return 1;
				// request_mask = S_IRUSR;
				// break;
			      case 'w':
				request_mask = S_IWUSR;
				break;
			      case ('r' + 'w'):
				request_mask = S_IRUSR + S_IWUSR;
				break;
			}
			break;
		      case DM_GROUP:
			switch (mode) {
			      case 'r':
				request_mask = S_IRGRP;
				break;
			      case 'w':
				request_mask = S_IWGRP;
				break;
			      case ('r' + 'w'):
				request_mask = S_IRGRP + S_IWGRP;
				break;
			}
			break;
		      case DM_OTHER:
			switch (mode) {
			      case 'r':
				request_mask = S_IROTH;
				break;
			      case 'w':
				request_mask = S_IWOTH;
				break;
			      case ('r' + 'w'):
				request_mask = S_IROTH + S_IWOTH;
				break;
			}
			break;
		}
		if ((request_mask & oid_mode) == 0) {
			return 0;
		}
	}
	return 1;
}

/*
 * Read the oid owner as a uid.
 */
_Tt_dm_status
_tt_read_oid_user(int isfd, const char *key, uid_t &uid,
		  gid_t &group, mode_t &mode)
{
	memcpy(_tt_record, key, OID_KEY_LENGTH);
	if (isstart(isfd, &_tt_oid_keydesc, OID_KEY_LENGTH, _tt_record,
		    ISEQUAL) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isstart failed");
		}
		if (iserrno == ENOREC) {
			return DM_NO_RECORD;
		} else {
			return DM_ERROR;
		}
	}
	if (isread(isfd, _tt_record, ISNEXT) == -1) {
		if (DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isread failed");
		}
		return DM_ERROR;
	}
	_Tt_oid_access_ptr oa = new _Tt_oid_access(_tt_record);
	uid = oa->user();
	group = oa->group();
	mode = oa->mode();
	return DM_OK;
}

/*
 * Write out the oid access fields.
 *
 * The uid can only be written if there does not already exist one.
 * The group can only be set by the owner and must be a group of the user.
 * The mode can only be changed by the owner.
 *
 * The superuser can change anything.
 */
_Tt_dm_status
_tt_write_oid_access(int isfd, const char *key, uid_t uid,
		     gid_t group, mode_t mode)
{
	_Tt_oid_access_ptr oa;

	memcpy(_tt_record, key, OID_KEY_LENGTH);
	if (isstart(isfd, &_tt_oid_keydesc, OID_KEY_LENGTH, _tt_record,
		    ISEQUAL) == -1) {
		if (iserrno != ENOREC) {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isstart failed");
			}
			return DM_ERROR;
		}
		// no record found so we are writing for the first time
		if (uid == (uid_t)-1) {
			// no record and we are not writing the uid
			return DM_ACCESS_DENIED;
		}
		if (_tt_uid == _TT_ROOT_UID) {
			// superuser can do anything
		} else if (_tt_uid != uid) {
			// Can only write yourself as owner
			return DM_ACCESS_DENIED;
		}
		oa = new _Tt_oid_access(key, uid, group, mode);
		isreclen = oa->reclen();
		if (iswrite(isfd, oa->rec()) == -1) {
			return DM_ERROR;
		}
	} else {
		if (isread(isfd, _tt_record, ISNEXT) == -1) {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isread failed");
			}
			return DM_ERROR;
		}
		oa = new _Tt_oid_access(_tt_record);
		uid_t owner = oa->user();
		int valid_group = 0;
		for (int i = 0; i < _tt_gidlen; i++) {
			if (group == _tt_gidlist[i]) {
				valid_group = 1;
				break;
			}
		}
		if (_tt_uid == _TT_ROOT_UID) {
			// superuser can do anything
		} else if (uid != (uid_t)-1) {
			// can't change uid
			return DM_ACCESS_DENIED;
		} else if (group != (gid_t)-1 &&
		           (_tt_uid != owner || !valid_group)) {
			// only owner can change group and group must be valid
			return DM_ACCESS_DENIED;
		} else if (mode != (mode_t)-1 && _tt_uid != owner) {
			// only owner can change mode
			return DM_ACCESS_DENIED;
		}
		if (uid != (uid_t)-1) {
			oa->set_user(uid);
		}
		if (group != (gid_t)-1) {
			oa->set_group(group);
		}
		if (mode != (uid_t)-1) {
			oa->set_mode(mode);
		}
		isreclen = oa->reclen();
		if (isrewrec(isfd, isrecnum, oa->rec()) == -1) {
			return DM_ERROR;
		}
		// Flush any cached access values
		_Tt_oid_access_ptr oa = _tt_oa_cache->lookup(key);
		if (! oa.is_null()) {
			_tt_oa_cache->remove(oa);
		}
		_Tt_link_access_ptr la = _tt_la_cache->lookup(key);
		if (! la.is_null()) {
			_tt_la_cache->remove(la);
		}
	}
	return DM_OK;
}

void
_tt_update_modtime(int isfd, keydesc *key, int key_len, _Tt_key_ptr oidkey,
		   _Tt_isam_results &res)
{
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(oidkey);
	proprec->set_propname(_MP_NODE_MOD_PROP);
	res.result = isstart(isfd, key, key_len, proprec->bufadr(), ISEQUAL);
	if (res.result == -1) {
		if (iserrno != ENOREC && iserrno != EENDFILE) {
			LOG_ERR(iserrno, "isstart failed");
			res.iserrno = iserrno;
			return;
		}
		// no mod time?
		res.result = 0;
		res.iserrno = 0;
		return;
	}
	res.result = isread(isfd, proprec->bufadr(), ISNEXT);
	if (res.result == -1) {
		if (iserrno != ENOREC && iserrno != EENDFILE) {
			LOG_ERR(iserrno, "isread failed");
			res.iserrno = iserrno;
			return;
		}
		// no mod time?
		res.result = 0;
		res.iserrno = 0;
		return;
	}
	time_t tsecs;
	if (time(&tsecs) < 0) {
		tsecs = 0;
	}
	char asctime[16];
	sprintf(asctime, "%ld", (long)tsecs);
	proprec->set_value(asctime);
	isreclen = proprec->reclength();
	res.result = isrewcurr(isfd, proprec->bufadr());
	res.iserrno = iserrno;
	return;
}

/*
 *  _tt_min_auth_level_1 - returns the minimally required authentication level.
 */

int *
_tt_min_auth_level_1(char ** /*file*/)
{
	return &_tt_auth_level;
}

/*
 *  _tt_isaddindex_1 - wrapper for NetISAM isaddindex
 */

_Tt_isam_results *
_tt_isaddindex_1(_Tt_isaddindex_args *args)
{
	/* check for stale NetISAM file descriptor */
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
	} else {
		res.result = isaddindex(args->isfd, args->key);
		res.iserrno = iserrno;
	}
	return (&res);
}

/*
 *  _tt_isbuild_1 - wrapper for NetISAM isbuild.  The input path is in the form
 *	<host>::<local path>
 */

_Tt_isam_results *
_tt_isbuild_1(_Tt_isbuild_args *args)
{
	mode_t prev_umask;
	isreclen = args->isreclen;
	prev_umask = umask(~(S_IRUSR+S_IWUSR));	// Only I can read and write
	res.result = isbuild(args->path, args->reclen, args->key, args->mode);
	umask(prev_umask);
	if (res.result == -1) {
		char *root_dir = args->path;
		int dir_len;
		if (root_dir) {
			dir_len = _Tt_dirname(root_dir);
		} else {
			dir_len = 0;
		}
		if (dir_len == 0 ||
		    ((iserrno != ENOENT) && (iserrno != EFNAME))) {
			// no root dir to build or strange error
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isbuild failed");
			}
			res.iserrno = iserrno;
			return (&res);
		}
		// failed because dir doesn't exist - create it
		char *dir = (char *)malloc(dir_len+2);
		memcpy(dir, root_dir, dir_len+1);
		dir[dir_len+1] = '\0';
		/*
		 * Create the TT_DIR directory with read and search (x)
		 * permissions for everyone.  Can't think of any harm that
		 * could be done by allowing people to see the file names,
		 * and it would be irritating to somebody poking around
		 * looking for a problem not to be able to cd into the
		 * directory.  Setting the group search (x) permission is
		 * particularly important, else if set-gid is set for the
		 * directory (to get BSD semantics) ls shows the perms as
		 * rwx--S---, and the capital S looks like a bug to most
		 * people.
		 */
		if (mkdir(dir, S_IRWXU+S_IRGRP+S_IXGRP+S_IROTH+S_IXOTH)
		    == -1) {
			if (DM_DEBUG(1)) {
				LOG_ERR(errno, "mkdir failed");
			}
			free(dir);
			res.iserrno = iserrno;
			return (&res);
		}
		free(dir);
		if (DM_DEBUG(1) > 1) {
			LOG_ERR(0, "created TT_DB directory");
		}
		prev_umask = umask(~(S_IRUSR+S_IWUSR));
		res.result = isbuild(args->path, args->reclen,
				     args->key, args->mode);
		umask(prev_umask);
		if (res.result == -1) {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isbuild failed");
			}
			res.iserrno = iserrno;
			return (&res);
		}
	}
	_tt_db_table[res.result].db_path = args->path;
	_tt_db_table[res.result].opener_uid = _tt_uid;
	res.iserrno = iserrno;
	return (&res);
}

/*
 *  _tt_isclose_1 - wrapper for NetISAM isclose
 */

_Tt_isam_results *
_tt_isclose_1(int *isfd)
{
	if (!_tt_check_stale_isfd(*isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	} else {
		res.result = cached_isclose(*isfd);
		if (res.result != -1) {
			_tt_db_table[*isfd].db_path = 0;
			_tt_db_table[*isfd].opener_uid = -1;
		} else {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isclose failed");
			}
		}
		res.iserrno = iserrno;
	}
	return (&res);
}

/*
 *  _tt_iscntl_1 - wrapper for NetISAM iscntl
 */

_Tt_iscntl_results *
_tt_iscntl_1(_Tt_iscntl_args *args)
{
	static _Tt_iscntl_results res;
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	} else {
		res.result = iscntl(args->isfd, args->func, args->arg.arg_val);
		res.iserrno = iserrno;
		res.arg.arg_val = args->arg.arg_val;
		res.arg.arg_len = args->arg.arg_len;
		if (res.result == -1 && DM_DEBUG(1)) {
			LOG_ERR(iserrno, "iscntl failed");
		}
	}
	return (&res);
}

/*
 *  _tt_isdelrec_1 - wrapper for NetISAM isdelrec
 */

_Tt_isam_results *
_tt_isdelrec_1(_Tt_isdelrec_args *args)
{
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	} else {
		if (args->rec.rec_len > 0) {
			if (_tt_oid_accessp(args->isfd, args->rec.rec_val, 'w')) {
				res.result = isdelrec(args->isfd, args->recnum);
				res.iserrno = iserrno;
			} else {
				res.result = -1;
				res.iserrno = DM_ACCESS_DENIED;
			}
		} else {
			res.result = -1;
			res.iserrno = ERPC;
			if (DM_DEBUG(1)) {
				LOG_ERR(-1, "rec_len = 0 in isdelrec");
			}
		}
	}
	return (&res);
}

/*
 *  _tt_iserase_1 - wrapper for NetISAM iserase
 */

_Tt_isam_results *
_tt_iserase_1(char **path)
{
	res.result = iserase(*path);
	res.iserrno = iserrno;
	if (res.result == -1 && DM_DEBUG(1)) {
		LOG_ERR(iserrno, "iserase failed");
	}
	return (&res);
}

/*
 *  _tt_isopen_1 - wrapper for NetISAM isopen
 */

_Tt_isam_results *
_tt_isopen_1(_Tt_isopen_args *args)
{
	char *db_path = args->path;
	if (!db_path) {
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "no db_path for isopen");
		}
		return (&res);
	}
	int prefix_len = _Tt_dirname(db_path) + 1;
	if (prefix_len < 1) {
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "no directory prefix in db_path for isopen");
		}
		return (&res);
	}
	// bugid 1049947: someone could use our dbserver to get at
	// other isam files on the same machine.  Protect (lightly)
	// against this by making sure "TT_DB" is in the path.
	// Someone could still bypass this by making symlinks to the
	// file he wants to get at, so the "right way" to fix this
	// would be to write a distinctive signature into the APPL_MAGIC
	// bucket, and check for that signature on open.  However,
	// that's a more widespread change than we want to try to
	// squeeze in only hours from Beta...  RFM 1/28/90

	int l = strlen(db_path);
	int tl = strlen("TT_DB");
	for (int j = 0; j<l; j++) {
		if (0==strncmp(db_path+j,"TT_DB",tl)) {
			break;
		}
	}
	if (j==l) {
		// Might consider logging this one to the console, since
		// it's evidence of an attempted security violation.
		res.result = -1;
		res.iserrno = DM_ACCESS_DENIED;
		LOG_ERR(res.iserrno, "Attempted to open a non-ToolTalk file.");
		return(&res);
	}


	memcpy(_tt_log_file, db_path, prefix_len);
	strcpy(_tt_log_file+prefix_len, _TT_LOG_FILE);
	if (access(_tt_log_file, F_OK) == 0) {
		_tt_process_transaction();
	}
	res.result = cached_isopen(args->path, args->mode);
	if (res.result != -1) {	/* record database name and isfd */
		_tt_db_table[res.result].db_path = args->path;
		_tt_db_table[res.result].opener_uid = _tt_uid;
	} else if (DM_DEBUG(1)) {
		LOG_ERR(iserrno, "isopen failed");
	}
	res.iserrno = iserrno;
	return (&res);
}

/*
 *  _tt_isread_1 - wrapper for NetISAM isread
 */

_Tt_isread_results *
_tt_isread_1(_Tt_isread_args *args)
{
	static _Tt_isread_results res;
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.isresult.result = -1;
		res.isresult.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
		return (&res);
	}
	if (_tt_oid_accessp(args->isfd, args->rec.rec_val, 'r')) {
		isrecnum = args->isrecnum;
		memcpy(_tt_record, args->rec.rec_val, args->rec.rec_len);
		res.isresult.result = isread(args->isfd, _tt_record, args->mode);
		res.isresult.iserrno = iserrno;
		res.rec.rec_len = isreclen;
		res.rec.rec_val = _tt_record;
		if (res.isresult.result == -1 && DM_DEBUG(1)) {
			LOG_ERR(iserrno, "isread failed");
		}
	} else {
		res.isresult.result = -1;
		res.isresult.iserrno = DM_ACCESS_DENIED;
		res.rec.rec_len = 0;
		res.rec.rec_val = 0;
	}
	res.isreclen = isreclen;
	res.isrecnum = isrecnum;
	return (&res);
}

/*
 *  _tt_isrewrec_1 - wrapper for NetISAM isrewrec
 */

_Tt_isam_results *
_tt_isrewrec_1(_Tt_isrewrec_args *args)
{
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	} else {
		if (args->rec.rec_len > 0) {
			if (_tt_oid_accessp(args->isfd, args->rec.rec_val, 'w')) {
				isreclen = args->rec.rec_len;
				res.result = isrewrec(args->isfd, args->recnum,
						      args->rec.rec_val);
				res.iserrno = iserrno;
				if (res.result == -1 && DM_DEBUG(1)) {
					LOG_ERR(iserrno, "isrewrec failed");
				}
			} else {
				res.result = -1;
				res.iserrno = DM_ACCESS_DENIED;
			}
		} else {
			res.result = -1;
			res.iserrno = ERPC;
			if (DM_DEBUG(1)) {
				LOG_ERR(-1, "rec_len = 0 in isrewrec");
			}
		}
	}
	return (&res);
}

/*
 *  _tt_isstart_1 - wrapper for NetISAM isstart
 */

_Tt_isam_results *
_tt_isstart_1(_Tt_isstart_args *args)
{
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	} else if (args->rec.rec_val==0 && args->mode!=ISFIRST) {
		res.result = -1;
		res.iserrno = EBADKEY;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "rec_val = 0 and mode != ISFIRST");
		}
	} else {
		res.result = isstart(args->isfd, args->key, args->key_len,
				     args->rec.rec_val, args->mode);
		res.iserrno = iserrno;
		if (res.result == -1) {
			// ENOREC happens a lot even in normal operation.
			if (iserrno==ENOREC && DM_DEBUG(5) ||
			    iserrno!=ENOREC && DM_DEBUG(1)) {
				LOG_ERR(iserrno, "isstart failed");
			}
		}
	}
	return (&res);
}

/*
 *  _tt_iswrite_1 - wrapper for NetISAM iswrite
 */

_Tt_isam_results *
_tt_iswrite_1(_Tt_iswrite_args *args)
{
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	} else {
		if (args->rec.rec_len > 0) {
			if (_tt_oid_accessp(args->isfd,
					    args->rec.rec_val, 'w')) {
				isreclen = args->rec.rec_len;
				res.result = iswrite(args->isfd, args->rec.rec_val);
				res.iserrno = iserrno;
				if (res.result == -1 && DM_DEBUG(1)) {
					LOG_ERR(iserrno, "iswrite failed");
				}
			} else {
				res.result = -1;
				res.iserrno = DM_ACCESS_DENIED;
			}
		} else {
			res.result = -1;
			res.iserrno = ERPC;
		}
	}
	return (&res);
}

/*
 *  _tt_test_and_set_1 - reads (test) the record with the given input
 *  (key + prop name).  If the record already existed, returns it and 0.
 *  Otherwise, writes (set) the given record out and returns 1.  If any error,
 *  returns -1.
 */

_Tt_test_and_set_results *
_tt_test_and_set_1(_Tt_test_and_set_args *args)
{
	static _Tt_test_and_set_results res;
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.isresult.result = -1;
		res.isresult.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
		return (&res);
	}
	if (!_tt_oid_accessp(args->isfd, args->rec.rec_val, 'r' + 'w')) {
		res.isresult.result = -1;
		res.isresult.iserrno = DM_ACCESS_DENIED;
		res.rec.rec_len = 0;
		res.rec.rec_val = 0;
		return (&res);
	}
	memcpy(_tt_record, args->rec.rec_val, args->rec.rec_len);
	// look for this record
	if (isstart(args->isfd, args->key, args->key_len,
		    _tt_record, ISEQUAL) == -1) {
		if (iserrno == ENOREC) {
			// not found, we can write ours
			isreclen = args->rec.rec_len;
			if (iswrite(args->isfd, args->rec.rec_val)
			    != -1) {
				res.isresult.result = 1;
				res.rec.rec_len = 0;
				res.rec.rec_val = 0;
				res.isrecnum = isrecnum;
				return (&res);
			}
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno,
					"test and set failed in iswrite");
			}
			res.isresult.iserrno = iserrno;
			res.isresult.result = -1;
			res.rec.rec_len = 0;
			res.rec.rec_val = 0;
			return (&res);
		} else {
			if (DM_DEBUG(1)) {
				LOG_ERR(iserrno,
					"test and set failed in isstart");
			}
			res.isresult.iserrno = iserrno;
			res.isresult.result = -1;
			res.rec.rec_len = 0;
			res.rec.rec_val = 0;
			return (&res);
		}
	}
	// we found a record, read it and return it
	if (isread(args->isfd, _tt_record, ISNEXT) != -1) {
		res.isresult.result = 0;
		res.isresult.iserrno = iserrno;
		res.rec.rec_len = isreclen;
		res.rec.rec_val = _tt_record;
		res.isrecnum = isrecnum;
		return (&res);
	}
	// EENDFILE happens a lot even in normal operation.
	if (iserrno==EENDFILE && DM_DEBUG(5) ||
	    iserrno!=EENDFILE && DM_DEBUG(1)) {
		LOG_ERR(iserrno, "isread failed");
	}
	res.isresult.iserrno = iserrno;
	res.isresult.result = -1;
	res.rec.rec_len = 0;
	res.rec.rec_val = 0;
	return (&res);
}


/*
 *  _tt_transaction_1 - given a list of records, writes them out to the log file
 *  associated with the given database.  If the log file writes succeed returns
 *  0, otherwise returns -1.  The actual updating of database records is done
 *  by procedure _tt_process_transaction and is invoked by _tt_dbserver_prog_1
 *  after a reply is sent to the client.  In case where there's a crash, the
 *  server recovers by checking for the existents of log files every time it
 *  opens a database and invoking _tt_process_transaction.  The log file is in
 *  the same directory as that of the database.  The log file's name is
 *  "log_file".
 *
 *  The log file has the following format:
 *	<transaction begin/commit flag>
 *	<path of the target database of the transaction>
 *	<the set of records to be written/updated>,
 *		where each element of the set is
 *		<record number, record length, record data>
 */

_Tt_isam_results *
_tt_transaction_error(int fd)
{
	if (fd != -1) {
		close(fd);
		unlink(_tt_log_file);
		_tt_log_file[0] = '\0';
	}
	res.result = -1;
	return (&res);
}

_Tt_isam_results *
_tt_transaction_1(_Tt_transaction_args* args)
{
	/* check for stale NetISAM file descriptor */
	if (!_tt_check_stale_isfd(args->isfd)) {
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
		return _tt_transaction_error(args->isfd);
	}
	_Tt_trans_record *trec = args->recs;
	if (!trec) {
		res.iserrno = ERPC;
		return _tt_transaction_error(-1);
	}
	int fd = -1;
	_tt_log_file[0] = '\0';
	/* Must have write permission to start transaction */
	if (_tt_oid_accessp(args->isfd, trec->rec.rec_val, 'w')) {
		char *db_path = _tt_db_table[args->isfd].db_path;
		if (!db_path) {
			res.iserrno = ERPC;
			return _tt_transaction_error(fd);
		}
		int prefix_len = _Tt_dirname(db_path) + 1;
		if (prefix_len < 1) {
			res.iserrno = ERPC;
			return _tt_transaction_error(fd);
		}
		memcpy(_tt_log_file, db_path, prefix_len);
		strcpy(_tt_log_file+prefix_len, _TT_LOG_FILE);
		if (access(_tt_log_file, F_OK) == 0) {
			_tt_process_transaction();
		}
		if ((fd = open(_tt_log_file, O_RDWR | O_CREAT, S_IREAD + S_IWRITE))
		    == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		/* reset to beginning of file */
		off_t offset;
		if ((offset = lseek(fd, 0, SEEK_SET)) == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		/* set the transaction flag to signify begin of transaction */
		int flag = 1;
		if (write(fd, (char *)&flag, sizeof(int)) == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		/* write the target database path out to the log file */
		if (write(fd, db_path, strlen(db_path)+1) == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		/* write the records out to the log file */
		while (trec) {
			/* write the record's new flag out to the log file */
			if (write(fd, (char *)&trec->newp, sizeof(int)) == -1) {
				res.iserrno = DM_WRITE_FAILED;
				return _tt_transaction_error(fd);
			}
			/* write the record number out to the log file */
			if (write(fd, (char *)&trec->recnum, sizeof(long))
			    == -1) {
				res.iserrno = DM_WRITE_FAILED;
				return _tt_transaction_error(fd);
			}
			/* write the record's length out to the log file */
			if (write(fd, (char *)&trec->rec.rec_len, sizeof(u_int))
			    == -1) {
				res.iserrno = DM_WRITE_FAILED;
				return _tt_transaction_error(fd);
			}
			/* write the record's content out to the log file */
			if (write(fd, (char *)trec->rec.rec_val,
				  trec->rec.rec_len) == -1) {
				res.iserrno = DM_WRITE_FAILED;
				return _tt_transaction_error(fd);
			}
			trec = trec->next;
		}
		if (DM_TEST_CRASH) {
			/* Test crash recovery */
			fprintf(stderr,"_tt_transaction_1: simulating server crash to test crash recovery . . . exiting\n");
			exit(1);
		}
		/* clear the transaction flag to signify transaction commit */
		if (lseek(fd, 0, SEEK_SET) == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		flag = 0;
		if (write(fd, (char *)&flag, sizeof(int)) == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		/* close the log file */
		if (close(fd) == -1) {
			res.iserrno = DM_WRITE_FAILED;
			return _tt_transaction_error(fd);
		}
		res.result = 0;
	} else {
		res.result = -1;
		res.iserrno = DM_ACCESS_DENIED;
	}
	return (&res);
}

/*
 *  _tt_mfs_1 - find a mount entry whose mounted directory/file system is the
 *  longest match of the given directory/absolute path.  For example, the mount
 *  entry "/home3" matches "/home3/dynamo" better than the mount entry "/".
 *  If msfp == 1, then match using directory.  Otherwise, match using absolute
 *  path.
 */

/* delete the specified mount entry if it exists */

void
_tt_delete_mfs(const MNTENT *e)
{
	_Tt_mfs_list_cursor c(_tt_mfs_table);
	while (c.next()) {
		if (strcmp(e->MNT_PT, (*c)->mntentry()->MNT_PT) == 0) {
			c.remove();
			return;
		}
	}
}

void
_tt_insert_mfs(const MNTENT *e)
{
	_tt_delete_mfs(e);	/* delete old entry if it existed */
	_tt_mfs_table->push(new _Tt_mfs(e));
}

/* update the mounted file systems info cache */

_Tt_dm_status
_tt_update_mfs_info()
{
	FILE *mtab = setmntent(MNTTAB, "r");
	if (mtab) {
#if defined(SVR4)
		struct MNTENT e;
		int err;
		while (-1 != (err=getmntent(mtab, &e))) {
			// getmntent can return positive error states if
			// mtab entries are somehow screwed up. To try
			// to be as robust as possible, skip any messed
			// up entries, but continue on to process
			// subsequent entries. 
			if (err==0) {
				_tt_insert_mfs(&e);
			}
		}
#else
		struct MNTENT *e = getmntent(mtab);
		while (e) {
			_tt_insert_mfs(e);
			e = getmntent(mtab);
		}
#endif /* SVR4 */
		endmntent(mtab);
		return DM_OK;
	} else {
		return DM_UPDATE_MFS_INFO_FAILED;
	}
}

MNTENT *
_tt_cache_lookup_mfs(const char *path, int *longest_index = 0)
{
	MNTENT *longest_match = 0;
	MNTENT *e;
	int maxpath_index = strlen(path) - 1;
	_Tt_mfs_list_cursor l;
	while (maxpath_index >= 0) {
		l.reset(_tt_mfs_table);
		while (l.next()) {
			e = l->mntentry();
			if ((memcmp(e->MNT_PT, path, maxpath_index+1) == 0) &&
			    (e->MNT_PT[maxpath_index+1] == '\0')) {
				if (!longest_match ||
				    (strlen(longest_match->MNT_PT) <
				     strlen(e->MNT_PT))) {
					longest_match = e;
					if (longest_index) {
						*longest_index = maxpath_index;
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
	}
	return longest_match;
}

MNTENT *
_tt_lookup_mfs(const char *path, int *longest_index = 0)
{
	struct stat mtab_stat;
	if ((stat(MNTTAB, &mtab_stat) == 0) &&
	    (mtab_stat.st_mtime > _tt_mtab_last_mtime)) {
			_tt_update_mfs_info();
			_tt_mtab_last_mtime = mtab_stat.st_mtime;
	}
	return _tt_cache_lookup_mfs(path, longest_index);
}

char **
_tt_mfs_1(char **path)
{
	static char *res;
	if (!*path) {
		res = "";
	} else {
		// Bug 1068765; Make sure the TT_TB path is the real mounted
		// path and not a sym-link path.
		char real_path [MAXPATHLEN+1];
		set_real_path (*path, real_path);
		MNTENT *e = _tt_lookup_mfs(real_path);
		if (e) {
			res = e->MNT_PT;
		} else {
			res = "";
		}
	}
	return (&res);
}

/*
 *  _tt_getoidaccess_1 - get the uid/group/mode for an oid
 */
_Tt_oidaccess_results *
_tt_getoidaccess_1(_Tt_oidaccess_args *args)
{
	static _Tt_oidaccess_results res;

	res.result = _tt_read_oid_user(args->isfd, args->key.key_val,
				       res.uid, res.group, res.mode);
	res.iserrno = iserrno;
	return (&res);
}

/*
 *  _tt_setoiduser_1 - set the user for an oid
 */
_Tt_isam_results *
_tt_setoiduser_1(_Tt_oidaccess_args *args)
{
	res.result = _tt_write_oid_access(args->isfd, args->key.key_val,
					  (uid_t)args->value, (gid_t)-1,
					  (mode_t)-1);
	res.iserrno = iserrno;
	return (&res);
}

/*
 *  _tt_setoidgroup_1 - set the user for an oid
 */
_Tt_isam_results *
_tt_setoidgroup_1(_Tt_oidaccess_args *args)
{
	res.result = _tt_write_oid_access(args->isfd, args->key.key_val,
					  (uid_t)-1, (gid_t)args->value,
					  (mode_t)-1);
	res.iserrno = iserrno;
	return (&res);
}

/*
 *  _tt_setoidmode_1 - set the user for an oid
 */
_Tt_isam_results *
_tt_setoidmode_1(_Tt_oidaccess_args *args)
{
	res.result = _tt_write_oid_access(args->isfd, args->key.key_val,
					  (uid_t)-1, (gid_t)-1,
					  (mode_t)args->value);
	res.iserrno = iserrno;
	return (&res);
}

_Tt_spec_props *
_tt_readspec_1(_Tt_spec_props *argp)
{
	static _Tt_spec_props res;

	res.iserrno = iserrno;
	return (&res);
}

_Tt_isam_results *
_tt_writespec_1(_Tt_spec_props *argp)
{
	res.iserrno = iserrno;
	return (&res);
}

_Tt_isam_results *
_tt_addsession_1(_Tt_session_args *argp)
{
	_Tt_string keystring((unsigned char *)argp->oidkey.oidkey_val,
			     argp->oidkey.oidkey_len);
	_Tt_key_ptr oidkey(new _Tt_key(keystring));
	_Tt_string sessionid((unsigned char *)argp->session.session_val,
			     argp->session.session_len);
	int isfd = argp->isfd;
	_Tt_string filejoin_prop(_TT_FILEJOIN_PROPNAME);

	if (!_tt_check_stale_isfd(isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	}
	// Start reading session props
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(oidkey);
	proprec->set_propname(filejoin_prop);
	res.result = isstart(isfd, argp->key, argp->key_len,
			     proprec->bufadr(), ISEQUAL);
	res.iserrno = iserrno;
	if (res.result == -1) {
		if (iserrno != ENOREC && iserrno != EENDFILE) {
			LOG_ERR(iserrno, "isstart failed");
			return (&res);
		}
		// no record found, no sessions on this doc node
	} else {
		// check to make sure this session is not already registered
		for (;;) {
			res.result = isread(isfd, proprec->bufadr(), ISNEXT);
			if (res.result == -1) {
				if (iserrno != ENOREC && iserrno != EENDFILE) {
					LOG_ERR(iserrno, "isread failed");
					return (&res);
				}
				break;
			}
			proprec->set_reclength(isreclen);
			if (proprec->propname() != filejoin_prop) {
				// ran past the session prop
				break;
			}
			if (*(proprec->oidkey()) != *oidkey) {
				// ran past our key
				break;
			}
			if (sessionid == proprec->value()) {
				// already here so we're done
				res.result = 0;
				return (&res);
			}
		}
	}
	// need to add this session to the doc node
	proprec->set_oidkey(oidkey);
	proprec->set_propname(filejoin_prop);
	proprec->set_value(sessionid);
	isreclen = proprec->reclength();
	res.result = iswrite(isfd, proprec->bufadr());
	if (res.result == -1) {
		LOG_ERR(iserrno, "iswrite failed");
		res.iserrno = iserrno;
		return (&res);
	}
	_tt_update_modtime(isfd, argp->key, argp->key_len, oidkey, res);
	return (&res);
}

_Tt_isam_results *
_tt_delsession_1(_Tt_session_args *argp)
{
	_Tt_string keystring((unsigned char *)argp->oidkey.oidkey_val,
			     argp->oidkey.oidkey_len);
	_Tt_key_ptr oidkey(new _Tt_key(keystring));
	_Tt_string sessionid((unsigned char *)argp->session.session_val,
			     argp->session.session_len);
	int isfd = argp->isfd;
	_Tt_string filejoin_prop(_TT_FILEJOIN_PROPNAME);

	if (!_tt_check_stale_isfd(isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	}
	// Start reading session props
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(oidkey);
	proprec->set_propname(filejoin_prop);
	res.result = isstart(isfd, argp->key, argp->key_len,
			     proprec->bufadr(), ISEQUAL);
	res.iserrno = iserrno;
	if (res.result == -1) {
		LOG_ERR(iserrno, "isstart failed");
		return (&res);
	}
	// look for this session
	for (;;) {
		res.result = isread(isfd, proprec->bufadr(), ISNEXT);
		if (res.result == -1) {
			LOG_ERR(iserrno, "isread failed");
			break;
		}
		proprec->set_reclength(isreclen);
		if (proprec->propname() != filejoin_prop) {
			// ran past the session prop
			break;
		}
		if (*(proprec->oidkey()) != *oidkey) {
			// ran past our key
			break;
		}
		if (sessionid == proprec->value()) {
			// we found it, now delete it
			res.result = isdelcurr(isfd);
			if (res.result == -1) {
				LOG_ERR(iserrno, "isdelcurr failed");
				res.iserrno = iserrno;
				return (&res);
			}
			break;
		}
	}
	_tt_update_modtime(isfd, argp->key, argp->key_len, oidkey, res);
	return (&res);
}

_Tt_spec_props *
_tt_gettype_1(_Tt_spec_props *argp)
{
	static _Tt_spec_props res;
	static _Tt_prop props;

	_Tt_string keystring((unsigned char *)argp->oidkey.oidkey_val,
			     argp->oidkey.oidkey_len);
	_Tt_key_ptr oidkey(new _Tt_key(keystring));
	_Tt_string propname((unsigned char *)argp->props.props_val[0].propname.propname_val,
			    argp->props.props_val[0].propname.propname_len);
	int isfd = argp->isfd;

	if (!_tt_check_stale_isfd(isfd)) {
		res.result = -1;
		res.iserrno = ERPC;
		if (DM_DEBUG(1)) {
			LOG_ERR(-1, "Stale isfd found");
		}
	}
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(oidkey);
	proprec->set_propname(propname);
	res.result = isstart(isfd, argp->key, argp->key_len,
			     proprec->bufadr(), ISEQUAL);
	res.iserrno = iserrno;
	if (res.result == -1) {
		LOG_ERR(iserrno, "isstart failed");
		return (&res);
	}
	res.result = isread(isfd, proprec->bufadr(), ISNEXT);
	if (res.result == -1) {
		LOG_ERR(iserrno, "isread failed");
		return (&res);
	}
	proprec->set_reclength(isreclen);
	res.props.props_len = 1;
	res.props.props_val = &props;
	props.value.value_val = (char *)proprec->value();
	props.value.value_len = proprec->value().len();
	props.recnum = 0;
	props.propname.propname_val = 0;
	props.propname.propname_len = 0;
	res.iserrno = iserrno;
	return (&res);
}

int
cached_isopen(const char *filepath, int mode)
{
	// First search for an available open isfd for this file,
	// reuse it if found.

	int i, isfd, lru_fd;
	_Tt_string fp(filepath);
	_Tt_db_info *p;

	for (i=0; i<_TT_MAX_ISFD; i++) {

		p = _tt_db_table+i;
		if (!p->client_has_open &&
		    p->db_path == fp &&
		    p->open_mode == mode) {
			p->client_has_open = 1;
			p->reftime = _tt_refclock++;
			if (DM_DEBUG(4)) {
				char buf[250];
				sprintf(buf,
					"Reusing open fd for %.100s,"
					" isfd = %d",
					filepath, i);
				LOG_ERR(iserrno,buf);
			}
			return i;
		}
	}

	// No suitable reusable isfd was found.  Try opening a new one.
	// If we can't open one because they're all in use (ETOOMANY),
	// close the least-recently-used one and try opening again.

	for (;;) {
		isfd = isopen(filepath, mode);
		if (isfd!=-1) {
			// Opened fine.
			if (DM_DEBUG(4)) {
				char buf[250];
				sprintf(buf,
					"Actual open of %.100s,"
					" isfd = %d",
					filepath, isfd);
				LOG_ERR(iserrno,buf);
			}
			p = _tt_db_table+isfd;
			p->db_path = fp;
			p->open_mode = mode;
			p->client_has_open = 1;
			p->server_has_open = 1;
			p->reftime = _tt_refclock++;
			return isfd;
		} else if (iserrno!=ETOOMANY) {
			// some REAL problem..
			return isfd;
		}
		// find the least-recently-used isfd and close it.
		// Note that any fd a client has open is considered
		// more recently used than any fd a client doesn't have
		// open; this prevents us from giving away fd's a client
		// thinks it has open, unless we're really in desparate
		// straits.  It would be nice to completely decouple the
		// "fd" numbers we hand back from the isfd's, so that
		// stale fd's could be more reliably distinguished.

		lru_fd = -1;

		for (i = 0; i<_TT_MAX_ISFD; i++) {
			if (!_tt_db_table[i].server_has_open) {
				// we never opened this one, so we better
				// not close it.
				continue;
			}
			if (lru_fd < 0) {
				lru_fd = i;
			}
			if (_tt_db_table[i].reftime<
				   _tt_db_table[lru_fd].reftime) {
				// this entry is older, check open status
				if (_tt_db_table[lru_fd].client_has_open ||
				    !_tt_db_table[i].client_has_open) {
					lru_fd = i;
				}
			} else {
				// this entry is newer, but still check
				// open status
				if (_tt_db_table[lru_fd].client_has_open &&
				    !_tt_db_table[i].client_has_open) {
					lru_fd = i;
				}
			}
		}

		if (DM_DEBUG(4)) {
			char buf[250];
			sprintf(buf,
				"Kicking %.100s out of fd cache,"
				" isfd = %d",
				(char *)(_tt_db_table[lru_fd].db_path),
				lru_fd);
			LOG_ERR(iserrno,buf);
		}
		isclose(lru_fd);


		// mark cache entry invalid in case open fails.

		_tt_db_table[lru_fd].client_has_open = 0;
		_tt_db_table[lru_fd].server_has_open = 0;
		_tt_db_table[lru_fd].db_path = "";
	}
}

int
cached_isclose(int isfd)
{
	int isrc;

	if (!_tt_db_table[isfd].server_has_open) {
		// The open was not cached (perhaps because it was an
		// isbuild instead of an isopen.)  So do a real
		// close.
		isrc = isclose(isfd);

		// mark cache entry invalid (it probably was already.)

		_tt_db_table[isfd].client_has_open = 0;
		_tt_db_table[isfd].server_has_open = 0;
		_tt_db_table[isfd].db_path = "";

		return isrc;
	}


	// Ensure everything gets written out.

	isrc = isfsync(isfd);

	// Mark cache entry as reusable

	_tt_db_table[isfd].client_has_open = 0;
	return isrc;
}

#endif /* _TT_DBSERVER */
