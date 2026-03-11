/*
 *
 * lsdbck.cc
 *
 * Link Service 2.0 link data base inspect and repair tool
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stddef.h>
#include <stdio.h>
#include <util/copyright.h>
#include <stdlib.h>
#include <isam.h>
#include <memory.h>
#include <sysent.h>     
#include "lsdbck.h"     
#include "dbck.h"
#include "options_ls.h"
#include "binkey.h"
#include "link.h"     
#include "dm/dm_recfmts.h"
#include "mp/mp_node.h" 
#include "mp/mp_mp.h"  

TT_INSERT_COPYRIGHT
char *progname;			// from argv[0]
Dbck_linkoptions *opts;
_Tt_dbref_ptr *dbref_under_repair_ptr;
_Tt_typedb_ptr *tdb_ptr;
FILE *tstream;			// for calling print() methods in dbx

// Global variables controlling state of main merge loop.

Table_link_prop link_prop_record;
Table_oid_access oid_access_record;
Table_link_ends link_ends_record;
Table_docoid_path docoid_path_record;

int link_prop_fd, link_access_fd, link_ends_fd, docoid_path_fd;

Binkey this_min_key;
Binkey link_prop_key;
Binkey link_access_key;
Binkey link_ends_key;
Binkey last_min_key;

int oid_access_inspected;
int link_ends_inspected;

_Tt_string link_prop_value;
_Tt_string link_prop_name;

_Tt_string link_end_objid;
char	   link_end_dir;
_Tt_string link_end_linkid;

_Tt_string link_prop_rootname;
_Tt_string link_access_rootname;
_Tt_string link_ends_rootname;

Link_list_ptr links_to_repair;

const char iserrmsg[] = "%s: %s failed on %s, iserrno = %d\n";
#define pisamerr(func,name) \
((void)fprintf(stderr,iserrmsg,progname,(func),(char *)(name),iserrno))

// TOC

void	main(int argc, char **argv);
int	process_directory(_Tt_string dirname);
void	process_link(Link_ptr s);
void	advance_link_prop();
void	advance_link_ends();
void	advance_link_access();
void	closeall();
Binkey	compute_min_key(Binkey a, Binkey b, Binkey c);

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
	opts = new Dbck_linkoptions;
	progname = argv[0];

	if (!opts->set_opts(argc,argv)) {
		fprintf(stderr,
			"Usage:\n"
			"%7s:[-f filename] [-k objidkey] [-t type]\n"
			  "\t[-bxcrimepa] [-T type] [-IXZRC]\n",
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
			"a diagnosis [-bxcr] option if a \n"
			"repair [-TXZR] option is specified\n",
			progname);
		exit (1);
	}

	if (opts->diag_badform_p()) {
		// Load the ce types database
		_tt_mp = new _Tt_mp(_TT_MP_MODE_CLIENT);
		tdb_ptr = new _Tt_typedb_ptr;
		(*tdb_ptr) = new _Tt_typedb;
		if (TT_OK != (*tdb_ptr)->init_ce()) {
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
	struct keydesc link_prop_keydesc;
	// struct keydesc link_access_keydesc;
	struct keydesc link_ends_keydesc;

	Link_ptr this_link;

	// Initialize for main loop.

	links_to_repair = new Link_list;

	link_prop_rootname = dirname.cat("link_prop");
	link_prop_keydesc.k_flags = ISDUPS;
	link_prop_keydesc.k_nparts = 2;
	link_prop_keydesc.k_part[0].kp_start =
		offsetof(Table_link_prop,linkkey);
	link_prop_keydesc.k_part[0].kp_leng =
		sizeof(link_prop_record.linkkey);
	link_prop_keydesc.k_part[0].kp_type = BINTYPE;
	link_prop_keydesc.k_part[1].kp_start =
		offsetof(Table_link_prop,propname);
	link_prop_keydesc.k_part[1].kp_leng =
		sizeof(link_prop_record.propname);
	link_prop_keydesc.k_part[1].kp_type = CHARTYPE;
	
/*
	link_access_rootname = dirname.cat("link_access");
	link_access_keydesc.k_flags = ISNODUPS;
	link_access_keydesc.k_nparts = 1;
	link_access_keydesc.k_part[0].kp_start =
		offsetof(Table_link_access,linkkey);
	link_access_keydesc.k_part[0].kp_leng =
		sizeof(link_access_record.linkkey);
	link_access_keydesc.k_part[0].kp_type = BINTYPE;
 */

	link_ends_rootname = dirname.cat("link_ends");
	link_ends_keydesc.k_flags = ISNODUPS;
	link_ends_keydesc.k_nparts = 2;
	link_ends_keydesc.k_part[0].kp_start =
		offsetof(Table_link_ends,linkkey);
	link_ends_keydesc.k_part[0].kp_leng =
		sizeof(link_ends_record.linkkey);
	link_ends_keydesc.k_part[0].kp_type = BINTYPE;
	link_ends_keydesc.k_part[1].kp_start =
		offsetof(Table_link_ends,direction);
	link_ends_keydesc.k_part[1].kp_leng =
		sizeof(link_ends_record.direction);
	link_ends_keydesc.k_part[1].kp_type = BINTYPE;

	last_min_key = Binkey::smallest;

	link_prop_fd = -1;
	link_access_fd = -1;
	link_ends_fd = -1;
	docoid_path_fd = -1;

	if (opts->repair_netisam_p()) {
		if (-1==isrepair(link_prop_rootname, 1)) {
			pisamerr("isrepair", link_prop_rootname);
			return 0;
		}
/*
		if (-1==isrepair(link_access_rootname, 1)) {
			pisamerr("isrepair", link_access_rootname);
			return 0;
		}
 */		
		if (-1==isrepair(link_ends_rootname, 1)) {
			pisamerr("isrepair", link_ends_rootname);
			return 0;
		}
	}

	link_prop_fd = isopen(link_prop_rootname, ISVARLEN+ISINPUT+ISMANULOCK);
	if (link_prop_fd==-1) {
		pisamerr("isopen",link_prop_rootname);
		closeall();
		return 0;
	}
