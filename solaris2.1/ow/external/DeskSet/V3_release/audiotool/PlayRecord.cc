/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)PlayRecord.cc	1.18	91/07/25 SMI"

#include <fcntl.h>
#include <math.h>
#include <unistd.h>
#include <stropts.h>

#include <multimedia/AudioLib.h>
#include <multimedia/tsm.h>
#include <multimedia/AudioTypePcm.h>
#include "PlayRecord.h"

// #define USETSM			// Time Scale Modification for ff/rew 

// Play/Record manipulation routines

// Constructor
PlayRecord::
PlayRecord():
	dev(0), aptr(0), which(INACTIVE),
	inbuf(NULL), outbuf(NULL)		// XXX - temporary
{
}

// Destructor
PlayRecord::
~PlayRecord()
{
	if (which != INACTIVE)
		(void) stop();
}

// Initialize for asynchronous play of current list entry
AudioError PlayRecord::
play_init(
	char*		devname,	// device name
	Audio*		obj,		// audio object to play
	Double		lpos,		// left edge of range
	Double		rpos,		// right edge of range
	Double		startpos,	// starting position of play
	Double		speed)		// play velocity (<0 for reverse)
{
	AudioError	err;
	Double		curpos;
	AudioInfo	info;

	// Get current audio list
	obj->Reference();
	aptr = obj;

	// Speed must be valid
	if (speed == 0.)
		return (AUDIO_ERR_BADARG);

	// Cannot play backwards from undefined endpoint.
	if (speed < 0.) {
		if (Undefined(rpos))
			rpos = obj->GetLength();	// try to get endpt
		if (Undefined(rpos))
			return (AUDIO_ERR_BADARG);
	}

	// If we're already playing, we need to determine whether or not the
	// new boundaries include the current play position.  If the play
	// position is not included, then we pause the play and then start
	// again from the new start position.  If the current position is
	// included, then we modify the finish point (dealing with what's
	// been queued, as appropriate).
	// XXX - may need to disable SIGPOLL while doing this??
	if (which != INACTIVE) {
		curpos = play_position();

		if ((speed == velocity) && (speed > 0.) &&
		    (startpos == AUDIO_UNKNOWN_TIME) &&
		    (curpos >= lpos) && (curpos <= rpos)) {
			// We are playing already, the speed is unchanged,
			// and the current position is within the new segment.
			rightpos = rpos;

			if (rpos < (inpos - 0.001)) {
				// We already queued beyond the new segment end,
				// so flush the output and start from here.
				err = dev->Pause(ReadOnly);
				flush();

				// Make sure an EOF gets written again.
				eofwritten = FALSE;
				eofseen = FALSE;
				inpos = play_position();
				if (!err)
					err = async();
				return (err);
			} else {
				// Keep playing normally, extend endpoint.
				eofwritten = FALSE;
				eofseen = FALSE;
				return (AUDIO_SUCCESS);
			}
		} else {
			// The segment and/or speed is changing.
			// Flush and start over.
			err = dev->Pause(ReadOnly);
			flush();
		}
	} else {
		// Open output device.  Don't hang on open().
		dev = new AudioDevice(devname, WriteOnly);
		if (dev == NULL)
			return (AUDIO_UNIXERROR);
		dev->Reference();
		dev->SetBlocking(FALSE);
		err = dev->Open();
		if (err) {
			dev->Dereference();
			dev = NULL;
			aptr->Dereference();
			aptr = NULL;
			return (err);
		}
		dev->SetSignal(TRUE);

	}

	// Set state information
	// outpos is the device output 'position' which is relative to
	// the start of the data actually played.
	outpos = 0.;
	dev->SetWritePosition(outpos, Absolute);

	// XXX - reset sample count (should be an AudioDevice method)
	info->play.samples = 0;
	dev->SetState(info);

	leftpos = lpos;
	rightpos = rpos;
	velocity = speed;
	if (startpos != AUDIO_UNKNOWN_TIME) {
		if (velocity > 0.) {
			lpos = startpos;
		} else {
			rpos = startpos;
		}

		inpos = startpos;
		svstartpos = inpos;	// saved start position
	} else {
		svstartpos = inpos = curpos;
	}

	// If not normal speed, set up to scale and/or reverse
	// XXX - this should be implemented as a libaudio filter
	if (velocity != 1.) {
		// Allocate a half-second processing buffer
		// XXX - assumes uniform input data type
		if (inbuf == NULL) {
			inbuf = new AudioBuffer(.5);
			inbuf->SetHeader(aptr->GetHeader());
			inbuf->Reference();
		}
	}

	which = PLAY;
	eofwritten = FALSE;
	eofseen = FALSE;

#ifdef notdef
	// open control device to ensure that SIGPOLL is generated
	// XXX - the problem here is that closing the device
	//       cancels all SIGPOLLS for other audioctl open fds
	ctldev = open("/dev/audioctl", O_RDWR, 0);
	ioctl(ctldev, I_SETSIG, S_MSG);
#endif

	return (AUDIO_SUCCESS);
}

