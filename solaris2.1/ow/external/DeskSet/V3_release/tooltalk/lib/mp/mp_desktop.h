/*
 *
 * mp_desktop.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef MP_DESKTOP_H
#define MP_DESKTOP_H
#include <mp/mp_global.h>
#include <util/tt_object.h>
#include <X11/Xlib.h>

enum _Tt_dt_type {
	_TT_DESKTOP_X11,
	_TT_DESKTOP_LAST
};

typedef int (*_Tt_dt_errfn)(void *);

class _Tt_desktop : public _Tt_object {
      public:
	_Tt_desktop();
	virtual ~_Tt_desktop();
	int			init(_Tt_string dt_handle, _Tt_dt_type t);
	int			close();
	int			notify_fd();
	int			process_event();
	int			lock_prop(_Tt_string pname);
	int			set_prop(_Tt_string pname, _Tt_string &val);
	int			del_prop(_Tt_string pname);
	int			get_prop(_Tt_string pname, _Tt_string &val);
	int			prop_is_locked(_Tt_string pname);
	_Tt_string		session_name(_Tt_string dt_handle);
	void			set_error_handler(_Tt_dt_errfn efn);
      private:
	Display				*_xdisplay;
	Atom				_tt_xatom;
};

#endif				/* MP_DESKTOP_H */
