#ident "@(#)si_utils.c 1.4 92/03/25"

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

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdarg.h>
#include <dirent.h>
#include <sys/utsname.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include <string.h>


extern char	**environ;		/* for exec's */

/*
 * si_exit()
 *
 * This function spawns a shell forcing an exit from ttinstall.
 */
void
si_exit()
{
	if (execle("/sbin/sh", "/sbin/sh", (char *) NULL, environ))
	{
		perror("exec of /sbin/sh failed: ");
	}
	exit(-1);
}

/*
 * si_log()
 *
 * This function logs the variable string to whatever I decide to, right
 * now, only stdout.
 */
void
si_log(char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);	/* point ap to 1st unnamed arg */

	vfprintf(stdout, fmt, ap);

	va_end(ap);

}


/*
 * si_system()
 *
 * This function executes shell commands and returns the correct return code.
 *
 */
int
si_system(const char *cmd)
{
#ifdef DEBUG
	si_log("%s\n", cmd);
#endif

#ifndef SI_DESTROY
	return(0);
#else
	return(system(cmd));
#endif
}