// Initialize for asynchronous record into a given Audio object
AudioError PlayRecord::
record_init(
	char*		devname,		// device name
	Audio*		obj,			// audio list
	Double		frompos,		// output start position
	Double		topos)			// end position
{
	AudioError	err;

	if (which != INACTIVE)
		return (AUDIO_ERR_NOEFFECT);

	// Get current audio list
	obj->Reference();
	aptr = obj;

	// Open input device.  Don't hang on open().
	dev = new AudioDevice(devname, ReadOnly);
	if (dev == NULL)
		return (AUDIO_UNIXERROR);
	dev->Reference();
	dev->SetBlocking(FALSE);
	err = dev->Open();
	if (err) {
		dev->Dereference();
		dev = NULL;
		aptr->Dereference();
		aptr = NULL;
		return (err);
	}
	dev->SetSignal(TRUE);

	// Set state information
	leftpos = frompos;
	rightpos = topos;
	svstartpos = frompos;	// saved start position
	inpos = 0.;
	outpos = frompos;
	velocity = 1.;
	which = RECORD;
	eofwritten = FALSE;
	eofseen = FALSE;

#ifdef notdef
	// open control device to ensure that SIGPOLL is generated
	// XXX - the problem here is that closing the device
	//       cancels all SIGPOLLS for other audioctl open fds
	ctldev = open("/dev/audioctl", O_RDWR, 0);
	ioctl(ctldev, I_SETSIG, S_MSG);
#endif

	return (AUDIO_SUCCESS);
}


// Flush play/record queues
AudioError PlayRecord::
flush()
{
	AudioError	err;

	switch (which) {
	case PLAY:
		// Flush and reset output position
		err = dev->Flush(WriteOnly);
		outpos = dev->WritePosition();
		break;
	case RECORD:
		// XXX - Should reset sample counter
		err = dev->Flush(ReadOnly);
		break;
	default:
		return (AUDIO_ERR_NOEFFECT);
	}

	// Throw away processing buffer, if any
	if (outbuf != NULL) {
		outbuf->Dereference();
		outbuf = NULL;
	}
	return (err);
}

// Return TRUE if i/o has drained
Boolean PlayRecord::
eof()
{
	switch (which) {
	case PLAY:
	case RECORD:
		return (eofseen);
	}
	return (TRUE);
}

// Stop asynchronous play/record
AudioError PlayRecord::
stop()
{
	AudioError	err;

	switch (which) {
	case PLAY:
		endpos = play_position();
		err = AUDIO_SUCCESS;
		break;
	case RECORD:
		// Pause recording and drain input to file
		err = dev->Pause(ReadOnly);
		if (!err)
			err = async();
		endpos = outpos;
		break;
	default:
		return (AUDIO_ERR_NOEFFECT);
	}
	// Close and dereference audio file
	aptr->Dereference();
	aptr = NULL;

	// Close and dereference audio device
	dev->Close();
	dev->Dereference();
	dev = NULL;
	which = INACTIVE;

#ifdef notdef
	// close control device
	// XXX - the problem here is that closing the device
	//       cancels all SIGPOLLS for other audioctl open fds
	close(ctldev);	// XXX
#endif

	// XXX - free any residual processing buffers
	if (inbuf != NULL) {
		inbuf->Dereference();
		inbuf = NULL;
	}
	if (outbuf != NULL) {
		outbuf->Dereference();
		outbuf = NULL;
	}
	return (err);
}

