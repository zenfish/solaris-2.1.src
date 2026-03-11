/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOERROR_H
#define	_MULTIMEDIA_AUDIOERROR_H

#ident	"@(#)AudioError.h	1.5	90/10/11 SMI"


/* XXX - error returns and exception handling need to be worked out */
enum audioerror_t {
	AUDIO_SUCCESS = 0,		/* no error */
	AUDIO_NOERROR = -2,		/* no error, no message */
	AUDIO_UNIXERROR = -1,		/* check errno for error code */
	AUDIO_EOF = 1,			/* end-of-file */
	AUDIO_ERR_NOEFFECT = 2,		/* device control ignored */
	AUDIO_ERR_INTERRUPTED = 3,	/* operation was interrupted */
	AUDIO_ERR_BADARG = 4,		/* bad subroutine argument */
	AUDIO_ERR_BADFILEHDR = 5,	/* bad file header format */
	AUDIO_ERR_BADHDR = 6,		/* bad audio header structure */
	AUDIO_ERR_ENCODING = 7,		/* unknown encoding format */
	AUDIO_ERR_HDRINVAL = 8,		/* unsupported data format */
	AUDIO_ERR_PRECISION = 9,	/* unsupported data precision */
	AUDIO_ERR_NOTDEVICE = 10,	/* not an audio device */
	AUDIO_ERR_DEVICEBUSY = 11,	/* audio device is busy */
	AUDIO_ERR_BADFRAME = 12,	/* partial sample frame */
};


/* Define static error string table if so requested */
#ifdef __AudioError_definelist

static char*	audio_errlist[] = {
	"Audio operation successful",		/* AUDIO_SUCCESS = 0 */
	"Audio end-of-file",			/* AUDIO_EOF = 1 */
	"Audio operation not performed",	/* AUDIO_ERR_NOEFFECT = 2 */
	"Audio operation interrupted",		/* AUDIO_ERR_INTERRUPTED = 3 */
	"Invalid argument or value",		/* AUDIO_ERR_BADARG = 4 */
	"Invalid audio file header",		/* AUDIO_ERR_BADFILEHDR = 5 */
	"Invalid audio header",			/* AUDIO_ERR_BADHDR = 6 */
	"Unknown audio encoding format",	/* AUDIO_ERR_ENCODING = 7 */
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
