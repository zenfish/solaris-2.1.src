/*
 *
 * binkey.h
 * 
 * Simple class for manipulating 16-byte keys.
 * This class simply encapsulates the storage and (lexical) comparison
 * of 16-byte binary keys.  Generally, _Tt_key is the class to
 * use to hold and manipulate keys; only code which depends on the
 * lexical ordering of keys (which should only be the inspect-and-
 * repair tools) should use this class.
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _BINKEY_H
#define _BINKEY_H

#include "tt_const.h"
#include "util/tt_object.h"
#include "util/tt_string.h"
#include "dm/dm_key.h"
#include <stdio.h>
#include <memory.h>

class Binkey : public _Tt_object {
      private:
	unsigned char	_binkey[OID_KEY_LENGTH];
	_Tt_key_ptr	_key;
      public:
	static Binkey smallest;
	static Binkey largest;
	Binkey();
	Binkey(const char *);
	~Binkey() {};
	operator _Tt_string() const {return (_Tt_string) *_key;};
	_Tt_key_ptr key() const {return _key;};
	friend int operator==(const Binkey &a, const Binkey &b);
	friend int operator!=(const Binkey &a, const Binkey &b) {
		return !(a==b);};
	friend int operator==(const Binkey &a, const _Tt_key &b);
	friend int operator!=(const Binkey &a, const _Tt_key &b) {
		return !(a==b);};
	friend int operator<(const Binkey &a, const Binkey &b);
	friend int operator>(const Binkey &a, const Binkey &b);
	Binkey &operator=(const Binkey &k);
	Binkey &operator=(const char *);
	virtual void print(FILE *f = stdout) const;
};

declare_list_of(Binkey)

#endif /* _BINKEY_H */
