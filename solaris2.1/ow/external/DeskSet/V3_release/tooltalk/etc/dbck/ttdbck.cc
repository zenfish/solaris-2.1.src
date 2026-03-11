/*
 *
 * ttdbck.cc
 *
 * ToolTalk 1.0 spec data base inspect and repair tool
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <isam.h>
#include <memory.h>
#include <sysent.h>     
#include <util/tt_port.h>
#include <util/tt_global_env.h>
#include "ttdbck.h"
#include "dbck.h"
#include "options_tt.h"
#include "binkey.h"
#include "spec.h"     
#include <util/copyright.h>
#include "dm/dm_recfmts.h"
#include "mp/mp_node.h" 
#include "mp/mp_mp.h"    


TT_INSERT_COPYRIGHT

#ifdef OPT_PATCH
static char PatchID[] = "Patch Id: 100626_03.";
static int Patch_ID100626_03;
#endif

char *progname;			// from argv[0]
Dbck_specoptions *opts;
_Tt_dbref_ptr *dbref_under_repair_ptr;
_Tt_typedb_ptr *tdb_ptr;
FILE *tstream;			// for calling print() methods in dbx

// Global variables controlling state of main merge loop.

Table_oid_prop oid_prop_record;
Table_oid_access oid_access_record;
Table_oid_container oid_container_record;
Table_docoid_path docoid_path_record;

int oid_prop_fd, oid_access_fd, oid_container_fd, docoid_path_fd;

Binkey this_min_key;
Binkey oid_prop_key;
Binkey oid_access_key;
Binkey oid_container_key;
Binkey last_min_key;

int oid_access_inspected;
int oid_container_inspected;

_Tt_string oid_prop_value;
_Tt_string oid_prop_name;

_Tt_string oid_prop_rootname;
_Tt_string oid_access_rootname;
_Tt_string oid_container_rootname;
_Tt_string docoid_path_rootname;

Spec_list_ptr specs_to_repair;


// TOC

void	main(int argc, char **argv);
int	process_directory(_Tt_string dirname);
void	process_spec(Spec_ptr s);
void	advance_oid_prop();
void	advance_oid_container();
void	advance_oid_access();
void	closeall();
Binkey	compute_min_key(Binkey a, Binkey b, Binkey c);
void	inspect_docoid_path(Spec_ptr p);
void	pisamerr(const char *func, const char *name);

// isam.h does not include function headers at all!!

extern "C" {
	int isaddindex(int, struct keydesc*);
	int isbuild(char*, int, struct keydesc*, int);
	int isclose(int);
	int iscntl(int, int, char*);
	int isdelrec(int, long);
	int iserase(char*);
	int isopen(char*, int);
	int isread(int, char*, int);
	int isrepair(const char *, int);
	int isrewrec(int, int, char*);
	int isstart(int, struct keydesc*, int, char*, int);
	int iswrite(int, char*);
}

void
main(int argc, char **argv)
{
	int status;
	
	tstream = stderr;
	opts = new Dbck_specoptions;
	progname = argv[0];

	if (!opts->set_opts(argc,argv)) {
		fprintf(stderr,
			"Usage:\n"
			"%7s:[-X] [-f filename] [-k objidkey] [-t type]\n"
			  "\t[-bximpa] [-T type] [-IZ]\n",
			progname);
		exit (1);
	}

	if (DBCK_DEBUG(1)) {
		opts->print(stderr);
	}

	if (opts->repairing_p() &&
	    !opts->selecting_p() &&
	    !opts->diagnosing_p()) {
		fprintf(stderr,
			"%s Error: must specify a selection [-fkt] option or "
			"a diagnosis [-bx] option if a \n"
			"repair [-FTZ] option is specified\n",
			progname);
		exit (1);
	}

	if (opts->diag_badform_p()) {
		// We have to initialize just enough of the ttsession
		// server state to make the _Tt_typedb class work.
		// XXX: really the _Tt_typedb class should be independent
		// of the server.
		_tt_global = new _Tt_global;
		_tt_mp = new _Tt_mp(_TT_MP_MODE_CLIENT);
		_tt_s_mp = new _Tt_s_mp;
		tdb_ptr = new _Tt_typedb_ptr;
		(*tdb_ptr) = new _Tt_typedb;

		Tt_status err;
		if (opts->use_xdr_typedb_p()) {
			// Load the xdr types database
			err = (*tdb_ptr)->init_xdr();
		} else {
			// Load the ce types database
			err = (*tdb_ptr)->init_ce();
		}
		if (TT_OK != err) {
			fprintf(stderr,"%s: Can't init type database.\n",
				progname);
			exit (1);
		}
	}
			
	status = do_directories(opts->dbdirectories(),process_directory);

	exit(status);
}




/*
 * Main guts of ttdbck.  Called once for each directory named on the
 * command line. Returns 1 if the directory was processed without
 * detecting any errors, else 0.
 */
