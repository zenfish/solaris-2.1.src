/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident	 "@(#)list_supported_archs.c 1.8 92/06/15 SMI"


/*
 * This is the main module for the list_supported_archs installation method.
 * This method is intended to return information to the framework that
 * indicates the architectures supported either on a CD installation file
 * system, or on a server.
 *
 * There are two input parameters:
 *
 *	clientflag	{ INSTALL or DISKLESS}
 *	dirpath		{ Path to mounted CD if clientflag == INSTALL }
 *
 * Output from the method is a list of supported architectures. Each
 * supported architecture is specified as a set of 4 items:
 *
 *	inst_set_arch	{ SPARC }
 *	imp_arch	{ sun4, sun4c, sun4m, ... }
 *	os_prod		{ sunos, ... }
 *	os_version	{ 5.0, 5.1, ... }
 *
 * If clientflag == INSTALL, the information must be extracted from the
 * files found on the CD in the archinfo directory, beneath the directory
 * named by dirpath. If clientflag == DISKLESS, then the information must
 * reflect what software architectures a server is set up to support, so
 * the information comes from files in the /var/sadm/softinfo directory.
 *
 * For more information on the structure of the files in these two directories,
 * see include file "infofile.h"
 */

#include	<stdio.h>
#include	<stdlib.h>
#include	<limits.h>		/* For PATH_MAX */
#include	<dirent.h>
#include	<locale.h>

#include	<admin/adm_fw.h>
#include	"cl_install_parms.h"
#include	"infofile.h"
#include	"field_parse.h"
#include	"fw_interface.h"
#include	"path_type.h"
#include	"softinfo_scan.h"
#include	"store_string.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif


#define	METHOD_NAME INST_LIST_SUPPORTED_ARCHS_MTHD /* "list_supported_archs" */
#define	METHOD_CLASS	INST_CLASS		    /* "install" */


/*
 * Prototypes for "static" functions
 */
static int	get_clientflag(char *);
static char	*get_dirpath(char *);
static int	list_install(char *);
static int	list_archinfo(char *, char *);
static int	list_diskless(char *, int);
static int	list_softinfo(char *, char *, int);
static void	arch_to_frame(char *, char *, char *, char *);


/*
 * The following lookup table is used to process both the softinfo and
 * archinfo files.
 */
static struct field_looktb	infofile_tbl[] = {
	INFO_OS_STR, INFO_OS_ID,
	INFO_VERSION_STR, INFO_VERSION_ID,
	INFO_INST_ARCH_STR, INFO_INST_ARCH_ID,
	INFO_IMP_ARCH_STR, INFO_IMP_ARCH_ID,
	INFO_ROOT_STR, INFO_ROOT_ID,
	INFO_USR_PATH_STR, INFO_USR_PATH_ID,
	INFO_KVM_PATH_STR, INFO_KVM_PATH_ID,
	INFO_SPOOLED_ROOT_STR, INFO_SPOOLED_ROOT_ID,
	NULL, -1
};


/*
 * This program actually performs two rather different functions. If the
 * input paramater clientflag is set to INSTALL, we look on a CD for all
 * the architectures supported on it. If clientflag is set to DISKLESS,
 * we look on a server for all the architectures supported on it.
 *
 * The main routine simply reads the clientflag parameter and calls one of
 * two routines to perform these functions.
 */


int
main(int argc, char *argv[])
{
	int		clientflag_id;	/* INST_CLIENT_{INSTALL,DISKLESS}_ID */
	int		success;	/* TRUE if at least 1 supported arch */
	char		*method;

	setlocale(LC_ALL, "");
	textdomain("install_msgs");

	method = METHOD_NAME;
	fw_init(argc, argv);		/* Pass command line to fw_interface */
	/*
	 * Get clientflag from framework
	 */
	clientflag_id = get_clientflag(method);	/* May exit if error */

	switch (clientflag_id) {
	  case INST_CLIENT_INSTALL_ID:
		/*
		 * Handle case when clientflag == INSTALL (i.e. list
		 * architectures supported on a CD)
		 */
		success = list_install(method);
		break;

	  case INST_CLIENT_DISKLESS_ID:
		/*
		 * Handle case when clientflag == DISKLESS (i.e. list
		 * architectures supported on a server; needs USR, KVM and ROOT)
		 */
		success = list_diskless(method, TRUE /* Needs ROOT */);
		break;

	  case INST_CLIENT_DATALESS_ID:
		/*
		 * Handle case when clientflag == DATALESS (i.e. list
		 * architectures supported on a server; needs USR and KVM only)
		 */
		success = list_diskless(method, FALSE /* Does not need ROOT */);
		break;

	  default:
		/* Shouldn't happen */
		fprintf(stderr, gettext("Assert - unknown clientflag\n"));
		fw_badval_fail(method, INST_CLIENTFLAG_PAR, "");
		/*NOTREACHED*/
	}
	if (! success) {
		fw_noarch_fail(method);
		/*NOTREACHED*/
	}
	return (ADM_SUCCESS);
}



