/*
 *  Tool Talk Database Manager
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *  This file contains the implementation of the _Tt_link_ends_record
 *  member functions.
 */

#include <stddef.h>
#include <dm/dm.h>
#include <dm/dm_link_ends_record.h>
#include <dm/dm_recfmts.h>
#include <memory.h>
#include <string.h>

const int FLD_LINK_ENDS_LINKKEY	=	0x1;
const int FLD_LINK_ENDS_DIRECTION =	0x2;
const int FLD_LINK_ENDS_ENDKEY	=	0x4;
const int FLD_LINK_ENDS_DBREFS  =	0x8;

_Tt_link_ends_record::
_Tt_link_ends_record()
{
	field = (Table_link_ends *)malloc(sizeof(Table_link_ends));
	// dbrefs field must always contain two NULL_CHAR terminated strings.
	field->dbrefs[0] = field->dbrefs[1] = NULL_CHAR;
	rec_len = offsetof(Table_link_ends,dbrefs);
}

_Tt_link_ends_record::
~_Tt_link_ends_record()
{
	free((char *)field);
}

_Tt_key_ptr _Tt_link_ends_record::
linkkey() const
{
	return new _Tt_key(field->linkkey);
}


/*
 * Set key_id and key_len depending on which fields are set.
 */
void _Tt_link_ends_record::
determine_key()
{
	switch (fields_set) {
	      case 0:
		key_id = DM_KEY_NONE;
		key_len = 0;
		break;
	      case FLD_LINK_ENDS_LINKKEY:
		key_id = DM_KEY_LINK_DIR;
		key_len = sizeof(field->linkkey);
		break;
	      case FLD_LINK_ENDS_LINKKEY+FLD_LINK_ENDS_DIRECTION:
		key_id = DM_KEY_LINK_DIR;
		key_len = sizeof(field->linkkey)+sizeof(field->direction);
		break;
	      case FLD_LINK_ENDS_ENDKEY:
		key_id = DM_KEY_END;
		key_len = sizeof(field->endkey);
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

_Tt_dm_status _Tt_link_ends_record::
set_linkkey(_Tt_key_ptr key)
{
	if (DM_DEBUG(5)) {
		printf("_Tt_link_ends_record::set_linkkey - key = ");
		key->print();
	}
	memcpy(field->linkkey, key->content(), sizeof(field->linkkey));
	fields_set |= FLD_LINK_ENDS_LINKKEY;
	return DM_OK;
}

_Tt_dm_status _Tt_link_ends_record::
set_linkkey(_Tt_string loid)
{
	_Tt_oid_ptr oidp = new _Tt_oid();
	if (oidp->open(loid) != DM_OK) {
		return DM_ERROR;
	}
	return set_linkkey(oidp->key());
}

char _Tt_link_ends_record::
dir() const
{
	return field->direction;
}

void _Tt_link_ends_record::
set_dir(char ldir)
{
	field->direction = ldir;
	fields_set |= FLD_LINK_ENDS_DIRECTION;
}

_Tt_key_ptr _Tt_link_ends_record::
endkey() const
{
	return new _Tt_key(field->endkey);
}

_Tt_dm_status _Tt_link_ends_record::
set_endkey(_Tt_key_ptr key)
{
	if (DM_DEBUG(5)) {
		printf("_Tt_link_ends_record::set_endkey - key = ");
		key->print();
	}
	memcpy(field->endkey, key->content(), sizeof(field->endkey));
	fields_set |= FLD_LINK_ENDS_ENDKEY;
	return DM_OK;
}

_Tt_dm_status _Tt_link_ends_record::
set_endkey(_Tt_string oid)
{
	_Tt_oid_ptr oidp = new _Tt_oid();
	if (oidp->open(oid) != DM_OK) {
		return DM_ERROR;
	}
	return set_endkey(oidp->key());
}

/* Return the LINK oid as the string "<key>:<dbref>" */

_Tt_dm_status _Tt_link_ends_record::
get_link(_Tt_string &loid) const
{
	_Tt_string s;
	_Tt_key_ptr k;

	k = new _Tt_key(field->linkkey);
	
	s = (_Tt_string)*k;
	s = s.cat(":");
	s = s.cat(ldbref());
	loid = s;
	return DM_OK;
}

/* Return the link oid as a _Tt_oid */

_Tt_dm_status _Tt_link_ends_record::
get_link(_Tt_oid_ptr &loid) const
{
	_Tt_dbref_ptr lref;
	if (_tt_dm->create_dbref(ldbref(), lref) != DM_OK) {
		return DM_ERROR;
	}
	loid = new _Tt_oid(lref, linkkey());
	return DM_OK;
}

/* Set the link's key and dbref given an oid */

_Tt_dm_status _Tt_link_ends_record::
set_link(_Tt_oid_ptr loid)
{
	set_linkkey(loid->key()); /* set end key */
	set_ldbref(_Tt_string(*loid->dbref()));
	return DM_OK;
}

_Tt_dm_status _Tt_link_ends_record::
set_link(_Tt_string loid) 
{
	_Tt_oid_ptr oid = new _Tt_oid();
	if (oid->open(loid) == DM_CONVERSION_ERROR) {
		return DM_CONVERSION_ERROR;
	}
	return set_link(oid);
}

/* Return the END oid as the string "<key>:<dbref>" */

_Tt_dm_status _Tt_link_ends_record::
get_end(_Tt_string &eoid) const
{
	_Tt_key_ptr k = new _Tt_key(field->endkey);
	_Tt_string s = (_Tt_string)*k;
	s = s.cat(":");
	s = s.cat(edbref());
	eoid = s;
	return DM_OK;
}

/* Return the END oid as a _Tt_oid */

_Tt_dm_status _Tt_link_ends_record::
get_end(_Tt_oid_ptr &eoid) const
{
	_Tt_dbref_ptr eref;
	_Tt_key_ptr k = new _Tt_key(field->endkey);

	if (_tt_dm->create_dbref(edbref(), eref) != DM_OK) {
		return DM_ERROR;
	}
	eoid = new _Tt_oid(eref, k);
	return DM_OK;
}

/* Set the END's key and dbref given an oid */

_Tt_dm_status _Tt_link_ends_record::
set_end(_Tt_oid_ptr eoid)
{
	set_endkey(eoid->key()); /* set end key */
	set_edbref((char *)(_Tt_string)*eoid->dbref());
	return DM_OK;
}

_Tt_dm_status _Tt_link_ends_record::
set_end(_Tt_string eoid)
{
	_Tt_oid_ptr oid = new _Tt_oid();
	if (oid->open(eoid) == DM_CONVERSION_ERROR) {
		return DM_CONVERSION_ERROR;
	}
	return set_end(oid);
}

char * _Tt_link_ends_record::
ldbref() const
{
	return field->dbrefs;
}

char * _Tt_link_ends_record::
edbref() const
{
	return (field->dbrefs + strlen(field->dbrefs) + 1);
}

void _Tt_link_ends_record::
set_ldbref(char *new_ldbref)
{
	_Tt_string old_edbref = edbref();
	char *p, *q;

	p = new_ldbref;
	q = field->dbrefs;
	while (*q++ = *p++);
	p = (char *)old_edbref;
	while (*q++ = *p++);
	rec_len = q-(char *)field;
}

void _Tt_link_ends_record::
set_edbref(char *new_edbref)
{
	char *p, *q;

	q = field->dbrefs;
	while (*q++);
	p = new_edbref;
	while (*q++ = *p++);
	rec_len = q-(char *)field;
}

void _Tt_link_ends_record::
print(FILE *fs) const
{
	char	*lkey =	(char *)(_Tt_string)*linkkey();

	_Tt_record::print(fs);
	fprintf(fs,
		"linkkey:   %s\n"
		"direction: %c\n"
		"endkey:    %s\n"
		"linkdbref: %s\n"
		"enddbref:  %s>\n",
		lkey,
		dir(),
		(char *)(_Tt_string)*endkey(),
		ldbref(),
		edbref());
}

char *_Tt_link_ends_record::
bufadr()
{
	return (char *)field;
}

const char *_Tt_link_ends_record::
bufadr() const
{
	return (const char *)field;
}

