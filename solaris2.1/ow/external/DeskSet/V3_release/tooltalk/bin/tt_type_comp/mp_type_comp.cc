/*
 *
 * mp_type_comp.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * ToolTalk type compiler. Performs syntax and semantics checks on
 * type input file and then writes out the type table in xdr format
 * or in Classing Engine format.
 */

#include <stdlib.h>
#include <string.h>
#include <mp/mp_global.h>
#include <dm/dm.h>
#include <mp/mp_mp.h>
#include <mp/mp_otype.h>
#include <mp/mp_ptype.h>
#include "mp_types_table.h"
#include <mp/mp_typedb.h>
#include <util/copyright.h>
#include <util/tt_global_env.h>

#if defined(sgi)
#include <getopt.h>
#endif

typedef void (*cmd_fn)();

TT_INSERT_COPYRIGHT

#ifdef OPT_PATCH
static char PatchID[] = "Patch Id: 100626_03.";
static int Patch_ID100626_03;
#endif

extern _Tt_db_manager	*_tt_dm;
char			*help_text = 
"Usage: tt_type_comp "
#ifdef OPT_CLASSING_ENGINE
"[-X] "
#endif
"[-d {user|system|network}] [-o ofile]\n"
"                     -{p|O|P|h|v|{r type1..typeN}|{m|c|x} file}\n"
#ifdef OPT_CLASSING_ENGINE
" -X -- set default type format to XDR (must be first option specified)\n"
" -c -- produce an ascii Classing Engine type file.\n"
#endif
" -d -- specify database to operate on. one of user (default),\n"
"       system, or network.\n"
" -h -- print out this message\n"
" -m -- Merge types into specified database\n"
" -p -- print out ToolTalk types in databases\n"
" -O -- list all currently known otypes\n"
" -P -- list all currently known ptypes.\n"
" -o -- use outputfile for compiled file (if not given then output file is\n"
"       <file>.xdr"
#ifdef OPT_CLASSING_ENGINE
"for xdr format and <file>.ce for Classing Engine format"
#endif
")\n"
" -r -- remove the given types from the specified database.\n"
" -s -- don't print out any status messages.\n"
" -x -- produce an xdr format type file.\n"
" -v -- print out version number\n"
" These cpp options will be passed through:\n"
"        -undef -Dname -Idirectory -Uname -Ydirectory\n";


_Tt_string 		ifile;
_Tt_string 		cedb;
_Tt_string 		ofile;
_Tt_string_list_ptr	cargs;
#ifdef OPT_CLASSING_ENGINE
int			option_xdr = 0;
#else
int			option_xdr = 1;
#endif				// OPT_CLASSING_ENGINE
int			option_remap_ptypes = 1;
_Tt_string		cpp_options("");

void
print_usage_and_exit()
{
	printf(help_text);
	exit(1);
}


void
read_types(_Tt_string ifile, _Tt_typedb_ptr &db)
{
	if (ifile.len() == 0) {
		fprintf(stderr,"No input filename given.\n");
		exit(1);
	}
	_Tt_parse_status result;
	_Tt_types_table *table = new _Tt_types_table(ifile, result);

	if (result == _TT_PARSE_OK) {
		db = new _Tt_typedb();
		
		if (table->check_semantics() != _TT_PARSE_OK) {
			fprintf(stderr,	"Semantic error in types file.\n");
			exit(1);
		}
		db->ptable = table->ptypes();
		db->otable = table->otypes();
	} else {


		fprintf(stderr,"Syntax errors detected in %s.\n",
			(char *)ifile);
		exit(1);
	}
}


void
f_ce_print()
{
	_Tt_typedb_ptr	db;
	db = new _Tt_typedb();
	if (db->init_ce() != TT_OK) {
		fprintf(stderr,"Can't init database from CE dbs\n");
		exit(1);
	}
	db->pretty_print(stdout);
}


