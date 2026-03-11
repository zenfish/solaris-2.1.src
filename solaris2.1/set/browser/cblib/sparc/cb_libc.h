/* LINTLIBRARY */
#ifndef sw_release_h_INCLUDED
#include <sparcworks/release.h>
#endif

#ident SW_HDR_IDENT(cb_libc.h 15.8 92/03/02)

/*
 *	Copyright (c) 1989-1992 Sun Microsystems, Inc.  All Rights Reserved.
 *	Sun considers its source code as an unpublished, proprietary
 *	trade secret, and it is available only under strict license
 *	provisions.  This copyright notice is placed here only to protect
 *	Sun in the event the source is deemed a published work.  Dissassembly,
 *	decompilation, or other means of reducing the object code to human
 *	readable form is prohibited by the license agreement under which
 *	this code is provided to the user or company in possession of this
 *	copy.
 *	RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *	Government is subject to restrictions as set forth in subparagraph
 *	(c)(1)(ii) of the Rights in Technical Data and Computer Software
 *	clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *	NASA FAR Supplement.
 *
 * 1.5 91/10/21
 */


#ifndef cb_libc_h_INCLUDED
#define	cb_libc_h_INCLUDED

#ifndef __stdlib_h
#include <stdlib.h>
#endif

#ifndef cb_portability_h_INCLUDED
#include "cb_portability.h"
#endif

#ifndef isalpha
#include <ctype.h>
#endif

#include <errno.h>

#include <memory.h>

#ifndef _sys_signal_h
#include <signal.h>
#endif

#ifndef FILE
#include <stdio.h>
#endif

#include <string.h>

#ifdef SUNOSSVR4
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#endif

#include <sys/time.h>

#ifndef _TYPES_
#include <sys/types.h>
#endif

#include <unistd.h>




/*
 *	externs for library routines
 */

extern	int		sys_nerr;
extern	char		*sys_errlist[];

#ifdef lint
extern	int		gethostname();
extern	int		getpagesize();
extern	int		gettimeofday();
extern	int		lstat();
extern	int		munmap();
extern	int		on_exit();
extern	int		pclose();
extern	int		putenv();
extern	int		readlink();
#endif

#ifdef SUNOSSVR4

extern	int		close(int);
extern	int		gettimeofday(struct timeval*, struct timezone*);

#else

extern	char		*sys_errlist[];
extern	int		sys_nerr;

PORT_EXTERN(char	*getwd(PORT_1ARG(char*)));
PORT_EXTERN(long	gethostid(PORT_0ARG));
PORT_EXTERN(off_t	lseek(PORT_3ARG(int, off_t, int)));

#endif

#ifdef sun_c
PORT_EXTERN(char	*sprintf(PORT_2ARG(char*, PORT_MANY_ARG)));
PORT_EXTERN(int		fread(PORT_4ARG(char*, int, int, FILE *)));
#endif

#endif
