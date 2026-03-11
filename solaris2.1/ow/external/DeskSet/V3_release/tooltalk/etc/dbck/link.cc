/*
 *
 * link.cc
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

Link::
Link()     
{
	key = (Binkey *) 0;
	type = "";
	linkid = "";
	props = new Prop_table(_tt_prop_name);
	propnames = new _Tt_string_list;
	to_ends = new _Tt_string_list;
	from_ends = new _Tt_string_list;
}

void Link::
add_prop_and_value(_Tt_string propname, _Tt_string value)
{
	// the reason we need to keep the list of names in 
	// propnames is that we want to preserve the order in
	// which they were encountered, so that adding them
	// back in goes smoothly.  A tt_table method that
	// returned a sorted list of keys would be nice, but
	// right now I don't have time... RFM 1/10/91

	Prop_ptr sp = props->lookup(propname);

	if (sp.is_null()) {
		sp = new Prop(propname);
		props->insert(sp);
		propnames->append(propname);
	}

	sp->_values->append(value);
}

void Link::
add_end(const char /*link_end_dir*/, _Tt_string /*link_end_objid*/)
{
	// Unimplemented
}

void Link::
add_linkid(_Tt_string /*linkid*/)
{
	// Unimplemented
}	   


void Link::
print(FILE *f) const
{
	print_key(f);
	print_mand(f);
	print_props(f);
}
void Link::
print_key(FILE *f) const
{
	fprintf(f,
		"-----------\n"
		"Link key:       ");
	key->print(f);
	fprintf(f, "\n");
}

void Link::
print_mand(FILE * /*f*/) const
{

}

void Link::
print_props(FILE *f) const
{
	_Tt_string_list_cursor c;
	Prop_ptr sp;
	_Tt_string_list_cursor v;
	int i;
	
	c.reset(propnames);
	while(c.next()) {
		sp = props->lookup(*c);
		v.reset(sp->_values);
		i = 0;
		while(v.next()) {
			fprintf(f,
				"Property %32s[%2d] = ",
				(char *)sp->_name, i++);
			v->print(f);
			fprintf(f,"\n");
		}
	}
}
	

//
// Called when all info for a link has been accumulated; see if the
// link is selected under the current selection options, diagnose
// according to diagnostic options, print according to printing
// options.
//
void Link::
process_link()
{
	// Possible things to go wrong.  Done as a bitmap not so much
	// to save space, but to make the determination whether any
	// bad things were found easy, by seeing if bad_flags is nonzero.

	int bad_flags = 0;
	const int BAD_NOFILE = 1;
	const int BAD_NOTYPE = 2;
	const int BAD_MULTITYPE = 4;
	const int BAD_FILE_STAT = 8;
	const int BAD_TYPE = 0x10;

	int save_errno = 0;

	Prop_ptr sp;	
	_Tt_otype_ptr ot;
	_Tt_string_list_ptr type_list;

	// All the props have been accumulated, now we can pick out
	// the type if it's there.
	
	sp = props->lookup(_Tt_string(TYPE_PROP_NAME));
	if (!sp.is_null()) {
		type_list = sp->_values;
	} else {
		type_list = new _Tt_string_list;
	}

	if (type_list->count()==1) {
		type = type_list->top();
	} else {
		type = "";
	}

	if (opts->selecting_p()) {

		if (opts->sel_type_p()) {
			if (!type.sh_match(opts->sel_type())) {
				return;
			}
		}

		if (opts->sel_objid_p()) {
			if (*key != *opts->sel_objid_key()) {
				return;
			}
		}
	}

	if (opts->diagnosing_p()) {
		if (opts->diag_badform_p()) {
			switch (type_list->count()) {
			      case 0:
				bad_flags |= BAD_NOTYPE;
				break;
			      case 1:
				/* ot = (*tdb_ptr)->otable->lookup(type);
  				   if (ot.is_null()) {
					   bad_flags |= BAD_TYPE;
				   }
				 */
				break;
			      default:
				bad_flags |= BAD_MULTITYPE;
			}
		}
	}


	// a link is eligible for display or repair only if it passes all
	// selection options (if not, we returned earlier) and if either the
	// link is bad somehow, or we aren't diagnosing in which case we
	// always display or repair all selected links.

	if (bad_flags || !opts->diagnosing_p()) {
		if (opts->displaying_p() || bad_flags) {
			print_key(stdout);
		}

		if (opts->disp_mand_p()) {
			print_mand(stdout);
		}

		if (opts->disp_prop_p()) {
			print_props(stdout);
		}

		// if we are diagnosing, now is the time to print the
		// diagnostics. Note that bad_flags will be zero if
		// we aren't diagnosing...

		if ((bad_flags & BAD_NOFILE)!=0) {
			printf("Error: no file for link.\n");
		}
		if ((bad_flags & BAD_NOTYPE)!=0) {
			printf("Error: no type for link.\n");
		}
		if ((bad_flags & BAD_TYPE)!=0) {
			printf("Error: Type %s not in type database.\n");
		}
		if ((bad_flags & BAD_MULTITYPE)!=0) {
			printf("Error: link has multiple "
			       "values for type property.\n");
		}

		// put the link on the list for later processing.

		if (opts->repairing_p()) {
			links_to_repair->append(this);
		}
	}
}

