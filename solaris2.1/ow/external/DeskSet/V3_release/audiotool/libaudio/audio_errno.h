/*	@(#)audio_errno.h 1.5 92/01/13 SMI	*/
/* Copyright (c) 1989 by Sun Microsystems, Inc. */

#ifndef _multimedia_audio_errno_h
#define	_multimedia_audio_errno_h

/*
 * libaudio error codes
 */

/* XXX - error returns and exception handling need to be worked out */
enum audioerror_t {
	AUDIO_SUCCESS = 0,		/* no error */
	AUDIO_NOERROR = -2,		/* no error, no message */
	AUDIO_UNIXERROR = -1,		/* check errno for error code */
	AUDIO_ERR_BADHDR = 1,		/* bad audio header structure */
	AUDIO_ERR_BADFILEHDR = 2,	/* bad file header format */
	AUDIO_ERR_BADARG = 3,		/* bad subroutine argument */
	AUDIO_ERR_NOEFFECT = 4,		/* device control ignored */
	AUDIO_ERR_ENCODING = 5,		/* unknown encoding format */
	AUDIO_ERR_INTERRUPTED = 6,	/* operation was interrupted */
	AUDIO_EOF = 7,			/* end-of-file */
	AUDIO_ERR_HDRINVAL = 8,		/* unsupported data format */
	AUDIO_ERR_PRECISION = 9,	/* unsupported data precision */
	AUDIO_ERR_NOTDEVICE = 10,	/* not an audio device */
	AUDIO_ERR_DEVICEBUSY = 11,	/* audio device is busy */
	AUDIO_ERR_BADFRAME = 12,	/* partial sample frame */
};

#endif /*!_multimedia_audio_errno_h*/
