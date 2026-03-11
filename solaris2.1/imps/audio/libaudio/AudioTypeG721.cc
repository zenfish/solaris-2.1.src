/* Copyright (c) 1992 by Sun Microsystems, Inc. */
#ident	"@(#)AudioTypeG721.cc	1.4	92/07/21 SMI"

#include <stdlib.h>
#include <memory.h>
#include <math.h>

#include "AudioTypeG721.h"

// This is the first stab at a conversion class for G721. It's used
// in audioconvert and seems to work well. The one problem that's known
// to exist is the potential for loosing the *last* byte of a file
// if there are an odd number of bytes. See the XXX - comment in
// the Convert method. 

// class AudioTypeG721 methods

// Constructor
AudioTypeG721::
AudioTypeG721()
{
	// Set up fixed header values; the rest are negotiable

	hdr.Clear();
	g721_init_state(&g721_state);

}

// Destructor
AudioTypeG721::
~AudioTypeG721()
{
}

// Test conversion possibilities.
// Return TRUE if conversion to/from the specified type is possible.
Boolean AudioTypeG721::
CanConvert(
	AudioHdr	h) const		// target header
{
	switch (h.encoding) {
	case LINEAR:
	case FLOAT:
	case ALAW:
		return (FALSE);
	case ULAW:
		switch (h.bytes_per_unit) {
		case 1:
			break;
		default:
			return (FALSE);
		}
		break;
	case G721:
		break;
	default:
		return (FALSE);
	}
	return (TRUE);
}

// Convert buffer to the specified type
// May replace the buffer with a new one, if necessary
AudioError AudioTypeG721::
Convert(
	AudioBuffer*&	inbuf,			// data buffer to process
	AudioHdr	outhdr)			// target header
{
	AudioBuffer*	outbuf;
	AudioHdr	inhdr;
	Audio_hdr	hdr;	// C struct for g721 convert code
	Double		length;
	size_t		nbytes;
	int		cnt;
	unsigned char*	inptr;
	unsigned char*	outptr;
	AudioError	err;

	inhdr = inbuf->GetHeader();
	length = inbuf->GetLength();

	if (Undefined(length)) {
		return (AUDIO_ERR_BADARG);
	}

	// Make sure we're not being asked to do the impossible
	// XXX - how do we deal with multi-channel data??
	// XXX - need a better error code
	if ((err = inhdr.Validate()) || (err = outhdr.Validate())) {
		return (err);
	}

	if ((inhdr.sample_rate != outhdr.sample_rate) ||
	 /* (inhdr.samples_per_unit != outhdr.samples_per_unit) || */
         /* (inhdr.samples_per_unit != 1) || */
	    (inhdr.channels != outhdr.channels) ||
	    (inhdr.channels != 1))
		return (AUDIO_ERR_HDRINVAL);

	// if conversion is a no-op, just return success
	if (inhdr.encoding == outhdr.encoding) {
		return(AUDIO_SUCCESS);
	}

	// Allocate a new buffer
	outbuf = new AudioBuffer(length, "(G721 conversion buffer)");
	if (outbuf == 0)
		return (AUDIO_UNIXERROR);
	if (err = outbuf->SetHeader(outhdr)) {
		delete outbuf;
		return (err);
	}

	// Convert from the input type to the output type
	inptr = (unsigned char*) inbuf->GetAddress();
	outptr = (unsigned char*) outbuf->GetAddress();
	nbytes = (size_t) inhdr.Time_to_Bytes(length);

	// XXX - NOTE: the last call to encode/decode may leave a dangling
	// byte if there's an odd number. we should check for that case
	// and make sure the dangler is dealt with properly. there's no
	// way in this part of the code to know when the last call will
	// happen unless you insure that this is always called with even
	// numbered buf size's except for the last call....

	switch (inhdr.encoding) {
	case ULAW:
		switch (outhdr.encoding) {
		case G721:
			hdr = (Audio_hdr)inhdr;
			err = g721_encode((void*)inptr, nbytes, &hdr, outptr,
					  &cnt, &g721_state);
			break;
		case ULAW:	// shouldn't happen
			memcpy(outptr, inptr, nbytes);
			break;
		default:
			err = AUDIO_ERR_HDRINVAL; break;
		}
		break;
	case G721:
		switch (outhdr.encoding) {
		case G721:	// shouldn't happen
			memcpy(outptr, inptr, nbytes);
			break;
		case ULAW:
			hdr = (Audio_hdr)outhdr;
			err = g721_decode(inptr, nbytes, &hdr,
					  (void*)outptr, &cnt, &g721_state);
			break;
		default:
			err = AUDIO_ERR_HDRINVAL; break;
		}
		break;
	default:
		err = AUDIO_ERR_HDRINVAL; break;
	}
	if (err) {
		if (outbuf != inbuf)
			delete outbuf;
		return (err);
	}


	// This will delete the buffer
	inbuf->Reference();
	inbuf->Dereference();

	// Set the valid data length
	outbuf->SetLength(length);
	inbuf = outbuf;

#ifdef notdef
	// store back to inbuf if it's big enough to hold it all
	if (inbuf->GetHeader.Time_to_Bytes(length) >
	    outbuf->GetHeader.Time_to_Bytes(length)) {
		memcpy((unsigned char*)inbuf->GetAddress(),
		       (unsigned char*)outbuf->GetAddress(),
		       outbuf->GetHeader.Time_to_Bytes(length));
		inbuf->SetHeader(outhdr);
		delete(outbuf);
	} else {
		// This will delete the buffer
		inbuf->Reference();
		inbuf->Dereference();

		// Set the valid data length
		outbuf->SetLength(length);
		inbuf = outbuf;
	}
#endif

	return (AUDIO_SUCCESS);
}

// XXX - this should really do something
AudioError AudioTypeG721::
Flush(AudioBuffer*& buf)
{
	return(AUDIO_SUCCESS);
}
