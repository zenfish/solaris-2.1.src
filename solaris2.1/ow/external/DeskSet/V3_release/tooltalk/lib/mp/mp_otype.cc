/*
 * mp_otype.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_mp.h>
#include <mp/mp_otype.h>
#include <mp/mp_ce_attrs.h>
#include <util/tt_enumname.h>

_Tt_otype::
_Tt_otype()
{
	_ancestors = new _Tt_string_list();
	_children = (_Tt_string_list *)0;
	_inhs = new _Tt_signature_list();
	_osigs = new _Tt_signature_list();
	_hsigs = new _Tt_signature_list();
	visitp = 0;
	ce_entry = 0;
}

bool_t _Tt_otype::
xdr(XDR *xdrs)
{
	return(_otid.xdr(xdrs) &&
	       _ancestors.xdr(xdrs) &&
	       _inhs.xdr(xdrs) &&
	       _osigs.xdr(xdrs) &&
	       _hsigs.xdr(xdrs) &&
	       xdr_int(xdrs, &visitp));
}

_Tt_otype::
_Tt_otype(_Tt_string otid)
{
	_otid = otid;
	visitp = 0;
}

_Tt_otype::
~_Tt_otype()
{
}


_Tt_string _Tt_otype::
otid()
{
	return _otid;
}

void _Tt_otype::set_otid(_Tt_string otid)
{
	_otid = otid;
}


void _Tt_otype::
set_ancestors(_Tt_string_list_ptr ancs)
{
	_ancestors = ancs;
}

void _Tt_otype::
append_inhs(_Tt_signature_ptr sig)
{
	if (_inhs.is_null()) {
		_inhs = new _Tt_signature_list();
		_inhs->push(sig);
	} else {
		_Tt_signature_list_cursor	sc(_inhs);

		while (sc.next()) {
			if (sc->match(sig)) {
				return;
			}
		}
		_inhs->append(sig);
	}
}


void _Tt_otype::
append_osig(_Tt_signature_ptr sig)
{
	sig->set_pattern_category(TT_OBSERVE);

	if (_osigs.is_null()) {
		_osigs = new _Tt_signature_list();
		_osigs->push(sig);
	} else {
		_Tt_signature_list_cursor 	sc(_osigs);

		while (sc.next()) {
			if (sc->match(sig)) {
				return;
			}
		}
		_osigs->append(sig);
	}
}


void _Tt_otype::
append_hsig(_Tt_signature_ptr sig)
{
	sig->set_pattern_category(TT_HANDLE);

	if (_hsigs.is_null()) {
		_hsigs = new _Tt_signature_list();
		_hsigs->push(sig);
	} else {
		_Tt_signature_list_cursor 	sc(_hsigs);

		while (sc.next()) {
			if (sc->match(sig)) {
				return;
			}
		}
		_hsigs->append(sig);
	}
}

void _Tt_otype::
append_osigs(_Tt_signature_list_ptr sigs)
{
	_Tt_signature_list_cursor 	sc(sigs);

	while (sc.next()) {
		sc->set_pattern_category(TT_OBSERVE);
	}
	if (_osigs.is_null()) {
		_osigs = sigs;
	} else {
		_osigs->append_destructive(sigs);
	}
}


void _Tt_otype::
append_hsigs(_Tt_signature_list_ptr sigs)
{
	_Tt_signature_list_cursor 	sc(sigs);

	while (sc.next()) {
		sc->set_pattern_category(TT_HANDLE);
	}
	if (_hsigs.is_null()) {
		_hsigs = sigs;
	} else {
		_hsigs->append_destructive(sigs);
	}
}

void _Tt_otype::
print(FILE *fs) const
{
	_Tt_string_list_cursor		anc;

	if (_otid.len()) {
		fprintf(fs, "\t(\n\t\t(%s,%s,<",
			_tt_ce_attr_string(_TYPE_NAME),
			_tt_ce_attr_string(_TT_TOOLTALK_OTYPE));
		_otid.print(fs);
		fputs(">)\n", fs);
		fprintf(fs,"\t\t(%s,string,<%s>)\n",
			_tt_ce_attr_string(_TT_TOOLTALK_TYPE),
			_tt_ce_attr_string(_TT_TOOLTALK_OTYPE));
		if (! _ancestors.is_null()) {
			anc.reset(_ancestors);
			while (anc.next()) {
				fprintf(fs,"\t\t(%s,string,<%s>)\n",
					_tt_ce_attr_string(_TT_PARENT),
					(char *)*anc);
			}
		}
		fprintf(fs,"\t)");
	}
}

_Tt_string_list_ptr & _Tt_otype::
children()
{
	_Tt_otype_table_cursor c;
	_Tt_string_list_ptr plist;
	_Tt_string parname;
	_Tt_otype_ptr cparent;

	if (!_children.is_null()) {
		return _children;
	}
	_children = new _Tt_string_list;

	c.reset(_tt_s_mp->otable);
	while(c.next()) {
		plist = c->parents();
		if (!plist.is_null() && plist->count()!=0) {
			parname = plist->top();
			cparent = _tt_s_mp->otable->lookup(parname);
			if (!cparent.is_null()) {
				if (cparent->otid() == otid()) {
					_children->append(c->otid());
				}
			}
		}
	}
	return _children;
}



_Tt_string_list_ptr & _Tt_otype::
parents()
{
	return _ancestors;
}


_Tt_signature_list_ptr &_Tt_otype::
hsigs()
{
	return _hsigs;
}

_Tt_signature_list_ptr &_Tt_otype::
osigs()
{
	return _osigs;
}


void _Tt_otype::
pretty_print(FILE *fs) const
{
	_Tt_string_list_cursor		anc;
	_Tt_signature_list_cursor	sigs;

	fprintf(fs,"otype ");
	_otid.print(fs);
	if (! _ancestors.is_null() && _ancestors->count()) {
		fprintf(fs," :");
		anc.reset(_ancestors);
		while (anc.next()) {
			fprintf(fs," %s", (char *)*anc);
		}
	}
	fprintf(fs," {\n");
	if (!_hsigs.is_null() && _hsigs->count()) {
		fprintf(fs,"handle:\n");
		sigs.reset(_hsigs);
		while (sigs.next()) {
			fprintf(fs,"\t");
			sigs->pretty_print(fs);
		}
	}
	if (!_osigs.is_null() && _osigs->count()) {
		fprintf(fs,"observe:\n");
		sigs.reset(_osigs);
		while (sigs.next()) {
			fprintf(fs,"\t");
			sigs->pretty_print(fs);
		}
	}
	fprintf(fs,"};\n");
}

_Tt_string
_tt_otype_otid(_Tt_object_ptr &o)
{
	return(((_Tt_otype *)o.c_pointer())->otid());
}

void 
_tt_otype_print(FILE *fs, const _Tt_object *obj)
{
	((_Tt_otype *)obj)->print(fs);
}
