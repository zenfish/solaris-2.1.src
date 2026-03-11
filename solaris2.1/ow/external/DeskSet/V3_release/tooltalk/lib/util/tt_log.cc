/*
 *
 * tt_log.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <osfcn.h>
#include <time.h>
#include <util/tt_log.h>

void
_tt_log_error(int errno, int line, char *file, char *msg)
{
	pid_t pid;
	char logfile[100];
	char *timestamp;
	FILE *fl;
	time_t clock;

	if (getenv("NSE_ENV") == (char *)0) {
		return;
	}
	pid = getpid();
	sprintf(logfile, "/tmp/tt.log.%d", pid);
	fl = fopen(logfile, "a");
	if (fl == (FILE *)0) {
		return;
	}
	time(&clock);
	timestamp = ctime(&clock);
	timestamp[19] = '\0';  // trim off year
	fprintf(fl, "%s: Error %d at line %d of file %s",
		timestamp+4, errno, line, file);  // skip day of week
	if (msg != (char *)0 && *msg) {
		fprintf(fl, ": %s", msg);
	}
	fprintf(fl, "\n");
	fclose(fl);
	return;
}
