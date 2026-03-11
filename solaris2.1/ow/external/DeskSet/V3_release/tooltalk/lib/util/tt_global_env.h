/*
 *
 * tt_global_env.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef TT_GLOBAL_ENV_H
#define TT_GLOBAL_ENV_H
#include <util/tt_object.h>
#include <util/tt_host_utils.h>
#include <mp/mp_rpc_implement.h>

class _Tt_global : public _Tt_object {
      public:
	_Tt_global();
	~_Tt_global();
	int				find_host(_Tt_string haddr,
						  _Tt_host_ptr &h,
						  int create_ifnot);

	int				find_host_byname(_Tt_string name,
							 _Tt_host_ptr &h);

	int				get_local_host(_Tt_host_ptr &h);
	_Tt_string			xdisplayname;
	_Tt_string			progname;
	FILE				*tstream;
	int				maxfds();
	int				silent;
	int				xdr_version() {
		return _xdr_version;
	}
	void		set_xdr_version(int v = TT_XDR_VERSION) {
		_xdr_version = v;
	}
	void		set_default_xdr_version(int v = 0) {
		if (v) {
			_xdr_version = _default_xdr_version = v;
		} else {
			_xdr_version = _default_xdr_version;
		}
	}
	uid_t				uid;
	gid_t				gid;
      private:
	int				_xdr_version;
	int				_default_xdr_version;
	_Tt_host_table_ptr		_host_cache;
	_Tt_host_table_ptr		_host_byname_cache;
	_Tt_host_ptr			_local_host;
};
extern	_Tt_global	*_tt_global;

#endif				/* TT_GLOBAL_ENV_H */
