/*
 *  Tool Talk Database Manager
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *  This file contains the implementation of the _Tt_link_access_record
 *  member functions.
 */

#include <dm/dm_link_access_record.h>
#include <dm/dm_oid.h>
#include <dm/dm_recfmts.h>     
#include <memory.h>
#include <sys/types.h>
#include <netinet/in.h>     


const int FLD_LINK_ACCESS_LINKKEY	= 	0x1;
const int FLD_LINK_ACCESS_PERMISSIONS	=	0x2;
const int FLD_LINK_ACCESS_USER		=	0x4;
const int FLD_LINK_ACCESS_GROUP		=	0x8;

_Tt_link_access_record::
_Tt_link_access_record()
{
	field = (Table_link_access *)malloc(sizeof(Table_link_access));
	rec_len = sizeof(Table_link_access);
}

_Tt_link_access_record::
~_Tt_link_access_record()
{
	free((char *)field);
}


/*
 * Set key_id and key_len depending on which fields are set.
 */
void _Tt_link_access_record::
determine_key()
{
	switch (fields_set) {
	      case 0:
		key_id = DM_KEY_NONE;
		key_len = 0;
		break;
	      case FLD_LINK_ACCESS_LINKKEY:
		key_id = DM_KEY_OID;
		key_len = sizeof(field->linkkey);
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

_Tt_key_ptr _Tt_link_access_record::
linkkey() const
{
	return new _Tt_key(field->linkkey);
}

void _Tt_link_access_record::
set_linkkey(_Tt_key_ptr linkkey)
{
	memcpy(field->linkkey, linkkey->content(), sizeof(field->linkkey));
	fields_set |= FLD_LINK_ACCESS_LINKKEY;
}

uid_t _Tt_link_access_record::
owner() const
{
	uid_t uid;
	memcpy((char *)&uid, (char *)&field->owner, sizeof(uid_t));
	return ntohl(uid);
}

void _Tt_link_access_record::
set_owner(uid_t _owner)
{
	memcpy((char *)&field->owner, (char *)htonl(_owner), sizeof(uid_t));
	fields_set |= FLD_LINK_ACCESS_USER;
}

gid_t _Tt_link_access_record::
group() const
{	
	gid_t gid;
	memcpy((char *)&gid, (char *)&field->group, sizeof(gid_t));
	return ntohl(gid);
}

void _Tt_link_access_record::
set_group(gid_t _group)

{
	memcpy((char *)&field->group, (char *)htonl(_group), sizeof(gid_t));
	fields_set |= FLD_LINK_ACCESS_GROUP;
}

mode_t _Tt_link_access_record::
mode() const
{
	mode_t mode;
	memcpy((char *)&mode, (char *)&field->mode, sizeof(mode_t));
	return ntohl(mode);
}

void 
_Tt_link_access_record::
set_mode(mode_t _mode)
{
	memcpy((char *)&field->mode, (char *)htonl(_mode), sizeof(mode_t));
	fields_set |= FLD_LINK_ACCESS_USER;
}

void _Tt_link_access_record::
print(FILE *fs) const
{
	_Tt_record::print(fs);
	fprintf(fs,
		"linkkey:     %s\n"
		"permissions: %o\n"
		"user:        %d\n"
		"group:       %d>\n",
		(char *)(_Tt_string)*linkkey(),
		mode(),
		owner(),
		group());
}

char *_Tt_link_access_record::
bufadr()
{
	return (char *)field;
}

const char *_Tt_link_access_record::
bufadr() const
{
	return (const char *)field;
}
