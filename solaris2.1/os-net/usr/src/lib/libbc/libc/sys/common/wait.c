/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)wait.c	1.11	92/07/14 SMI"

/*******************************************************************

		PROPRIETARY NOTICE (Combined)

This source code is unpublished proprietary information
constituting, or derived under license from AT&T's UNIX(r) System V.
In addition, portions of such source code were derived from Berkeley
4.3 BSD under license from the Regents of the University of
California.



		Copyright Notice 

Notice of copyright on this source code product does not indicate 
publication.

	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
	          All rights reserved.
********************************************************************/ 

/*
 *      Compatibility lib for BSD's wait3(). It is not
 *      binary compatible, since BSD's WNOHANG and WUNTRACED
 *      carry different #define values.
 */

#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/wait.h>
#include <sys/param.h>
#include <sys/resource.h>
#include "signalmap.h"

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

/*
 * arguments to wait functions from SVR4
 */

#define N_WEXITED         0001    /* wait for processes that have exite   */
#define N_WTRAPPED        0002    /* wait for processes stopped while tracing */
#define N_WSTOPPED        0004    /* wait for processes stopped by signals */
#define N_WCONTINUED      0010    /* wait for processes continued */
 
#define N_WUNTRACED       N_WSTOPPED /* for POSIX */
 
#define N_WNOHANG         0100    /* non blocking form of wait    */
#define N_WNOWAIT         0200    /* non destructive form of wait */

#define WCOREFLG	  0200

/*
 * SIGCLD signal codes from SVr4
 */

#define CLD_EXITED      1       /* child has exited */
#define CLD_KILLED      2       /* child was killed */
#define CLD_DUMPED      3       /* child has coredumped */
#define CLD_TRAPPED     4       /* traced child has stopped */
#define CLD_STOPPED     5       /* child has stopped on signal */
#define CLD_CONTINUED   6       /* stopped child has continued */
#define NSIGCLD         6

/* 
 * id type from SVR4 procset.h
 */
typedef enum idtype {
        P_PID,          /* A process identifier.                */
        P_PPID,         /* A parent process identifier.         */
        P_PGID,         /* A process group (job control group)  */
                        /* identifier.                          */
        P_SID,          /* A session identifier.                */
        P_CID,          /* A scheduling class identifier.       */
        P_UID,          /* A user identifier.                   */
        P_GID,          /* A group identifier.                  */
        P_ALL           /* All processes.                       */
} idtype_t;


wait(status)
int *status;
{
	int ret, nstatus;
	
	if ((int)status == -1) {
		errno = EFAULT;
		return(-1);
	}

	ret = _wait(&nstatus);
	if (status) 
		mapstatus(status, nstatus);
	return(ret);
}

		
waitpid(pid, status, options)
int pid, *status, options;
{
	int noptions, ret;
	int nstatus;

	if ((int)status == -1) {
		errno = EFAULT;
		return(-1);
	}
	/*
	 * BSD's wait3() only supports WNOHANG & WUNTRACED
	 */
	noptions = (N_WEXITED|N_WSTOPPED|N_WTRAPPED);

	if (options & WNOHANG)
		noptions |= N_WNOHANG;
	else if (options & WUNTRACED)
		noptions |= N_WUNTRACED;
	
	ret = _waitpid(pid, &nstatus, noptions);
	
	if (status)
		mapstatus(status, nstatus);

	return(ret);
}

wait3(status, options, rp)
        int	*status;
        int     options;
	struct	rusage	*rp;
 
{
        struct  tms     before_tms;
        struct  tms     after_tms;
        siginfo_t       info;
	int		noptions;
        int             error;

	if ((int)status == -1) {
		errno = EFAULT;
		return(-1);
	}
		
	if (rp)
		memset((void *)rp, 0, sizeof(struct rusage));
	memset((void *)&info, 0, sizeof(siginfo_t));
        if ( times(&before_tms) < 0 ) 
                return (-1);            /* errno is set by times() */

	/*
	 * BSD's wait3() only supports WNOHANG & WUNTRACED
	 */
	noptions = (N_WEXITED|N_WSTOPPED|N_WTRAPPED);