int
process_directory(_Tt_string dirname)
{
	struct keydesc oid_prop_keydesc;
	struct keydesc oid_access_keydesc;
	struct keydesc oid_container_keydesc;
	struct keydesc docoid_path_keydesc;

	Spec_ptr this_spec;

	// Initialize for main loop.

	specs_to_repair = new Spec_list;

	oid_prop_rootname = dirname.cat("oid_prop");
	oid_prop_keydesc.k_flags = ISDUPS;
	oid_prop_keydesc.k_nparts = 2;
	oid_prop_keydesc.k_part[0].kp_start =
		offsetof(Table_oid_prop,objkey);
	oid_prop_keydesc.k_part[0].kp_leng =
		sizeof(oid_prop_record.objkey);
	oid_prop_keydesc.k_part[0].kp_type = BINTYPE;
	oid_prop_keydesc.k_part[1].kp_start =
		offsetof(Table_oid_prop,propname);
	oid_prop_keydesc.k_part[1].kp_leng =
		sizeof(oid_prop_record.propname);
	oid_prop_keydesc.k_part[1].kp_type = CHARTYPE;
	
	oid_access_rootname = dirname.cat("oid_access");
	oid_access_keydesc.k_flags = ISNODUPS;
	oid_access_keydesc.k_nparts = 1;
	oid_access_keydesc.k_part[0].kp_start =
		offsetof(Table_oid_access,objkey);
	oid_access_keydesc.k_part[0].kp_leng =
		sizeof(oid_access_record.objkey);
	oid_access_keydesc.k_part[0].kp_type = BINTYPE;

	oid_container_rootname = dirname.cat("oid_container");
	oid_container_keydesc.k_flags = ISNODUPS;
	oid_container_keydesc.k_nparts = 1;
	oid_container_keydesc.k_part[0].kp_start =
		offsetof(Table_oid_container,objkey);
	oid_container_keydesc.k_part[0].kp_leng =
		sizeof(oid_container_record.objkey);
	oid_container_keydesc.k_part[0].kp_type = BINTYPE;

	docoid_path_rootname = dirname.cat("docoid_path");
	docoid_path_keydesc.k_flags = ISNODUPS;
	docoid_path_keydesc.k_nparts = 1;
	docoid_path_keydesc.k_part[0].kp_start =
		offsetof(Table_docoid_path, dockey);
	docoid_path_keydesc.k_part[0].kp_leng =
		sizeof(docoid_path_record.dockey);
	docoid_path_keydesc.k_part[0].kp_type = BINTYPE;

	last_min_key = Binkey::smallest;

	oid_prop_fd = -1;
	oid_access_fd = -1;
	oid_container_fd = -1;
	docoid_path_fd = -1;

	if (opts->repair_netisam_p()) {
		if (-1==isrepair(oid_prop_rootname, 1)) {
			pisamerr("isrepair", oid_prop_rootname);
			return 0;
		}
		if (-1==isrepair(oid_access_rootname, 1)) {
			pisamerr("isrepair", oid_access_rootname);
			return 0;
		}
		if (-1==isrepair(oid_container_rootname, 1)) {
			pisamerr("isrepair", oid_container_rootname);
			return 0;
		}
		if (-1==isrepair(docoid_path_rootname, 1)) {
			pisamerr("isrepair", docoid_path_rootname);
			return 0;
		}
	}

	oid_prop_fd = isopen(oid_prop_rootname, ISVARLEN+ISINPUT+ISMANULOCK);
	if (oid_prop_fd==-1) {
		pisamerr("isopen",oid_prop_rootname);
		closeall();
		return 0;
	}
	oid_access_fd = isopen(oid_access_rootname,
			       ISVARLEN+ISINPUT+ISMANULOCK);
	if (oid_access_fd==-1) {
		pisamerr("isopen",oid_access_rootname);
		closeall();
		return 0;
	}
	oid_container_fd = isopen(oid_container_rootname,
				  ISVARLEN+ISINPUT+ISMANULOCK);
	if (oid_container_fd==-1) {
		pisamerr("isopen",oid_container_rootname);
		closeall();
		return 0;
	}
	docoid_path_fd = isopen(docoid_path_rootname,
				ISVARLEN+ISINPUT+ISMANULOCK);
	if (docoid_path_fd==-1) {
		pisamerr("isopen",docoid_path_rootname);
		closeall();
		return 0;
	}
	if (-1==isstart(oid_prop_fd, &oid_prop_keydesc,
			0,
			(char *)&oid_prop_record,
			ISFIRST)) {
		pisamerr("isstart",oid_prop_rootname);
		closeall();
		return 0;
	}
	if (-1==isstart(oid_access_fd, &oid_access_keydesc,
			0,
			(char *)&oid_access_record,
			ISFIRST)) {
		pisamerr("isstart", oid_access_rootname);
		closeall();
		return 0;
	}
	if (-1==isstart(oid_container_fd, &oid_container_keydesc,
			0,
			(char *)&oid_container_record,
			ISFIRST)){
		pisamerr("isstart", oid_container_rootname);
		closeall();
		return 0;
	}
	if (-1==isstart(docoid_path_fd, &docoid_path_keydesc,
			0,
			(char *)&docoid_path_record,
			ISFIRST)){
		pisamerr("isstart", docoid_path_rootname);
		closeall();
		return 0;
	}

	advance_oid_prop();
	advance_oid_access();
	advance_oid_container();
	this_min_key = compute_min_key(oid_prop_key,
				       oid_access_key,
				       oid_container_key);
	while (this_min_key<Binkey::largest) {
		if (last_min_key<this_min_key) {
			// At this point, we have read all information
			// about the previous spec.  Analyze it,
			// list it if called for, queue it for later
			// repair if called for.
			
			if (!this_spec.is_null()) {
				this_spec->process_spec();
			}
			
			// Complain about any missing required props
			// in previous spec, and reset the required property
			// list.

			// start accumulating a new spec

			this_spec = new Spec;
			this_spec->key = new Binkey(this_min_key);

			if (oid_access_key>this_min_key) {
				// mark spec as no access rec
			}

			if (oid_container_key>this_min_key) {
				// mark spec as no container rec
			}
		}
		
		if (!oid_container_inspected &&
		    oid_container_key==this_min_key) {
			oid_container_inspected = 1;
			inspect_docoid_path(this_spec);
		}

		if (oid_prop_key==this_min_key) {

			// Accumulate property

			this_spec->add_prop_and_value(oid_prop_name,
						      oid_prop_value);
		}

		// Advance to next records.

		if (oid_prop_key==this_min_key) {
			advance_oid_prop();
		} else {
			if (oid_container_key==this_min_key) {
				advance_oid_container();
			}
			if (oid_access_key==this_min_key) {
				advance_oid_access();
			}
		}
		last_min_key = this_min_key;
		this_min_key = compute_min_key(oid_prop_key,
					       oid_access_key,
					       oid_container_key);
	}
	// And remember to process the last spec.

	if (!this_spec.is_null()) {
		this_spec->process_spec();
	}

	closeall();

	if (opts->repairing_p()) {
		Spec_list_cursor c(specs_to_repair);
		char host_name[MAXHOSTNAMELEN];

		// Set up a dbref for this database so we can access
		// it through the normal dm interface.

		// XXX: this assumes we run on the same machine
		// that the db files physically exist on.  This
		// is inconvenient, but given that the files are
		// generally accessible only by root, net access
		// is probably impossible anyway.  RFM 4/2/91


		_tt_gethostname(host_name, MAXHOSTNAMELEN);
		_tt_dm_init();
		_tt_mp_node_init();

		dbref_under_repair_ptr = new _Tt_dbref_ptr;
		(*dbref_under_repair_ptr) =
		    new _Tt_dbref(DM_NS_NFS,
				  dirname.left(dirname.len()-sizeof("/TT_DB")),
				  host_name);

		while(c.next()) {
			c->repair_spec();
		}
	}
	return 1;
}
	
