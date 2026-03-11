/*
 *
 * mp_typedb.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <fcntl.h>
#include <tt_options.h>
#include <mp/mp_arg.h>
#include <mp/mp_mp.h>
#include <mp/mp_otype.h>
#include <mp/mp_ptype.h>
#include <mp/mp_typedb.h>
#include <sys/stat.h>
#include <mp/mp_ce_attrs.h>
#ifdef OPT_CLASSING_ENGINE
#	include <desktop/ce.h>
#	include <desktop/ce_err.h>
#endif
#include <stdlib.h>
#include <unistd.h>
#include <util/tt_enumname.h>
#include <util/tt_global_env.h>
#include <util/tt_xdr_version.h>

enum _Tt_typedb_flags {
	_TT_TYPEDB_USER,
	_TT_TYPEDB_SYSTEM,
	_TT_TYPEDB_NETWORK,
	_TT_TYPEDB_XDR_MODE,
	_TT_TYPEDB_LOCKED
};

#ifdef OPT_CLASSING_ENGINE
#	ifdef OPT_DLOPEN_CE
#		include <util/tt_ldpath.h>
#		include <dlfcn.h>

typedef void *(*_Tt_cefn_ptr)(...);
struct {
	_Tt_cefn_ptr	ce_abort_write;
	_Tt_cefn_ptr	ce_add_attribute;
	_Tt_cefn_ptr	ce_add_entry;
	_Tt_cefn_ptr	ce_add_namespace;
	_Tt_cefn_ptr	ce_alloc_entry;
	_Tt_cefn_ptr	ce_alloc_ns_entry;
	_Tt_cefn_ptr	ce_begin;
	_Tt_cefn_ptr	ce_commit_write;
	_Tt_cefn_ptr	ce_get_attribute;
	_Tt_cefn_ptr	ce_get_attribute_id;
	_Tt_cefn_ptr	ce_get_attribute_name;
	_Tt_cefn_ptr	ce_get_attribute_type;
	_Tt_cefn_ptr	ce_get_entry_db_info;
	_Tt_cefn_ptr	ce_get_namespace_id;
	_Tt_cefn_ptr	ce_map_through_attrs;
	_Tt_cefn_ptr	ce_map_through_entries;
	_Tt_cefn_ptr	ce_remove_entry;
	_Tt_cefn_ptr	ce_start_write;
} _tt_celib;	
#		define CALLCE(fn) (*_tt_celib . fn)
#	else
#		define CALLCE(fn) fn
#	endif				// OPT_DLOPEN_CE
/*
 * Handle to the Type namespace
 */
static CE_NAMESPACE	_ce_type_ns = (CE_NAMESPACE)0;
/* 
 * Set of CE attributes used to avoid having to do string comparisons for
 * string fields in the CE databases. Each CE namespace assigns unique
 * numeric ids to all attribute names in order to provide a cheap way for
 * clients to compare against attribute names.
 */
static CE_ATTRIBUTE	_tt_attrs[_TT_CE_ATTR_LAST];
static CE_NAMESPACE	_ce_write_ns = (CE_NAMESPACE)0;
#endif				// OPT_CLASSING_ENGINE