/*
 * When clientflag == INSTALL, we need to run through the archinfo directory
 * searching for supported architectures. This routine handles that case.
 *
 * Steps involved:
 *	1.  Get dirpath parameter from framework
 *	2.  For each file in $dirpath/archinfo:
 *	2a. Extract architecture spec from file
 *	2b. Decide if this is a valid archinfo file, skip if not
 *	2c. Return architecture spec to framework
 */
static int
list_install(
	char *method)		/* Method name */
{
	char		archinfo_dir[PATH_MAX];	  /* Name of archinfo dir */
	char		archinfo_file[PATH_MAX];  /* Individual files */
	DIR		*dir_handle;		  /* Handle for reading dir */
	char		*dirpath;		  /* Mount point of CD */
	struct dirent	*arch_ent;	/* Structure returned from readdir */
	int		success;	/* TRUE if 1 supported arch found */


	success = FALSE;

	/*
	 * Step 1. Get dirpath from framework
	 *
	 * dirpath is the path to where the installation CD is mounted.
	 * Upon return, we know that dirpath was valid, and that it
	 * is an existing directory.
	 */
	dirpath = get_dirpath(method);	/* May exit if error */

	/*
	 * Step 2.  For each file in $dirpath/archinfo:
	 */
	sprintf(archinfo_dir, "%s/%s", dirpath, ARCHINFO_DATABASE);
	if ((dir_handle = opendir(archinfo_dir)) == NULL) {
		/*
		 * fw_*_fail never return
		 */
		fw_baddir_fail(method, INST_DIRPATH_PAR,
			archinfo_dir, FALSE /* non-dirty */);
		/*NOTREACHED*/
	}
	while ((arch_ent = readdir(dir_handle)) != NULL) {
		if (arch_ent->d_reclen > (sizeof archinfo_file))
			continue;	/* Just in case */
		sprintf(archinfo_file, "%s/%s", archinfo_dir, arch_ent->d_name);
		if (path_is_plainfile(archinfo_file)) {
			/*
			 * list_archinfo reads through an archinfo file and
			 * returns any valid architecture specs it finds to
			 * the framework. If it returned an architecture
			 * spec to the framework, it returns TRUE; FALSE if not.
			 */
			if (list_archinfo(method, archinfo_file))
				success = TRUE;
		}
	}
	closedir(dir_handle);
	return (success);
}


/*
 * list_archinfo reads through a named archinfo file and returns the
 * architecture specification to the framework, if a valid one is found.
 *
 * In the description above, this includes steps 2a. through 2c. If anything
 * is wrong with the contents of the file, we just silently ignore it. At
 * this writing, there should be nothing in the archinfo directory other
 * than archinfo files, but who knows what else may end up there. If a
 * file exists in that directory, and is unreadable, or does not conform
 * to the format, we ignore it.
 *
 * Note that once we read through an archinfo file, we should be able to
 * correctly predict what the name of the file should have been. One could
 * then do an additional validity check at that point, but I'll forego that
 * for the present.
 *
 * The routine returns TRUE if it found a valid architecture, FALSE otherwise
 *
 * The infofile_tbl lookup table, defined near the beginning, is used to
 * parse entries in the archinfo file.
 */



