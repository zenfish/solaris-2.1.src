/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIOHDR_H
#define	_MULTIMEDIA_AUDIOHDR_H

#ident	"@(#)AudioHdr.h	1.9	92/06/09 SMI"

#include "AudioTypes.h"
#include "AudioError.h"

#include "audio_hdr.h"


// Define an in-core audio data header.
//
// This is different than the on-disk file header.
//
//
// The audio header contains the following fields:
//
//	sample_rate		Number of samples per second (per channel).
//
//	samples_per_unit	This field describes the number of samples
//				  represented by each sample unit (which, by
//				  definition, are aligned on byte boundaries).
//				  Audio samples may be stored individually
//				  or, in the case of compressed formats
//				  (e.g., ADPCM), grouped in algorithm-
//				  specific ways.  If the data is bit-packed,
//				  this field tells the number of samples
//				  needed to get to a byte boundary.
//
//	bytes_per_unit		Number of bytes stored for each sample unit
//
//	channels		Number of interleaved sample units.
//				   For any given time quantum, the set
//				   consisting of 'channels' sample units
//				   is called a sample frame.  Seeks in
//				   the data should be aligned to the start
//				   of the nearest sample frame.
//
//	encoding		Data encoding format.
//
//
// The first four values are used to compute the byte offset given a
// particular time, and vice versa.  Specifically:
//
//	seconds = offset / C
//	offset = seconds * C
// where:
//	C = (channels * bytes_per_unit * sample_rate) / samples_per_unit


// Define the possible encoding types.
// XXX - Should the names that overlap the encodings in <sun/audioio.h>
//	have the same values here?
// XXX - How can encoding types be added dynamically?
enum AudioEncoding {
	NONE = 0,	// no encoding type set
	ULAW = 1,	// ISDN u-law
	ALAW = 2,	// ISDN A-law
	LINEAR = 3,	// PCM 2's-complement (0-center)
	FLOAT = 4,	// IEEE float (-1. <-> +1.)
	G721 = 5,	// ISDN G.721 compression
// NOTE: changed FLOAT & G721 to match what's in audio_hdr.h --ijs.
//	FLOAT = 100,	// IEEE float (-1. <-> +1.)
//	G721 = 101,	// ISDN G.721 compression
};


// Define a public data header structure.
// Clients must be able to modify multiple fields inbetween validity checking.
class AudioHdr {
public:
	unsigned int	sample_rate;		// samples per second
	unsigned int	samples_per_unit;	// samples per unit
	unsigned int	bytes_per_unit;		// bytes per sample unit
	unsigned int	channels;		// # of interleaved channels
	AudioEncoding	encoding;		// data encoding format

	AudioHdr():					// Constructor
	    sample_rate(0), samples_per_unit(0), bytes_per_unit(0),
	    channels(0), encoding(NONE) { }

	virtual void Clear();				// Init header

	// XXX - should this return an explicit error code?
	virtual AudioError Validate() const;		// Check hdr validity

	// Conversion between time (in seconds) and byte offsets
	virtual Double Bytes_to_Time(off_t cnt) const;
	virtual off_t Time_to_Bytes(Double sec) const;

	// Conversion between time (in seconds) and sample frames
	virtual Double Samples_to_Time(unsigned long cnt) const;
	virtual unsigned long Time_to_Samples(Double sec) const;

	// Return the number of bytes in a sample frame for the audio encoding.
	virtual unsigned int FrameLength() const;

	/* XXX - tmp workaround for BugID: 1077088 */
        AudioHdr& operator=( const AudioHdr& from)
	{
		sample_rate = from.sample_rate;
        	samples_per_unit = from.samples_per_unit;
        	bytes_per_unit = from.bytes_per_unit;
        	channels = from.channels;
        	encoding = from.encoding;

		return (*this);
	};

	// for casting to C Audio_hdr struct
	operator Audio_hdr()
	{
		Audio_hdr hdr;

		hdr.sample_rate = sample_rate;
        	hdr.samples_per_unit = samples_per_unit;
        	hdr.bytes_per_unit = bytes_per_unit;
        	hdr.channels = channels;
        	hdr.encoding = encoding;

		return (hdr);
	};
};

#endif /* !_MULTIMEDIA_AUDIOHDR_H */
