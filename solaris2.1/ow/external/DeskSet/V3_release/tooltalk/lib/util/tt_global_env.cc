/*
 *
 * tt_global_env.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <sysent.h>
#include <sys/resource.h>

#include "util/tt_global_env.h"
#include "util/tt_host.h"
#include "util/tt_port.h"     



_Tt_global	*_tt_global = (_Tt_global *)0;

_Tt_global::
_Tt_global()
{
	silent = 0;
	tstream = stdout;
	if (tstream == (FILE *)0) {
		tstream = fopen("/dev/console","w");
	}
	_host_cache = new _Tt_host_table(_tt_host_addr, 50);
	_host_byname_cache = new _Tt_host_table(_tt_host_name, 50);
	uid = geteuid();
	gid = getegid();
	xdisplayname = getenv("DISPLAY");
}


_Tt_global::
~_Tt_global()
{
}


int _Tt_global::
find_host(_Tt_string haddr, _Tt_host_ptr &h, int create_ifnot)
{
	_Tt_host_ptr			hc;
	
	hc = _host_cache->lookup(haddr);
	
	if (!hc.is_null()) {
		h = hc;
		return(1);
	}
	
	if (! create_ifnot) {
		return(0);
	}

	h = new _Tt_host();
	/* host not found, add it to list */
	if (! h->init_byaddr(haddr)) {
		if (! h->init_bystringaddr(haddr)) {
			return(0);
		}
	}
	_host_cache->insert(h);
	_host_byname_cache->insert(h);
	return(1);
}


int _Tt_global::
find_host_byname(_Tt_string name, _Tt_host_ptr &h)
{
	_Tt_host_ptr			hc;
	
	hc = _host_byname_cache->lookup(name);
	
	if (!hc.is_null()) {
		h = hc;
		return(1);
	}
	
	h = new _Tt_host();
	if (h->init_byname(name)) {
		_host_cache->insert(h);
		_host_byname_cache->insert(h);
		return(1);
	}
	
	return(0);
}


int _Tt_global::
get_local_host(_Tt_host_ptr &h)
{
	if (_local_host.is_null()) {
		_local_host = new _Tt_host();
		
		if (! _local_host->init_byname((char *)0)) {
			_local_host = (_Tt_host *)0;
			return(0);
		}
	}
	
	h = _local_host;
	return(1);
}


int _Tt_global::
maxfds()
{
	static	int	limit = -1;
	
	if (limit != -1) {
		return(limit);
	}

	limit = _tt_getdtablesize();

	return(limit);
}