#ifdef OPT_CLASSING_ENGINE
_Tt_typedb::
_Tt_typedb(char *ce_dir)
{
	_ce_dir = ce_dir;
#else
_Tt_typedb::
_Tt_typedb(char * /* ce_dir */)
{
#endif
	_flags = 0;
	ptable = new _Tt_ptype_table(_tt_ptype_ptid);
	otable = new _Tt_otype_table(_tt_otype_otid);
	user_db = (char *)0;
	system_db = (char *)0;
	network_db = (char *)0;
}


_Tt_typedb::
~_Tt_typedb()
{
}


bool_t _Tt_typedb::
xdr(XDR *xdrs)
{
	_Tt_xdr_version	xvers(1);

	return(ptable.xdr(xdrs) && otable.xdr(xdrs));
}



/* 
 * Check whether the xdr types file is up to date relative to the source
 * type files.  Since the primary type file may have include files, we must
 * check all of them, using the dependency file produced by cpp
 */
static int
is_newer(char *srcfl, char *xdrfl)
{
	class stat	xdrbuf;
	class stat	srcbuf;

	if (stat(xdrfl, &xdrbuf) < 0) {
		return 0;
	}
	if (stat(srcfl, &srcbuf) < 0) {
		return 0;
	}
	if (srcbuf.st_mtime > xdrbuf.st_mtime) {
		// source file is newer
		return 1;
	}
	// now check all of the include files from the cpp dependency file
	_Tt_string depsfl(srcfl);
	depsfl = depsfl.cat(".deps");
	FILE *deps = fopen((char *)depsfl, "r");
	if (deps == (FILE *)0) {
		if (! _tt_global->silent) {
			fprintf(stderr,
				"Warning: no types dependency file `%s`\n",
				(char *)depsfl);
		}
		// no dependency file
		return 0;
	}
	fgetc(deps);  // read the beginning colon
	int i, ch;
	char incfl[1024];
	for (i = 0; (ch = fgetc(deps)) != EOF;) {
		if (ch == ' ' || ch == '\n' || ch == '\t') {
			if (i == 0) {
				continue;
			}
			// got a file name
			incfl[i] = '\0';  // zero terminate file name
			if (stat(incfl, &srcbuf) < 0) {
				// file is missing?  then out of date
				fclose(deps);
				return 1;
			}
			if (srcbuf.st_mtime > xdrbuf.st_mtime) {
				// source file is newer
				if (! _tt_global->silent) {
					fprintf(stderr, "Include file `%s` has been changed\n",
						incfl);
				}
				fclose(deps);
				return 1;
			}
			i = 0;
		} else if (i > 1023) {
			// dependency file must be corrupted, just return
			if (! _tt_global->silent) {
				fprintf(stderr, "Dependency file appears corrupted - `%s`\n",
					(char *)depsfl);
			}
			fclose(deps);
			return 0;
		} else {
			incfl[i++] = ch;
		}
	}
	// check for last file before EOF
	if (i > 0) {
		incfl[i] = '\0';
		if (stat(incfl, &srcbuf) < 0) {
			// file is missing?  then out of date
			fclose(deps);
			return 1;
		}
		if (srcbuf.st_mtime > xdrbuf.st_mtime) {
			// source file is newer
			fclose(deps);
			return 1;
		}
	}
	fclose(deps);
	return 0;
}


static int
map_xdr_dbpaths(_Tt_string &udb, _Tt_string &sdb, _Tt_string &ndb)
{
	_Tt_string	path = getenv("CEPATH");
	_Tt_string	uhome;
	_Tt_string	thome;
	int		n;

	if (! path.len()) {
		uhome = getenv("HOME");
		thome = getenv("TTHOME");
		udb = uhome.cat("/.tt/types.xdr");
		sdb = "/etc/tt/types.xdr";
		if (thome.len()) {
			ndb = thome.cat("/tt/types.xdr");
		} else {
			ndb = (char *)0;
		}
	} else {
		// parse the user:system:network from path variable
		n = path.index(':');
		if (n == -1) {
			udb = path;
			sdb = (char *)0;
			ndb = (char *)0;
		} else {
			udb = path.left(n);
			path = path.right(path.len() - n - 1);

			n = path.index(':');
			if (n == -1) {
				sdb = path;
				ndb = (char *)0;
			} else {
				sdb = path.left(n);
				path = path.right(path.len() - n - 1);

				n = path.index(':');
				if (n != -1) {
					ndb = (char *)0;
				} else {
					ndb = path;
				}
			}
		}
	}

	return(1);
}


static Tt_status
init_xdr_from(_Tt_string dbpath, _Tt_typedb_ptr &tdb)
{
        class stat		s;
	XDR			xdrs;
	FILE			*f;
	_Tt_string		dbpath_src;
	int			n, version;

	n = dbpath.rindex('.');
	if (n != -1) {
		dbpath_src = dbpath.mid(0, n);
	} else {
		dbpath_src = (char *)0;
	}
	if (f = fopen((char *)dbpath, "r")) {
		if (! _tt_global->silent) {
//  Nice idea, but doesn't work well in practice
//			if (dbpath_src.len()) {
//				if (is_newer((char *)dbpath_src,(char *)dbpath)) {
//					fprintf(stderr,"Warning: %s (or one of its include files) is more recent than %s\n",
//						(char *)dbpath_src, (char *)dbpath);
//				}
//			}
		}
		xdrstdio_create(&xdrs, f, XDR_DECODE);
		if (! xdr_int(&xdrs, &version)) {
			fclose(f);
			return(TT_ERR_INTERNAL);
		}
		if (version != _TT_TYPES_XDR_VERSION) {
			fclose(f);
			return(TT_ERR_NO_MATCH);
		}
		if (! tdb.xdr(&xdrs)) {
			fclose(f);
			return(TT_ERR_INTERNAL);
		}
		fclose(f);
	} else if (!_tt_global->silent && stat((char *)dbpath_src, &s) == 0) {
		fprintf(stderr,"Warning: %s not compiled.\n",
			(char *)dbpath_src);
	}

	return(TT_OK);
}


Tt_status _Tt_typedb::
init_xdr(char *xdb)
{
	_Tt_typedb_ptr		tmpdb;
	Tt_status		status;
	
	if (! map_xdr_dbpaths(user_db, system_db, network_db)) {
		fprintf(stderr,	"%s: bad CEPATH format\n",
			(char *)_tt_global->progname);
		return(TT_ERR_INTERNAL);
	}

	_flags |= (1<<_TT_TYPEDB_XDR_MODE);
	
	// type files are read in in reverse order of CEPATH
	// variable so that entries in databases to the left
	// of others in CEPATH shadow those to the right.
	
	if (xdb == (char *)0 || !strcmp(xdb,"network")) {
		if (network_db.len()) {
			status = init_xdr_from(network_db, tmpdb);
			if (status != TT_OK) {
				return(status);
			}
			_flags |= (1<<_TT_TYPEDB_NETWORK);
		} else if (xdb != (char *)0) {
			fprintf(stderr,"%s: network db undefined\n",
				(char *)_tt_global->progname);
			return(TT_ERR_INTERNAL);
		}
	}
	
	if (xdb == (char *)0 || !strcmp(xdb,"system")) {
		if (system_db.len()) {
			status = init_xdr_from(system_db, tmpdb);
			if (status != TT_OK) {
				return(status);
			}
			_flags |= (1<<_TT_TYPEDB_SYSTEM);
		} else if (xdb != (char *)0) {
			fprintf(stderr,"%s: system db undefined\n",
				(char *)_tt_global->progname);
			return(TT_ERR_INTERNAL);
		}
	}
	
	if (xdb == (char *)0 || !strcmp(xdb,"user")) {
		if (user_db.len()) {
			status = init_xdr_from(user_db, tmpdb);
			if (status != TT_OK) {
				return(status);
			}
			_flags |= (1<<_TT_TYPEDB_USER);
		} else if (xdb != (char *)0) {
			fprintf(stderr,"%s: user db undefined\n",
				(char *)_tt_global->progname);
			return(TT_ERR_INTERNAL);
		}
	}
	
	if (!tmpdb.is_null()) {
		if (!tmpdb->ptable.is_null()) {
			ptable = tmpdb->ptable;
		}
		if (!tmpdb->otable.is_null()) {
			otable = tmpdb->otable;
		}
	}
	
	return(TT_OK);
}

#ifdef OPT_CLASSING_ENGINE
static void
print_ce_error(int ce_err)
{
	fprintf(stderr,"Received Classing Engine error %d (", ce_err);
	switch (ce_err) {
	      case CE_ERR_INTERNAL_ERROR:
		fprintf(stderr, "Internal Error");
		break;
	      case CE_ERR_ERROR_READING_DB:
		fprintf(stderr, "Error reading db");
		break;
	      case CE_ERR_WRITE_IN_PROGRESS:
		fprintf(stderr,"Write in progress");
		break;
	      case CE_ERR_DB_NOT_LOADED:
		fprintf(stderr,"Db not loaded");
		break;
	      case CE_ERR_WRITE_NOT_STARTED:
		fprintf(stderr,"Write not started");
		break;
	      case CE_ERR_NAMESPACE_EXISTS:
		fprintf(stderr,"Namespace exists");
		break;
	      case CE_ERR_NAMESPACE_NOT_EMPTY:
		fprintf(stderr,"Namespace not empty");
		break;
	      case CE_ERR_NAMESPACE_DOES_NOT_EXIST:
		fprintf(stderr,"Namespace does not exist");
		break;
	      case CE_ERR_NS_ENTRY_EXISTS:
		fprintf(stderr,"Namespace entry already exists");
		break;
	      case CE_ERR_ENTRY_NOT_ALLOCED:
		fprintf(stderr,"Namespace entry not allocated");
		break;
	      case CE_ERR_ATTRIBUTE_EXISTS:
		fprintf(stderr,"Namespace attribute already exists");
		break;
	      case CE_ERR_NO_MEMORY:
		fprintf(stderr,"No memory");
		break;
	      case CE_ERR_NO_PERMISSION_TO_WRITE:
		fprintf(stderr,"Permission to write denied");
		break;
	      case CE_ERR_WRONG_ARGUMENTS:
		fprintf(stderr,"Wrong arguments");
		break;
	      case CE_ERR_ERROR_WRITING_DB:
		fprintf(stderr,"Error writing db");
		break;
	      case CE_ERR_OPENING_DB:
		fprintf(stderr,"Error opening db");
		break;
	      case CE_ERR_DB_LOCKED:
		fprintf(stderr,"Db locked");
		break;
	      case CE_ERR_ERROR_OPENING_FILE:
		fprintf(stderr,"Error opening file");
		break;
	      case CE_ERR_WRONG_DATABASE_VERSION:
		fprintf(stderr,"Database version mismatch");
		break;
	      case CE_ERR_UNKNOWN_DATABASE_NAME:
		fprintf(stderr,"Unknown database name");
		break;
	      case CE_ERR_BAD_DATABASE_FILE:
		fprintf(stderr,"Bad database file");
		break;
	      default:
		fprintf(stderr,"Unknown error");
		break;
	}
	fprintf(stderr,")\n");
}
#endif				// OPT_CLASSING_ENGINE


int _Tt_typedb::
abort_write()
{
#ifdef OPT_CLASSING_ENGINE
	if (_flags&(1<<_TT_TYPEDB_XDR_MODE)) {
#endif

		(void)unlink((char *)_lock_file);
		return(1);

#ifdef OPT_CLASSING_ENGINE
	} else {
		int	   ce_err;

		ce_err = (int)CALLCE(ce_abort_write)(0);

		return(ce_err != 0);
	}
#endif				// !OPT_CLASSING_ENGINE
}


int _Tt_typedb::
remove_otype(_Tt_string otid)
{
	_Tt_otype_ptr	ot = otable->lookup(otid);

	if (ot.is_null()) {
		return(1);
	}

#ifdef OPT_CLASSING_ENGINE
	char		*db_name, *db_path;

	if (! (_flags&(1<<_TT_TYPEDB_XDR_MODE))) {
		int				ce_err;
		_Tt_signature_list_cursor	sigs;

		ce_err = (int)CALLCE(ce_remove_entry)(_ce_type_ns,
						      (CE_ENTRY)ot->ce_entry);
		sigs.reset(ot->_osigs);
		while (ce_err == 0 && sigs.next()) {
			ce_err = (int)CALLCE(ce_get_entry_db_info)(_ce_type_ns,
							      (CE_ENTRY)sigs->ce_entry,
							      &db_name, &db_path);
			if (ce_err==0 && _ce_dir==db_name) {
				ce_err = (int)CALLCE(ce_remove_entry)(_ce_type_ns,
								 (CE_ENTRY)sigs->ce_entry);
			}
		}
		sigs.reset(ot->_hsigs);
		while (ce_err == 0 && sigs.next()) {
			ce_err = (int)CALLCE(ce_get_entry_db_info)(_ce_type_ns,
							      (CE_ENTRY)sigs->ce_entry,
							      &db_name, &db_path);
			if (ce_err==0 && _ce_dir==db_name) {
				ce_err = (int)CALLCE(ce_remove_entry)(_ce_type_ns,
								 (CE_ENTRY)sigs->ce_entry);
			}
		}
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(0);
		}
	}
#endif				// OPT_CLASSING_ENGINE

	otable->remove(otid);
	return(1);
}


