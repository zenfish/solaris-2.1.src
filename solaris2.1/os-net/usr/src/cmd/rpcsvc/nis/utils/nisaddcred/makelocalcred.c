/*
 *	makelocalcred.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)makelocalcred.c	1.6	92/07/14 SMI"

/*
 * makelocalcred.c
 *
 * Make a "local" credential. The local credential is used to map from
 * a UID in the nis_local_directory() to a principal name in some other
 * NIS+ directory. Needless to say the principal name is required and
 * this function must be run as the NIS+ administrator.
 */

#include <stdio.h>
#include <pwd.h>
#include <limits.h>
#include <rpcsvc/nis.h>
#include "nisaddcred.h"

static int
__getnisgroupsbymember(uid, username, basegid, maxgids, gidlist)
	uid_t uid;
	char* username;
	gid_t basegid;
	int   maxgids;
	gid_t *gidlist;
{
	int gidlen;

	if (uid != my_uid )
		initgroups(username, basegid);

	gidlen = getgroups(maxgids, gidlist);

	return( gidlen );
}


int
make_local_cred(nisprinc, uidstr, domain)
	char	*nisprinc;
	char	*uidstr;
	char	*domain;
{
	nis_object	*obj = init_entry();
	nis_error	err;
	int             i, len, gidlen;
	uid_t		uid; 
	gid_t		gidlist[NGROUPS_MAX];
	struct passwd	*pw;
	char		nisname[NIS_MAXNAMELEN+1],
			pdata[NIS_MAXATTRVAL+1],
			gidstr[MAXIPRINT+1];
	int             status, addition;

	if( !isdigit(*uidstr) ) {
		fprintf(stderr, 
			"%s: invalid local principal '%s' (must be number)\n",
			program_name, uidstr );
		return(0);
	}

	uid = (uid_t) atoi(uidstr);
	if( uid == 0 ) {
		fprintf(stderr, "%s: need not add LOCAL entry for root\n",
			program_name);
		return(0);
	}

	pw = getpwuid(uid);
	if (!pw) {
		fprintf(stderr, "%s: no password entry for uid %d\n", 
			program_name, uid);
		return (0);
	}

	if ( nisprinc == 0 )
		sprintf(nisname, "%s.%s", pw->pw_name, domain);
	else
		strcpy(nisname, nisprinc);
	len = strlen(nisname);
	if( nisname[len-1] != '.' )
		strcat( nisname, "." );

	/* Another principal owns same credentials? (exits if that happens) */
	(void) auth_exists(nisname, uidstr, "LOCAL", domain);

	addition = (cred_exists( nisname, "LOCAL", domain ) == NIS_NOTFOUND);

	/* build up list of group ids */
	gidlen = __getnisgroupsbymember( uid, pw->pw_name, pw->pw_gid, 
					NGROUPS_MAX, gidlist );
	pdata[0] = NUL;
	for (i=0; i<gidlen; i++) {
		if (i+1 < gidlen)
			sprintf(gidstr, "%d,", gidlist[i]);
		else
			sprintf(gidstr, "%d", gidlist[i]);
		strcat(pdata, gidstr);
	}

	ENTRY_VAL(obj, 0) = nisname;
	ENTRY_LEN(obj, 0) = strlen(nisname) + 1;

	ENTRY_VAL(obj, 1) = "LOCAL";
	ENTRY_LEN(obj, 1) = 6;

	ENTRY_VAL(obj, 2) = uidstr;
	ENTRY_LEN(obj, 2) = strlen(uidstr)+1;

	ENTRY_VAL(obj, 3) = pdata;
	ENTRY_LEN(obj, 3) = strlen(pdata) + 1;

	ENTRY_VAL(obj, 4) = "";
	ENTRY_LEN(obj, 4) = 0;


	if( addition ) {
		obj->zo_owner = my_nisname;
		obj->zo_group = my_group;
		obj->zo_domain = domain;
		/* owner: rmcd, group: rmcd */
		obj->zo_access =  ((NIS_READ_ACC|NIS_MODIFY_ACC|
				    NIS_CREATE_ACC|NIS_DESTROY_ACC)<<8) | 
					    ((NIS_READ_ACC|NIS_MODIFY_ACC|
					      NIS_CREATE_ACC|NIS_DESTROY_ACC)<<16);
		status = add_cred_obj( obj, domain );
	} else {
		/* columns that could have changed */
		obj->EN_data.en_cols.en_cols_val[2].ec_flags |= EN_MODIFIED;
		obj->EN_data.en_cols.en_cols_val[3].ec_flags |= EN_MODIFIED;

		status = modify_cred_obj( obj, domain );
	}
	return( status );
}




/*
 * Return a string representation of the "LOCAL" authentication name.
 * In this case it is easy, its our uid.
 */
char *
get_local_cred( domain )
	char* domain;   /* ignored  for local case */
{
	static char 	myname[MAXIPRINT];

	sprintf(myname, "%d", my_uid);
	return (myname);
}