void
f_merge()
{

	int				status_ok = 1;
	int				overwrite;
	_Tt_typedb_ptr			db;
	_Tt_ptype_table_cursor		db_ptypes;
	_Tt_otype_table_cursor		db_otypes;
	_Tt_typedb_ptr			xdb;
	_Tt_ptype_ptr			pt;
	_Tt_otype_ptr			ot;
	Tt_status			st = TT_OK;

	if (cedb != "user" && cedb != "system" && cedb != "network") {
		fprintf(stderr,"Illegal db specifier: %s\n", (char *)cedb);
		exit(1);
	}

	xdb = new _Tt_typedb();
	read_types(ifile, db);

	if ((option_xdr && (st=xdb->init_xdr(cedb)) != TT_OK) ||
	    (!option_xdr && (st=xdb->init_ce(cedb)) != TT_OK)) {
		// if TT_ERR_DBEXIST is returned from init_ce
		// we continue with the merge. It just means
		// we're starting up in an environment where
		// no tooltalk namespaces exist in any of the
		// Classing Engine databases.
		if (st != TT_ERR_DBEXIST) {
			if (st == TT_ERR_NO_MATCH) {
				fprintf(stderr,"Can't read types in %s database - version mismatch\n", (char *)cedb);
			} else {
				fprintf(stderr,
					"Can't read types in %s database\n",
					(char *)cedb);
			}
			/*
			 * The most common way for this to fail seems to be
			 * to not have OPENWINHOME set. Suggest this
			 * to the user.
			 */
			if (0==getenv("OPENWINHOME")) {
				(void)fprintf(stderr,"Environment variable "
					      " OPENWINHOME not set.\n");
			}
			exit(1);
		}
	}

	if (! xdb->begin_write(cedb)) {
		fprintf(stderr,
			"Can't initialize %s db for writing\n",
			(char *)cedb);
		exit(1);
	}
	if (! _tt_global->silent) {
		printf("======= Merging otypes...\n");
	}
	db_otypes.reset(db->otable);
	while (db_otypes.next()) {
		ot = xdb->otable->lookup(db_otypes->otid());
		overwrite = (! ot.is_null());
		if (overwrite) {
			if (! xdb->remove_otype(db_otypes->otid())) {
				fprintf(stderr,"Couldn't remove old definition for %s\n", (char *)db_otypes->otid());
				xdb->abort_write();
				exit(1);
			}
		}
		if (! _tt_global->silent) {
			printf("%s %s...\n",
			       (overwrite) ? "Overwriting" : "Writing",
			       (char *)db_otypes->otid());
		}
		if (! xdb->insert(*db_otypes)) {
			fprintf(stderr,"Couldn't add new definition for %s\n",
				(char *)db_otypes->otid());
			xdb->abort_write();
			exit(1);
		}
	}

	if (! _tt_global->silent) {
		printf("======= Merging ptypes...\n");
	}
	db_ptypes.reset(db->ptable);
	while (db_ptypes.next()) {
		pt = xdb->ptable->lookup(db_ptypes->ptid());
		overwrite = (! pt.is_null());
		if (overwrite) {
			if (! xdb->remove_ptype(db_ptypes->ptid())) {
				fprintf(stderr,"Couldn't remove old definition for %s\n", (char *)db_ptypes->ptid());
				xdb->abort_write();
			}
		}
		if (! _tt_global->silent) {
			printf("%s %s...\n",
			       (overwrite) ? "Overwriting" : "Writing",
			       (char *)db_ptypes->ptid());
		}
		if (! xdb->insert(*db_ptypes)) {
			fprintf(stderr,"Couldn't add new definition for %s\n",
				(char *)db_ptypes->ptid());
			xdb->abort_write();
		}
	}

	if (! xdb->end_write()) {
		fprintf(stderr,"Couldn't commit write.\n");
		exit(1);
	}
}


void
f_list_ptypes()
{
	_Tt_typedb_ptr			db;
	_Tt_ptype_table_cursor		db_ptypes;
	Tt_status			err;

	db = new _Tt_typedb();
	if ((option_xdr && (err = db->init_xdr()) != TT_OK) ||
	    (!option_xdr && (err = db->init_ce()) != TT_OK)) {
		if (err == TT_ERR_NO_MATCH) {
			fprintf(stderr,"Can't read types in xdr database - version mismatch\n");
		} else {
			fprintf(stderr,"Can't read types in xdr database\n");
		}
		/*
		 * The most common way for this to fail seems to be
		 * to not have OPENWINHOME set. Suggest this
		 * to the user.
		 */
		if (0==getenv("OPENWINHOME")) {
			(void)fprintf(stderr,"Environment variable "
				      " OPENWINHOME not set.\n");
		}
		exit(1);
	}
	db_ptypes.reset(db->ptable);
	while (db_ptypes.next()) {
		printf("%s\n", (char *)db_ptypes->ptid());
	}
}



