/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)logname.c	6.1"
#ident	"@(#)sccs:lib/comobj/logname.c	6.6"
# include	<pwd.h>
# include	<sys/types.h>
# include	<macros.h>
# include	<ccstypes.h>

char saveid[50];
char	*logname()
{
	struct passwd *getpwuid();
	struct passwd *log_name;
	uid_t	getuid();
	uid_t uid;

	uid = getuid();
	log_name = getpwuid(uid);
	if(!log_name)
		return(0);
	else
		strcpy(saveid,log_name->pw_name);
	endpwent();
	if (! log_name)
		return(0);
	else
		return(saveid);
}
