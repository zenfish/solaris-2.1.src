/* Copyright (c) 1992 by Sun Microsystems, Inc. */
#ident	"@(#)AudioTypeSampleRate.cc	1.1	92/06/05 SMI"

#include <stdlib.h>
#include <memory.h>
#include <math.h>

#include "AudioTypeSampleRate.h"

// This is the first stab at a conversion class for Sample Rate conversions

// class AudioTypeSampleRate methods

// Constructor
AudioTypeSampleRate::
AudioTypeSampleRate(int inrate, int outrate) : 
	resampler(inrate, outrate), input_rate(inrate), output_rate(outrate)
{
}

// Destructor
AudioTypeSampleRate::
~AudioTypeSampleRate()
{
}

// Test conversion possibilities.
// Return TRUE if conversion to/from the specified type is possible.
Boolean AudioTypeSampleRate::
CanConvert(
	AudioHdr	h) const		// target header
{
	if (   (h.encoding != LINEAR)
	    || (h.sample_rate != output_rate)
	    || (h.bytes_per_unit != 2)
	    || (h.channels !=1)) {
		return(FALSE);
	}

	return (TRUE);
}

// Convert buffer to the specified type
// May replace the buffer with a new one, if necessary
AudioError AudioTypeSampleRate::
Convert(
	AudioBuffer*&	inbuf,			// data buffer to process
	AudioHdr	outhdr)			// target header
{
	AudioBuffer*	outbuf;
	AudioHdr	inhdr;
	Double		length;
	size_t		nsamps;
	AudioError	err;

	inhdr = inbuf->GetHeader();
	length = inbuf->GetLength();

	if (Undefined(length)) {
		return (AUDIO_ERR_BADARG);
	}

	// Make sure we're not being asked to do the impossible
	// XXX - need a better error code
	if ((err = inhdr.Validate()) || (err = outhdr.Validate())) {
		return (err);
	}

	// if conversion is a no-op, just return success
	if (inhdr.sample_rate == outhdr.sample_rate) {
		return(AUDIO_SUCCESS);
	}

	// Allocate a new buffer
	outbuf = new AudioBuffer(length, "(SampleRate conversion buffer)");
	if (outbuf == 0)
		return (AUDIO_UNIXERROR);
	if (err = outbuf->SetHeader(outhdr)) {
		delete outbuf;
		return (err);
	}

	// here's where the guts go ...
	nsamps = resampler.filter((short*)inbuf->GetAddress(),
		   (int)inbuf->GetHeader().Time_to_Samples(inbuf->GetLength()),
		   (short*)outbuf->GetAddress());

	// set output size apropriately
	outbuf->SetLength(outbuf->GetHeader().Samples_to_Time(nsamps));

	// error
	if (nsamps == 0) {
		if (outbuf != inbuf)
			delete outbuf;
		return (AUDIO_ERR_BADARG); // is this apropriate?
	}

	// This will delete the buffer
	inbuf->Reference();
	inbuf->Dereference();

	inbuf = outbuf;

	return (AUDIO_SUCCESS);
}

AudioError AudioTypeSampleRate::
Flush(AudioBuffer*& buf)
{
	int nsamp = 0;

	// XXX - for now, only bother if a buf is passed (don't
	// cons one up since we don't know how big to make it).
	// just hope that the passed in buf is big enough!
	if (buf) {
		nsamp = resampler.getFlushSize();
		if (nsamp > 0) {
			buf->SetLength(
			       buf->GetHeader().Samples_to_Time(nsamp));
			// this does a flush
			nsamp = resampler.filter(NULL, 0, 
						 (short*)buf->GetAddress());
		}
	}

	return (AUDIO_SUCCESS);
}

#ifdef notdef
void AudioTypeSampleRate::
ReInit(AudioHdr inhdr, AudioHdr outhdr);
{
	if (resampler) {
		delete (resampler);
	}

	resampler = new ResampleFilter(inhdr.sample_rate, outhdr.sample_rate);
}
#endif
