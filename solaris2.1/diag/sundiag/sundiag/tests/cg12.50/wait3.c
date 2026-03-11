#ifndef lint
static  char sccsid[] = "@(#)wait3.c 1.3 92/04/21 Copyr 1990 Sun Micro";
#endif

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <syscall.h>
#define      RUSAGE_SELF     0

wait3(status, options)
	int *status;
	int options;
{
/*
	getrusage(RUSAGE_SELF, rusage);
*/
	return ((int)waitpid(0, status, options));
}