static int
list_archinfo(							/*ARGSUSED*/
	char	*method, 		/* Invoked method name */
	char	*file)			/* Name of archinfo file */
{
	FILE		*arch_fp;
	char		os[INFO_KEYWORD_MAXLEN];
	char		version[INFO_KEYWORD_MAXLEN];
	char		inst_arch[INFO_KEYWORD_MAXLEN];
	char		imp_arch[INFO_KEYWORD_MAXLEN];
	int		nentries, entry_type;
	char		*arch_fields[INFO_NFIELDS];

	if ((arch_fp = fopen(file, "r")) == NULL)
		return (FALSE);
	
	/*
	 * Scan through archinfo file
	 */
	os[0] = '\0';
	version[0] = '\0';
	inst_arch[0] = '\0';
	imp_arch[0] = '\0';

	/*
	 * Step 2a. Extract architecture spec from file
	 */
	for (;;) {
		nentries = field_input(arch_fp, INFO_DELIMITER, INFO_NFIELDS,
			arch_fields);
		if (nentries != INFO_NFIELDS) {
			if (nentries == 0)		/* EOF? */
				break;
			else
				continue;
		}
		entry_type =
			field_lookup(infofile_tbl,
				     arch_fields[INFO_FLD_KEYWORD],
				     TRUE /* Ignore case */);
		
		switch (entry_type) {
		  case INFO_OS_ID:		/* "OS=" string */
			strncpy(os, arch_fields[INFO_FLD_VALUE],
				sizeof os);
			break;
		
		  case INFO_VERSION_ID:		/* "VERSION=" string */
			strncpy(version, arch_fields[INFO_FLD_VALUE],
				sizeof version);
			break;
		
		  case INFO_IMP_ARCH_ID:	/* "IMP_ARCH=" string */
			strncpy(imp_arch, arch_fields[INFO_FLD_VALUE],
				sizeof imp_arch);
			break;

		  case INFO_INST_ARCH_ID:	/* "INST_ARCH=" string */
			strncpy(inst_arch, arch_fields[INFO_FLD_VALUE],
				sizeof inst_arch);
			break;
		
		  default:			/* Don't care about others */
			break;
		}
	}

	fclose(arch_fp);

	/*
	 * Step 2b. Decide if this is a valid archinfo file, skip if not
	 *
	 * We apply one test to see if it is a valid archinfo file:
	 * are all four of the required entries present?
	 */
	
	if ((os[0] == '\0') || (version[0] == '\0') ||
	    (inst_arch[0] == '\0') || (imp_arch[0] == '\0')) {
		return (FALSE);
	}

	/*
	 * Step 2c. Return architecture spec to framework
	 */
	arch_to_frame(inst_arch, imp_arch, os, version);
	return (TRUE);
}


/*
 * This routine is used when clientflag == DISKLESS. In this case, we
 * must search through the files in the softinfo directory and figure
 * out the list of architectures supported in each.
 *
 * This job is harder than in the archinfo case. The contents of the
 * softinfo files is more complicated than the softinfo files. For one
 * thing, either the instruction set architecture or the implementation
 * architecture may be "any". For another, we need 3 items for an architecture
 * to be supported: a SPOOLED_ROOT, a USR_PATH and a KVM_PATH. The USR_PATH
 * can be and often is shared among implementation architectures. And each
 * softinfo file can have multiple instances of each of these entries.
 *
 * The steps involved are:
 *
 *	Foreach file in the softinfo directory:
 *	1.  Read through the file, isolating the OS, VERSION, and all the
 *	    architectures supported for USR, KVM and ROOT
 *	2.  Build a matrix of all the architecture combinations supported
 *	    by this file (i.e. appropriate entry in all three of the lists)
 *	3.  Return the list to the framework
 */

static int
list_diskless(
	char	*method, 		/* Invoked method name */
	int	needs_root)		/* TRUE if SPOOLED_ROOT must be found */
{
	char		*softinfo_dir;		  /* Name of softinfo dir */
	char		softinfo_file[PATH_MAX];  /* Individual files */
	DIR		*dir_handle;		  /* Handle for reading dir */
	struct dirent	*soft_ent;	/* Structure returned from readdir */
	int		success;	/* TRUE if 1 supported arch found */


	success = FALSE;


	/*
	 * Get the names of each file in the softinfo directory, passing
	 * each to list_softinfo.
	 */
	softinfo_dir = SOFTINFO_DIRECTORY;
	if ((dir_handle = opendir(softinfo_dir)) == NULL) {
		/*
		 * fw_*_fail never return
		 */
		fw_baddir_fail(method, INST_DIRPATH_PAR,
			softinfo_dir, FALSE /* non-dirty */);
		/*NOTREACHED*/
	}
	while ((soft_ent = readdir(dir_handle)) != NULL) {
		if (soft_ent->d_reclen > (sizeof softinfo_file))
			continue;	/* Just in case */
		sprintf(softinfo_file, "%s/%s", softinfo_dir, soft_ent->d_name);
		if (path_is_plainfile(softinfo_file)) {
			/*
			 * list_softinfo reads through a softinfo file and
			 * returns any valid architecture specs it finds to
			 * the framework. If it returned an architecture
			 * spec to the framework, it returns TRUE; FALSE if not.
			 */
			if (list_softinfo(method, softinfo_file, needs_root))
				success = TRUE;
		}
	}
	closedir(dir_handle);
	
	return (success);
}



