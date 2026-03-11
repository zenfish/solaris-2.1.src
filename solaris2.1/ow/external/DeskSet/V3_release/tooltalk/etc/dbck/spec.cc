/*
 *
 * spec.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stddef.h>
#include <stdio.h>
#include <errno.h>

#if defined(SVR4)
// These aren't in the SVR4 header files, but we'll assume they're there.
extern int sys_nerr;
extern char *sys_errlist[];
#endif /* SVR4 */

#include <sys/stat.h>     
#include "spec.h"
#include "options_tt.h"
#include "ttdbck.h"

Spec::
Spec()     
{
	key = (Binkey *) 0;
	filename = "";
	type = "";
	props = new Prop_table(_tt_prop_name);
	propnames = new _Tt_string_list;
}

void Spec::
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

void Spec::
print(FILE *f) const
{
	print_key(f);
	print_mand(f);
	print_props(f);
}
void Spec::
print_key(FILE *f) const
{
	fprintf(f,
		"-----------\n"
		"Spec key:       ");
	key->print(f);
	fprintf(f, "\n");
}

void Spec::
print_mand(FILE *f) const
{
	fprintf(f,
		"Type: %s\nFile: %s\n",
		(char *)type, (char *)filename);
}

void Spec::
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
// Called when all info for a spec has been accumulated; see if the
// spec is selected under the current selection options, diagnose
// according to diagnostic options, print according to printing
// options.
//
void Spec::
process_spec()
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

	_Tt_string filehostname, filelocalpath;
	filelocalpath = filename.split(':',filehostname);

	if (opts->selecting_p()) {
		if (opts->sel_filename_p()) {
			if (!filelocalpath.sh_match(opts->sel_filename())) {
				return;
			}
		}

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
			if (filename=="") {
				bad_flags |= BAD_NOFILE;
			}
			switch (type_list->count()) {
			      case 0:
				bad_flags |= BAD_NOTYPE;
				break;
			      case 1:
				ot = (*tdb_ptr)->otable->lookup(type);
				if (ot.is_null()) {
					bad_flags |= BAD_TYPE;
				}
				break;
			      default:
				bad_flags |= BAD_MULTITYPE;
			}
		}
				
		if (opts->diag_exist_p() && filename!="") {
			struct stat statbuf;

			// HACK: ought to check that filehostname is
			// same as localhost, but that's expensive
			// due to aliases, possibly domain-qualified
			// names, etc.
			if (-1==stat(filelocalpath,&statbuf)) {
				save_errno = errno;
				bad_flags |= BAD_FILE_STAT;
			}
		}
	}


	// a spec is eligible for display or repair only if it passes all
	// selection options (if not, we returned earlier) and if either the
	// spec is bad somehow, or we aren't diagnosing in which case we
	// always display or repair all selected specs.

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
			printf("Error: no file for spec.\n");
		}
		if ((bad_flags & BAD_NOTYPE)!=0) {
			printf("Error: no type for spec.\n");
		}
		if ((bad_flags & BAD_TYPE)!=0) {
			printf("Error: Type %s not in type database.\n");
		}
		if ((bad_flags & BAD_MULTITYPE)!=0) {
			printf("Error: spec has multiple "
			       "values for type property.\n");
		}
		if ((bad_flags & BAD_FILE_STAT)!=0) {
			printf("Error: file %s not found, "
			       "errno = %d (%s)\n",
			       (char *)filename,
			       save_errno,
			       (save_errno<sys_nerr) ?
			         sys_errlist[save_errno] : "unknown");
		}

		// put the spec on the list for later processing.

		if (opts->repairing_p()) {
			specs_to_repair->append(this);
		}
	}
}

