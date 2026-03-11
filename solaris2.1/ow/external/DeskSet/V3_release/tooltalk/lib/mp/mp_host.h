/*
 *
 * mp_host.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * This file implements the _Tt_host object which is a utility object
 * that handles locating a host address by name or locating a host name
 * by a host address. 
 */
#ifndef _MP_HOST_H
#define _MP_HOST_H
#include <util/tt_netdb.h>
#include <stdlib.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <util/tt_object.h>
#include <util/tt_string.h>

class _Tt_host : public _Tt_object {
      public:
	_Tt_host();
	virtual ~_Tt_host();
	int			init_byaddr(_Tt_string addr);
	int			init_byname(_Tt_string name);
	int			init_bystringaddr(_Tt_string addr);
	_Tt_string		name();
	_Tt_string		netname();
	_Tt_string		addr();
	int			addr_length();
	_Tt_string		stringaddr();
	virtual	bool_t		xdr(XDR *xdrs);		
      private:
	int			init_from_hostent(hostent *h);
	_Tt_string		_name;
	_Tt_string		_netname;
	_Tt_string		_string_address;
	_Tt_string		_addr;
};

_Tt_string _tt_host_addr(_Tt_object_ptr &o);
_Tt_string _tt_host_name(_Tt_object_ptr &o);
#endif				/* _MP_HOST_H */
