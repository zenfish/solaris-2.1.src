/*
 *
 * options.cc
 *
 * Common option handling routines
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <util/copyright.h>
#if defined(sgi)
#include <getopt.h>
#endif     
#include "dbck.h"     
#include "options.h"
     
Dbck_options::
Dbck_options()
{
	_dbdirectories = new _Tt_string_list;
#ifdef OPT_CLASSING_ENGINE
	_use_xdr_typedb_p = 0;
#else
	_use_xdr_typedb_p = 1;
#endif	
	_sel_filename_p = 0;
	_sel_filename = (char *) 0;
	_sel_objid_p = 0;
	_sel_objid_key = (_Tt_key *) 0;
	_sel_type_p = 0;
	_sel_type = (char *) 0;
	_diag_badform_p = 0;
	_diag_exist_p = 0;
	_disp_id_p = 0;
	_disp_mand_p = 0;
	_disp_prop_p = 0;
	_repair_netisam_p = 0;
	_repair_type_p = 0;
	_repair_type = (char *) 0;
	_repair_delete_p = 0;
	_debug_level = 0;
}

int Dbck_options::
set_opts(int argc, const char **argv)
{
	int c;
	char *opts = optstring();

	while (-1 != (c = getopt(argc,(char * const *)argv,opts))) {
		if (!set_option(c, optarg)) {
			//print help
			return 0;
		}
	}
	_dbdirectories = new _Tt_string_list;
	for (; optind<argc; ++optind) {
		_Tt_string s(argv[optind]);
		_dbdirectories->append(s);
	}
	return 1;
}


int Dbck_options::
set_common_option(int optchar, const char *optval)
{
	switch (optchar) {
	      case '?':
	      case 'h':		// treat h as illegal, forces Usage: msg
		return 0;
	      case 'v':
		_TT_PRINT_VERSIONS(progname)
		exit(0);
	      case 'd':
		_debug_level = atoi(optval);
		break;
	      case 'f':
		_sel_filename_p = 1;
		_sel_filename = optval;
		break;
	      case 'X':
		_use_xdr_typedb_p = 1;
		break;
	      case 'k':
		_sel_objid_p = 1;
		_sel_objid_key = new _Tt_key(_Tt_string(optval));
		break;
	      case 't':
		_sel_type_p = 1;
		_sel_type = optval;
		break;
	      case 'b':
		_diag_badform_p = 1;
		break;
	      case 'x':
		_diag_exist_p = 1;
		break;
	      case 'i':
		_disp_id_p = 1;
		break;
	      case 'm':
		_disp_mand_p = 1;
		break;
	      case 'p':
		_disp_prop_p = 1;
		break;
	      case 'I':
		_repair_netisam_p = 1;
		break;
	      case 'T':
		_repair_type_p = 1;
		_repair_type = optval;
		break;
	      case 'Z':
		_repair_delete_p = 1;
		break;
	      default:
		return 0;
	}
	return 1;
}

void Dbck_options::
print(FILE *f) const
{
	fprintf(f,"%s <\n",type_string());
	fprintf(f,"\nDirectories:\n");
	dbdirectories()->print(_tt_string_print,f);
	fprintf(f,"\n");
	if (_use_xdr_typedb_p) {
		fprintf(f,"Use XDR type data base.\n");
	} else {
		fprintf(f,"Use Classing Engine type data base.\n");
	}
			
	if (_sel_filename_p) {
		fprintf(f,"Select by filename: %s\n",
			(char *)_sel_filename);
	}
	if (_sel_objid_p) {
		fprintf(f,"Select by objid key:");
		_sel_objid_key->print(f);
		fprintf(f,"\n");
	}
	if (_sel_type_p) {
		fprintf(f,"Select by type: %s\n",
			(char *)_sel_type);
	}
	if (_diag_badform_p) {
		fprintf(f,"Diagnose badly formed entities\n");
	}
	if (_diag_exist_p) {
		fprintf(f,"Diagnose references to non-existent entities\n");
	}
	if (_disp_id_p) {
		fprintf(f,"Display ids\n");
	}
	if (_disp_mand_p) {
		fprintf(f,"Display mandatory data\n");
	}
	if (_disp_prop_p) {
		fprintf(f,"Display properties and values data\n");
	}
	if (_repair_netisam_p) {
		fprintf(f,"Invoke NetISAM isrepair() function before "
			"inspecting\n");
	}
	if (_repair_type_p) {
		fprintf(f,"Repair by setting to type: %s\n",
			(char *)_repair_type);
	}	
	if (_repair_delete_p) {
		fprintf(f,"Repair by deleting\n");
	}
	fprintf(f,"Debugging printout level %d\n",_debug_level);
}