/*
 * Steps involved:
 *	1.  Open input file
 *	2.  Read each line
 *	If line is:
 *	    3.  "OS=", save value
 * 	    4.  "VERSION=", save value
 *	    5.  "SPOOLED_ROOT=", "USR_PATH=" or "KVM_PATH="
 *		5a. Isolate imp_arch, inst_arch
 *		5b. If pair is already in list for that keyword, skip
 *		5c. If not in list, add to list
 *	For each entry in the KVM list:
 *	    6.  Make sure that file name of softinfo file is valid
 *	    7.  Check if architecture is supported in USR list, skip if not
 *	    8.  Check if architecture is supported in ROOT list, skip if not
 *	    9.  Return architecture specification to framework
 *
 * This would be lots simpler if there were no "any" entries.
 */	


struct arch_list {
	int			inst_wild;	/* TRUE if inst_arch == any */
	int			imp_wild;	/* TRUE if imp_arch == any */
	char			*inst_string;	/* Pointer to inst_arch */
	char			*imp_string;	/* Pointer to imp_arch */
};

#define	AL_KVM	0
#define	AL_USR	1
#define	AL_ROOT	2
#define	AL_MAX	3		/* Size of list */

#define		MAX_ARCHS	256

static struct arch_list		arch_lists[AL_MAX][MAX_ARCHS];
static int			arch_maxentry[AL_MAX];


