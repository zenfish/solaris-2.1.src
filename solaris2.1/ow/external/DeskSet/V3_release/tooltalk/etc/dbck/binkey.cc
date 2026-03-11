/*
 *
 * binkey.cc
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include "binkey.h"
#include <memory.h>

static char sixteen_zeroes[OID_KEY_LENGTH] = {
	0,0,0,0,
	0,0,0,0,
	0,0,0,0,
	0,0,0,0};
static char sixteen_foxes[OID_KEY_LENGTH] = {
	255,255,255,255,
	255,255,255,255,
	255,255,255,255,
	255,255,255,255};

Binkey Binkey::smallest(sixteen_zeroes);
Binkey Binkey::largest(sixteen_foxes);

static int binkey_compare(const unsigned char *a, const unsigned char *b);

Binkey::
Binkey()
{
	memset((char *)_binkey, 0, sizeof(_binkey));
	_key = (_Tt_key *)0;
}

Binkey::
Binkey(const char *k)
{
	memcpy((char *)_binkey, k, sizeof(_binkey));
	_key = new _Tt_key((char *)_binkey);
}

Binkey & Binkey::
operator=(const Binkey &k)
{
	memcpy((char *)_binkey, (char *)k._binkey, sizeof(_binkey));
	_key = new _Tt_key((char *)_binkey);
	return *this;
}

Binkey & Binkey::
operator=(const char *k)
{
	memcpy((char *)_binkey, k, sizeof(_binkey));
	_key = new _Tt_key((char *)_binkey);
	return *this;
}

int
operator==(const Binkey &a, const _Tt_key &b)
{
	return b==*a._key;
}	

int
operator==(const Binkey &a, const Binkey &b)
{
	return binkey_compare(a._binkey,b._binkey)==0;
}
int
operator<(const Binkey &a, const Binkey &b)
{
	return binkey_compare(a._binkey,b._binkey)<0;
}
int
operator>(const Binkey &a, const Binkey &b)
{
	return binkey_compare(a._binkey,b._binkey)>0;
}

static int
binkey_compare(const unsigned char *pa, const unsigned char *pb)
{
	// No libc routines seem to guarantee to handle unsigned chars!
	int i = OID_KEY_LENGTH;
	while (i--) {
		if (*pa>*pb) return 1;
		if (*pa++<*pb++) return -1;
	}
	return 0;
}

void Binkey::
print(FILE* f) const
{
	if (_key.is_null()) {
		fprintf(f,"(null key)");
	} else {
		_key->print(f);
	}
}