/*
	link_access_fd = isopen(link_access_rootname,
			       ISVARLEN+ISINPUT+ISMANULOCK);
	if (link_access_fd==-1) {
		pisamerr("isopen",link_access_rootname);
		closeall();
		return 0;
	}
 */	
	link_ends_fd = isopen(link_ends_rootname,
				  ISVARLEN+ISINPUT+ISMANULOCK);
	if (link_ends_fd==-1) {
		pisamerr("isopen",link_ends_rootname);
		closeall();
		return 0;
	}
	if (-1==isstart(link_prop_fd, &link_prop_keydesc,
			0,
			(char *)&link_prop_record,
			ISFIRST)) {
		pisamerr("isstart",link_prop_rootname);
		closeall();
		return 0;
	}
/*
	if (-1==isstart(link_access_fd, &link_access_keydesc,
			0,
			(char *)&link_access_record,
			ISFIRST)) {
		pisamerr("isstart", link_access_rootname);
		closeall();
		return 0;
	}
 */	
	if (-1==isstart(link_ends_fd, &link_ends_keydesc,
			0,
			(char *)&link_ends_record,
			ISFIRST)){
		pisamerr("isstart", link_ends_rootname);
		closeall();
		return 0;
	}

	advance_link_prop();
	advance_link_access();
	advance_link_ends();
	this_min_key = compute_min_key(link_prop_key,
				       link_access_key,
				       link_ends_key);
	while (this_min_key<Binkey::largest) {
		if (last_min_key<this_min_key) {
			// At this point, we have read all information
			// about the previous link.  Analyze it,
			// list it if called for, queue it for later
			// repair if called for.
			
			if (!this_link.is_null()) {
				this_link->process_link();
			}
			
			// Complain about any missing required props
			// in previous link, and reset the required property
			// list.

			// start accumulating a new link

			this_link = new Link;
			this_link->key = new Binkey(this_min_key);

/*
			if (link_access_key>this_min_key) {
				// mark link as no access rec
			}
 */
		}
		
		// Strategy: run down all the ends for this key, then run down
		// all the props, and finally step over the access record

		if (link_ends_key==this_min_key) {
			// because the link data base is not fully
			// normalized, we have to deduce the objid of
			// the link from the link_ends record, so
			// it actually happens redundantly.
			// (A future improvement would be to CHECK that
			// all the link locations in the link_ends
			// record are the same.

			this_link->add_linkid(link_end_linkid);

			// Accumulate end
			
			this_link->add_end(link_end_dir, link_end_objid);
			advance_link_ends();
		} else if (link_prop_key==this_min_key) {

			// Accumulate property

			this_link->add_prop_and_value(link_prop_name,
						      link_prop_value);
			advance_link_prop();
		} else {
			// handle access record
			/* cannot occur until access recs enabled...*/
			abort();
		}

		last_min_key = this_min_key;
		this_min_key = compute_min_key(link_prop_key,
					       link_access_key,
					       link_ends_key);
	}
	// And remember to process the last link.

	if (!this_link.is_null()) {
		this_link->process_link();
	}

	closeall();

	if (opts->repairing_p()) {
		Link_list_cursor c(links_to_repair);

		while(c.next()) {
			c->repair_link();
		}
	}
	return 1;
}
	