void
f_list_otypes()
{
	_Tt_typedb_ptr			db;
	_Tt_otype_table_cursor		db_otypes;
	Tt_status			err;

	db = new _Tt_typedb();
	if (option_xdr) {
		if ((err = db->init_xdr()) != TT_OK) {
			if (err == TT_ERR_NO_MATCH) {
				fprintf(stderr,"Can't read types in xdr databases - version mismatch\n");
			} else {
				fprintf(stderr,"Can't read types in xdr databases\n");
			}
			/*
			 * The most common way for this to fail seems to be
			 * to not have OPENWINHOME set. Suggest this
			 * to the user.
			 */
			if (0==getenv("OPENWINHOME")) {
				(void)fprintf(stderr,"Environment variable "
					      " OPENWINHOME not set.\n");
			}

			exit(1);
		}
	} else if (db->init_ce() != TT_OK) {
		fprintf(stderr,"Can't read types in Classing Engine databases\n");
		/*
		 * The most common way for this to fail seems to be
		 * to not have OPENWINHOME set. Suggest this
		 * to the user.
		 */
		if (0==getenv("OPENWINHOME")) {
			(void)fprintf(stderr,"Environment variable "
				      " OPENWINHOME not set.\n");
		}

		exit(1);
	}
	db_otypes.reset(db->otable);
	while (db_otypes.next()) {
		printf("%s\n", (char *)db_otypes->otid());
	}
}



void
f_remove_types()
{
	_Tt_string_list_cursor	argc;
	_Tt_typedb_ptr		db;
	_Tt_otype_ptr		ot;
	_Tt_ptype_ptr		pt;
	int			db_changed = 0;
	Tt_status		err;

	if (cedb != "user" && cedb != "system" && cedb != "network") {
		fprintf(stderr,"Illegal db specifier: %s\n", (char *)cedb);
		exit(1);
	}
	db = new _Tt_typedb();
	if ((option_xdr && (err = db->init_xdr(cedb)) != TT_OK) ||
	    (!option_xdr && (err = db->init_ce(cedb)) != TT_OK)) {
		if (err == TT_ERR_NO_MATCH) {
			fprintf(stderr,"Can't read types in %s database - version mismatch\n",
				(char *)cedb);
		} else {
			fprintf(stderr,"Can't read types in %s database\n",
				(char *)cedb);
		}
		/*
 		 * The most common way for this to fail seems to be
		 * to not have OPENWINHOME set. Suggest this
		 * to the user.
		 */
		if (0==getenv("OPENWINHOME")) {
			(void)fprintf(stderr,"Environment variable "
				      " OPENWINHOME not set.\n");
		}
		exit(1);
	}

	if (! db->begin_write(cedb)) {
		fprintf(stderr,"Can't initialize db for writing\n");
		exit(1);
	}

	argc.reset(cargs);
	while (argc.next()) {
		pt = db->ptable->lookup(*argc);
		if (pt.is_null()) {
			ot = db->otable->lookup(*argc);
			if (! ot.is_null()) {
				if (! _tt_global->silent) {
					printf("Removing otype %s\n",
					       (char *)(*argc));
				}
				db_changed = 1;
				db->remove_otype(*argc);
			}
		} else {
			if (! _tt_global->silent) {
				printf("Removing ptype %s\n", (char *)(*argc));
			}
			db->remove_ptype(*argc);
			db_changed = 1;
		}
	}
	if (db_changed ) {
		// write out changes
		if (! db->end_write()) {
			fprintf(stderr,"Couldn't commit write.\n");
			exit(1);
		}
	} else {
		db->abort_write();
	}
}


void
f_ce_file()
{
	_Tt_typedb_ptr	db;
	FILE		*f;

	read_types(ifile, db);

	if (ofile.len() == 0) {
		ofile = ifile.cat(".ce");
	}
	if (!(f=fopen((char *)ofile,"w"))) {
		fprintf(stderr,	"Couldn't open %s for writing.\n",
			(char *)ofile);
		exit(1);
	}
	db->print(f);
	fclose(f);
	printf("output file written to %s\n", (char *)ofile);
}


void
f_xdr_file()
{
	_Tt_typedb_ptr	db;
	FILE		*f;
	XDR		xdrs;
	int		version;


	if (ofile.len() == 0) {
		ofile = ifile.cat(".xdr");
	}
	if (!(f=fopen((char *)ofile,"w"))) {
		fprintf(stderr,	"Couldn't open %s for writing.\n",
			(char *)ofile);
		exit(1);
	}
	read_types(ifile, db);
	xdrstdio_create(&xdrs, f, XDR_ENCODE);
	version = _TT_TYPES_XDR_VERSION;
	if (! xdr_int(&xdrs, &version) || ! db.xdr(&xdrs)) {
		fprintf(stderr,	"Couldn't encode %s.\n",
			(char *)ifile);
		fclose(f);
		exit(1);
	}
	fclose(f);
	printf("output file written to %s\n", (char *)ofile);
}


