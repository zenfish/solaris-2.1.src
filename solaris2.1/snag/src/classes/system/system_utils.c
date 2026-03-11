/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)system_utils.c 1.5 92/06/12 SMI"

/*
 * These utilities:
 *	- add entries to /etc/vfstab
 *	- add entries to /etc/fstab
 *	- add entries to /etc/inet/hosts or /etc/hosts
 *	- copy trees for /var/yp or /var/nis
 */

#include <stdio.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"
#include "system_impl.h"
#include "string_op.h"

extern char *strrchr();

#define	COLUMN_SEP	"\t "
#define	COMMENT_SEP	"#"

#define	UFS_HOSTS_ADDR_COL	0
#define	UFS_HOSTS_CNAME_COL	1

mntadd(	char *vfstabname,
	char *resourcename,
	char *fsckdev,
	char *mountpt,
	char *fstype,
	char *fsckpass,
	char *automnt,
	char *options )
{
	int err;
	Col_list *clp = NULL;
	char *tmpptr, *servername;

	/*
	 * Now, want to add/replace this entry into the /etc/vfstab
	 * database. Need to properly format data for the
	 * replace_db_entry() call
	 */

	if ((err = new_col_list(&clp, COLUMN_SEP, COMMENT_SEP, NULL)) != 0) {
		return (err);
	}

	if ((resourcename == NULL) || (strlen(resourcename) == 0))
		resourcename = MINUS;
	/*
	 * Well, because hostnames must be treated in a Case
	 * Insensitive manner, and because pathnames provided
	 * as the resource name *can* begin with hostnames, we need to
	 * rip out the "servername" part that we might find
	 * before the ":". If we find a ":" in the resourcename
	 * we need to make everything before it lower case. This
	 * will force us to treat it in a case-insensitive manner.
	 * RFC 1035 which describes host naming is the culprit
	 */

	tmpptr = strdup(resourcename);
	if ((servername = strpbrk(tmpptr, ":")) != (char *) NULL) {
		servername = strtok(tmpptr, ":");
		servername = strlwr(servername);
		strncpy(resourcename, servername, strlen(servername));
	}

	if (err = new_column(clp, UFS_VFSTAB_RESOURCE_COL, 
		UFS_VFSTAB_RESOURCE_COL, UFS_VFSTAB_RESOURCE_COL, 
		resourcename, resourcename, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((fsckdev == NULL) || (strlen(fsckdev) == 0))
		fsckdev = MINUS;
	if (err = new_column(clp, UFS_VFSTAB_FSCKDEV_COL, 
	      UFS_VFSTAB_FSCKDEV_COL, UFS_VFSTAB_FSCKDEV_COL, 
	      NULL, fsckdev, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((mountpt == NULL) || (strlen(mountpt) == 0))
		mountpt = MINUS;
	if (err = new_column(clp, UFS_VFSTAB_MOUNTPT_COL, 
	      UFS_VFSTAB_MOUNTPT_COL, UFS_VFSTAB_MOUNTPT_COL, 
	      NULL, mountpt, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((fstype == NULL) || (strlen(fstype) == 0))
		fstype = MINUS;
	if (err = new_column(clp, UFS_VFSTAB_FSTYPE_COL, 
	      UFS_VFSTAB_FSTYPE_COL, UFS_VFSTAB_FSTYPE_COL, 
	      NULL, fstype, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((fsckpass == NULL) || (strlen(fsckpass) == 0))
		fsckpass = MINUS;
	if (err = new_column(clp, UFS_VFSTAB_FSCKPASS_COL, 
	      UFS_VFSTAB_FSCKPASS_COL, UFS_VFSTAB_FSCKPASS_COL, 
	      NULL, fsckpass, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((automnt == NULL) || (strlen(automnt) == 0))
		automnt = MINUS;
	if (err = new_column(clp, UFS_VFSTAB_AUTOMNT_COL, 
	      UFS_VFSTAB_AUTOMNT_COL, UFS_VFSTAB_AUTOMNT_COL, 
	      NULL, automnt, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((options == NULL) || (strlen(options) == 0))
		options = MINUS;
	if (err = new_column(clp, UFS_VFSTAB_OPTIONS_COL, 
	      UFS_VFSTAB_OPTIONS_COL, UFS_VFSTAB_OPTIONS_COL, 
	      NULL, options, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	err = replace_db_entry(vfstabname, clp, DBE_ADD_OVERWRITE);

	return (err);
}


mntadd4x(	char *fstabname,
	char *resourcename,
	char *mountpt,
	char *fstype,
	char *options,
	char *fsckpass1,
	char *fsckpass2 )
{
	int err;
	Col_list *clp = NULL;
	char *tmpptr, *servername;

	if (err = new_col_list(&clp, COLUMN_SEP, COMMENT_SEP, NULL) != 0) {
		return (err);
	}

	if ((resourcename == NULL) || (strlen(resourcename) == 0))
		resourcename = MINUS;
	/*
	 * Well, because hostnames must be treated in a Case
	 * Insensitive manner, and because pathnames provided
	 * as the resource name *can* begin with hostnames, we need to
	 * rip out the "servername" part that we might find
	 * before the ":". If we find a ":" in the resourcename
	 * we need to make everything before it lower case. This
	 * will force us to treat it in a case-insensitive manner.
	 * RFC 1035 which describes host naming is the culprit
	 */

	tmpptr = strdup(resourcename);
	if ((servername = strpbrk(tmpptr, ":")) != (char *) NULL) {
		servername = strtok(tmpptr, ":");
		servername = strlwr(servername);
		strncpy(resourcename, servername, strlen(servername));
	}
	free(tmpptr);

	if (err = new_column(clp, UFS_FSTAB_RESOURCE_COL,
		UFS_FSTAB_RESOURCE_COL, UFS_FSTAB_RESOURCE_COL, 
		resourcename, resourcename, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((mountpt == NULL) || (strlen(mountpt) == 0))
		mountpt = MINUS;
	if (err = new_column(clp, UFS_FSTAB_MOUNTPT_COL, 
	      UFS_FSTAB_MOUNTPT_COL, UFS_FSTAB_MOUNTPT_COL, 
	      NULL, mountpt, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((fstype == NULL) || (strlen(fstype) == 0))
		fstype = MINUS;
	if (err = new_column(clp, UFS_FSTAB_FSTYPE_COL, 
	      UFS_FSTAB_FSTYPE_COL, UFS_FSTAB_FSTYPE_COL, 
	      NULL, fstype, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((options == NULL) || (strlen(options) == 0))
		options = MINUS;
	if (err = new_column(clp, UFS_FSTAB_OPTIONS_COL, 
	      UFS_FSTAB_OPTIONS_COL, UFS_FSTAB_OPTIONS_COL, 
	      NULL, options, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((fsckpass1 == NULL) || (strlen(fsckpass1) == 0))
		fsckpass1 = MINUS;
	if (err = new_column(clp, UFS_FSTAB_FSCKPASS1_COL, 
	      UFS_FSTAB_FSCKPASS1_COL, UFS_FSTAB_FSCKPASS1_COL, 
	      NULL, fsckpass1, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	if ((fsckpass2 == NULL) || (strlen(fsckpass2) == 0))
		fsckpass2 = MINUS;
	if (err = new_column(clp, UFS_FSTAB_FSCKPASS2_COL, 
	      UFS_FSTAB_FSCKPASS2_COL, UFS_FSTAB_FSCKPASS2_COL, 
	      NULL, fsckpass2, DBE_CASE_SENSITIVE) != 0) {
		return (err);
	}

	err = replace_db_entry(fstabname, clp, DBE_ADD_OVERWRITE);

	return (err);
}




/*
 * This routine sets up the local hosts file
 * specified by the hostfile parameter
 */
set_hosts(	char *hostfile,
		char *hostaddr,
		char *hostname)
{
	int err;
	Col_list *clp = NULL;

#ifdef DEBUG
	if ((strlen(hostfile) == 0) ||
		(strlen(hostaddr) == 0) ||
		(strlen(hostname) == 0)) {
		return (SYS_MISSING_VALUE);
	}
#endif

	if (err = new_col_list(&clp, COLUMN_SEP, COMMENT_SEP, NULL) != 0) {
		return (err);
	}

	if (err = (new_column(clp, UFS_HOSTS_ADDR_COL, UFS_HOSTS_ADDR_COL, 
		UFS_HOSTS_ADDR_COL, hostaddr, hostaddr, DBE_CASE_SENSITIVE) != 0)) {

		free_col_list(&clp);
		return (err);
	}

	if (err = (new_column(clp, UFS_HOSTS_CNAME_COL, UFS_HOSTS_CNAME_COL, 
		UFS_HOSTS_CNAME_COL, NULL, hostname, DBE_CASE_INSENSITIVE) != 0)) {

		free_col_list(&clp);
		return (err);
	}

	err = replace_db_entry(hostfile, clp, DBE_ADD_OVERWRITE);
	return (err);
}



int
copyfile(char *topathname, char *frompathname)
{
	char workbuffer[SYS_MAXLINELEN];
	int rc;
	char *lasttoslash, *lastfromslash;

	if ((topathname == NULL) || (*topathname != '/')
	    || (frompathname == NULL) || (*frompathname != '/')) 
		return(-1);

	/* create the directory tree above the destination */
	strcpy(workbuffer, topathname);
	lasttoslash = strrchr(workbuffer, '/');
	*(lasttoslash + 1) = '\0';
	mkdir_path(workbuffer);

	sprintf(workbuffer, "cp %s %s", frompathname, topathname);
	rc = system(workbuffer);
	return(rc);
}

int
copytree(char *topathname, char *frompathname)
{
	char workbuffer[SYS_MAXLINELEN];
	int rc;
	char *lasttoslash, *lastfromslash;

	if ((topathname == NULL) || (*topathname != '/')
	    || (frompathname == NULL) || (*frompathname != '/')) 
		return(-1);

	lasttoslash = strrchr(topathname, '/');
	lastfromslash = strrchr(frompathname, '/');

	/*
	 * if caller inadvertently respecifies immediate
	 * directory name as last part of destination
	 * as well as of source, silently remove it
	 */
	if (strcmp(lasttoslash, lastfromslash) == 0)
		*(lasttoslash + 1) = '\0';

	/* create the directory tree above the destination */
	strcpy(workbuffer, topathname);
	lasttoslash = strrchr(workbuffer, '/');
	*(lasttoslash + 1) = '\0';
	mkdir_path(workbuffer);

	sprintf(workbuffer, "cp -r %s %s", frompathname, topathname);
	rc = system(workbuffer);
	return(rc);
}