int _Tt_typedb::
remove_ptype(_Tt_string ptid)
{
	_Tt_ptype_ptr	pt = ptable->lookup(ptid);

	if (pt.is_null()) {
		return(1);
	}

#ifdef OPT_CLASSING_ENGINE
	char		*db_name, *db_path;

	if (! (_flags&(1<<_TT_TYPEDB_XDR_MODE))) {
		int				ce_err;
		_Tt_signature_list_cursor	sigs;

		ce_err = (int)CALLCE(ce_remove_entry)(_ce_type_ns,
						 (CE_ENTRY)pt->ce_entry);
		sigs.reset(pt->_osigs);
		while (ce_err==0 && sigs.next()) {
			ce_err = (int)CALLCE(ce_get_entry_db_info)(_ce_type_ns,
							      (CE_ENTRY)sigs->ce_entry,
							      &db_name, &db_path);
			if (ce_err==0 && _ce_dir==db_name) {
				ce_err = (int)CALLCE(ce_remove_entry)(_ce_type_ns,
								 (CE_ENTRY)sigs->ce_entry);
			}
		}
		sigs.reset(pt->_hsigs);
		while (ce_err==0 && sigs.next()) {
			ce_err = (int)CALLCE(ce_get_entry_db_info)(_ce_type_ns,
							      (CE_ENTRY)sigs->ce_entry,
							      &db_name, &db_path);
			if (ce_err==0 && _ce_dir==db_name) {
				ce_err = (int)CALLCE(ce_remove_entry)(_ce_type_ns,
								 (CE_ENTRY)sigs->ce_entry);
			}
		}
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(0);
		}
	}
#endif				// OPT_CLASSING_ENGINE

	ptable->remove(ptid);
	return(1);
}


int _Tt_typedb::
insert(_Tt_ptype_ptr &pt)
{

	ptable->insert(pt);


#ifndef OPT_CLASSING_ENGINE
	return(1);
#else	
	if (_flags&(_TT_TYPEDB_XDR_MODE)) {
		return(1);
	}

	int				ce_err;
	_Tt_signature_list_cursor	sigs;

	pt->ce_entry = make_ce_entry(pt);
	ce_err = (int)CALLCE(ce_add_entry)(_ce_write_ns, pt->ce_entry);
	sigs.reset(pt->_osigs);
	while (ce_err==0 && sigs.next()) {
		if (sigs->otid().len()) {
			continue;
		}
		sigs->ce_entry = (void *)make_ce_entry(*sigs);
		if (sigs->ce_entry == (void *)0) {
			return(0);
		}
		ce_err = (int)CALLCE(ce_add_entry)(_ce_write_ns,
					      (CE_ENTRY)sigs->ce_entry);
	}
	sigs.reset(pt->_hsigs);
	while (ce_err==0 && sigs.next()) {
		if (sigs->otid().len()) {
			continue;
		}
		sigs->ce_entry = (void *)make_ce_entry(*sigs);
		if (sigs->ce_entry == (void *)0) {
			return(0);
		}
		ce_err = (int)CALLCE(ce_add_entry)(_ce_write_ns,
					      (CE_ENTRY)sigs->ce_entry);
	}
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(0);
	}

	return(1);
#endif				// !OPT_CLASSING_ENGINE

}


