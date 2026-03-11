/*
 *
 * tt_int_rec.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef TT_INT_REC_H
#define TT_INT_REC_H
#include <util/tt_object.h>
#include <util/tt_list.h>

/* 
 * _Tt_int_rec is essentially just a wrapper around an integer so we can
 * have lists of integers (which isn't allowed in the implementation of
 * the list utility).
 */
class _Tt_int_rec : public _Tt_object {
      public:
	_Tt_int_rec();
	_Tt_int_rec(int val);
	virtual ~_Tt_int_rec();
	int			val;
	bool_t			xdr(XDR *xdrs);
	void			print(FILE *fs = stdout) const;
};
declare_list_of(_Tt_int_rec)

class _Tt_pid_t_rec : public _Tt_object {
      public:
	_Tt_pid_t_rec();
	_Tt_pid_t_rec(pid_t val);
	virtual ~_Tt_pid_t_rec();
	pid_t			val;
	bool_t			xdr(XDR *xdrs);
	void			print(FILE *fs = stdout) const;
};
declare_list_of(_Tt_pid_t_rec)

#endif				/*  TT_INT_REC_H */
