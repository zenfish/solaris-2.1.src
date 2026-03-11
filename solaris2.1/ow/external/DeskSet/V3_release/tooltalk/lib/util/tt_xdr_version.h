/*
 *
 * tt_xdr_version.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <util/tt_global_env.h>

class	_Tt_xdr_version {
      public:
	_Tt_xdr_version(int v, int rv = 0) {
		_vers = rv;
		_tt_global->set_xdr_version(v);
	};
	~_Tt_xdr_version() {
		if (! _vers) {
			_tt_global->set_default_xdr_version();
		} else {
			_tt_global->set_xdr_version(_vers);
		}
	}
      private:
	int	_vers;
};