int _Tt_typedb::
insert(_Tt_otype_ptr &ot)
{

	otable->insert(ot);

#ifndef OPT_CLASSING_ENGINE
	return(1);
#else	
	if (_flags&(_TT_TYPEDB_XDR_MODE)) {
		return(1);
	}

	int				ce_err;
	_Tt_signature_list_cursor	sigs;

	ot->ce_entry =  make_ce_entry(ot);
	if (ot->ce_entry == (void *)0) {
		return(0);
	}
	ce_err = (int)CALLCE(ce_add_entry)(_ce_write_ns, ot->ce_entry);
	sigs.reset(ot->_osigs);
	while (ce_err==0 && sigs.next()) {
		sigs->ce_entry = (void *)make_ce_entry(*sigs);
		if (sigs->ce_entry == (void *)0) {
			return(0);
		}
		ce_err = (int)CALLCE(ce_add_entry)(_ce_write_ns,
					      (CE_ENTRY)sigs->ce_entry);
	}
	sigs.reset(ot->_hsigs);
	while (ce_err==0 && sigs.next()) {
		sigs->ce_entry = (void *)make_ce_entry(*sigs);
		if (sigs->ce_entry == (void *)0) {
			return(0);
		}
		ce_err = (int)CALLCE(ce_add_entry)(_ce_write_ns,
					      (CE_ENTRY)sigs->ce_entry);
	}
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(0);
	}

	return(1);
#endif				// !OPT_CLASSING_ENGINE
}

#ifdef OPT_CLASSING_ENGINE
int _Tt_typedb::
begin_write(_Tt_string db)
{
#else
int _Tt_typedb::
begin_write(_Tt_string /* db */)
{
#endif

#ifdef OPT_CLASSING_ENGINE
	if (! (_flags&(1<<_TT_TYPEDB_XDR_MODE))) {
		CE_ENTRY	cn;
		int		ce_err;
		int		i;
		_Tt_string	val;
		int		namespace_created = 0;

		ce_err = (int)CALLCE(ce_start_write)((char *)db);
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(0);
		}
		ce_err = (int)CALLCE(ce_add_namespace)(TT_NS_NAME, &_ce_write_ns);
		switch (ce_err) {
		      case 0:
			// namespace not already there add it
			ce_err = (int)CALLCE(ce_alloc_ns_entry)(_ce_write_ns, &cn);
			if (ce_err != 0) {
				print_ce_error(ce_err);
				return(0);
			}
			val = "$CEPATH/tns_mgr.so";
			ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
							  "NS_MANAGER",
							  "string",
							  val, val.len());
			for (i=0; ce_err == 0 && i < _TT_CE_ATTR_LAST; i++) {
				ce_err = (int)CALLCE(ce_alloc_entry)(_ce_write_ns,
								&cn);
				if (ce_err != 0) {
					break;
				}
				val = "$CEPATH/tns_mgr.so";
				ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns,
								  &cn,
								  _tt_ce_attr_string((_Tt_ce_attr)i), "string", "attr", strlen("attr"));
			}
			if (ce_err != 0) {
				print_ce_error(ce_err);
				return(0);
			}
			namespace_created = 1;
			// fall into next case
		      case CE_ERR_NAMESPACE_EXISTS:
			if (!namespace_created) {
				_ce_write_ns = _ce_type_ns;
			}
			_ce_dir = db;
			return(1);
		      default:
			print_ce_error(ce_err);
			break;
		}

		return(0);
	}
#endif				// OPT_CLASSING_ENGINE

	int		n;
	_Tt_string	path;

	// acquire a write lock
	if (_flags&(1<<_TT_TYPEDB_USER)) {
		path = user_db;
	} else if (_flags&(1<<_TT_TYPEDB_SYSTEM)) {
		path = system_db;
	} else if (_flags&(1<<_TT_TYPEDB_NETWORK)) {
		path = network_db;
	}

	n = path.rindex('/');
	if (n == -1) {
		_lock_file = "./.tt_lock";
	} else {
		_lock_file = (path.mid(0,n)).cat("/.tt_lock");
	}
	n = 0;
	while (open((char *)_lock_file, O_WRONLY|O_CREAT|O_EXCL, 511) == -1) {
		if (n++ == 5) {
			_flags &= ~(1<<_TT_TYPEDB_LOCKED);
			fprintf(stderr,"Can't acquire lock file '%s'\n",
				(char *)_lock_file);
			return(0);
		}
		fprintf(stderr,"Waiting on lock file '%s'\n",
			(char *)_lock_file);
		sleep(2);
	}
	_flags |= (1<<_TT_TYPEDB_LOCKED);
	return(1);
}


int _Tt_typedb::
end_write()
{
#ifdef OPT_CLASSING_ENGINE
	if (! (_flags&(1<<_TT_TYPEDB_XDR_MODE))) {
		int	ce_err = (int)CALLCE(ce_commit_write)(0);

		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(0);
		}

		return(1);
	}
#endif				// OPT_CLASSING_ENGINE

	FILE			*f;
	XDR			xdrs;
	_Tt_string		dbpath;
	_Tt_string		dbpath_tmp;
	int			status = 1;
	_Tt_typedb_ptr		tdb_ptr = this;
	int			version;

	if (!(_flags&(1<<_TT_TYPEDB_LOCKED))) {
		return(0);
	}
	if (_flags&(1<<_TT_TYPEDB_USER)) {
		dbpath = user_db;
	} else if (_flags&(1<<_TT_TYPEDB_SYSTEM)) {
		dbpath = system_db;
	} else if (_flags&(1<<_TT_TYPEDB_NETWORK)) {
		dbpath = network_db;
	}
	dbpath_tmp = dbpath.cat("_tmp");
	if (!(f=fopen((char *)dbpath_tmp,"w"))) {
		fprintf(stderr,	"Couldn't open %s for writing.\n",
			(char *)dbpath_tmp);
		(void)unlink((char *)_lock_file);
		return(0);
	}
	xdrstdio_create(&xdrs, f, XDR_ENCODE);
	version = _TT_TYPES_XDR_VERSION;
	if (! xdr_int(&xdrs, &version)) {
		fclose(f);
		return(TT_ERR_INTERNAL);
	}
	if (! tdb_ptr.xdr(&xdrs)) {
		fprintf(stderr,	"Couldn't encode database.\n");
		fclose(f);
		(void)unlink((char *)dbpath_tmp);
		(void)unlink((char *)_lock_file);
		return(0);
	}
	fclose(f);
	
	status = (0 == rename((char *)dbpath_tmp, (char *)dbpath));
	(void)unlink((char *)_lock_file);
	(void)unlink((char *)dbpath_tmp);
	if (status) {
		if (! _tt_global->silent) {
			printf("Overwrote %s\n", (char *)dbpath);
		}
	} else {
		fprintf(stderr,"Rename of %s to %s failed.\n",
			(char *)dbpath_tmp, (char *)dbpath);
	}
	return(status);
}