// Asynchronous entry for play/record
AudioError PlayRecord::
async()
{
	Double		startpos;
	Double		limit;
	Double		resid;
	AudioInfo	info, info2;
	AudioError	err;
#ifdef USETSM
	TSM_STATE	*state_ptr;
	AudioHdr	hdr;
#endif

	// Detect output eof if playing
	if (which == PLAY) {
		// Get device state, clearing the eof flag
		err = dev->GetState(info2);
		if (err)
			return (err);
		if (info2->play.eof > 0) {
			// Reset eof flag - generates a SIGPOLL

			info->play.eof = 0;
			err = dev->SetState(info);
			if (err)
				return (err);

			if (eofwritten && !info->play.active) {
				// if there was an eof and there's no more data
				eofseen = TRUE;
			}
		}
	}

	// XXX - loop for now, since Copy paradigm is not worked out yet

#ifdef USETSM
	if (velocity != 1.) {
		hdr = inbuf->GetHeader();
		state_ptr = tsm_create_state(hdr.sample_rate);
	}
#endif

	startpos = inpos;
	do {
		// Calculate amount remaining to copy
		if (velocity > 0.) {
			if (Undefined(rightpos))
				limit = rightpos;
			else
				limit = rightpos - inpos;
		} else {
			// Playing backward
			limit = inpos - leftpos;
		}

		switch (which) {
		case PLAY:
			if ((outbuf == NULL) && (limit == 0.)) {
				err = AUDIO_EOF;
			} else if (velocity == 1.) {
				// Copy data to device
				err = AudioAsyncCopy(aptr, dev,
				    startpos, outpos, limit);

				// Update pointers
				if (err == AUDIO_NOERROR) {
					limit = 0.;	// read > written
					err = AUDIO_SUCCESS;
				}
				inpos = startpos;
				if (inpos >= rightpos)
					inpos = rightpos;

			} else if (outbuf == NULL) {
				// Non-standard velocity...
				// Process more input data
				// XXX - this processing should be in the API
				inbuf->SetLength(0.);
				if (velocity < 0.) {
					// If reverse, set ptrs accordingly
					startpos -=
					    min(limit, inbuf->GetSize());
				}

				// Read a segment of data and update ptrs
				err = AudioCopy(aptr, inbuf,
				    startpos, resid = 0., limit);
				if (velocity < 0.) {
					startpos -= limit;
					if (startpos <= leftpos)
						startpos = leftpos;
				} else {
					if (startpos >= rightpos)
						startpos = rightpos;
				}
				inpos = startpos;

				// If playing backward, reverse the data
				if (velocity < 0.) {
				}

				if (fabs(velocity == 1.)) {
					// no timescale...we're ready to output
					outbuf = inbuf;
					outbuf->Reference();
					outbuf_offset = 0.;
				} else {
#ifndef USETSM
					// XXX - temporary hack for speed>1
					outbuf = inbuf;
					outbuf->SetLength(inbuf->GetLength() /
					    fabs(velocity));
					outbuf->Reference();
#else
					AudioTypePcm	conv;
					AudioHdr	newhdr;

					// set hdr for converting
					newhdr = inbuf->GetHeader();
					newhdr.encoding = LINEAR;
					newhdr.bytes_per_unit = 2;

					// XXX inbuf *will* be replaced
					// since ULAW->LINEAR grows
					// by 2x. what side effect will
					// this have? also, new inbuf
					// is *not* referenced!
					err = conv.Convert(inbuf, newhdr);
					if (err != AUDIO_SUCCESS) {
						return (err);
					}

					outbuf = new AudioBuffer();
					// outbuf is same type as inbuf (PCM)
					outbuf->SetHeader(inbuf->GetHeader());
					// calculate & set size
					outbuf->SetSize(
					  outbuf->GetHeader().Samples_to_Time(
					    tsm_outbuf_leng(
					        inbuf->GetByteCount() / 2, 
						1. / fabs(velocity),
						state_ptr)));
					outbuf->SetLength(outbuf->GetSize());
					outbuf->Reference();

					// XXX - is return val useful? looks
					// like # bytes leftover. should
					// do outbuf->SetLength() to 
					// correspond to this number
					tsm((short *) (inbuf->GetAddress()),
					    inbuf->GetByteCount() / 2,
					    1. / fabs(velocity), state_ptr,
					    (short *) (outbuf->GetAddress()));

					// new cvt back to ULAW
					newhdr.encoding = ULAW;
					newhdr.bytes_per_unit = 1;
					err = conv.Convert(outbuf, newhdr);
					if (err != AUDIO_SUCCESS) {
						return (err);
					}
#endif
					outbuf_offset = 0.;
				}
			}

			// If there is any residual data in the
			// processing buffer, write it out now
			if (outbuf != NULL) {
				err = AudioAsyncCopy(outbuf, dev,
				    outbuf_offset, outpos,
				    resid = AUDIO_UNKNOWN_TIME);
				if (err == AUDIO_NOERROR) {
					limit = 0.;	// more data in buffer
					err = AUDIO_SUCCESS;
					break;
				}
				// Free output buffer
				outbuf->Dereference();
				outbuf = NULL;
				if ((err == AUDIO_EOF) && (limit != 0.))
					err = AUDIO_SUCCESS;
			}

			// Write an EOF record, if needed
			if ((err == AUDIO_EOF) && !eofwritten) {
				eofseen = FALSE;
				eofwritten = TRUE;	// Assume success
				err = dev->WriteEof();
				eofwritten = !err;
				// If no EOF written, try later
				if (err == AUDIO_ERR_NOEFFECT)
					err = AUDIO_EOF;
			}
			break;
		case RECORD:
			if (limit == 0.) {
				err = AUDIO_EOF;
			} else {
				// Copy data from device
				err = AudioAsyncCopy(dev, aptr,
				    startpos, outpos, limit);

				// Update pointers
				inpos += limit;
				if (inpos < startpos)
					limit = 0.;	// read > written
				inpos = startpos;
				if (inpos >= rightpos)
					inpos = rightpos;
			}
			break;
		default:
			err = AUDIO_ERR_NOEFFECT;
			break;
		}
	} while ((err == AUDIO_SUCCESS) && (limit != 0.));
	return (err);
}

