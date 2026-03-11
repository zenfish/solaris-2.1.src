/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOFILE_H
#define	_MULTIMEDIA_AUDIOFILE_H

#ident	"@(#)AudioFile.h	1.11	91/07/03 SMI"

#include "AudioUnixfile.h"


// This is the 'base' class for regular files containing audio data
class AudioFile : public AudioUnixfile {
private:
	static const FileAccess	defmode;	// Default access mode

	off_t			hdrsize;	// length of file header
	off_t			seekpos;	// current system file pointer
	Double			origlen;	// initial length of file

	AudioFile operator=(AudioFile);			// Assignment is illegal

protected:
	virtual AudioError createfile(			// Create named file
	    const char* path);			// filename

	// class AudioUnixfile methods specialized here
	virtual AudioError seekread(			// Seek in input stream
	    Double pos,				// position to seek to
	    off_t& offset);			// returned byte offset
	virtual AudioError seekwrite(			// Seek in output stream
	    Double pos,				// position to seek to
	    off_t& offset);			// returned byte offset

public:
	AudioFile();					// Constructor w/no args
	AudioFile(					// Constructor with path
	    const char* path,			// filename
	    const FileAccess acc=defmode);	// access mode
	virtual ~AudioFile();				// Destructor

	static AudioError SetTempPath(			// Set tmpfile location
	    const char* path);			// directory path

	// class AudioUnixfile methods specialized here
	virtual void SetBlocking(Boolean) { }		// No-op for files

	virtual AudioError Create();			// Create file
	virtual AudioError Open();			// Open file
	virtual AudioError Close();			// Close file

	virtual AudioError ReadData(			// Read from position
	    void* buf,				// buffer to fill
	    size_t& len,			// buffer length (updated)
	    Double& pos);			// start position (updated)
	virtual AudioError WriteData(			// Write at position
	    void* buf,				// buffer to copy
	    size_t& len,			// buffer length (updated)
	    Double& pos);			// start position (updated)

	// class Audio methods specialized here
	virtual Boolean isFile() const { return (TRUE); }
};

#endif /* !_MULTIMEDIA_AUDIOFILE_H */