#ifdef OPT_CLASSING_ENGINE
void * _Tt_typedb::
make_ce_entry(_Tt_ptype_ptr &pt)
{
	CE_ENTRY			cn;
	int				ce_err;
	const char			*val;
	int				len;
	_Tt_ptype_prop_list_cursor	props;

	ce_err = (int)CALLCE(ce_alloc_entry)(_ce_write_ns, &cn);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}
	val = (char *)pt->ptid();
	len = pt->ptid().len();
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
				  _tt_ce_attr_string(_TYPE_NAME),
				  _tt_ce_attr_string(_TT_TOOLTALK_PTYPE),
				  val, len);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}
	val = _tt_ce_attr_string(_TT_TOOLTALK_PTYPE);
	len = strlen(val);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_TOOLTALK_TYPE),
					  "string", val,len);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}
	props.reset(pt->_props);
	while (props.next()) {
		val = (char *)props->value();
		len = props->value().len();
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
						  (char *)props->name(),
						  "string", val, len);
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}
	}

	return((void *)cn);
}


void * _Tt_typedb::
make_ce_entry(_Tt_otype_ptr &ot)
{
	CE_ENTRY			cn;
	int				ce_err;
	_Tt_string_list_cursor		anc;
	const char		       *val;
	int				len;

	ce_err = (int)CALLCE(ce_alloc_entry)(_ce_write_ns, &cn);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return((void *)0);
	}
	val = (char *)ot->_otid;
	len = ot->_otid.len();
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TYPE_NAME),
					  _tt_ce_attr_string(_TT_TOOLTALK_OTYPE),
					  val, len);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return((void *)0);
	}	
	val = _tt_ce_attr_string(_TT_TOOLTALK_OTYPE);
	len = strlen(val);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_TOOLTALK_TYPE),
					  "string", val, len);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return((void *)0);
	}
	if (! ot->_ancestors.is_null()) {
		anc.reset(ot->_ancestors);
		while (anc.next()) {
			val = (char *)*anc;
			len = strlen(val);
			ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
							  _tt_ce_attr_string(_TT_PARENT),
							  "string",val, len);

			if (ce_err != 0) {
				print_ce_error(ce_err);
				return(void *)0;
			}
		}
	}

	return((void *)cn);
}



void * _Tt_typedb::
make_ce_entry(_Tt_signature_ptr &st)
{
	CE_ENTRY		cn;
	int			ce_err;
	_Tt_arg_list_cursor	argc;
	_Tt_string		val;
	const char	       *name;
	Tt_mode			amode;

	ce_err = (int)CALLCE(ce_alloc_entry)(_ce_write_ns, &cn);
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}
	if (st->_mangled_args.len() == 0) {
		st->_mangled_args = "_";
		argc.reset(st->_args);
		while (argc.next()) {
			amode = argc->mode();
			st->_mangled_args = st->_mangled_args.cat(_tt_enumname(amode)).cat(argc->type()).cat("_");
		}
	}

	val = ((st->_otid.len()) ? st->_otid : st->_ptid);
	val = val.cat("::").cat(st->_op).cat(st->_mangled_args);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TYPE_NAME),
					  _tt_ce_attr_string(_TT_TOOLTALK_TYPE),
					  (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}
	val = _tt_ce_attr_string(_TT_TOOLTALK_SIGNATURE);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_TOOLTALK_TYPE),
					  "string", (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}

	val = st->_op;
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_OP),
					  "string", (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}

	val = _tt_enumname(st->_pattern_category);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_CATEGORY),
					  "string", (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}

	argc.reset(st->_args);
	int argn=0;
	_Tt_string	argc_type;
	char *attrname =
	  (char *)malloc(strlen(_tt_ce_attr_string(_TT_ARG)) + 5);
	char *attrnamenum = attrname+strlen(_tt_ce_attr_string(_TT_ARG));
	strcpy(attrname,_tt_ce_attr_string(_TT_ARG));

	while (argc.next()) {
		sprintf((char *)attrnamenum, "%d", argn);
		val = _tt_enumname(argc->mode());
		argc_type = argc->type();
		val = val.cat(" ").cat(argc_type).cat(" ").cat(argc->name());
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
						       attrname,
						       "string",
						       (char *)val, val.len());
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}
		argn++;
	}
	free(attrname);

	name = ((st->_otid.len()) ? _tt_ce_attr_string(_TT_MSET_SCOPE) :
		_tt_ce_attr_string(_TT_SCOPE));
	val = _tt_enumname(st->_scope);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn, name, "string",
					  (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}

	val = _tt_enumname(st->_message_class);
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_CLASS),
					  "string", (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}
	_Tt_string attr_typename = "string";
	switch (st->_reliability) {
	    case TT_START+TT_QUEUE:
#ifdef NOT_BACKWARD_COMPATIBLE
		val = _tt_ce_attr_string( _TT_START );
		val = val.cat( "+" ).cat( _tt_ce_attr_string( _TT_QUEUE ));
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
						  _tt_ce_attr_string(_TT_MSET_DISPOSITION),
						  (char *)attr_typename,
						  (char *)val, val.len());
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}
		break;
#else
		//
		// Version 1.0 can only handle finding start, queue,
		// or discard in the disposition attribute (bug
		// 1082628).  So we will hide a clue that we are
		// something else in the typename of this attribute.
		// This works because in 1.0 _tt_convert_signature_attrs()
		// assumes the typename is "string", and never checks it.
		//
		attr_typename =
			attr_typename.cat( ":" )
			.cat( _tt_ce_attr_string( _TT_START ))
			.cat( "+" )
			.cat( _tt_ce_attr_string( _TT_QUEUE ));
		//
		// Fall through, so that we put start reliability
		// where 1.0 versions will find it.  We assume here
		// that starting is more important than queueing.
		//
#endif NOT_BACKWARD_COMPATIBLE
	    case TT_START:
		val = "TT_START";
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
						  _tt_ce_attr_string(_TT_MSET_DISPOSITION),
						  (char *)attr_typename,
						  (char *)val, val.len());
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}
		break;
	    case TT_QUEUE:
		val = "TT_QUEUE";
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
						  _tt_ce_attr_string(_TT_MSET_DISPOSITION),
						  (char *)attr_typename,
						  (char *)val, val.len());
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}
		break;
	    case TT_DISCARD:
	    default:
		val = "TT_DISCARD";
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
						  _tt_ce_attr_string(_TT_MSET_DISPOSITION),
						  (char *)attr_typename,
						  (char *)val, val.len());
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}
		break;
	}
	char opnumstring[40];
	sprintf(opnumstring,"%d", st->_opnum);
	val = opnumstring;
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_MSET_OPNUM),
					  "string", (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}

	val = st->_ptid;
	ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
				  _tt_ce_attr_string(_TT_MSET_HANDLER_PTYPE),
				  "string", (char *)val, val.len());
	if (ce_err != 0) {
		print_ce_error(ce_err);
		return(void *)0;
	}

	if (st->_otid.len()) {
		val = st->_otid;
		ce_err = (int)CALLCE(ce_add_attribute)(_ce_write_ns, &cn,
					  _tt_ce_attr_string(_TT_MSET_OTYPE),
					  "string", (char *)val, val.len());
		if (ce_err != 0) {
			print_ce_error(ce_err);
			return(void *)0;
		}		
	}

	return((void *)cn);
}




