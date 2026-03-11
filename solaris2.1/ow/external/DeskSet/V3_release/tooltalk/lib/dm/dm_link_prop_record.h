/*
 * Tool Talk Database Manager (DM) - dm_link_prop_record.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * The class _Tt_link_prop_record extends the _Tt_record type to provide the
 * behavior of a LINK_PROP record.
 */

#ifndef  _TT_DM_LINK_PROP_RECORD_H
#define  _TT_DM_LINK_PROP_RECORD_H

#include <dm/dm_record.h>
#include <dm/dm_key.h>
#include <util/tt_string.h>

struct Table_link_prop;

class _Tt_link_prop_record : public _Tt_record {
      public:
	_Tt_link_prop_record();
	virtual ~_Tt_link_prop_record();
	_Tt_key_ptr	linkkey() const;
	_Tt_dm_status	set_linkkey(_Tt_key_ptr key);
	_Tt_dm_status	set_linkkey(_Tt_string linkoid);
	_Tt_string	propname() const;
	void		set_propname(_Tt_string propname);
	_Tt_string	value() const;
	void		set_value(_Tt_string value);
	void		print(FILE *fs = stdout) const;
	virtual void	determine_key();
	virtual char *	bufadr();
	virtual const char *bufadr() const;
      private:
	Table_link_prop *field;
};

declare_derived_ptr_to(_Tt_link_prop_record,_Tt_record)

#endif  /* _TT_DM_LINK_PROP_RECORD_H */
