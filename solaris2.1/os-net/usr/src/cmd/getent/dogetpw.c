#ident	"@(#)dogetpw.c	1.2	92/07/14 SMI"

#include <stdio.h>
#include <pwd.h>
#include <stdlib.h>
#include <userdefs.h>
#include "getent.h"

/*
 * getpwnam - get entries from password database
 */
int
dogetpw(const char **list)
{
	struct passwd *pwp;
	int rc = EXC_SUCCESS;
	char c;


	if (list == NULL || *list == NULL) {
		while ((pwp = getpwent()) != NULL)
			(void)putpwent(pwp, stdout);
	}
	else {
		for (; *list != NULL; list++) {
			if ((pwp = getpwnam(*list)) == NULL)
				rc = EXC_NAME_NOT_FOUND;
			else
				(void)putpwent(pwp,stdout);
		}
	}

	return(rc);
}
