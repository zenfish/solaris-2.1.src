/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_PLAYRECORD_H
#define	_MULTIMEDIA_PLAYRECORD_H

#ident	"@(#)PlayRecord.h	1.6	91/07/17 SMI"

#include <multimedia/AudioBuffer.h>
#include <multimedia/AudioDevice.h>


// Define a play/record class
class PlayRecord {
private:
	AudioDevice*	dev;		// audio device
	int		ctldev;		// XXX - audio control device
	Audio*		aptr;		// audio file
	Double		inpos;		// current input position
	Double		outpos;		// current output position
	Double		svstartpos;	// saved start of input position
	Double		endpos;		// final file position
	Double		leftpos;	// start of audio segment
	Double		rightpos;	// end of audio segment
	Double		velocity;	// play velocity
	Boolean		eofwritten;	// TRUE: eof flag written out
	Boolean		eofseen;	// TRUE: eof flag seen
	AudioBuffer*	inbuf;		// XXX - input filter buffer
	AudioBuffer*	outbuf;		// XXX - output filter buffer
	Double		outbuf_offset;	// XXX - partial write position
	enum { INACTIVE, PLAY, RECORD, SCRUB }
			which;		// current operation type

	void operator=(PlayRecord);		// Assignment is illegal
public:
	PlayRecord();				// Constructor
	~PlayRecord();				// Destructor
	AudioError play_init(			// Init for playing
	    char* devname,		// device name
	    Audio* obj,			// audio list
	    Double lpos,		// left edge of range
	    Double rpos,		// right edge of range
	    Double startpos,		// start position
	    Double speed);		// velocity (<0 for reverse play)
	AudioError record_init(			// Init for recording
	    char* devname,		// device name
	    Audio* obj,			// audio list
	    Double frompos,		// output start position
	    Double topos);		// end position
	AudioError flush();			// Flush play/record
	AudioError stop();			// Stop play/record
	AudioError async();			// Async entry
	Boolean eof();				// TRUE if i/o drained
	Double play_position();			// Get play position
	Double record_position();		// Get record position
	Double record_bufposition();		// Get record buffer position
};

#endif /* !_MULTIMEDIA_PLAYRECORD_H */