// the advance_*() routines try to read the next record in the table;
// when eof is hit, they set the record key to the largest possible
// key.  This makes all the merge comparisons work right.

void
advance_oid_prop()
{
	if (-1==isread(oid_prop_fd, (char *)&oid_prop_record, ISNEXT)) {
		switch (iserrno) {
		      case EENDFILE:
			break;
		      default:
			pisamerr("isread", oid_prop_rootname);
			break;
		}
		oid_prop_key = Binkey::largest;
	} else {
		int l;
		oid_prop_key = oid_prop_record.objkey;
		l = sizeof(oid_prop_record.propname);
		if (oid_prop_record.propname[l-1]==NULL_CHAR) {
			// strip nulls
			l = strlen(oid_prop_record.propname);
		}
		oid_prop_name.set((unsigned char *)oid_prop_record.propname,l);
		oid_prop_value.set((unsigned char *)oid_prop_record.propval,
				   isreclen-offsetof(Table_oid_prop,propval));
	}
}
void
advance_oid_access()
{
	if (-1==isread(oid_access_fd, (char *)&oid_access_record, ISNEXT)) {
		switch (iserrno) {
		      case EENDFILE:
			break;
		      default:
			pisamerr("isread", oid_access_rootname);
			break;
		}
		oid_access_key = Binkey::largest;
	} else {
		oid_access_key = oid_access_record.objkey;
	}
	oid_access_inspected = 0;
}
void
advance_oid_container()
{
	if (-1==isread(oid_container_fd,
		       (char *)&oid_container_record, ISNEXT)) {
		switch (iserrno) {
		      case EENDFILE:
			break;
		      default:
			pisamerr("isread", oid_container_rootname);
			break;
		}
		oid_container_key = Binkey::largest;
	} else {
		oid_container_key = oid_container_record.objkey;
	}
	oid_container_inspected = 0;
}

