#include <stdlib.h>
#include <memory.h>
#include "AudioZBuffer.h"
#include "zmalloc.h"

// class AudioZBuffer methods

// Constructor with optional hdr, size, and name arguments
AudioZBuffer::
AudioZBuffer(
	double		len,			// buffer length, in seconds
	const char*	name):			// name
	AudioBuffer(len, name)
{
}

// Destructor
AudioZBuffer::
~AudioZBuffer()
{
	(void) SetSize(0.);		// deallocate the buffer
}

// Allocate buffer.  Size and header must be set. use zmalloc to get
// memory by mmapping /dev/zero ...
AudioError AudioZBuffer::
alloc()
{
	ssize_t		size;
	void*		tmpbuf;

	size = (ssize_t)GetHeader().Time_to_Bytes(GetSize());
	bufsize = 0;

	if (size == 0) {
		// Zero size deletes the buffer
		if (bufaddr != 0)
			(void) zfree((char*) bufaddr);
		bufaddr = 0;

	} else if (size < 0) {
		// Ridiculous size
		return (Error(AUDIO_ERR_BADARG));

	} else if (bufaddr == 0) {
		// Allocate a new buffer
		bufaddr = (void*) zmalloc((unsigned int)size);
		if (bufaddr == 0)
			return (Error(AUDIO_UNIXERROR));

	} else {
		// A buffer was already allocated.
		// Change its size, preserving as much data as possible.
		tmpbuf = bufaddr;
		bufaddr = (void*) zmalloc((unsigned int)size);
		if (bufaddr == 0) {
			return (Error(AUDIO_UNIXERROR));
		}
		(void) memcpy(bufaddr, tmpbuf, (unsigned int)size);
		(void) zfree((char*) tmpbuf);
	}
	bufsize = (size_t)size;
	return (AUDIO_SUCCESS);
}