static void *
_tt_convert_ptype_attrs(CE_ATTRIBUTE attr, char *value, void *arg)
{
	char				*name;
	_Tt_string			name_s;
	_Tt_string			value_s;
	_Tt_ptype			*p = (_Tt_ptype *)arg;
	
	if (attr ==  _tt_attrs[_TYPE_NAME] ||
	    attr == _tt_attrs[_TT_TOOLTALK_TYPE]) {
		return(0);
	}
	name = (char *)CALLCE(ce_get_attribute_name)(attr);
	name_s = name;
	if (p->getprop(name_s, value_s)) {
		return(0);
	}
	// add property to ptype.
	value_s = value;
	p->appendprop(name_s, value_s);
	
	return(0);
}


static void *
_tt_convert_otype_attrs(CE_ATTRIBUTE attr, char *value, void *arg)
{
	_Tt_string_list_ptr	ancs;
	_Tt_string_list_cursor	anc_c;
	_Tt_otype		*o = (_Tt_otype *)arg;
	
	if (attr ==  _tt_attrs[_TYPE_NAME] ||
	    attr == _tt_attrs[_TT_TOOLTALK_TYPE]) {
		return(0);
	}
	if (attr == _tt_attrs[_TT_PARENT]) {
		ancs = o->parents();
		if (ancs.is_null()) {
			ancs = new _Tt_string_list();
			o->set_ancestors(ancs);
		}
		anc_c.reset(ancs);
		while (anc_c.next()) {
			if (*anc_c == value) {
				return(0);
			}
		}
		ancs->push(_Tt_string(value));
	}
	
	return(0);
}


static void *
_tt_convert_signature_attrs(CE_ATTRIBUTE attr, char *value, void *arg)
{
	char			*name;
	_Tt_signature		*s = (_Tt_signature *)arg;
	_Tt_arg_list_ptr	args;
	_Tt_arg_ptr		narg;
	_Tt_string		valstring;
	_Tt_string		mstring;
	_Tt_string		tstring;
	_Tt_string		nstring;
	CE_ATTRIBUTE		val_id;
	
	if (attr ==  _tt_attrs[_TYPE_NAME] ||
	    attr == _tt_attrs[_TT_TOOLTALK_TYPE]) {
		return 0;
	} else if (attr ==  _tt_attrs[_TT_OP]) {
		s->set_op(value);
	} else if (attr == _tt_attrs[_TT_CLASS]) {
		val_id = CALLCE(ce_get_attribute_id)(_ce_type_ns, value);
		if (val_id == _tt_attrs[_TT_REQUEST]) {
			s->set_message_class(TT_REQUEST);
		} else if (val_id == _tt_attrs[_TT_NOTICE]) {
			s->set_message_class(TT_NOTICE);
		} else {
			// XXX: assume TT_CLASS_UNDEFINED
			s->set_message_class(TT_CLASS_UNDEFINED);
		}
	} else if ((attr ==  _tt_attrs[_TT_SCOPE])
		   || (attr == _tt_attrs[_TT_MSET_SCOPE])) {
		val_id = CALLCE(ce_get_attribute_id)(_ce_type_ns, value);
		if (val_id ==  _tt_attrs[_TT_SESSION]) {
			s->set_scope(TT_SESSION);
		} else if (val_id == _tt_attrs[_TT_FILE]) {
			s->set_scope(TT_FILE);
		} else if (val_id == _tt_attrs[_TT_BOTH]) {
			s->set_scope(TT_BOTH);
		} else if (val_id == _tt_attrs[_TT_FILE_IN_SESSION]) {
			s->set_scope(TT_FILE_IN_SESSION);
		} else {
			return(arg);
		}
	} else if ((attr == _tt_attrs[_TT_DISPOSITION]) ||
		   (attr == _tt_attrs[_TT_MSET_DISPOSITION])) {
		_Tt_string typename = (char *)CALLCE(ce_get_attribute_type)(
							_ce_type_ns,
							s->ce_entry, attr );
		if (typename == "string") {
			val_id = CALLCE(ce_get_attribute_id)(_ce_type_ns, value);
			if (val_id == _tt_attrs[_TT_DISCARD]) {
				s->set_reliability(TT_DISCARD);
			} else if (val_id == _tt_attrs[_TT_QUEUE]) {
				s->set_reliability(TT_QUEUE);
			} else if (val_id == _tt_attrs[_TT_START]) {
				s->set_reliability(TT_START);
			} else {
				Tt_disposition disp= TT_DISCARD;
				_Tt_string valstring = value;
				_Tt_string left, right;

				while (valstring.len() > 0) {
					right = valstring.split('+', left);
					if (left.len() <= 0) {
						// XXX change split's behavior
						left = right;
						right = 0;
					}
					if (left ==
					    _tt_ce_attr_string(_TT_START)) {
						disp = (Tt_disposition)
						       (disp | TT_START);
					} else if (left ==
						   _tt_ce_attr_string(_TT_QUEUE)) {
						disp = (Tt_disposition)
						       (disp | TT_QUEUE);
					}
					valstring = right;
				}
				s->set_reliability( disp );
			}
		} else {
			_Tt_string hack = "string:";
			hack = hack.cat( _tt_ce_attr_string( _TT_START ))
				.cat( "+" )
				.cat( _tt_ce_attr_string( _TT_QUEUE ));
			if (typename == hack) {
				s->set_reliability (TT_START);
				s->set_reliability (TT_QUEUE);
			} else {
				return(arg);
			}
		}
	} else if (attr == _tt_attrs[_TT_MSET_HANDLER_PTYPE]) {
		s->set_ptid(value);
	} else if (attr == _tt_attrs[_TT_MSET_OTYPE]) {
		s->set_otid(value);
	} else if (attr == _tt_attrs[_TT_MSET_OPNUM]) {
		s->set_opnum(atoi(value));
	} else if (attr == _tt_attrs[_TT_CATEGORY]) {
		val_id = CALLCE(ce_get_attribute_id)(_ce_type_ns, value);
		if (val_id == _tt_attrs[_TT_OBSERVE]) {
			s->set_pattern_category(TT_OBSERVE);
		} else if (val_id == _tt_attrs[_TT_HANDLE]) {
			s->set_pattern_category(TT_HANDLE);
		} else {
			return(arg);
		}
	} else {
		
		// none of the above, check for TT_ARG%d which is
		// an argument specifier.
		name = (char *)CALLCE(ce_get_attribute_name)(attr);
		if (! strncmp(name,
			      _tt_ce_attr_string(_TT_ARG),
			      strlen(_tt_ce_attr_string(_TT_ARG)))) {
			narg = new _Tt_arg();
			valstring = value;
			valstring = valstring.split(' ',mstring);
			nstring = valstring.split(' ',tstring);
			val_id = CALLCE(ce_get_attribute_id)(_ce_type_ns,
							     (char *)mstring);
			if (val_id ==  _tt_attrs[_TT_OUT]) {
				narg->set_mode(TT_OUT);
			} else if (val_id ==  _tt_attrs[_TT_IN]) {
				narg->set_mode(TT_IN);
			} else if (val_id == _tt_attrs[_TT_INOUT]) {
				narg->set_mode(TT_INOUT);
			} else {
				return(arg);
			}
			narg->set_type(tstring);
			narg->set_name(nstring);
			s->append_arg(narg);
		} else {
			fprintf( stderr, "Ignoring unknown attribute <%s> of "
				 "ToolTalk signature...\n", name );
		}
	}
	
	return(0);
}


