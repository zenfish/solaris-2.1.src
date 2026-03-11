/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)AudioBuffer.cc	1.23	92/06/08 SMI"

#include <stdlib.h>
#include <memory.h>
#include "AudioBuffer.h"
#include "zmalloc.h"

// class AudioBuffer methods

// Constructor with optional hdr, size, and name arguments
AudioBuffer::
AudioBuffer(
	double		len,			// buffer length, in seconds
	const char*	name):			// name
	AudioStream(name), buflen(len), bufaddr(0), zflag(0)
{
}

// Destructor
AudioBuffer::
~AudioBuffer()
{
	(void) SetSize(0.);		// deallocate the buffer
}

// XXX - the following functions are good candidates for inlining

// Return TRUE if the stream is 'open'
Boolean AudioBuffer::
opened() const
{
	// A buffer is open if it is allocated and has a valid header
	return (hdrset() && (GetAddress() != 0));
}

#define	MIN_ZBUFFER	(8192 * 10)	// only for large buffers

// Allocate buffer.  Size and header must be set.
AudioError AudioBuffer::
alloc()
{
	ssize_t		size;
	size_t		cnt;
	void*		tmpbuf;

	// this is going to be the size we're setting the buffer
	// to (buflen field). it's set by calling SetSize(). 
	size = (ssize_t)GetHeader().Time_to_Bytes(GetSize());

	// this is actual current size, in bytes, of the allocated
	// buffer (the bufsize field).
	cnt = GetByteCount();

	bufsize = 0;

	if (size == 0) {
		// Zero size deletes the buffer
		if (bufaddr != 0) {
			if (zflag != 0) {
				(void) zfree((char*) bufaddr);
			} else {
				(void) free((char*) bufaddr);
			}
			zflag = 0;
		}
		bufaddr = 0;

	} else if (size < 0) {
		// Ridiculous size
		return (Error(AUDIO_ERR_BADARG));

	} else if (bufaddr == 0) {
		// Allocate a new buffer
		if (size > MIN_ZBUFFER) {
			bufaddr = (void*) zmalloc((unsigned int)size);
			zflag = 1;
		} else {
			bufaddr = (void*) malloc((unsigned int)size);
			zflag = 0;
		}
		if (bufaddr == 0)
			return (Error(AUDIO_UNIXERROR));

	} else {
		// A buffer was already allocated.
		// Change its size, preserving as much data as possible.
		if ((cnt <= MIN_ZBUFFER) && (size <= MIN_ZBUFFER)
		    && (zflag == 0)) {
			bufaddr = (void*)
			    realloc((char*)bufaddr, (unsigned int)size);
		} else {
			tmpbuf = bufaddr;
			bufaddr = (void*) zmalloc((unsigned int)size);
			// copy over as much of the old data as will
			// fit. 
			if (bufaddr != 0) {
				(void) memcpy(bufaddr, tmpbuf,
					(cnt < size) ? (unsigned int)cnt :
					      (unsigned int)size); 
			}
			if ((cnt > MIN_ZBUFFER) && (zflag != 0))
				(void) zfree((char*) tmpbuf);
			else
				(void) free((char*) tmpbuf);
			zflag = 1;
		}
		if (bufaddr == 0) {
			return (Error(AUDIO_UNIXERROR));
		}
	}
	bufsize = (size_t)size;
	return (AUDIO_SUCCESS);
}


// Return the buffer address
void* AudioBuffer::
GetAddress() const
{
	return (bufaddr);
}

// Return the buffer size, in bytes
// (as opposed to 'length' which indicates how much data is in the buffer)
size_t AudioBuffer::
GetByteCount() const
{
	return (bufsize);
}

// Return the buffer size, in seconds
// (as opposed to 'length' which indicates how much data is in the buffer)
Double AudioBuffer::
GetSize() const
{
	return (buflen);
}

// Set the buffer size, allocating the buffer as necessary
AudioError AudioBuffer::
SetSize(
	Double		len)			// new size, in seconds
{
	// If no change in size, do nothing
	if (len == buflen)
		return (AUDIO_SUCCESS);

	// If header not set, store the size for later
	buflen = len;
	if (!hdrset()) {
		return (AUDIO_SUCCESS);
	}

	// If shrinking buffer, note this
	if (buflen < GetLength())
		SetLength(buflen);
	return (alloc());
}

