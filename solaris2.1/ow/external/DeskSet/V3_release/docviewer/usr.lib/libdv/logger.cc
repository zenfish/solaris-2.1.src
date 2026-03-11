#ident "@(#)logger.cc	1.6 12/11/90 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/logger.h>
#include <sys/time.h>
#include <sys/resource.h>

/*
 * We have to undef all the macros defined in varargs.h (va_alist, va_arg,
 * va_dcl, va_end, va_list, and va_start) because we want to use the defines
 * in stdarg.h and XView wants to use varargs.h and the two of them
 * (varargs.h and stdargs.h) won't play together.
 */

#ifdef	_sys_varargs_h
#undef va_alist
#undef va_arg
#undef va_dcl
#undef va_end
#undef va_list
#undef va_start
#endif	/* _sys_varargs_h */

#include <stdarg.h>

#define	SEPARATOR	(char) 0x20
#define	ONE_SEC		1000000

STATUS
LOGGER::Init()
{
	// Already inited?
	if (pid != NULL)
		return(STATUS_OK);

	DbgFunc("LOGGER::Init: " << logfile << endl);

	// Open log file.
	if (logfile == NULL)
		return(STATUS_FAILED);

	if ((fp = fopen(logfile, "a+"))  ==  NULL) {
		perror(logfile);
		cerr << "Error opening logfile: logging turned off\n";
		return(STATUS_FAILED);
	}


	pid = getpid();

	LogIt("START_APPLICATION", "pid=%d", pid);
	return(STATUS_OK);
}

void
LOGGER::LogIt(char *eventType, char *fmtStr, ...)
{
	assert(fp != NULL);
	assert(eventType != NULL);

	if (!pid) {
		return;
	}

	DbgFunc("LOGGER::LogIt: " << eventType << endl);

	(void) fputc(SEPARATOR, fp);

	// Print the time stamp
	if (TimeStamp() != STATUS_OK) {
		pid = 0;
		return;
	}
	(void) fputc(SEPARATOR, fp);

	// Print the rusage if user wants it on
	if (getenv("DVRUSAGE") != NULL) {
		if (RUsageStamp() != STATUS_OK) {
			pid = 0;
			return;
		}
		(void) fputc(SEPARATOR, fp);
	}	

	// Print the event
	(void) fputs(eventType, fp);

	(void) fputc(SEPARATOR, fp);

	// Print any arguments
	if (fmtStr) {
		va_list		ap;

		va_start(ap, fmtStr);
		(void) vfprintf(fp, fmtStr, ap);
		va_end(ap);
		(void) fputc(SEPARATOR, fp);
	}

	(void) fputc('\n', fp);
	(void) fflush(fp);
}

STATUS
LOGGER::TimeStamp()
{
	struct timeval	currTime;

	if (gettimeofday(&currTime, NULL) == -1) {
		perror("LOGGER::LogIt: ftime failed");
		(void) fprintf(fp, "LOGGER::LogIt: ftime() failed %s\n",
			       "logging terminated");
		(void) fclose(fp);
		fp = NULL;
		return(STATUS_FAILED);
	}

	// Set the start time
	if (!startTime) {
		startTime = new(struct timeval);
		bcopy(&currTime, startTime, sizeof(struct timeval));
	}

	// Calculate current time relative to start time
	currTime.tv_sec -= startTime->tv_sec;

	if ((currTime.tv_usec -= startTime->tv_usec) < 0) {
		currTime.tv_sec--;
		currTime.tv_usec += (long) ONE_SEC;
	}

	(void) fprintf(fp, "%12.4f", 
		       currTime.tv_sec + (currTime.tv_usec / (float) ONE_SEC));

	return(STATUS_OK);
}

STATUS
LOGGER::RUsageStamp()
{
	struct rusage currRUsage;

	if (getrusage(RUSAGE_SELF, &currRUsage) == -1) {
		perror("LOGGER::LogIT: getrusage() failed");
		(void)fprintf(fp, "LOGGER::LogIT: getrusage() failed",
			      "logging terminated\n");
		(void)fclose(fp);
		fp = NULL;
		return(STATUS_FAILED);
	}
	
	// Set the start rusage time
	if (!RUsageTime) {
		RUsageTime = new(struct rusage);
		bcopy(&currRUsage, RUsageTime, sizeof(struct rusage));
	}

	// Calculate the delta time for the output fields
	// ru_utim, ru_stime, ru_majflt, ru_min_flt

	currRUsage.ru_utime.tv_sec -= RUsageTime->ru_utime.tv_sec;

	if ((currRUsage.ru_utime.tv_usec-=RUsageTime->ru_utime.tv_usec)< 0) {
		currRUsage.ru_utime.tv_sec--;
		currRUsage.ru_utime.tv_usec += (long) ONE_SEC;
	}
	(void) fprintf(fp, "%1.4f", 
		       currRUsage.ru_utime.tv_sec +
		      (currRUsage.ru_utime.tv_usec / (float) ONE_SEC));

	(void) fputc(SEPARATOR, fp);

	currRUsage.ru_stime.tv_sec -= RUsageTime->ru_stime.tv_sec;

	if ((currRUsage.ru_stime.tv_usec-=RUsageTime->ru_stime.tv_usec)< 0) {
		currRUsage.ru_stime.tv_sec--;
		currRUsage.ru_stime.tv_usec += (long) ONE_SEC;
	}
	(void) fprintf(fp, "%1.4f", 
		       currRUsage.ru_stime.tv_sec +
		      (currRUsage.ru_stime.tv_usec / (float) ONE_SEC));

	(void) fputc(SEPARATOR, fp);

	(void) fprintf(fp, "%d", currRUsage.ru_majflt -
		       RUsageTime->ru_majflt   );
	
	(void) fputc(SEPARATOR, fp);

	(void) fprintf(fp, "%d", currRUsage.ru_minflt -
		       RUsageTime->ru_minflt   );
	
	return(STATUS_OK);
}

LOGGER::~LOGGER()
{
	DbgFunc("LOGGER::~LOGGER\n");
	LogIt("EXIT_APPLICATION", "pid=%d", pid);
	delete(startTime);
	delete(RUsageTime);
	(void) fclose(fp);
}
