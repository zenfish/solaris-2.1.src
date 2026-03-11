/* Copyright (c) 1992 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOTYPEG721_H
#define	_MULTIMEDIA_AUDIOTYPEG721_H

#ident	"@(#)AudioTypeG721.h	1.3	92/06/08 SMI"

#include "AudioTypeConvert.h"
#include "audio_encode.h"

// This is the class for a linear PCM conversion module

class AudioTypeG721 : public AudioTypeConvert {
private:
	struct audio_g72x_state 	g721_state;

protected:

public:
	AudioTypeG721();	// Constructor
	~AudioTypeG721();	// Destructor

	// Class AudioTypeConvert methods specialized here
	virtual Boolean CanConvert(		// TRUE if conversion ok
	    AudioHdr h) const;			// type to check against

	// Convert buffer to the specified type
	// Either the input or output type must be handled by this class
	virtual AudioError Convert(		// Convert to new type
	    AudioBuffer*& inbuf,		// data buffer to process
	    AudioHdr outhdr);			// target header

	virtual AudioError Flush(AudioBuffer*& buf);
};

#endif /* !_MULTIMEDIA_AUDIOTYPEG721_H */
