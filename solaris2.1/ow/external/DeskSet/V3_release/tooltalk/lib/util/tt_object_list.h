/*
 *
 * tt_object_list.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef _TT_OBJECT_LIST_H
#define _TT_OBJECT_LIST_H
#include <stdio.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <util/tt_ptr.h>
#include <util/tt_object.h>



class _Tt_object_list_element;
class _Tt_object_list_ptr;
class _Tt_object_list: public _Tt_object {
	friend class _Tt_object_list_cursor;
      public:
        _Tt_object_list();
	_Tt_object_list(const _Tt_object_list &t);
	virtual ~_Tt_object_list();
	void flush();
	_Tt_object_list &push(const _Tt_object_ptr &e);
	_Tt_object_list &pop();
	_Tt_object_list &append(const _Tt_object_ptr &e);
	_Tt_object_list &append(_Tt_object_list_ptr l);
	_Tt_object_list &append_destructive(_Tt_object_list_ptr l);
	_Tt_object_list &dequeue();
	_Tt_object_ptr &top() const;
	_Tt_object_ptr &bot() const;
	_Tt_object_ptr &operator[] (int n) const;
	int is_empty() const;
	int count() const {
		return _count;
	}
	bool_t xdr(XDR * /* xdrs */) {
		fprintf(stderr,"Warning: _Tt_object_list::xdr called");
		return 0;
	}
	bool_t xdr(XDR *xdrs, _Tt_new_xdrfn xdrfn, _Tt_object *(*make_new)());
	void print(_Tt_object_printfn print_elt, FILE *fs = stdout) const;
      public:
	_Tt_object_list_element *first, *last;
	int _count;
	include_ref_counts(_Tt_object_list);
};
declare_ptr_to(_Tt_object_list);

class _Tt_object_list_element: public _Tt_object {
	friend class _Tt_object_list;
	friend class _Tt_object_list_cursor;
      private:
	_Tt_object_list_element();
	~_Tt_object_list_element();
	_Tt_object_ptr data;
	_Tt_object_list_element *next, *prev;
};

class _Tt_object_list_cursor : public _Tt_allocated {
      public:
	_Tt_object_list_cursor();
	~_Tt_object_list_cursor();
	_Tt_object_list_cursor(const _Tt_object_list_cursor &c);
	_Tt_object_list_cursor(const _Tt_object_list_ptr &l);
	_Tt_object_ptr &operator *() const;
	_Tt_object_ptr &operator->() const;
	_Tt_object_list_cursor &reset();
	_Tt_object_list_cursor &reset(const _Tt_object_list_ptr &l);
	int next();
	int prev();
	_Tt_object_list_cursor &insert(const _Tt_object_ptr &p);
	_Tt_object_list_cursor &remove();
	int is_valid() const;
      private:
	_Tt_object_list_element *current;
	_Tt_object_list_ptr listhdr;
	enum { DELETED, INIT };
	int flags;
};

#endif				/* _TT_OBJECT_LIST_H */
