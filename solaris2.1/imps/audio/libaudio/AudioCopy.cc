/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)AudioCopy.cc	1.11	92/06/04 SMI"

#include <stdlib.h>
#include <errno.h>
#include "Audio.h"
#include "AudioBuffer.h"
#include "AudioLib.h"

// Generic Audio functions


// State structure for copy operations
class AudioCopyState {
private:
	void operator=(AudioCopyState);			// Assignment is illegal
public:
	Audio*		from;		// input stream
	Audio*		to;		// output stream
	Double		frompos;	// input position
	Double		topos;		// output position
	Double		limit;		// transfer limit

	AudioBuffer*	ibuf;		// input buffer
	AudioBuffer*	obuf;		// output buffer
	Boolean		ilocal;		// TRUE, if ibuf allocated locally
	Boolean		olocal;		// TRUE, if obuf allocated locally
	size_t		iresid;		// residual data in ibuf
	size_t		oresid;		// residual data in obuf
	void*		ioff;		// offset to ibuf residual data
	void*		ooff;		// offset to obuf residual data

	AudioCopyState();				// Constructor
	~AudioCopyState();				// Destructor

	AudioError input_fill();			// Copy input to ibuf
	AudioError input_translate();			// Copy ibuf to obuf
	AudioError output_residual();			// Copy obuf to output
};

// Copy an entire data stream
// Data format translation occurs transparently
AudioError
AudioCopy(
	Audio*		from,		// input source
	Audio*		to)		// output sink
{
	Double		frompos;
	Double		topos;
	Double		limit;

	return (AudioCopy(from, to, frompos=0., topos=0.,
	    limit=AUDIO_UNKNOWN_TIME));
}


// Copy a data stream
// Data format translation occurs transparently
AudioError
AudioCopy(
	Audio*		from,		// input source
	Audio*		to,		// output sink
	Double&		frompos,	// input position (updated)
	Double&		topos,		// output position (updated)
	Double&		limit)		// amount to copy (updated)
{
	Double		len;
	Double		svpos;
	AudioError	err;

	svpos = frompos;
	do {
		// Calculate remaining copy size
		if (Undefined(limit)) {
			len = limit;
		} else {
			len = limit - (frompos - svpos);
		}
		if (len == 0.)
			break;
		// Copy one segment
		err = AudioAsyncCopy(from, to, frompos, topos, len);
	} while (err == AUDIO_SUCCESS);

	// Calculate total transfer count
	limit = frompos - svpos;

	// If end-of-file, declare victory
	if (err == AUDIO_EOF)
		return (AUDIO_SUCCESS);
	return (err);
}

// Copy one segment of a data stream
// Data format translation occurs transparently
AudioError
AudioAsyncCopy(
	Audio*		from,		// input source
	Audio*		to,		// output sink
	Double&		frompos,	// input position (updated)
	Double&		topos,		// output position (updated)
	Double&		limit)		// amount to copy (updated)
{
	char*		buf; // allocate this as needed ...
	size_t		bufsiz;
	size_t		lim;
	size_t		svlim;
	Double		svfrom;
	Double		svto;
	AudioError	err;

	// XXX - temporary bogus implementation

        // our max x-fer buf will be 1 second of data (1/2 second for stereo)

	if (to->GetHeader().channels < 2) {
		bufsiz = (size_t) to->GetHeader().Time_to_Bytes(1.0);
	} else {
		bufsiz = (size_t) to->GetHeader().Time_to_Bytes(0.5);
	}

	// XXX - should use new/delete
	if (!(buf =  (char*)malloc(bufsiz))) {
		return(AUDIO_UNIXERROR);
	}

	lim = (size_t) to->GetHeader().Time_to_Bytes(limit);
	if (Undefined(limit) || (lim > bufsiz)) {
		lim = bufsiz;
	}

	limit = 0.;
	if (lim == 0) {
		free(buf);
		return (AUDIO_EOF);
	}

	svfrom = frompos;
	err = from->ReadData(buf, lim, frompos);
	if (err == AUDIO_SUCCESS) {
		svto = topos;
		svlim = lim;
		err = to->WriteData(buf, lim, topos);
		limit = topos - svto;

		// If the write was short, back up the input pointer
		if (lim < svlim) {
			frompos = svfrom + limit;
			if (err == AUDIO_SUCCESS)
				err = AUDIO_NOERROR;
		}
	}

	free(buf);

	return (err);
}

#ifdef notyet
// Copy input data to the input buffer.
AudioError AudioCopyState::
input_fill()
{
	size_t		cnt;
	size_t		frame;
	Double		svpos;
	AudioError	err;

	// XXX - Check consistency
	if (!ilocal) {
		from->Error(AUDIO_NOERROR, Fatal,
		    "input_fill called for input AudioBuffer");
	}

	// If an incomplete frame was read, try to complete it now
	frame = (size_t) from->GetHeader().FrameLength();
	cnt = resid % frame; 
	if (cnt != 0) {
		cnt = frame - cnt;
		err = from->ReadData((char*)ioff + iresid, cnt, frompos);
		resid += cnt;
		return (err);
	}

	// Return if nothing to do
	if (iresid > 0)
		return (AUDIO_SUCCESS);
	if (limit == 0.)
		return (AUDIO_EOF);

	// Read input stream and update residual count
	cnt = buf->GetByteCount();
	svpos = frompos;
	err = from->ReadData(ibuf->GetAddress(), cnt, frompos);
	limit -= frompos - svpos;
	iresid = cnt;
	ioff = ibuf->GetAddress();

	return (err);
}

// Copy residual input data to the output buffer, translating as necessary.
AudioError AudioCopyState::
input_translate()
{
	Double		cnt;
	AudioError	err;

	// Return if nothing to do
	if (iresid == 0.)
		return (AUDIO_SUCCESS);

	return (AUDIO_SUCCESS);
}

// Copy residual output data to the output stream.
AudioError AudioCopyState::
output_residual()
{
	size_t		cnt;
	AudioError	err;

	// Return if nothing to do
	if (oresid == 0)
		return (AUDIO_SUCCESS);

	// XXX - Check consistency
	if (!olocal) {
		to->Error(AUDIO_NOERROR, Fatal,
		    "output_residual called for output AudioBuffer");
	}

	// Copy residual output data to output stream and update residual count
	cnt = oresid;
	err = to->WriteData(ooff, cnt, topos);
	ooff += cnt;
	oresid -= cnt;
	if (oresid == 0.)
		ooff = 0;

	return (err);
}

#endif
