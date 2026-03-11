/*-*-C++-*-
 *
 * tt_string.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Headers for tt string class.
 */
#ifndef _TT_STRING_H
#define _TT_STRING_H
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include "util/tt_list.h"
#include "util/tt_object.h"
#include <memory.h>

declare_list_of(_Tt_string_buf)
class _Tt_string_buf : public _Tt_object {
    friend class _Tt_string;
      public:
	_Tt_string_buf() 
	{
		content = (char *)0;
		length = 0;
	}
	_Tt_string_buf(_Tt_string_buf &b);
	virtual ~_Tt_string_buf();
        void    set(const unsigned char*s, int len);
        bool_t	xdr(XDR *xdrs);
	bool_t	xdr_1(XDR *xdrs);
	bool_t	xdr_2(XDR *xdrs);
	void	print(FILE *fs = stdout) const;
      private:
	char * content;
	int length;		// includes null byte (length=strlen()+1)
};

class _Tt_string : public _Tt_string_buf_ptr {
      public:
	_Tt_string();
	_Tt_string(_Tt_string_buf_ptr &s) : _Tt_string_buf_ptr(s) {};
	_Tt_string(_Tt_string &s);
	_Tt_string(const char *s);
	_Tt_string(const unsigned char *s, int len);
	_Tt_string(int len);	// Used by cat/substring to make result cells
	~_Tt_string();
	_Tt_string& operator=(const char *s);
	_Tt_string& operator=(const _Tt_string_buf_ptr &s)
			{*(_Tt_string_buf_ptr *)this = s; return *this;}
	_Tt_string& set(const unsigned char*s, int len);
	char& operator[](int offset) const;
	operator char *() const;
	_Tt_string left(int len) const;
	_Tt_string right(int len) const;
	_Tt_string mid(int offset, int len) const;
	_Tt_string split(char c, _Tt_string &prefix);
	_Tt_string rsplit(char c, _Tt_string &prefix);
	_Tt_string quote_nulls() const;
	_Tt_string unquote_nulls() const;
	_Tt_string cat(const _Tt_string &s);
	int len() const {
		return (*this)->length;
	}
	int operator==(const _Tt_string& s) const {
		return((*this)->length==s->length &&
		       0==memcmp((*this)->content, s->content,
				 (*this)->length));
	}
	int operator==(const char *s) const {return 0==cmp(s);}
	int operator<(const _Tt_string& s) const
	{return -1==cmp(s->content, s->length);}
	int operator<(const char *s) const {return -1==cmp(s);}
	int operator>(const _Tt_string& s) const
	{return +1==cmp(s->content, s->length);}
	int operator>(const char *s) const {return +1==cmp(s);}
	int operator!=(const _Tt_string &s) const {return !(*this==s);}
	int operator!=(const char *s) const {return !(*this==s);}
	int operator<=(const _Tt_string &s) const {return !(*this>s);}
	int operator<=(const char *s) const {return !(*this>s);}
	int operator>=(const _Tt_string &s) const {return !(*this<s);}
	int operator>=(const char *s) const {return !(*this<s);}
	int sh_match(const _Tt_string &pattern) const;
	int index(char c) const;
	int rindex(char c) const;
	int hash(int max_buckets) const;
	bool_t xdr(XDR *xdrs);
	void print(FILE *fs = stdout) const;
      private:
	int cmp(const _Tt_string &s) const {return cmp(s->content, s->length);}
	int cmp(const char *q, int qlen = -1) const;
};

// Since _Tt_string is "just a _Tt_string_buf_ptr" with some extra operations,
// a _Tt_string_list and associated classes are just the _Tt_string_buf_list
// class and associated classes.

void	_tt_string_print(FILE *fs, const _Tt_object *obj);
class _Tt_string_list : public _Tt_string_buf_list {
      public:
	_Tt_string_list() : _Tt_string_buf_list() {};
	_Tt_string_list(_Tt_string_list &l) : _Tt_string_buf_list(l) {};
	~_Tt_string_list();
};

class _Tt_string_list_ptr : public _Tt_string_buf_list_ptr {
      public:
	_Tt_string_list_ptr();
	_Tt_string_list_ptr(_Tt_string_list *s) :
	  _Tt_string_buf_list_ptr((_Tt_string_buf_list *)s) {};
	_Tt_string_list_ptr(_Tt_string_list_ptr &p) :
	  _Tt_string_buf_list_ptr(p) {};
	~_Tt_string_list_ptr();
	_Tt_string_list_ptr &operator=(_Tt_string_list *s);
};

class _Tt_string_list_cursor: public _Tt_string_buf_list_cursor {
      public:
	_Tt_string_list_cursor();
	_Tt_string_list_cursor(_Tt_string_list_cursor &c);
	_Tt_string_list_cursor(const _Tt_string_list_ptr &l);
	~_Tt_string_list_cursor();
	_Tt_string operator *() const;
	_Tt_string operator ->() const;
};	
	
int _tt_xdr_encode(xdrproc_t xdr_fn, void *data, _Tt_string &opaque_string);
int _tt_xdr_decode(xdrproc_t xdr_fn, void *data, _Tt_string opaque_string);
bool_t tt_xdr_string(XDR *xdrs, _Tt_string *s);
bool_t _tt_xdr_string_list(XDR *xdrs, _Tt_string_list_ptr *strings_ptr);
#endif












