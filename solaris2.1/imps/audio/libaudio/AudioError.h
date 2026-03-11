/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOERROR_H
#define	_MULTIMEDIA_AUDIOERROR_H

#ident	"@(#)AudioError.h	1.7	92/06/09 SMI"

#include "audio_errno.h"	/* to get enum for error codes */

/* Define static error string table if so requested */
#ifdef __AudioError_definelist

/* XXX - these must jive with what's in audio_errno.h */
static char*	audio_errlist[] = {
	"Audio operation successful",		/* AUDIO_SUCCESS = 0 */
	"Invalid audio header",			/* AUDIO_ERR_BADHDR = 1 */
	"Invalid audio file header",		/* AUDIO_ERR_BADFILEHDR = 2 */
	"Invalid argument or value",		/* AUDIO_ERR_BADARG = 3 */
	"Audio operation not performed",	/* AUDIO_ERR_NOEFFECT = 4 */
	"Unknown audio encoding format",	/* AUDIO_ERR_ENCODING = 5 */
	"Audio operation interrupted",		/* AUDIO_ERR_INTERRUPTED = 6 */
	"Audio end-of-file",			/* AUDIO_EOF = 7 */
	"Unsupported audio data format",	/* AUDIO_ERR_HDRINVAL = 8 */
	"Unsupported audio data precision",	/* AUDIO_ERR_PRECISION = 9 */
	"Not an audio device",			/* AUDIO_ERR_NOTDEVICE = 10 */
	"Audio device is busy",			/* AUDIO_ERR_DEVICEBUSY = 11 */
	"Partial sample frame",			/* AUDIO_ERR_BADFRAME = 12 */
};
#endif /*__AudioError_definelist*/

/* If compiling C++ code... */
#ifdef __cplusplus

// The AudioError class allows various interesting automatic conversions
class AudioError {
private:
	audioerror_t	code;			// error code

public:
	inline AudioError (audioerror_t val = AUDIO_SUCCESS):	// Constructor
	    code(val) { }
	inline AudioError (int val):			// Constructor from int
	    code((audioerror_t)val) { }
	inline operator int()				// Cast to integer
	    { return (code); }
	inline operator== (audioerror_t e)			// Compare
	    { return (code == e); }
	inline operator!= (audioerror_t e)			// Compare
	    { return (code != e); }

	char* msg();					// Return error string
};

#endif /* __cplusplus */

#endif /* !_MULTIMEDIA_AUDIOERROR_H */
