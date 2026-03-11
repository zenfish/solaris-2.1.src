/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _PWD_H
#define	_PWD_H

#pragma ident	"@(#)pwd.h	1.8	92/07/14 SMI"	/* SVr4.0 1.3.1.9 */

#include <sys/types.h>
#include <stdio.h>

#ifdef	__cplusplus
extern "C" {
#endif

struct passwd {
	char	*pw_name;
	char	*pw_passwd;
	uid_t	pw_uid;
	gid_t	pw_gid;
	char	*pw_age;
	char	*pw_comment;
	char	*pw_gecos;
	char	*pw_dir;
	char	*pw_shell;
};

#if !defined(_POSIX_SOURCE)
struct comment {
	char	*c_dept;
	char	*c_name;
	char	*c_acct;
	char	*c_bin;
};
#endif /* !defined(_POSIX_SOURCE) */

#if defined(__STDC__)

#if !defined(_POSIX_SOURCE)
extern struct passwd *getpwent(void);
#endif /* !defined(_POSIX_SOURCE) */
extern struct passwd *getpwuid(uid_t);
extern struct passwd *getpwnam(const char *);
#if !defined(_POSIX_SOURCE)
extern void setpwent(void);
extern void endpwent(void);
extern struct passwd *fgetpwent(FILE *);
extern int putpwent(const struct passwd *, FILE *);
#endif /* !defined(_POSIX_SOURCE) */

#else

#if !defined(_POSIX_SOURCE)
extern struct passwd *getpwent();
#endif /* !defined(_POSIX_SOURCE) */
extern struct passwd *getpwuid();
extern struct passwd *getpwnam();
#if !defined(_POSIX_SOURCE)
extern void setpwent();
extern void endpwent();
extern struct passwd *fgetpwent();
extern int putpwent();
#endif /* !defined(_POSIX_SOURCE) */

#endif

#ifdef	__cplusplus
}
#endif

#endif /* _PWD_H */
