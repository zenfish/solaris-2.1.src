/*
 *
 * spec.h
 *
 * Part of the link inspect&repair tool.
 *
 * accumulates, prints, rewrites(?) data for a link.
 * This is for the sole use of lsdbck, so much less information
 * hiding is done than the usual TT class definition style:
 * in particular, data members are simply made public,
 * instead of defining access functions.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _LINK_H
#define _LINK_H

#include "util/tt_object.h"
#include "util/tt_list.h"
#include "util/tt_table.h"
#include "util/tt_string.h"
#include "binkey.h"
#include "prop.h"

declare_list_of(Link)

class Link : public _Tt_object {
      public:
	Link();
	~Link() {};
	Binkey_ptr	key;
	_Tt_string	type;
	virtual void print(FILE * f) const;
	void		process_link();
	void		print_key(FILE * f) const;
	void		print_mand(FILE * f) const;
	void		print_props(FILE * f) const;
	void		add_prop_and_value(_Tt_string propname,
					   _Tt_string value);
	void		add_end(const char link_end_dir,
				_Tt_string link_end_objid);
	void		add_linkid(_Tt_string linkid);
	void		repair_link();
      private:
	_Tt_string		linkid;
	Prop_table_ptr		props;
	_Tt_string_list_ptr	propnames;
	_Tt_string_list_ptr	to_ends;
	_Tt_string_list_ptr	from_ends;
};



#endif /* _LINK_H */
