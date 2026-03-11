/*
 *
 * spec_repair.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stddef.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>     
#include "spec.h"
#include "options_tt.h"
#include "ttdbck.h"
#include "mp/mp_node.h"
#include "dm/dm_path.h"
     
     
     void Spec::
     repair_spec()
{
	// by this point all the information about the spec is collected
	// in the Spec instance.  We make any requested changes to
	// the Spec instance, then completely replace the
	// info on disk with the info from the Spec instance.
	
	_Tt_node_ptr newspec;
	_Tt_oid_ptr oid;
	_Tt_mp_status mp_err;
	Tt_status tt_err;
	_Tt_dm_status dm_err;
	
	if (opts->repair_type_p()) {
		type = opts->repair_type();
	}
	
	if (opts->repair_filename_p()) {
		filename = opts->repair_filename();
	}
	
	
	newspec = new _Tt_node;
	oid = new _Tt_oid(*dbref_under_repair_ptr, key->key());
	
	mp_err = newspec->open((_Tt_string)(*oid));
	switch (mp_err) {
	    case _MP_OK:
		tt_err = TT_OK;
		break;
	    case _MP_ERR_ACCESS:
		tt_err = TT_ERR_ACCESS;
		break;
	    case _MP_ERR_TYPE:
		tt_err = TT_ERR_OTYPE;
		break;
	    case _MP_ERR_DB:
		tt_err = TT_ERR_DBAVAIL;
		break;
	    case _MP_NO_NODE:
		tt_err = TT_ERR_OBJID;
		break;
	    case _MP_ERR:
	    default:
		tt_err = TT_ERR_INTERNAL;
		break;
	}
	if (tt_err != TT_OK) {
		fprintf(stderr, "ttdbck: error in _Tt_node::open(): %s\n",
			tt_status_message(tt_err));
		return;
	}
	mp_err = newspec->destroy();
	switch (mp_err) {
	    case _MP_OK:
		tt_err = TT_OK;
		break;
	    case _MP_ERR_ACCESS:
		tt_err = TT_ERR_ACCESS;
		break;
	    case _MP_ERR_TYPE:
		tt_err = TT_ERR_OTYPE;
		break;
	    case _MP_ERR_DB:
		tt_err = TT_ERR_DBAVAIL;
		break;
	    case _MP_NO_NODE:
		tt_err = TT_ERR_OBJID;
		break;
	    case _MP_ERR:
	    default:
		tt_err = TT_ERR_INTERNAL;
		break;
	}
	if (tt_err != TT_OK) {
		fprintf(stderr, "ttdbck: error in _Tt_node::destroy(): %s\n",
			tt_status_message(tt_err));
		return;
	}
	
	if (opts->repair_delete_p()) {
		// don't recreate the spec.
	} else {
		// Should ensure we are running under a particular namespace
		// for this?  Like an override namespace to force into the
		// db under repair?
		_Tt_string network_abs_filename;
		dm_err = _tt_abs_path_of(filename, network_abs_filename);
		if (dm_err != DM_OK) {
			fprintf(stderr, "ttdbck: _tt_abs_path_of() failed.\n");
			return;
		}
		mp_err = newspec->create(network_abs_filename,key->key());
		switch (mp_err) {
		    case _MP_OK:
			tt_err = TT_OK;
			break;
		    case _MP_ERR_ACCESS:
			tt_err = TT_ERR_ACCESS;
			break;
		    case _MP_ERR_TYPE:
			tt_err = TT_ERR_OTYPE;
			break;
		    case _MP_ERR_DB:
			tt_err = TT_ERR_DBAVAIL;
			break;
		    case _MP_NO_NODE:
			tt_err = TT_ERR_OBJID;
			break;
		    case _MP_ERR:
		    default:
			tt_err = TT_ERR_INTERNAL;
			break;
		}
		if (tt_err != TT_OK) {
			fprintf(stderr,
				"ttdbck: error in _Tt_node::create(): %s\n",
				tt_status_message(tt_err));
			return;
		}
		newspec->set_type(type);
		
		_Tt_string_list_cursor c;
		Prop_ptr sp;
		_Tt_string_list_cursor v;
		
		c.reset(propnames);
		while(c.next()) {
			sp = props->lookup(*c);
			v.reset(sp->_values);
			if (!v.next()) {
				// No values for the property.  This is
				// theoretically impossible -- delete the
				// property.
			} else if (sp->_name == TYPE_PROP_NAME) {
				// this is the special prop that holds the
				// type name. Don't try to set it by that name.
			} else {
				// Set the first property
				newspec->set_propval(sp->_name,*v);
				while(v.next()) {
					// add any remaining properties.
					newspec->add_propval(sp->_name,*v);
				}
			}
		}
	}
	
	mp_err = newspec->close();
	switch (mp_err) {
	    case _MP_OK:
		tt_err = TT_OK;
		break;
	    case _MP_ERR_ACCESS:
		tt_err = TT_ERR_ACCESS;
		break;
	    case _MP_ERR_TYPE:
		tt_err = TT_ERR_OTYPE;
		break;
	    case _MP_ERR_DB:
		tt_err = TT_ERR_DBAVAIL;
		break;
	    case _MP_NO_NODE:
		tt_err = TT_ERR_OBJID;
		break;
	    case _MP_ERR:
	    default:
		tt_err = TT_ERR_INTERNAL;
		break;
	}
	if (tt_err != TT_OK) {
		fprintf(stderr,
			"ttdbck: error in _Tt_node::close(): %s\n",
			tt_status_message(tt_err));
		return;
	}
}

