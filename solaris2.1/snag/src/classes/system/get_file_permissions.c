/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_file_permissions.c	1.5	92/05/27 SMI"

/*
 * Takes a full pathname as input, returns the owning user & group as well as the
 * mode.  User & group are translated into names if possible; otherwise the uid & gid
 * are returned.  The mode string code is borrowed from /usr/bin/ls.
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <pwd.h>
#include <grp.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <cl_system_parms.h>
#include <cl_system_errs.h>
#include <admin/adm_fw.h>
#include <libintl.h>

#define METHOD_NAME	GET_FILE_PERMISSIONS_MTHD

static void select_bit(
	int *pairp, 
	mode_t flags,
	char *cp)
{
	register int n;

	n = *pairp++;
	while (n-->0) {
		if((flags & *pairp) == *pairp) {
			pairp++;
			break;
		} else {
			pairp += 2;
		}
	}
	*cp = *pairp;
}

main()
{
	Adm_arg *arg_p;
	char temp[80];
	char perm[20];
	char *filename;
	struct stat stbuf;
	struct passwd *pw;
	struct group *grp;
        /* these arrays are declared static to allow initializations */
	static int	m0[] = { 1, S_IRUSR, 'r', '-' };
	static int	m1[] = { 1, S_IWUSR, 'w', '-' };
	static int	m2[] = { 3, S_ISUID|S_IXUSR, 's', S_IXUSR, 'x', S_ISUID, 'S', '-' };
	static int	m3[] = { 1, S_IRGRP, 'r', '-' };
	static int	m4[] = { 1, S_IWGRP, 'w', '-' };
	static int	m5[] = { 3, S_ISGID|S_IXGRP, 's', S_IXGRP, 'x', S_ISGID, 'l', '-'};
	static int	m6[] = { 1, S_IROTH, 'r', '-' };
	static int	m7[] = { 1, S_IWOTH, 'w', '-' };
	static int	m8[] = { 3, S_ISVTX|S_IXOTH, 't', S_IXOTH, 'x', S_ISVTX, 'T', '-'};

        static int  *m[] = { m0, m1, m2, m3, m4, m5, m6, m7, m8};
	int **mp;
	int i;

	adm_init();
	
	if (adm_args_geti(SYS_FILE_PAR, ADM_STRING, &arg_p) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_FILE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	filename = arg_p->valuep;

	if (stat(filename, &stbuf) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "stat");
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}
	
	if ((pw = getpwuid(stbuf.st_uid)) != NULL)
	        strcpy(temp, pw->pw_name);
	else
		sprintf(temp, "%d", stbuf.st_uid);
	adm_args_set(SYS_OWNER_PAR, ADM_STRING, strlen(temp), temp);
	
	if ((grp = getgrgid(stbuf.st_gid)) != NULL)
	        strcpy(temp, grp->gr_name);
	else
		sprintf(temp,"%d",  stbuf.st_gid);
	adm_args_set(SYS_GROUP_PAR, ADM_STRING, strlen(temp), temp);

	for (mp = &m[0], i = 0; mp < &m[sizeof(m)/sizeof(m[0])];++mp, ++i)
		select_bit(*mp, stbuf.st_mode, &perm[i]);
	perm[i] = '\0';
	adm_args_set(SYS_MODE_PAR, ADM_STRING, i, perm);

	exit(ADM_SUCCESS);
}


