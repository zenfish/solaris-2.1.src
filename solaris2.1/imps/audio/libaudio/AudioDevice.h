/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIODEVICE_H
#define	_MULTIMEDIA_AUDIODEVICE_H

#ident	"@(#)AudioDevice.h	1.15	92/06/08 SMI"

#ifdef SUNOS41
#include <sun/audioio.h>
#else
#include <sys/ioccom.h>
#include <sys/audioio.h>
#endif

#include "AudioUnixfile.h"


// The audio information structure is defined as a class so that
// it is automatically initialized whenever allocated.
class AudioInfo {
private:
	audio_info_t	info;			// device info structure
public:
	AudioInfo();					// Constructor
	audio_info_t* operator &()			// Cast to info ptr
		{ return (&info); }
	audio_info_t* operator ->()			// Cast to info ptr
		{ return (&info); }
};

// Audio device encoding structure (play/record state)
typedef audio_prinfo_t	AudioPRinfo;


// This is the 'base' class for audio devices
//
// Since audio devices can theoretically have separate input and output
// encoding formats, there are separate methods for input and output headers.
// For compatibility with other AudioStream classes, GetHeader() gets the
// input data encoding and SetHeader() sets the output data encoding.

class AudioDevice : public AudioUnixfile {
private:
	static const FileAccess defmode;	// Default access mode
	AudioHdr		readhdr;	// input data encoding

	AudioDevice operator=(AudioDevice);		// Assignment is illegal

protected:
	virtual AudioError info_to_hdr(
	    const AudioPRinfo& prinfo,		// device encoding info
	    AudioHdr& h) const;			// header to set
	virtual AudioError hdr_to_info(
	    const AudioHdr& h,			// header to encode
	    AudioPRinfo& prinfo) const;		// output device encoding info

	// class AudioUnixfile methods specialized here
	virtual AudioError decode_filehdr()		// No-op for devices
	    { return (AUDIO_ERR_BADARG); }
	virtual AudioError encode_filehdr()		// No-op for devices
	    { return (AUDIO_ERR_BADARG); }

	// class AudioStream methods specialized here
	virtual Boolean opened() const;			// TRUE, if open

public:
	AudioDevice(					// Constructor with path
	    const char*	path="/dev/audio",	// default device
	    const FileAccess acc=defmode);	// access mode

	// class AudioUnixfile methods specialized here
	virtual AudioError Create();			// Create file
	virtual AudioError Open();			// Open file

	virtual AudioError ReadData(			// Read from position
	    void* buf,				// buffer to fill
	    size_t& len,			// buffer length (updated)
	    Double& pos);			// start position (updated)
	virtual AudioError WriteData(			// Write at position
	    void* buf,				// buffer to copy
	    size_t& len,			// buffer length (updated)
	    Double& pos);			// start position (updated)

	// class AudioStream methods specialized here
	virtual AudioError SetHeader(			// Set header
	    const AudioHdr& h);			// header to copy

	// class Audio methods specialized here
	virtual AudioHdr GetHeader();		// Get header

	virtual Boolean isDevice() const { return (TRUE); }

	// Device control and status functions
	virtual AudioError GetState(			// Get device state
	    AudioInfo& info) const;
	virtual AudioError SetState(			// Set device state
	    AudioInfo& info);
	virtual AudioError SetSignal(			// Turn SIGPOLL on/off
	    Boolean on);

	virtual AudioError SetReadHeader(		// Set input encoding
	    AudioHdr& h);			// header to copy (updated)
	virtual AudioError SetWriteHeader(		// Set output encoding
	    AudioHdr& h);			// header to copy (updated)
	virtual AudioHdr GetReadHeader();		// Get input encoding
	virtual AudioHdr GetWriteHeader();		// Get output encoding

	virtual AudioError WriteEof();			// Write eof sync flag
	virtual AudioError Pause(const FileAccess);	// Set pause flags
	virtual AudioError Resume(const FileAccess);	// Clear pause flags
	virtual AudioError Flush(const FileAccess);	// Flush data
	virtual AudioError DrainOutput();		// Wait for output
};

#endif /* !_MULTIMEDIA_AUDIODEVICE_H */