// Return the current play position.  This corresponds to the
// actual output position, not queue time.
Double PlayRecord::
play_position()
{
	Double		pos;
	AudioInfo	info;
	AudioError	err;

	// If inactive, return the final position
	if (which == INACTIVE)
		return (endpos);

	// Get device state
	err = dev->GetState(info);
	if (err) {
		return (AUDIO_UNKNOWN_TIME);
	}

	pos = svstartpos + (velocity *
		    dev->GetHeader().Bytes_to_Time(info->play.samples));

	if (pos < 0.)
		pos = 0.;
	return pos;
}


// Return the current record position.  This corresponds to the
// actual input position, not queue time.
Double PlayRecord::
record_position()
{
	Double		pos;
	AudioInfo	info;
	AudioError	err;

	// If inactive, return the final position
	if (which == INACTIVE)
		return (endpos);

	// Get device state
	err = dev->GetState(info);
	if (!err) {
		pos = svstartpos + (velocity *
		    dev->GetHeader().Bytes_to_Time(info->record.samples));
	}
	if (err)
		return (AUDIO_UNKNOWN_TIME);
	return (pos);
}

// Return the current position of the next write in the record output
// buffer
Double PlayRecord::
record_bufposition()
{
	Double		pos;
	AudioError	err;

	return (outpos);
}

