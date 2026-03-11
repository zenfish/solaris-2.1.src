/*
 *
 * lm_link_filter.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#include <lm/lm_link_filter.h>
#include <lm/link.h>     
#include <api/c/tt_c.h>
#include <api/c/ls_c.h>
#include <osfcn.h>

_Ls_link_filter::
_Ls_link_filter()
{
	filter = FILTER_ALL;
	cached_uid = geteuid();
}

_Ls_link_filter::
~_Ls_link_filter()
{
}


     
/*
 * Get the link filter named by the session link filter property.
 */
_Ls_lm_status _Ls_link_filter::
set_from_session(_Tt_string sessid)
{
	int stackmark = tt_mark();
	char *t;
	_Tt_string filtername;
	

	t = tt_session_prop(sessid,LS_FILTER_PROPNAME,0);
	if (TT_OK!=tt_ptr_error(t) ||
	    t==(char*)0) {
		// No session filter set yet. Probably ought to
		// initialize from the user preference object, but
		// currently that's unavailable outside of the
		// linkmgr. So use hard-coded default of SHOW_ALL_LINKS.
		filtername = SHOW_ALL_LINKS;
	} else {
		filtername = t;
	}
	if (filtername==SHOW_ALL_LINKS) {
		filter = FILTER_ALL;
	} else if (filtername==HIDE_ALL_LINKS) {
		filter = FILTER_NONE;
	} else if (filtername==HIDE_THIRD_PARTY_LINKS) {
		filter = FILTER_MINE;
	} else {
		//Unknown filter name...
		filter = FILTER_ALL;
		tt_release(stackmark);
		return (_Ls_lm_status)TT_ERR_INTERNAL;
	}
	tt_release(stackmark);
	return (_Ls_lm_status)LS_OK;
}

/*
 * See if the given link is in the filter.
 */
int _Ls_link_filter::
shows_link(_Tt_string linkid) const
{
	_Ls_lm_status err;
	_Ls_link_ptr link;
	_Tt_string_list_ptr propvalues;
	_Tt_string propvalue;
	int result;

	switch (filter) {
	      case FILTER_ALL:
		return 1;
	      case FILTER_NONE:
		return 0;
	      case FILTER_MINE:
		result = 1;
		err = _lm_open(linkid, link);
		if (err!=LS_OK) {
			result = 0;
		} else {
			err = link->prop_get(TT_OBJECT_OWNER_PROPERTY,
					     propvalues);
			if (err!=LS_OK || propvalues->count()<1) {
				result = 0;
			} else {
				propvalue = propvalues->top();
				if (propvalue.len()!=sizeof(uid_t)) {
					result = 0;
				} else if (*(uid_t *)(char *)propvalue !=
					   cached_uid) {
					result = 0;
				}
			}
			err = link->close();
		}
		return result;
	}
}

/*
 * See if the given node is in the filter.
 */
int _Ls_link_filter::
shows_node(_Tt_string objid) const
{
	unsigned char *propval;
	int proplen;
	int result;

	switch (filter) {
	      case FILTER_ALL:
		return 1;
	      case FILTER_NONE:
		return 0;
	      case FILTER_MINE:
		int stackmark = tt_mark();	
		tt_spec_bprop(objid,TT_OBJECT_OWNER_PROPERTY, 0,
			      &propval, &proplen);
		if (proplen!=sizeof(uid_t) ||
		    propval == (unsigned char *)0) {
			result = 0;
		} else if (*(uid_t *)propval==cached_uid) {
			result = 1;
		} else {
			result = 0;
		}
		tt_release(stackmark);
		return result;
	}
}

void _Ls_link_filter::
print(FILE *fs) const
{
	(void)fprintf(fs,"<_Ls_link_filter: %s>\n",
		      filter==FILTER_ALL?	"ALL"	:
		      filter==FILTER_NONE?	"NONE"	:
		      filter==FILTER_MINE?	"MINE"	:
		      				"UNKNOWN");
}

implement_ptr_to(_Ls_link_filter)