static int
_tt_ce_entry_to_ptype(_Tt_ptype *p, CE_ENTRY ne)
{
	p->ce_entry = (void *)ne;
	return(0==CALLCE(ce_map_through_attrs)(_ce_type_ns, ne,
					       _tt_convert_ptype_attrs, p));
}


static int 
_tt_ce_entry_to_otype(_Tt_otype *o, CE_ENTRY ne)
{
	o->ce_entry = (void *)ne;
	return(0==CALLCE(ce_map_through_attrs)(_ce_type_ns, ne,
					       _tt_convert_otype_attrs, o));
}


static int
_tt_ce_entry_to_signature(_Tt_signature *s, CE_ENTRY ne)
{
	s->ce_entry = (void *)ne;
	return(0==CALLCE(ce_map_through_attrs)(_ce_type_ns, ne,
					       _tt_convert_signature_attrs,
					       s));
}


void *
_tt_collect_types_in_cedb(CE_NAMESPACE ns, CE_ENTRY ne, void *t)
{
	_Tt_otype_ptr		o;
	_Tt_ptype_ptr		p;
	_Tt_signature_ptr	s;
	_Tt_typedb		*tdb = (_Tt_typedb *)t;
	char			*type;
	CE_ATTRIBUTE		type_id;
	char			*ptid;
	char			*otid;
	int			insert_required = 0;
	
	// --> should use attribute_type when it's implemented
	//
	// type = CALLCE(ce_get_attribute_type)(ne, _TT_TYPE_NAME);
	type = (char *)CALLCE(ce_get_attribute)(ns, ne, _tt_attrs[_TT_TOOLTALK_TYPE]);
	if (type == (char *)0) {
		return(0);
	}
	type_id = CALLCE(ce_get_attribute_id)(_ce_type_ns, type);
	if (type_id == _tt_attrs[_TT_TOOLTALK_PTYPE]) {
		ptid = (char *)CALLCE(ce_get_attribute)(ns, ne,
							_tt_attrs[_TYPE_NAME]);
		if (tdb->ptable.is_null()) {
			tdb->ptable = new _Tt_ptype_table(_tt_ptype_ptid);
		}
		
		p = tdb->ptable->lookup(ptid);
		if (p.is_null()) {
			p = new _Tt_ptype();
			p->set_ptid(ptid);
			insert_required = 1;
		}
		if (!_tt_ce_entry_to_ptype(p.c_pointer(), ne)) {
			return(t);
		}
		if (insert_required) {
			tdb->ptable->insert(p);
		}
		
		return(0);
	} else if (type_id == _tt_attrs[_TT_TOOLTALK_OTYPE]) {
		otid = (char *)CALLCE(ce_get_attribute)(ns, ne,
							_tt_attrs[_TYPE_NAME]);
		if (tdb->otable.is_null()) {
			tdb->otable = new _Tt_otype_table(_tt_otype_otid);
		}
		
		o = tdb->otable->lookup(otid);
		if (o.is_null()) {
			o = new _Tt_otype(otid);
			insert_required = 1;
		}
		if (!_tt_ce_entry_to_otype(o.c_pointer(), ne)) {
			return(t);
		}
		if (insert_required) {
			tdb->otable->insert(o);
		}
	} else if (type_id == _tt_attrs[_TT_TOOLTALK_SIGNATURE]) {
		_Tt_signature_list_ptr	sp;
		
		s = new _Tt_signature();
		if (! _tt_ce_entry_to_signature(s.c_pointer(), ne)) {
			// failed to decode signature
			return(t);
		}
		// first insert the signature into the relevant
		// ptype.
		p = tdb->ptable->lookup(s->ptid());
		
		if (p.is_null()) {
			p = new _Tt_ptype();
			p->set_ptid(s->ptid());
			tdb->ptable->insert(p);
		}
		if (s->category() == TT_OBSERVE) {
			p->append_osig(s);
		} else if (s->category() == TT_HANDLE) {
			p->append_hsig(s);
		}
		if (s->otid().len() > 0) {
			// otype signature
			if (tdb->otable.is_null()) {
				tdb->otable = new _Tt_otype_table(_tt_otype_otid);
			}
			o = tdb->otable->lookup(s->otid());
			
			if (o.is_null()) {
				o = new _Tt_otype(s->otid());
				
				tdb->otable->insert(o);
			}
			if (s->category() == TT_OBSERVE) {
				o->append_osig(s);
			} else if (s->category() == TT_HANDLE) {
				o->append_hsig(s);
			} else { // inherited
				o->append_inhs(s);
			}
		}
	}
	
	return(0);
}
#endif				// OPT_CLASSING_ENGINE


