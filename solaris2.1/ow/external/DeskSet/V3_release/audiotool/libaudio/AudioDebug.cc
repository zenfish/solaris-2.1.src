/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)AudioDebug.cc	1.4	90/10/17 SMI"

// XXX - all this either goes away or gets repackaged
#include <stdio.h>
#include <stdlib.h>
#include "AudioDebug.h"


// Global debugging level variable
int	Audio_debug;


// Get debug level
int
GetDebug()
{
	return (Audio_debug);
}

// Set debug level
void
SetDebug(
	int	val)			// new level
{
	Audio_debug = val;
}

// Default error printing routine
Boolean
AudioStderrMsg(
	const Audio*	cp,		// object pointer
	AudioError	code,		// error code
	AudioSeverity	sev,		// error severity
	char*		str)		// additional message string
{
	int		id;
	char*		name;

	id = cp->getid();
	switch (sev) {
	default:
		name = cp->GetName();
		break;
	case InitMessage:		// virtual function table not ready
	case InitFatal:
		name = cp->Audio::GetName();
		break;
	}

	switch (sev) {
	case InitMessage:
	case Message:
		if (Audio_debug > 1)
			(void) fprintf(stderr, "%d: %s (%s) %s\n",
			    id, str, name, code.msg());
		return (TRUE);
	case Warning:
		(void) fprintf(stderr, "Warning: %s: %s %s\n",
		    name, code.msg(), str);
		if (Audio_debug > 2)
			abort();
		return (TRUE);
	case Error:
		(void) fprintf(stderr, "Error: %s: %s %s\n",
		    name, code.msg(), str);
		if (Audio_debug > 1)
			abort();
		return (FALSE);
	case Consistency:
		(void) fprintf(stderr, "Audio Consistency Error: %s: %s %s\n",
		    name, str, code.msg());
		if (Audio_debug > 0)
			abort();
		return (FALSE);
	case InitFatal:
	case Fatal:
		(void) fprintf(stderr, "Audio Internal Error: %s: %s %s\n",
		    name, str, code.msg());
		if (Audio_debug > 0)
			abort();
		return (FALSE);
	}
	return (TRUE);
}
