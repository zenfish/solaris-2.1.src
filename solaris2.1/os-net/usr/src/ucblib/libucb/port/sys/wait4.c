/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* 	Portions Copyright(c) 1988, Sun Microsystems Inc.	*/
/*	All Rights Reserved					*/

#ident	"@(#)wait4.c	1.1	90/04/27 SMI"	/* SVr4.0 1.1	*/

/*
 *      Compatibility lib for BSD's wait3(). It is not
 *      binary compatible, since BSD's WNOHANG and WUNTRACED
 *      carry different #define values.
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/wait.h>
#include <sys/siginfo.h>
#include <sys/procset.h>
#include <sys/param.h>
#include <sys/resource.h>
#include <errno.h>

/*
 * Since sysV does not support rusage as in BSD, an approximate approach
 * is:
 *      ...
 *      call times
 *      call waitid
 *      if ( a child is found )
 *              call times again
 *              rusage ~= diff in the 2 times call
 *      ...
 * 
 */

extern int errno;

wait4(pid, status, options, rusage)
	pid_t	pid;
        int	*status;
        int     options;
        struct  rusage  *rusage;
 
{
        struct  tms     before_tms;
        struct  tms     after_tms;
        siginfo_t       info;
        int             error;
	int 		noptions;

	if ((int)status == -1 || (int)rusage == -1) {
		errno = EFAULT;
		return(-1);
	}

	if (rusage)
		memset((void *)rusage, 0, sizeof(struct rusage));

        if ( times(&before_tms) < 0 ) 
                return (-1);            /* errno is set by times() */

	/*
	 * SunOS's wait4() only supports WNOHANG & WUNTRACED
	 */
        noptions = options |
                (WEXITED|N_WSTOPPED|WTRAPPED);
        error = waitid(P_PID, pid, &info, noptions);
        if ( error == 0 ) {
                clock_t	diffu;  /* difference in usertime (ticks) */
                clock_t	diffs;  /* difference in systemtime (ticks) */

                if ( times(&after_tms) < 0 )
                        return (-1);    /* errno already set by times() */

                if ( (options & WNOHANG) && (info.si_pid == 0) )
                        return (0);     /* no child found */

                /*
                 * The system/user time is an approximation only !!!
                 */
                diffu = after_tms.tms_cutime - before_tms.tms_cutime;
                diffs = after_tms.tms_cstime - before_tms.tms_cstime;
                rusage->ru_utime.tv_sec = diffu/HZ;
                rusage->ru_utime.tv_usec = (diffu % HZ) / HZ * 1000000;
                rusage->ru_stime.tv_sec = diffs/HZ;
                rusage->ru_stime.tv_usec = (diffs % HZ) / HZ * 1000000;
		if (status)
                	*status = wstat(info.si_code, info.si_status);
                return (info.si_pid);

        } else {
                return (-1);            /* error number is set by waitid() */
        }
}

