/*
 *
 * lm_link_filter.h - the link filter class
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _LM_LINK_FILTER_H
#define _LM_LINK_FILTER_H

#include <lm/status.h>
#include <lm/ptr_defs.h>
#include <sys/types.h>

declare_ptr_to(_Ls_link_filter)

class _Ls_link_filter: public _Tt_object {
      public:
	_Ls_link_filter();
	~_Ls_link_filter();
	_Ls_lm_status	set_from_session(_Tt_string sessid);
	int		shows_link(_Tt_string linkid) const;
	int		shows_node(_Tt_string objid) const;
	virtual void	print(FILE *fs = stdout) const;
	virtual char	*type_string() const{
		return "_Ls_link_filter";
	};
      private:
	enum {FILTER_ALL, FILTER_NONE, FILTER_MINE} filter;
	uid_t		cached_uid;
};


#endif /* _LS_LINK_FILTER_H */

