/*
 * Tool Talk Database Manager (DM)
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * The class _Tt_link_ends_record extends the _Tt_record type to provide the
 * behavior of an LINK_ENDS record.  The record layout is:
 *
 *	<LINK key> <NODE key> <dir> <LINK dbref> <NODE dbref>
 *
 * The record layout for a dbref is:
 *
 *	"<namespace>:<env>:<path>"
 *
 * Note: because the LINK dbref and the NODE dbref are contigous variable fields,
 * set_link must always be invoked before set_end.
 */

#ifndef  _TT_DM_LINK_ENDS_RECORD_H
#define  _TT_DM_LINK_ENDS_RECORD_H

#include <dm/dm_enums.h>
#include <dm/dm_key.h>
#include <dm/dm_oid.h>
#include <dm/dm_record.h>
#include <util/tt_string.h>

struct Table_link_ends;

class _Tt_link_ends_record : public _Tt_record {
      public:
	_Tt_link_ends_record();
	virtual ~_Tt_link_ends_record();
	_Tt_key_ptr	linkkey() const;
	_Tt_dm_status	set_linkkey(_Tt_key_ptr lkey);
	_Tt_dm_status	set_linkkey(_Tt_string loid);
	char		dir() const;
	void		set_dir(char ldir);
	_Tt_key_ptr	endkey() const;
	_Tt_dm_status	set_endkey(_Tt_key_ptr ekey);
	_Tt_dm_status	set_endkey(_Tt_string oid);
	_Tt_dm_status	get_link(_Tt_string &link) const;
	_Tt_dm_status	get_link(_Tt_oid_ptr &loid) const;
	_Tt_dm_status	set_link(_Tt_string loid);
	_Tt_dm_status	set_link(_Tt_oid_ptr loid);
	_Tt_dm_status	get_end(_Tt_string &eoid) const;
	_Tt_dm_status	get_end(_Tt_oid_ptr &eoid) const;
	_Tt_dm_status	set_end(_Tt_string eoid);
	_Tt_dm_status	set_end(_Tt_oid_ptr eoid);
	void		print(FILE *fs = stdout) const;
	virtual void	determine_key();
	virtual char *	bufadr();
	virtual const char *bufadr() const;
      private:
	Table_link_ends *field;
	char		*ldbref() const;
	char		*edbref() const;
	void		set_ldbref(char *dbref);
	void		set_edbref(char *dbref);	
};

declare_derived_ptr_to(_Tt_link_ends_record,_Tt_record)

#endif  /* _TT_DM_LINK_ENDS_RECORD_H */
