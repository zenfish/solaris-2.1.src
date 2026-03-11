/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)AudioError.cc	1.7	92/06/08 SMI"

#include <errno.h>

#define	__AudioError_definelist		// declare static error string table
#include "AudioError.h"

// class Audio methods


// Calculate size of error string table
static int	audio_nerr = sizeof (audio_errlist) / sizeof (audio_errlist[0]);

// XXX -- bogus. this is in the 4.x version of include/CC, but not 5.0
#ifndef SUNOS41
extern int sys_nerr;
extern char *sys_errlist[];
#endif

// Convert error code to string
char* AudioError::
msg()
{
	if (code == AUDIO_NOERROR)
		return ("");
	if (code == AUDIO_UNIXERROR) {
		if ((errno < sys_nerr) && (errno >= 0))
			return (sys_errlist[errno]);
		else
			return ("Unknown UNIX error");
	}
	if ((code < audio_nerr) && (code >= 0))
		return (audio_errlist[code]);
	else
		return ("Unknown audio error");
}
