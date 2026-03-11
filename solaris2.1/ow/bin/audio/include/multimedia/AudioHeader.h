/*	@(#)AudioHeader.h 1.3 90/08/27 SMI	*/
/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _multimedia_AudioHeader_h
#define _multimedia_AudioHeader_h

// Not all of these .h files should be here. 
// #include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stream.h>

#include "libaudio.h"
#include "audio_device.h"
#include "audio_hdr.h"


#define OK 	0
#define ERR	-1

// Predefine all the classes here.  Eliminates confusion about 
// pointers to classes that are not yet defined by nested includes.
class AudioBuffer;
class AudioDev;
class AudioExtent;
class AudioFile;
class AudioHeader;
class AudioList;
class AudioPipe;
class AudioStream;
class AudioUnixFile;


class AudioHeader {

protected: 
    Audio_hdr	hdr;

public:
    Audio_hdr	*GetHeader() 		{ return(&hdr); }
    void	SetHeader(Audio_hdr *h) { hdr = *h; }
    unsigned	GetSampleRate() 	{ return(hdr.sample_rate); }
    void 	SetSampleRate(unsigned i) { hdr.sample_rate = i; }
    unsigned 	GetSamplesPerUnit() 	{ return(hdr.samples_per_unit); }
    void 	SetSamplesPerUnit(unsigned i) { hdr.samples_per_unit = i; }
    unsigned 	GetBytesPerUnit() 	{ return(hdr.bytes_per_unit); }
    void 	SetBytesPerUnit(unsigned i) { hdr.bytes_per_unit = i; }
    unsigned 	GetChannels() 		{ return(hdr.channels); }
    void 	SetChannels(unsigned i) { hdr.channels = i; }
    unsigned 	GetEncoding() 		{ return(hdr.encoding); }
    void 	SetEncoding(unsigned i) { hdr.encoding = i; }
    unsigned 	GetDataSize() 		{ return(hdr.data_size); }
    void 	SetDataSize(unsigned i) { hdr.data_size = i; }
};

#endif /*!_multimedia_AudioHeader_h*/
