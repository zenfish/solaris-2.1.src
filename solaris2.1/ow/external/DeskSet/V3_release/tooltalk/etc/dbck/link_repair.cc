/*
 *
 * link_repair.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stddef.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>     
#include "link.h"
#include "options_ls.h"
#include "lsdbck.h"
#include "mp/mp_node.h"
     
     
     void Link::
     repair_link()
{
	// by this point all the information about the link is collected
	// in the Link instance.  We make any requested changes to
	// the Link instance, then completely replace the
	// info on disk with the info from the Link instance.
	
	if (opts->repair_type_p()) {
		type = opts->repair_type();
	}
	
	// UNIMP: delete the old link
		
	if (opts->repair_delete_p()) {
		// don't recreate the link.
	} else {
		// UNIMP:  recreate the link (how to preserve its id?)
		// UNIMP:  add in all ends and props.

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
				// UNIMP: Set the first property
				
				while(v.next()) {
					// UNIMP: add any remaining properties.
				}
			}
		}
	}
}