void
f_xdr_print()
{
	_Tt_typedb_ptr	db;
	FILE		*f;
	XDR		xdrs;
	int		version;
	
	if (ifile.len() != 0) {
		if (!(f=fopen((char *)ifile, "r"))) {
			fprintf(stderr,"%s: Can't open %s for reading.\n",
				(char *)_tt_global->progname,(char *)ifile);
			exit(1);
		}
		xdrstdio_create(&xdrs,f,XDR_DECODE);
		if (! xdr_int(&xdrs, &version)) {
			fprintf(stderr,"%s: Can't decode %s\n",
				(char *)_tt_global->progname,
				(char *)ifile);
			fclose(f);
			exit(1);
		}
		if (version != _TT_TYPES_XDR_VERSION) {
			fclose(f);
			fprintf(stderr, "%s: Version mismatch - this is version %d, expecting %d\n",
				(char *)ifile, version, _TT_TYPES_XDR_VERSION);
		}
		if (!db.xdr(&xdrs)) {
			fprintf(stderr,"%s: Can't decode %s\n",
				(char *)_tt_global->progname,
				(char *)ifile);
			fclose(f);
			exit(1);
		}
		fclose(f);
	} else {
		db = new _Tt_typedb();
		if (db->init_xdr() != TT_OK) {
			fprintf(stderr,"%s: Can't init types\n",
				(char *)_tt_global->progname);
			exit(1);
		}
	}
	if (!db.is_null()) {
		db->pretty_print(stdout);
	}
}


void
process_args(int argc, char **argv)
{
	extern char 	*optarg;
	extern int	optind;
	extern int	opterr;
	int		c;
	int		args_left;
	cmd_fn		fn;
	int		fn_set = 0;

	// default function is to merge types
	fn = f_merge;

	// default db specifier is "user"
	cedb = "user";

	// Need to parse out the cpp options specially because they
	// don't work with getopt
	for (int i = 1; i < argc; i++) {
		if (argv[i][0] == '-' &&
		    (argv[i][1] == 'u' || argv[i][1] == 'D' ||
		     argv[i][1] == 'I' || argv[i][1] == 'U' ||
		     argv[i][1] == 'Y')) {
			if (argv[i][1] == 'u' &&
			    strcmp(argv[i], "-undef") != 0) {
				print_usage_and_exit();
			}
			cpp_options = cpp_options.cat(argv[i]).cat(" ");
			// getopt stops processing on an empty string, so
			// need a fake option for below
			argv[i] = "-Y";
		}
	}

	while ((c = getopt(argc, argv, "XOPscd:hmo:prvxY")) != -1) {
		switch (c) {
		      case 'X':
			option_xdr = 1;
			break;
		      case 'O':
			fn_set++;
			fn = f_list_otypes;
			break;
		      case 'P':
			fn_set++;
			fn = f_list_ptypes;
			break;
		      case 's':
			_tt_global->silent = 1;
			break;
		      case 'c':
			fn_set++;
			fn = f_ce_file;
			break;
		      case 'd':
			cedb = optarg;
			break;
		      case 'h':
			print_usage_and_exit();
			break;
		      case 'm':
			fn_set++;
			fn = f_merge;
			break;
		      case 'o':
			ofile = optarg;
			break;
		      case 'p':
			fn_set++;
			if (option_xdr) {
				fn = f_xdr_print;
			} else {
				fn = f_ce_print;
			}
			break;
		      case 'r':
			fn_set++;
			fn = f_remove_types;
			break;
		      case 'v':
			_TT_PRINT_VERSIONS((char *)_tt_global->progname)
			exit(0);
		      case 'x':
			fn_set++;
			fn = f_xdr_file;
			break;
		      case 'Y':
			// A cpp option was handled, ignore this
			break;
		      case '?':
		      default:
			print_usage_and_exit();
			break;
		}
	}
	if (fn_set > 1) {
		fprintf(stderr,"Specify only one of the options "
			"-O -P -C -m -p -r -x.\n");
		exit(1);
	}
	ifile = argv[optind];
	args_left = optind;
	cargs = new _Tt_string_list();
	while (argv[args_left]) {
		cargs->append(_Tt_string(argv[args_left++]));
	}
	(*fn)();
}


main(int argc, char **argv)
{
	_tt_global = new _Tt_global();
	_tt_global->progname = argv[0];
	process_args(argc, argv);
	exit(0);
}