static int
list_softinfo(							/*ARGSUSED*/
	char	*method,		/* Method name */
	char	*softinfo_file,		/* Full name of softinfo file */
	int	needs_root)		/* TRUE if SPOOLED_ROOT must be found */
{
	FILE		*si_fp;		/* Softinfo file stream */
	int		i, j;		/* Loop counters */
	int		nentries, urentries, entry_type;
	char		*si_fields[INFO_NFIELDS];
	char		*value, *keyword;
	char		os[INFO_KEYWORD_MAXLEN];
	char		version[INFO_KEYWORD_MAXLEN];
	int		al_index;
	char		*imp_arch, *inst_arch;
	register struct arch_list	*arch_lp, *kvm_lp;
	int		success;
	char		try_softinfo[PATH_MAX];

	for (i = 0; i < AL_MAX; i++)
		arch_maxentry[i] = 0;
	os[0] = '\0';
	version[0] = '\0';
	
	/*
	 *	1.  Open input file
	 */
	si_fp = fopen(softinfo_file, "r");
	if (si_fp == NULL) {
		return (FALSE);
	}

	/*
	 *	2.  Read each line
	 */
	for (;;) {
		nentries = field_input(si_fp, INFO_DELIMITER, INFO_NFIELDS,
			si_fields);
		if (nentries != INFO_NFIELDS) {
			if (nentries == 0)		/* EOF? */
				break;
			else
				continue;
		}
		keyword = si_fields[INFO_FLD_KEYWORD];
		value = si_fields[INFO_FLD_VALUE];

		/*
		 *	If line is:
		 *	    3.  "OS=", save value
		 * 	    4.  "VERSION=", save value
		 */
		entry_type =
			field_lookup(infofile_tbl, keyword,
				     TRUE /* Ignore case */);
		
		al_index = -1;
		switch (entry_type) {
		  case INFO_OS_ID:		/* "OS=" string */
			strncpy(os, value, sizeof os);
			continue;
		
		  case INFO_VERSION_ID:		/* "VERSION=" string */
			strncpy(version, value, sizeof version);
			continue;
		
		  case INFO_USR_PATH_ID:	/* "USR_PATH=" string */
			al_index = AL_USR;
			break;

		  case INFO_KVM_PATH_ID:	/* "KVM_PATH=" string */
			al_index = AL_KVM;
			break;

		  case INFO_SPOOLED_ROOT_ID:	/* "SPOOLED_ROOT=" string */
			al_index = AL_ROOT;
			break;
		
		  case INFO_ROOT_ID:		/* Ignore "ROOT=" string */
		  case INFO_IMP_ARCH_ID:	/* Ignore "IMP_ARCH=" string */
		  case INFO_INST_ARCH_ID:	/* Ignore "INST_ARCH=" string */
		  default:			/* Don't care about others */
			continue;
		}

		/*
		 * Get here only if line is:
		 *   5.  "SPOOLED_ROOT=", "USR_PATH=" or "KVM_PATH="
		 *	5a. Isolate imp_arch, inst_arch
		 *	5b. If pair is already in list for that keyword, skip
		 *	5c. If not in list, add to list
		 *
		 * al_index is set to index into the appropriate list (KVM,
		 * USR or ROOT). Isolate the two architecture specs. Both
		 * are converted to lower case by the get_* routines.
		 */
		if ((inst_arch = get_inst_arch(value)) == NULL)
			continue;		/* Malformed line? */
		if ((imp_arch = get_imp_arch(value)) == NULL)
			continue;		/* Malformed line? */

		nentries = arch_maxentry[al_index];
		/*
		 *	5b. If pair is already in list for that keyword, skip
		 */
		for (i = 0; i < nentries; i++) {
			arch_lp = &arch_lists[al_index][i];
			if ((strcoll(inst_arch, arch_lp->inst_string) == 0) &&
			    (strcoll(imp_arch, arch_lp->imp_string) == 0))
				break;
		}
		if (i == nentries) {	/* New entry, not in list */
			/*
			 *	5c. If not in list, add to list
			 */
			if (nentries >= MAX_ARCHS)
				continue;	/* Should be an error */

			arch_maxentry[al_index]++;
			arch_lp = &arch_lists[al_index][nentries];
			arch_lp->inst_wild = FALSE;
			arch_lp->imp_wild = FALSE;
			arch_lp->inst_string = store_string(inst_arch);
			arch_lp->imp_string = store_string(imp_arch);

			/*
			 * Check if either spec is a "wildcard"
			 */
			if (strcoll(inst_arch, INST_SET_ARCH_ANY) == 0)
				arch_lp->inst_wild = TRUE;
			if (strcoll(imp_arch, IMP_ARCH_ANY) == 0)
				arch_lp->imp_wild = TRUE;
		}
	}
	fclose(si_fp);

	/*
	 * At this point, we have built the three lists of unique supported
	 * architectures. First, we make sure we got valid specs for the
	 * OS and VERSION. Then, since the KVM list should not contain any
	 * "wildcard" architecture specs, we run through that list. For each
	 * architecture pair in it, we check both the USR list and the ROOT
	 * list to see if they also have valid specs that match, taking
	 * wildcard specs into account. For any architecture that is covered
	 * by all three (or just by KVM and USR if needs_root is FALSE),
	 * we pass it back to the framework.
	 *
	 * First, make sure we have an OS and VERSION:
	 */

	if ((os[0] == '\0') || (version[0] == '\0'))
		return (FALSE);

	/*
	 *	6.  Make sure that file name of softinfo file is valid
	 *
	 * It might be somewhat common to rename a softinfo file you
	 * want to get out of the way, such as
	 * "mv solaris.5.0 solaris.5.0.save". Without this check to
	 * ensure that the softinfo file si well formed, these bogus
	 * file names are accepted as well.
	 */
	SOFTINFO_PATH(try_softinfo, inst_arch, imp_arch, os,
		version, NULL);
	if (strcoll(try_softinfo, softinfo_file) != 0) {
		return (FALSE);
	}
		

	/*
	 *	For each entry in the KVM list:
	 */
	success = FALSE;   /* Return FALSE unless we list at least one arch */

	nentries = arch_maxentry[AL_KVM];
	for (i = 0; i < nentries; i++) {
		kvm_lp = &arch_lists[AL_KVM][i];
		if (kvm_lp->inst_wild || kvm_lp->imp_wild)
			continue;

		/*
		 *	    7.  If arch is not supported in USR list, skip
		 */
		urentries = arch_maxentry[AL_USR];
		for (j = 0; j < urentries; j++) {
			arch_lp = &arch_lists[AL_USR][j];
			if (! arch_lp->inst_wild) {
				if (strcoll(arch_lp->inst_string,
					   kvm_lp->inst_string) != 0)
					continue;
			}
			/*
			 * Get here if inst_arch matched
			 */
			if (! arch_lp->imp_wild) {
				if (strcoll(arch_lp->imp_string,
					   kvm_lp->imp_string) != 0)
					continue;
			}

			/*
			 * Get here if both inst_arch and imp_arch matched
			 */
			break;
		}
		if (j >= urentries)
			continue;
		/*
		 * Get here if we have a match in the USR list
		 *
		 * 	    8.  If arch is not in ROOT list, skip it
		 */
		if (needs_root) {
			urentries = arch_maxentry[AL_ROOT];
			for (j = 0; j < urentries; j++) {
				arch_lp = &arch_lists[AL_ROOT][j];
				if (! arch_lp->inst_wild) {
					if (strcoll(arch_lp->inst_string,
					   	kvm_lp->inst_string) != 0)
						continue;
				}
				/*
			 	* Get here if inst_arch matched
			 	*/
				if (! arch_lp->imp_wild) {
					if (strcoll(arch_lp->imp_string,
					   	kvm_lp->imp_string) != 0)
						continue;
				}

				/*
				 * Get here if both inst_arch and imp_arch
				 * matched
				 */
				break;
		    	}
			if (j >= urentries)
				continue;
		}
		
		/*
		 * We have an entry with matches in both the USR and ROOT.
		 *
		 *	    9.  Return architecture specification to framework
		 */
		arch_to_frame(kvm_lp->inst_string, kvm_lp->imp_string,
			os, version);
		success = TRUE;
	}
	return (success);
}


