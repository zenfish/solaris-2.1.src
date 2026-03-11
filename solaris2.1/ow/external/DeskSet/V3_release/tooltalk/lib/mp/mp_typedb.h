/*
 *
 * mp_typedb.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef _MP_TYPEDB_H
#define _MP_TYPEDB_H
#include <sys/stat.h>
#include <util/tt_object.h>
#include <mp/mp_global.h>
#include <mp/mp_otype_utils.h>
#include <mp/mp_ptype_utils.h>
#include <mp/mp_signature_utils.h>
#include <mp/mp_typedb_utils.h>

#define TT_NS_NAME "SUN_TOOLTALK_TYPES"

class _Tt_typedb : public _Tt_object {
      public:
	_Tt_typedb(char *ce_dir = (char *)0);
	virtual ~_Tt_typedb();
	int				abort_write();
	int				begin_write(_Tt_string db);
	int				end_write();
	int				remove_otype(_Tt_string otid);
	int				remove_ptype(_Tt_string ptid);
	int				insert(_Tt_ptype_ptr &pt);
	int				insert(_Tt_otype_ptr &ot);
	Tt_status			init_xdr(char *xdb = (char *)0);
	Tt_status			init_ce(char *xdb = (char *)0);
	_Tt_ptype_table_ptr		ptable;
	_Tt_otype_table_ptr		otable;
	void				print(FILE *fs = stdout) const;
	void				pretty_print(FILE *fs = stdout);
	bool_t				xdr(XDR *xdrs);
	_Tt_string			user_db;
	_Tt_string			system_db;
	_Tt_string			network_db;
      private:
#ifdef OPT_CLASSING_ENGINE
	void				*make_ce_entry(_Tt_ptype_ptr &pt);
	void				*make_ce_entry(_Tt_otype_ptr &ot);
	void				*make_ce_entry(_Tt_signature_ptr &st);
	_Tt_string			_ce_dir;
#endif				/* OPT_CLASSING_ENGINE */
	int				write_ce_header(FILE *ofile) const;
	int				_flags;
	_Tt_string			_lock_file;
};

#endif				/* _MP_TYPEDB_H */