#ifdef OPT_CLASSING_ENGINE
Tt_status _Tt_typedb::
init_ce(char * /* db */)
{
#else
Tt_status _Tt_typedb::
init_ce(char * /* db */)
{
#endif

#ifndef OPT_CLASSING_ENGINE
	fprintf(stderr,"Classing Engine not supported.\n");
	return(TT_ERR_INTERNAL);
#else
	int		i;
	CE_ATTRIBUTE	c;
	int		ce_err;

#ifdef OPT_DLOPEN_CE
	int		load_celib_environment();

	if (! load_celib_environment()) {
		fprintf(stderr,"Couldn't find libce.so library\n");
		return(TT_ERR_INTERNAL);
	}
#endif				// OPT_DLOPEN_CE

	if ((ce_err = (int)CALLCE(ce_begin)(0)) != 0) {
		print_ce_error(ce_err);
		return(TT_ERR_INTERNAL);
	}
	_ce_type_ns = CALLCE(ce_get_namespace_id)(TT_NS_NAME);
	if (_ce_type_ns == (CE_NAMESPACE)0) {
		return(TT_ERR_DBEXIST);
	}
	// Initialize the ce attributes relevant to ToolTalk types
	for (i = 0; i < _TT_CE_ATTR_LAST; i++) {
		c = CALLCE(ce_get_attribute_id)(_ce_type_ns,
					_tt_ce_attr_string((_Tt_ce_attr)i));
		// if c==0 then we can continue reading the database
		// since it just means we've encountered an attribute
		// not present in any of the namespace entries.
		_tt_attrs[i] = c;
	}
	if (0 != CALLCE(ce_map_through_entries)(_ce_type_ns,
						_tt_collect_types_in_cedb,
						(void *)this)) {
		return(TT_ERR_INTERNAL);
	}
	return(TT_OK);
#endif				// !OPT_CLASSING_ENGINE
}



static void
write_out_tt_attrs(FILE *fs)
{
	int		i;
	
	for (i=0; i < _TT_CE_ATTR_LAST; i++) {
		fprintf(fs,"\t\t(%s,string,<attr>)\n",
			_tt_ce_attr_string((_Tt_ce_attr)i));
	}
	fprintf(fs,"\t)");
}


void _Tt_typedb::
pretty_print(FILE *fs)
{
	_Tt_ptype_table_cursor 	ptypes(ptable);
	while (ptypes.next()) {
		ptypes->pretty_print(fs);
		fprintf(fs,"\n");
	}
	_Tt_otype_table_cursor	otypes(otable);
	while (otypes.next()) {
		otypes->pretty_print(fs);
		fprintf(fs,"\n");
	}
}



void _Tt_typedb::
print(FILE *fs) const
{
	if (write_ce_header(fs)) {
		fprintf(fs,"\nNS_ENTRIES= (\n\t(\t");
		write_out_tt_attrs(fs);
		ptable->print(_tt_ptype_print, fs);
		otable->print(_tt_otype_print, fs);
		fprintf(fs,"\n)\n}");
	}
}


int _Tt_typedb::
write_ce_header(FILE *ofile) const
{
	fprintf(ofile,"{\nNS_NAME=%s\nNS_ATTR=(\n\t\t(NS_MANAGER,string,<$CEPATH/tns_mgr.so>)\n\t)", TT_NS_NAME);
	return(1);
}



#if defined(OPT_DLOPEN_CE) && defined(OPT_CLASSING_ENGINE)

/************************************************************************** 
 * This section contains functions for dynamically loading in the
 * necessary ce functions. This avoids the need for applications to link
 * in libce. Note that all of this section is ifdefd with OPT_DLOPEN_CE so
 * only functions relevant to dynamic loading of ce should be included.
 **************************************************************************/



static int
load_celib_environment()
{
	int		load_celib_fns_from_handle(void *);
	void		*dlhandle;
	_Tt_string	path;

	// first try opening the current executable to see if the
	// functions have already been defined
	dlhandle = dlopen((char *)0, 1);
	if (load_celib_fns_from_handle(dlhandle)) {
		return(1);
	}

#ifndef SVR4	
	if (! tt_ldpath("libce.so", path)) {
		return(0);
	}
#else
	// SVR4 version of dlopen does the path searching for us
	// (yay!). 
	path = "libce.so";
#endif				// !SVR4

#ifdef SVR4
	// XXX: In theory, RTLD_LAZY (the default) is the preferred way of
	// using dlopen. However, libce seems to be using some
	// unitialized automatic variables. This can cause its use
	// with dlopen to slow down considerably if RTLD_LAZY is used.
	// For now, we'll use RTLD_NOW which seems to get rid of the
	// behavior but perhaps not the cause.
	dlhandle = dlopen((char *)path, RTLD_NOW);
#else
	dlhandle = dlopen((char *)path, 1);
#endif
	if (dlhandle == (void *)0) {
		return(0);
	}
	
	return(load_celib_fns_from_handle(dlhandle));
}


/* 
 * XXX: This is sort of ugly. dlopen doesn't make the symbol available
 * for normal dynamic linking. This means that if the library that is
 * dlopened itself uses some of the symbols that are made available by
 * the use of dlsym then the library needs to be linked in with the
 * executable. We circumvent this by defining those symbols directly
 * here. This is unfortunately sensitive to the implementation of libce
 * changing. Ie. if it is changed to use more symbols than
 * ce_get_attribute_id and ce_get_attribute then libce will have to be
 * linked in regardless of whether it is dlopened or not.
 */
CE_ATTRIBUTE
ce_get_attribute_id(CE_NAMESPACE ns, char *a)
{
	return((CE_ATTRIBUTE)CALLCE(ce_get_attribute_id)(ns,a));
}

char *
ce_get_attribute(CE_NAMESPACE ns, CE_ENTRY e, CE_ATTRIBUTE a)
{
	return((char *)CALLCE(ce_get_attribute)(ns,e,a));
}


static int
load_celib_fns_from_handle(void *dlhandle)
{
#if defined(__STDC__)
#define	DLINK_FN(fn)\
	_tt_celib . fn = (_Tt_cefn_ptr)dlsym(dlhandle, #fn);		\
	if (_tt_celib . fn == (_Tt_cefn_ptr)0) {			\
		return(0);						\
	}
#else
#define	DLINK_FN(fn)\
	_tt_celib . fn = (_Tt_cefn_ptr)dlsym(dlhandle, "fn");		\
	if (_tt_celib . fn == (_Tt_cefn_ptr)0) {			\
		return(0);						\
	}
#endif /* __STDC__ */

	DLINK_FN(ce_abort_write)
	DLINK_FN(ce_add_attribute)
	DLINK_FN(ce_add_entry)
	DLINK_FN(ce_add_namespace)
	DLINK_FN(ce_alloc_entry)
	DLINK_FN(ce_alloc_ns_entry)
	DLINK_FN(ce_get_attribute_id)
	DLINK_FN(ce_begin)
	DLINK_FN(ce_commit_write)
	DLINK_FN(ce_get_attribute)
	DLINK_FN(ce_get_attribute_name)
	DLINK_FN(ce_get_attribute_type)
	DLINK_FN(ce_get_entry_db_info)
	DLINK_FN(ce_get_namespace_id)
	DLINK_FN(ce_map_through_attrs)
	DLINK_FN(ce_map_through_entries)
	DLINK_FN(ce_remove_entry)
	DLINK_FN(ce_start_write)

	return(1);
}

#endif				// OPT_DLOPEN_CE && OPT_CLASSING_ENGINE