/*
 * get_clientflag gets the "clientflag" parameter from the framework,
 * interprets the value, and returns a number indicating which value the
 * string represented. If the parameter was missing, or it did not match
 * any of the values we expected, this routine does error processing
 * through the framework and never returns.
 *
 * The lookup table below is for interpreting the parameter with the help
 * of field_lookup.
 */

static struct field_looktb	client_tbl[] = {
	INST_CLIENT_INSTALL_STR,	INST_CLIENT_INSTALL_ID,	
	INST_CLIENT_DISKLESS_STR,	INST_CLIENT_DISKLESS_ID,	
	INST_CLIENT_DATALESS_STR,	INST_CLIENT_DATALESS_ID,	
	NULL
};


static int
get_clientflag(char *method)
{
	int		flag_id;
	char		*clientflag_value;

	/*
	 * fw_req_arg never returns if the argument was missing
	 */
	clientflag_value = fw_req_arg(method, INST_CLIENTFLAG_PAR);

	/*
	 * Use the lookup table to see if the value is valid. The third
	 * argument to field_lookup being TRUE means ignore any differences
	 * between upper and lower case
	 */
	flag_id = field_lookup(&client_tbl[0], clientflag_value, TRUE);
	if (flag_id < 0) {	/* Not found */
		fw_badval_fail(method, INST_CLIENTFLAG_PAR,
			clientflag_value);	/* Never returns */
		/*NOTREACHED*/
	}

	return (flag_id);	/* INST_CLIENT_{INSTALL,DISKLESS}_ID */
}


static char *
get_dirpath(char *method)
{
	char		*dirpath;

	/*
	 * fw_req_arg never returns if the argument was missing
	 */
	dirpath = fw_req_arg(method, INST_DIRPATH_PAR);

	/*
	 * dirpath must name a valid directory
	 */
	if (! path_is_directory(dirpath)) {
		fw_badval_fail(method, INST_DIRPATH_PAR,
			dirpath);	/* Never returns */
		/*NOTREACHED*/
	}
	
	return (dirpath);
}


/*
 * Return a 4-member architecture spec to framework
 */
static void
arch_to_frame(
	char		*inst_arch,	/* Instruction set */
	char		*imp_arch,	/* Implementation */
	char		*os,		/* Operating system */
	char		*version)	/* OS Version */
{
	fw_stringarg_set(INST_INST_SET_ARCH_PAR, inst_arch);
	fw_stringarg_set(INST_IMP_ARCH_PAR, imp_arch);
	fw_stringarg_set(INST_OS_PROD_PAR, os);
	fw_stringarg_set(INST_OS_VERSION_PAR, version);
	fw_endrow();
}
