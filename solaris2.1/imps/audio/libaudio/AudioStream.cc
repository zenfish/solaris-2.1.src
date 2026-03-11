/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)AudioStream.cc	1.6	90/12/17 SMI"

#include "AudioStream.h"

// class AudioStream methods


// Constructor
AudioStream::
AudioStream(
	const char*	path):			// pathname
	Audio(path), length(AUDIO_UNKNOWN_TIME)
{
}

// Set the header structure, even if it is already set
AudioError AudioStream::
updateheader(
	const AudioHdr&	h)			// new header to set
{
	AudioError	err;

	// Validate the header before stuffing it in
	err = h.Validate();
	if (err != AUDIO_SUCCESS)
		return (Error(err));

	// Copy in the new header
	hdr = h;
	return (AUDIO_SUCCESS);
}

// Set the header structure
AudioError AudioStream::
SetHeader(
	const AudioHdr&	h)			// new header to set
{
	// Once the header is set and the file is open, it cannot be changed
	// XXX - hdrset test might be redundant?
	if (hdrset() && opened())
		return (Error(AUDIO_ERR_NOEFFECT));

	return (updateheader(h));
}
