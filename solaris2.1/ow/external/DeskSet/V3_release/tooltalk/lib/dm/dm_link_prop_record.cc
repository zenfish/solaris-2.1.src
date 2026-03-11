/*
 *  Tool Talk Database Manager (DM) - dm_link_props_record.cc
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *  This file contains the implementation of the _Tt_link_prop_record
 *  member functions.
 */

#include <dm/dm_link_prop_record.h>
#include <dm/dm_oid.h>
#include <dm/dm_recfmts.h>
#include <isam.h>
#include <memory.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

const int FLD_LINK_PROP_LINKKEY		=	0x1;
const int FLD_LINK_PROP_PROPNAME	=	0x2;
const int FLD_LINK_PROP_PROPVAL		= 	0x4;

_Tt_link_prop_record::
_Tt_link_prop_record()
{
	field = (Table_link_prop *)malloc(sizeof(Table_link_prop));
	rec_len = offsetof(Table_link_prop,propval);
}

_Tt_link_prop_record::
~_Tt_link_prop_record()
{
	free((char *)field);
}


/*
 * Set key_id and key_len depending on which fields are set.
 */
void _Tt_link_prop_record::
determine_key()
{
	switch (fields_set) {
	      case 0:
		key_id = DM_KEY_NONE;
		key_len = 0;
		break;
	      case FLD_LINK_PROP_LINKKEY:
		key_id = DM_KEY_LINK_PROP;
		key_len = sizeof(field->linkkey);
		break;
	      case FLD_LINK_PROP_LINKKEY+FLD_LINK_PROP_PROPNAME:
		key_id = DM_KEY_LINK_PROP;
		key_len = sizeof(field->linkkey) + sizeof(field->propname);
		break;
	      default:
		if (fields_set & FLD_REC_NUM) {
			key_id = DM_KEY_NONE;
			key_len = 0;
		} else {
			key_id = DM_KEY_UNDEFINED;
			key_len = 0;
		}
		break;
	}
}


_Tt_key_ptr _Tt_link_prop_record::
linkkey() const
{
	return new _Tt_key(field->linkkey);
}

_Tt_dm_status _Tt_link_prop_record::
set_linkkey(_Tt_key_ptr lkey)
{
	memcpy(field->linkkey, lkey->content(), sizeof(field->linkkey));
	fields_set |= FLD_LINK_PROP_LINKKEY;
	return DM_OK;
}

_Tt_dm_status _Tt_link_prop_record::
set_linkkey(_Tt_string loid)
{
	_Tt_oid_ptr oidp = new _Tt_oid();
	if (oidp->open(loid) != DM_OK) {
		return DM_ERROR;
	}
	return set_linkkey(oidp->key());
}

_Tt_string _Tt_link_prop_record::
propname() const
{
	_Tt_string result;
	int l;

	if (field->propname[sizeof(field->propname)-1]!=NULL_CHAR) {
		// name is of maximal length, has no null at end
		l = sizeof(field->propname);
	} else {
		l = strlen(field->propname);
	}
	result.set((unsigned char *)field->propname,l);
	return result;
}

void _Tt_link_prop_record::
set_propname(_Tt_string prop_name)
{
	memset(field->propname,0,sizeof(field->propname));
	strncpy(field->propname, (char *) prop_name, sizeof(field->propname));
	fields_set |= FLD_LINK_PROP_PROPNAME;
}

_Tt_string _Tt_link_prop_record::
value() const
{
	_Tt_string s((unsigned char *)(field->propval),
		     rec_len - offsetof(Table_link_prop,propval));
	return s;
}

void _Tt_link_prop_record::
set_value(_Tt_string _value)
{
	memcpy(field->propval, (char *)_value, _value.len());
	rec_len = offsetof(Table_link_prop,propval)+_value.len();
	fields_set |= FLD_LINK_PROP_PROPVAL;
};


void _Tt_link_prop_record::
print(FILE *fs) const
{
	_Tt_record::print(fs);
	fprintf(fs,
		"linkkey:   %s\n"
		"propname:  %s\n"
		"value:     ",
		(char *)(_Tt_string)*linkkey(),
		(char *)propname());
	value().print(fs);
	fprintf(fs,"\n>\n");
}

char *_Tt_link_prop_record::
bufadr()
{
	return (char *)field;
}

const char *_Tt_link_prop_record::
bufadr() const
{
	return (const char *)field;
}