	if (options & WNOHANG)
		noptions |= N_WNOHANG;
	else if (options & WUNTRACED)
		noptions |= N_WUNTRACED;

        error = waitid(P_ALL, 0, &info, noptions);
        if ( error == 0 ) {
                long	diffu;  /* difference in usertime (ticks) */
                long	diffs;  /* difference in systemtime (ticks) */

                if ( (options & WNOHANG) && (info.si_pid == 0) )
                        return (0);     /* no child found */

		if (rp) {
                	if ( times(&after_tms) < 0 )
                        	return (-1);    /* errno set by times() */
                	/*
                 	 * The system/user time is an approximation only !!!
                 	 */
                	diffu = after_tms.tms_cutime - before_tms.tms_cutime;
                	diffs = after_tms.tms_cstime - before_tms.tms_cstime;
                	rp->ru_utime.tv_sec = diffu/HZ;
                	rp->ru_utime.tv_usec = (diffu % HZ) / HZ * 1000000;
                	rp->ru_stime.tv_sec = diffs/HZ;
                	rp->ru_stime.tv_usec = (diffs % HZ) / HZ * 1000000;
		}
		if (status)
               		*status = wstat(info.si_code, info.si_status);
                return (info.si_pid);

        } else {
                return (-1);            /* error number is set by waitid() */
        }
}

wait4(pid, status, options, rusage)
        pid_t   pid;
        int     *status;
        int     options;
        struct  rusage  *rusage;

{
        struct  tms     before_tms;
        struct  tms     after_tms;
        siginfo_t       info;
        int             error;
        int             noptions;
 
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
	noptions = (N_WEXITED|N_WSTOPPED|N_WTRAPPED);

	if (options & WNOHANG)
		noptions |= N_WNOHANG;
	else if (options & WUNTRACED)
		noptions |= N_WUNTRACED;

        error = waitid(P_PID, pid, &info, noptions);
        if ( error == 0 ) {
                long diffu;  /* difference in usertime (ticks) */
                long diffs;  /* difference in systemtime (ticks) */

                if ( times(&after_tms) < 0 )
                        return (-1);    /* errno already set by times() */

                if ( (options & WNOHANG) && (info.si_pid == 0) )
                        return (0);     /* no child found */

                /*
                 * The system/user time is an approximation only !!!
                 */
                diffu = after_tms.tms_cutime - before_tms.tms_cutime;
                diffs = after_tms.tms_cstime - before_tms.tms_cstime;
		if (rusage) {
                	rusage->ru_utime.tv_sec = diffu/HZ;
                	rusage->ru_utime.tv_usec = (diffu % HZ) / HZ * 1000000;
                	rusage->ru_stime.tv_sec = diffs/HZ;
                	rusage->ru_stime.tv_usec = (diffs % HZ) / HZ * 1000000;
		}
                if (status)
                        *status = wstat(info.si_code, info.si_status);
                return (info.si_pid);
 
        } else {
                return (-1);            /* error number is set by waitid() */
        }
}


/*
 * Convert the status code to old style wait status
 */
wstat(code, status)
        int     code;
        int     status;
{
        register stat = (status & 0377);

        switch (code) {
                case CLD_EXITED:
                        stat <<= 8;
                        break;
                case CLD_KILLED:
			stat = maptooldsig(stat);
			if (code == CLD_DUMPED)
				stat |= WCOREFLG;
                        break;
                case CLD_DUMPED:
                        stat |= WCOREFLG;
                        break;
                case CLD_TRAPPED:
                case CLD_STOPPED:
			stat = maptooldsig(stat);
                        stat <<= 8;
                        stat |= _WSTOPPED;
                        break;
        }
        return (stat);
}


mapstatus(new, old)
int *new, old;
{
	int stat = old & 0xFF;

	switch(stat) {
		case _WSTOPPED:
			*new = maptooldsig(stat >> 8);
			*new = (stat << 8) | _WSTOPPED;
			break;
		case 0:
			*new = old;
			break;
		default:
			*new = maptooldsig(old & 0x7F);
			if (old & 0x80)
				*new |= 0x80;		/* set WCOREFLG */
	}
}
			
