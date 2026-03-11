/* Copyright (c) 1992 by Sun Microsystems, Inc. */
#ident	"@(#)AudioTypeChannel.cc	1.3	92/07/21 SMI"

#include <stdlib.h>
#include <memory.h>
#include <math.h>

#include "AudioTypeChannel.h"

// This is the first stab at a conversion class for channel conversions
// (stereo -> mono, etc.).

// class AudioTypeChannel methods

// Constructor
AudioTypeChannel::
AudioTypeChannel()
{
}

// Destructor
AudioTypeChannel::
~AudioTypeChannel()
{
}

// Test conversion possibilities.
// Return TRUE if conversion to/from the specified type is possible.
Boolean AudioTypeChannel::
CanConvert(
	AudioHdr	h) const		// target header
{
	switch (h.encoding) {
	case FLOAT:
	case ULAW:
	case ALAW:
	case G721:
		return (FALSE);
	}
	return (TRUE);
}

// Convert buffer to the specified type
// May replace the buffer with a new one, if necessary
AudioError AudioTypeChannel::
Convert(
	AudioBuffer*&	inbuf,			// data buffer to process
	AudioHdr	outhdr)			// target header
{
	AudioBuffer*	outbuf;
	AudioHdr	inhdr;
	AudioHdr	newhdr;
	Double		length;
	size_t		nsamps;
	register int	i;
	char*		cin, *cout;
	short*		sin, *sout;
	AudioError	err;
	long		smix;

	inhdr = inbuf->GetHeader();
	length = inbuf->GetLength();

	if (Undefined(length)) {
		return (AUDIO_ERR_BADARG);
	}

	// Make sure we're not being asked to do the impossible
	// XXX - need a better error code
	if ((err = inhdr.Validate())) {
		return (err);
	}

	// XXX - just look at the channels part of the outhdr and nothing
	// else.
#ifdef notdef
	if ((inhdr.sample_rate != outhdr.sample_rate) ||
	    (inhdr.samples_per_unit != outhdr.samples_per_unit) ||
	    (inhdr.encoding != outhdr.encoding) || 
	    (inhdr.bytes_per_unit != outhdr.bytes_per_unit))
		return (AUDIO_ERR_HDRINVAL);
#endif

	// if conversion is a no-op, just return success
	if (inhdr.channels == outhdr.channels) {
		return(AUDIO_SUCCESS);
	}

	// setup header for output buffer
	newhdr = inhdr;
	newhdr.channels = outhdr.channels;

	// Allocate a new buffer
	outbuf = new AudioBuffer(length, "(Channel conversion buffer)");
	if (outbuf == 0)
		return (AUDIO_UNIXERROR);
	if (err = outbuf->SetHeader(newhdr)) {
		delete outbuf;
		return (err);
	}

#ifdef notdef
	// Convert from the input type to the output type
	inptr = (unsigned char*) inbuf->GetAddress();
	outptr = (unsigned char*) outbuf->GetAddress();
	nbytes = (size_t) inhdr.Time_to_Bytes(length);
#endif
	nsamps = (size_t) inhdr.Time_to_Samples(length);

	// XXX - NOTE: the last call to encode/decode may leave a dangling
	// byte if there's an odd number. we should check for that case
	// and make sure the dangler is dealt with properly. there's no
	// way in this part of the code to know when the last call will
	// happen unless you insure that this is always called with even
	// numbered buf size's except for the last call....
	
	// stereo -> mono conversion
	if ((inhdr.channels == 2) && (newhdr.channels == 1)) {
		switch(inhdr.bytes_per_unit) {
		case 1:
			cin = (char*)inbuf->GetAddress();
			cout = (char*)outbuf->GetAddress();
			
			for(i=0; i < nsamps; i++) {
				smix = *cin++;
				smix += *cin++;
				if (smix < -0x7f) {
					smix = -0x7f;
				} else if (smix > 0x7f) {
					smix = 0x7f;
				}
				*cout++ = (char)smix;
			}
			break;
		case 2:
			sin = (short*)inbuf->GetAddress();
			sout = (short*)outbuf->GetAddress();
			
			for(i=0; i < nsamps; i++) {
				smix = *sin++;
				smix += *sin++;
				if (smix < -0x7fff) {
					smix = -0x7fff;
				} else if (smix > 0x7fff) {
					smix = 0x7fff;
				}
				*sout++ = (short)smix;
			}
			break;
		default:
			err = AUDIO_ERR_HDRINVAL;
		}
	} else if ((inhdr.channels == 1) && (newhdr.channels == 2)) {
		// mono -> stereo
		switch(inhdr.bytes_per_unit) {
		case 1:
			cin = (char*)inbuf->GetAddress();
			cout = (char*)outbuf->GetAddress();
			
			for(i=0; i < nsamps; i++) {
				*cout++ = *cin;
				*cout++ = *cin++;
			}
			break;
		case 2:
			sin = (short*)inbuf->GetAddress();
			sout = (short*)outbuf->GetAddress();
			
			for(i=0; i < nsamps; i++) {
				*sout++ = *sin;
				*sout++ = *sin++;
			}
			break;
		default:
			err = AUDIO_ERR_HDRINVAL;
		}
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


	return (AUDIO_SUCCESS);
}

AudioError AudioTypeChannel::
Flush(AudioBuffer*& buf)
{
	return(AUDIO_SUCCESS);
}