// the advance_*() routines try to read the next record in the table;
// when eof is hit, they set the record key to the largest possible
// key.  This makes all the merge comparisons work right.

void
advance_link_prop()
{
	if (-1==isread(link_prop_fd, (char *)&link_prop_record, ISNEXT)) {
		switch (iserrno) {
		      case EENDFILE:
			break;
		      default:
			pisamerr("isread", link_prop_rootname);
			break;
		}
		link_prop_key = Binkey::largest;
	} else {
		int l;
		link_prop_key = link_prop_record.linkkey;
		l = sizeof(link_prop_record.propname);
		if (link_prop_record.propname[l-1]==NULL_CHAR) {
			// strip nulls
			l = strlen(link_prop_record.propname);
		}
		link_prop_name.set((unsigned char *)link_prop_record.propname,l);
		link_prop_value.set((unsigned char *)link_prop_record.propval,
				   isreclen-offsetof(Table_link_prop,propval));
	}
}
void
advance_link_access()
{
/*
	if (-1==isread(link_access_fd, (char *)&link_access_record, ISNEXT)) {
		switch (iserrno) {
		      case EENDFILE:
			break;
		      default:
			pisamerr("isread", link_access_rootname);
			break;
		}
		link_access_key = Binkey::largest;
	} else {
		link_access_key = link_access_record.linkkey;
	}
	link_access_inspected = 0;
 */
	link_access_key = Binkey::largest;
}

void
advance_link_ends()
{
	Binkey link_endkey;
	if (-1==isread(link_ends_fd,
		       (char *)&link_ends_record, ISNEXT)) {
		switch (iserrno) {
		      case EENDFILE:
			break;
		      default:
			pisamerr("isread", link_ends_rootname);
			break;
		}
		link_ends_key = Binkey::largest;
	} else {
		link_ends_key = link_ends_record.linkkey;
	}
	link_endkey = link_ends_record.endkey;

	link_end_linkid = link_ends_key;
	link_end_linkid =
	  link_end_linkid.cat(":").cat(link_ends_record.dbrefs);
	link_end_objid = link_endkey;
	link_end_objid = 
          link_end_objid.cat(":").
          cat(link_ends_record.
	      dbrefs[strlen(link_ends_record.dbrefs)+1]);

	link_end_dir = link_ends_record.direction;

	link_ends_inspected = 0;
}

void
closeall()
{
	if (link_ends_fd!=-1)		isclose(link_ends_fd);
	if (link_access_fd!=-1)		isclose(link_access_fd);
	if (link_prop_fd!=-1)		isclose(link_prop_fd);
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


