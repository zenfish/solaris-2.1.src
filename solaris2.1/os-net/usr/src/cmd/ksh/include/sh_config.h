/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sh_config.h	1.7	92/07/14 SMI"	/* from SVr4.0 1.6 */

#ifndef _sh_config_
#define _sh_config_     1
/*
 * This has been generated from install/config
 * The information is based on the compile time environment.
 * It may be necessary to change values of some parameters for cross
 *  development environments.
 */

#include        <sys/types.h>

#define _sys_acct_      1
#define _dirent_ 1
#define _sys_dirent_    1
#define _fcntl_ 1
#define _sys_fcntl_     1
#define _sys_file_      1
#define _sys_filio_     1
#define _sys_ioctl_     1
#define _sys_jioctl_    1
#define _locale_ 1
#define _mnttab_ 1
#define _sys_mnttab_    1
#define _poll_ 1
#define _sys_poll_      1
#define _sys_ptem_      1
#define _sys_stream_    1
#define _sgtty_ 1
#define _time_ 1
#define _sys_time_      1
#define _sys_times_     1
#define _termio_ 1
#define _sys_termio_    1
#define _sys_termios_   1
#define _wait_ 1
#define _sys_wait_      1
#define _unistd_ 1
#define _sys_unistd_ 1
#define _sys_utsname_   1
#define _bin_grep_      1
#define _usr_bin_lp_    1
#define _usr_bin_vi_    1
#define _bin_newgrp_    1
#define _sys_resource_  1
#ifdef __STDC__
#define VOID    void
#define PROTO 1
#else
#ifdef PROTO
#undef PROTO
#endif
#define VOID	char
#endif
#undef _sys_file_
#define signal  nsignal
/*#define SIG_NORESTART   1*/
extern VOID (*nsignal())();
#define sigrelease(s)	{ \
	sigset_t mask; \
	sigemptyset(&mask); \
	sigaddset(&mask, (s)); \
	sigprocmask(SIG_UNBLOCK, &mask, NULL); \
}
#define sig_begin()	{ \
	sigset_t mask; \
	sigemptyset(&mask); \
	sigprocmask(SIG_SETMASK, &mask, NULL); \
}
#define killpg(a,b)     kill(-(a),b)
#define NFILE	64
#define sh_rand() rand()
#define PIPE_ERR        29
#define	NGROUPS	16		/* max number groups */
#define SHELLMAGIC      1
#define PATH_MAX        1024
#define HZ      100             /* 100 ticks/second of the clock */
#define	FIONREAD        _IOR('f', 127, int)	/* get # bytes to read */
#define LSTAT   1
#define SYSCALL 1
#define DEVFD   1
#define MNTTAB  "/etc/mnttab"
#define	YELLOWP	1
#define ECHO_RAW	1
#define JOBS    1
#define WINSIZE 1
#define SELECT5 1
#define ESH     1
#define JOBS    1
#define NEWTEST 1
#define OLDTEST 1
#define VSH     1
#define SUID_EXEC	1
#endif
