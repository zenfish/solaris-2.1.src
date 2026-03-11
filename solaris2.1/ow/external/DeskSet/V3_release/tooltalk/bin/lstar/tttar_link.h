/*
 * tttar_link.h - Interface to links for the Link Service/ToolTalk archive tool
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#ifndef _LSTAR_LINK_H
#define _LSTAR_LINK_H

#if defined(LINK_MANAGER)

#include "tttar_string_map.h"

declare_list_of(Lstar_link_prop);

class Lstar_link : public _Tt_object {
    public:
	Lstar_link();
	Lstar_link(  _Tt_string id );
	Lstar_link(  _Tt_string id, Ls_link handle );
	~Lstar_link();

	_Tt_string	id()		{return _id;};
	Ls_link		handle()	{return _handle;};
	_Tt_string_list_ptr origins()	{return _origins;}
	_Tt_string_list_ptr dests()	{return _dests;}
	bool_t		xdr( XDR *xdrs );
	Ls_status	open();
	Ls_status	close();
	Ls_status	read_self();
	bool_t		remap_ends(Lstar_string_map_table_ptr spec_map);
	char	       *write_self( bool_t preserve__props, Ls_status *err );
	void		print(FILE *fs = stdout) const;

    private:
	_Tt_string		_id;
	Ls_link			_handle;
	_Tt_string		_type;
	_Tt_string_list_ptr	_origins;
	_Tt_string_list_ptr	_dests;
	Lstar_link_prop_list_ptr	_props;
};

class Lstar_link_prop : public _Tt_object {
    public:
	Lstar_link_prop();
	Lstar_link_prop( Ls_link handle, _Tt_string propname );
	~Lstar_link_prop();

	bool_t			xdr( XDR *xdrs );
	Ls_status		write_self( Ls_link link,
					    bool_t preserve__props );
	void			print(FILE *fs = stdout) const;

    private:
	_Tt_string		_propname;
	_Tt_string_list_ptr	_values;
};

#endif /* LINK_MANAGER */

#endif /* _LSTAR_LINK_H */