// Set the data header
// If no buffer allocated, allocate one now (if size is set).
// If buffer allocated, fiddle the sizes to account for new header type.
AudioError AudioBuffer::
SetHeader(
	const AudioHdr& h)			// header to copy
{
	AudioError	err;

	// Validate, then update the header
	err = h.Validate();
	if (err)
		return (Error(err));
	(void) AudioStream::updateheader(h);

	// If no size set, done for now
	if (buflen == 0.)
		return (AUDIO_SUCCESS);

	// If no buffer allocated, allocate one now
	if (GetAddress() == 0)
		return (alloc());

	// If buffer allocated, change size to match new header
	buflen = h.Bytes_to_Time(GetByteCount());
	return (AUDIO_SUCCESS);
}

// Set the buffer length (ie, the amount of data written to the buffer)
void AudioBuffer::
SetLength(
	Double		len)			// new length
{
	if (!opened() || (len < 0.))		// no-op if not ready
		return;

	if (Undefined(len) || (len > GetSize())) {
		// Limit to the size of the buffer
		setlength(GetSize());
	} else {
		setlength(len);
	}
}

// Copy data from local buffer into specified buffer.
// No data format translation takes place.
// The object's read position is not updated.
AudioError AudioBuffer::
ReadData(
	void*		buf,		// destination buffer address
	size_t&		len,		// buffer length (updated)
	Double&		pos)		// start position (updated)
{
	ssize_t		resid;
	ssize_t		cnt;
	off_t		offset;

	// Copy length, zero return value
	cnt = (ssize_t)len;
	len = 0;

	// Cannot read if buffer or header not valid
	if (!opened())
		return (Error(AUDIO_ERR_NOEFFECT));

	// Position must be valid
	if ((pos < 0.) || (cnt < 0))
		return (Error(AUDIO_ERR_BADARG));

	// If the starting offset is at or beyond EOF, return eof flag
	if (pos >= GetLength())
		return (AUDIO_EOF);

	// Limit transfer to remaining room in buffer
	offset = (off_t)GetHeader().Time_to_Bytes(pos);
	resid = (ssize_t)GetHeader().Time_to_Bytes(GetLength()) - offset;
	if (resid <= 0)
		return (AUDIO_EOF);
	if (cnt > resid)
		cnt = resid;

	// Check the alignment to make sure we're not splitting frames
	cnt -= (ssize_t) (cnt % GetHeader().FrameLength());

	// Zero-length requests are easy
	if (cnt == 0)
		return (AUDIO_SUCCESS);

	// Copy as much data as possible
	memcpy((char*)buf, (char*)((off_t)GetAddress() + offset), (int)cnt);

	// Return the updated transfer size and position
	len = (size_t)cnt;
	pos = GetHeader().Bytes_to_Time(offset + cnt);

	return (AUDIO_SUCCESS);
}

// Copy data to local buffer from specified buffer.
// No data format translation takes place.
// The object's write position is not updated.
AudioError AudioBuffer::
WriteData(
	void*		buf,		// source buffer address
	size_t&		len,		// buffer length (updated)
	Double&		pos)		// start position (updated)
{
	ssize_t		resid;
	ssize_t		cnt;
	off_t		offset;

	// Copy length, zero return value
	cnt = (ssize_t)len;
	len = 0;

	// Cannot write if buffer or header not valid
	if (!opened())
		return (Error(AUDIO_ERR_NOEFFECT));

	// Position must be valid
	if ((pos < 0.) || (cnt < 0))
		return (Error(AUDIO_ERR_BADARG));

	// If the starting offset is at or beyond end of buffer, return eof flag
	if (pos >= GetSize())
		return (AUDIO_EOF);

	// Limit transfer to remaining room in buffer
	offset = (off_t) GetHeader().Time_to_Bytes(pos);
	resid = (ssize_t) bufsize - offset;
	if (resid <= 0)
		return (AUDIO_EOF);
	if (cnt > resid)
		cnt = resid;

	// Check the alignment to make sure we're not splitting frames
	cnt -= (size_t) (cnt % GetHeader().FrameLength());

	// Copy as much data as possible
	if (cnt > 0) {
		memcpy((char*)((off_t)GetAddress() + offset), (char*)buf, 
		    (int)cnt);
	}

	// Return the updated transfer size and position
	len = (size_t)cnt;
	pos = GetHeader().Bytes_to_Time(offset + cnt);

	// The end of a write to a buffer always becomes the buffer EOF
	setlength(pos);

	return (AUDIO_SUCCESS);
}
