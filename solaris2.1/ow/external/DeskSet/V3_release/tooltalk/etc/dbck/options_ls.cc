/*
 *
 * options_ls.cc
 *
 * lsdbck option handling routines
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <stdlib.h>
#include "dbck.h"     
#include "options_ls.h"

Dbck_linkoptions::
Dbck_linkoptions()
{
	_diag_check_p = 0;
	_diag_rep_p = 0;
	_disp_ends_p = 0;
	_repair_exist_p = 0;
	_repair_push_p = 0;
	_repair_pull_p = 0;
}	


/*
 * Return the getopt valid-options string
 */
char * Dbck_linkoptions::
optstring()
{
	return "hvf:k:t:bxcrimepaIT:XZRCd:";
}

int Dbck_linkoptions::
set_option(int optchar, const char *optval)
{
	switch (optchar) {
	      case 'a':
		_disp_id_p = _disp_mand_p = _disp_ends_p = _disp_prop_p = 1;
		break;
	      case 'c':
		_diag_check_p = 1;
		break;
	      case 'r':
		_diag_rep_p = 1;
		break;
	      case 'e':
		_disp_ends_p = 1;
		break;
	      case 'X':
		_repair_exist_p = 1;
		break;
	      case 'C':
		_repair_push_p = 1;
		break;
	      case 'R':
		_repair_pull_p = 1;
		break;
	      default:
		return set_common_option(optchar, optval);
	}
	return 1;
}


void Dbck_linkoptions::
print(FILE *f) const
{
	Dbck_options::print(f);
	if (_diag_check_p) {
		fprintf(f,"Send check messages to link ends.\n");
	}
	if (_diag_rep_p) {
		fprintf(f,"Compare replicates to their masters.\n");
	}
	if (_disp_ends_p) {
		fprintf(f,"Display link ends\n");
	}
	if (_repair_exist_p) {
		fprintf(f,"Repair by deleting non-existent ends\n");
	}	
	if (_repair_push_p) {
		fprintf(f,"Repair by pushing masters out to replicates\n");
	}	
	if (_repair_pull_p) {
		fprintf(f,"Repair by pulling replicates from masters\n");
	}	
	fprintf(f,">\n");
}
