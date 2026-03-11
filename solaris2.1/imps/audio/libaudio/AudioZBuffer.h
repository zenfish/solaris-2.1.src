/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOZBUFFER_H
#define	_MULTIMEDIA_AUDIOZBUFFER_H

#ident	"@(#)AudioZBuffer.h	1.2	91/06/28 SMI"

#include "AudioBuffer.h"

// This is the class describing a mapped buffer of audio data.
// It's a special version of AudioBuffer that mmap's /dev/zero
// instead of using malloc().

class AudioZBuffer : public AudioBuffer {

protected:
	virtual AudioError alloc();			// Allocate buffer

public:
	AudioZBuffer(					// Constructor
	    double len = 0.,			// buffer size, in seconds
	    const char* name = "(zbuffer)");	// name
	~AudioZBuffer();				// Destructor

};

#endif /* !_MULTIMEDIA_AUDIOZBUFFER_H */
