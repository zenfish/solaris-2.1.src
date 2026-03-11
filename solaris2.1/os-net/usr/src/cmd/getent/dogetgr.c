#ident	"@(#)dogetgr.c	1.2	92/07/14 SMI"

#include <stdio.h>
#include <grp.h>
#include <stdlib.h>
#include <userdefs.h>
#include <errno.h>
#include "getent.h"


int
putgrent(const struct group *grp, FILE *fp)
{
	extern int errno;
	char **mem;
	static char * nullstr = "";
	int rc = 0;

	if (grp == NULL) {
		errno = EINVAL;
		return 1;
	}

	if (fprintf(fp, "%s:%s:%d:",
		    grp->gr_name != NULL ? grp->gr_name : nullstr,
		    grp->gr_passwd != NULL ? grp->gr_passwd : nullstr,
		    grp->gr_gid) == EOF)
		rc = 1;

	mem = grp ->gr_mem;

	if (mem != NULL) {
		if (*mem != NULL)
			if (fputs(*mem++, fp) == EOF)
				rc = 1;

		while (*mem != NULL)
			if (fprintf(fp, ",%s", *mem++) == EOF)
				rc = 1;
	}
	if (putc('\n', fp) == EOF)
		rc = 1;
}

int
dogetgr(const char **list)
{
	struct group *grp;
	int rc = EXC_SUCCESS;
	char c;

	if (list == NULL || *list == NULL) {
		while ((grp = getgrent()) != NULL)
			(void)putgrent(grp, stdout);
	}
	else {
		for (; *list != NULL; list++) {
			if ((grp = getgrnam(*list)) == NULL)
				rc = EXC_NAME_NOT_FOUND;
			else
				(void) putgrent(grp,stdout);
		}
	}

	return(rc);
}