void
closeall()
{
	if (oid_container_fd!=-1)	isclose(oid_container_fd);
	if (oid_access_fd!=-1)		isclose(oid_access_fd);
	if (oid_prop_fd!=-1)		isclose(oid_prop_fd);
	if (docoid_path_fd!=-1)		isclose(docoid_path_fd);
}

// compute_min_key finds the least key

Binkey
compute_min_key(Binkey a, Binkey b, Binkey c)
{
	Binkey result = a;
	if (b<result) result = b;
	if (c<result) result = c;
	return result;
}

// inspect_docoid_path retrieves the docoid_path record for the current
// spec and fills the file name into this_spec.

void
inspect_docoid_path(Spec_ptr this_spec)
{
	memset((char *)&docoid_path_record, 0, sizeof(docoid_path_record));
	memcpy(docoid_path_record.dockey, oid_container_record.dockey,
	       sizeof(docoid_path_record.dockey));
	
	if (-1==isread(docoid_path_fd, (char *)&docoid_path_record, ISEQUAL)) {
		switch (iserrno) {
		      case ENOREC:
			// oid doesn't have a file!
			this_spec->filename = "";
			return;
		      default:
			pisamerr("isread", oid_container_rootname);
			break;
		}
	}

	if (docoid_path_record.filepath[MAX_KEY_LEN-1] == '\0') {
		// strip padding.
		this_spec->filename = (char *)docoid_path_record.filepath;
	} else {
		this_spec->filename.set((unsigned char *)
					docoid_path_record.filepath,
					isreclen-offsetof(Table_docoid_path,
							 filepath));
	}
}

/*
 * Print ISAM error message.  Too bad there's no isperror().  Some
 * error codes are special cased to give more "helpful" messages.
 */

void
pisamerr(const char *func, const char *name)
{
	(void)fprintf(stderr,"%s: %s failed on %s, iserrno = %d\n",
		      progname, func, name, iserrno);
	

	/* Special messages */

	switch (iserrno) {
	      case EBADFILE:
		(void)fprintf(stderr,
			      "%s: Bad ISAM file format. Try running "
			      "'ttdbck -I'.\n",
			      progname);
		break;
	      default:
		break;
	}
}
