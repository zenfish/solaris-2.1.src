/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ident	"@(#)convert.cc	1.11	92/07/22 SMI"

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/param.h>

#include <multimedia/Audio.h>
#include <multimedia/AudioFile.h>

#include <multimedia/AudioPipe.h>
#include <multimedia/AudioRawPipe.h>
#include <multimedia/AudioLib.h>
#include <multimedia/AudioTypePcm.h>
#include <multimedia/AudioTypeG721.h>
#include <multimedia/AudioTypeChannel.h>
#include <multimedia/AudioTypeSampleRate.h>

#include "convert.h"

AudioError add_ulaw_to_pcm(struct conv_list*& list, Audio* ifp);
AudioError add_pcm_to_ulaw(struct conv_list*& list, Audio* ifp);
AudioError add_ulaw_to_g721(struct conv_list*& list, Audio* ifp);
AudioError add_g721_to_ulaw(struct conv_list*& list, Audio* ifp);
AudioError add_alaw_to_pcm(struct conv_list*& list, Audio* ifp);
AudioError add_pcm_to_alaw(struct conv_list*& list, Audio* ifp);
AudioError add_ulaw_to_alaw(struct conv_list*& list, Audio* ifp);
AudioError add_alaw_to_ulaw(struct conv_list*& list, Audio* ifp);


AudioError add_channel_convert(struct conv_list*& list, Audio* ifp, 
			       Audio* ofp);
AudioError add_rate_convert(struct conv_list*& list, Audio* ifp, Audio* ofp);
AudioError add_chan_rate_conv(struct conv_list*& list, Audio* ifp, Audio* ofp);

AudioError build_conversion_list(struct conv_list*&, AudioStream* ifp, 
				 AudioStream* ofp);
void append_conv_list(struct conv_list*& list, AudioTypeConvert* conv, 
		 AudioHdr hdr, char *desc);
void free_conv_list(struct conv_list* list);
struct conv_list* get_last_conv(struct conv_list*);

// check if this is a valid conversion. return -1 if not, 0 if OK.
int
verify_conversion(AudioHdr ihdr, AudioHdr ohdr)
{
	if (ohdr.encoding == G721 && (ohdr.channels > 1)) {
		Err(T("can't convert multi-channel data to G721\n"));
		return(-1);
	}


	if ((ihdr.encoding != ULAW) &&
	    (ihdr.encoding != ALAW) &&
	    (ihdr.encoding != LINEAR) &&
	    (ihdr.encoding != G721) &&
	    (ohdr.encoding != ULAW) &&
	    (ohdr.encoding != ALAW) &&
	    (ohdr.encoding != LINEAR) &&
	    (ohdr.encoding != G721)) {
		Err(T("can't convert from %s to %s\n"),
		      encoding_to_string(ihdr.encoding),
		      encoding_to_string(ohdr.encoding));
		return(-1);
	}

	return(0);
}

// check if this conversion is a no-op
int
noop_conversion(AudioHdr ihdr,
		AudioHdr ohdr,
		format_type i_fmt,
		format_type o_fmt,
		off_t i_offset,
		off_t o_offset)
{
	if (   (ihdr.sample_rate == ohdr.sample_rate)
	    && (ihdr.encoding == ohdr.encoding)
	    && (ihdr.channels == ohdr.channels)
	    && (ihdr.samples_per_unit == ohdr.samples_per_unit)
	    && (ihdr.bytes_per_unit == ohdr.bytes_per_unit)
	    && (i_fmt == o_fmt)
	    && (i_offset == o_offset)) {
		return(1);
	} else {
		return(0);
	}
}

#define RATE_CONV(ifp, ofp) (ifp->GetHeader().sample_rate \
				!= ofp->GetHeader().sample_rate)
#define CHAN_CONV(ifp, ofp) (ifp->GetHeader().channels \
				!= ofp->GetHeader().channels)
#define MONO_CONV(ifp, ofp) ((ifp->GetHeader().channels == 2) \
				&& (ofp->GetHeader().channels == 1))

#define STEREO_CONV(ifp, ofp) ((ifp->GetHeader().channels == 1) \
				&& (ofp->GetHeader().channels == 2))
#define IS_MONO(ap) (ap->GetHeader().channels == 1)

#define IS_STEREO(ap) (ap->GetHeader().channels == 2)

#define ADD_CONV(f) if (err == AUDIO_SUCCESS) err = f

AudioError
build_conversion_list(struct conv_list*& list, AudioStream* ifp, 
		      AudioStream* ofp)
{
	AudioError	err = AUDIO_SUCCESS;	// for error msgs

	switch(ifp->GetHeader().encoding) {
	case ULAW:
		// check each potential output encoding
		switch (ofp->GetHeader().encoding) {
		case LINEAR:
			ADD_CONV(add_ulaw_to_pcm(list, ifp));
			// check for and do rate/chan convert
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			break;
		case G721:
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then back to ulaw
				ADD_CONV(add_ulaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_ulaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			}
			ADD_CONV(add_ulaw_to_g721(list, ifp));
			break;
		case ULAW:
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then back to ulaw
				ADD_CONV(add_ulaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_ulaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			}
			break;
		case ALAW:
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then back to ulaw
				ADD_CONV(add_ulaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_alaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_ulaw_to_alaw(list, ifp));
			} else {
				ADD_CONV(add_ulaw_to_alaw(list, ifp));
			}
			break;
		}
		break;
	case ALAW:
		// check each potential output encoding
		switch (ofp->GetHeader().encoding) {
		case LINEAR:
			ADD_CONV(add_alaw_to_pcm(list, ifp));
			// check for and do rate/chan convert
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			break;
		case G721:
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then back to alaw
				ADD_CONV(add_alaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_ulaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_alaw_to_ulaw(list, ifp));
			} else {
				ADD_CONV(add_alaw_to_ulaw(list, ifp));
			}
			ADD_CONV(add_ulaw_to_g721(list, ifp));
			break;
		case ULAW:
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then to ulaw
				ADD_CONV(add_alaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_ulaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_alaw_to_ulaw(list, ifp));
			} else {
				ADD_CONV(add_alaw_to_ulaw(list, ifp));
			}
			break;
		case ALAW:
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then to alaw
				ADD_CONV(add_alaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_alaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			}
			break;
		}
		break;
	case LINEAR:
		switch (ofp->GetHeader().encoding) {
		case ULAW:
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			ADD_CONV(add_pcm_to_ulaw(list, ifp));
			break;
		case ALAW:
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			ADD_CONV(add_pcm_to_alaw(list, ifp));
			break;
		case G721:
			// XXX - this is dumb since the g721 code will 
			// convert back to PCM
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			ADD_CONV(add_pcm_to_ulaw(list, ifp));
			ADD_CONV(add_ulaw_to_g721(list, ifp));
			break;
		case LINEAR:
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			break;
		}
		break;
	case G721:
		switch (ofp->GetHeader().encoding) {
		case LINEAR:
			ADD_CONV(add_g721_to_ulaw(list, ifp));
			ADD_CONV(add_ulaw_to_pcm(list, ifp));
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			break;
		case ALAW:
			ADD_CONV(add_g721_to_ulaw(list, ifp));
			ADD_CONV(add_ulaw_to_pcm(list, ifp));
			ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			ADD_CONV(add_pcm_to_alaw(list, ifp));
			break;
		case ULAW:
			ADD_CONV(add_g721_to_ulaw(list, ifp));
			if (RATE_CONV(ifp, ofp)) {
				// if doing rate conversion, must go to
				// PCM first - then back to ulaw
				ADD_CONV(add_ulaw_to_pcm(list, ifp));
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
				ADD_CONV(add_pcm_to_ulaw(list, ifp));
			} else if (CHAN_CONV(ifp, ofp)) {
				ADD_CONV(add_chan_rate_conv(list, ifp, ofp));
			}
			break;
		}
		break;
	default:
		break;
	}

	return (err);
}

// this code checks for rate and channel conversions.
// rate conversions can only happen on mono data.
// if the data is mono or is being converted to mono,
// do the mono convert first, then the rate convert.
// likewise, if the data is mono and being converted
// to stereo, do the rate conversion, then
// the stereo conversion.

AudioError
add_chan_rate_conv(struct conv_list*& list, Audio* ifp, Audio* ofp)
{
	AudioError err = AUDIO_SUCCESS;

	if (RATE_CONV(ifp, ofp)) {
		if (IS_MONO(ifp)) {
			ADD_CONV(add_rate_convert(list, ifp, ofp));
		} else if (MONO_CONV(ifp, ofp)) {
			ADD_CONV(add_channel_convert(list, ifp, ofp));
			ADD_CONV(add_rate_convert(list, ifp, ofp));
		} else {
			Err(T(
		"%s - rate conversion not supported on multi-channel data\n"),
			    ifp->GetName());
			return(AUDIO_ERR_HDRINVAL);
		}
		if (STEREO_CONV(ifp, ofp)) {
			ADD_CONV(add_channel_convert(list, ifp, ofp));
		}
	} else {
		if (CHAN_CONV(ifp, ofp)) {
			ADD_CONV(add_channel_convert(list, ifp, ofp));
		}
	}

	return(err);
}


do_convert(AudioStream* ifp, AudioStream* ofp)
{
	struct conv_list* list = NULL, *lp = NULL;
	AudioBuffer* 	obuf;
	AudioError	err;
	AudioHdr	hdr;
	Double		pos = 0.0;
	size_t		len = (size_t)ifp->GetHeader().Time_to_Bytes(CVTLEN);
	
	// create conversion list
	if ((err = build_conversion_list(list, ifp, ofp)) != AUDIO_SUCCESS) {
		free_conv_list(list);
		Err(T("Error building conversion list for %s (%s)\n"),
		    ifp->GetName(), err.msg());
		return (-1);
	}
	
	// XXX - check conversions by running CanConvert() method?
	
	// create output buf 
	if (!(obuf = new AudioBuffer(CVTLEN, T("Audio Convert Buffer")))) {
		Err(T("Can't create conversion buffer\n"));
		exit(1);
	}
	
	
	while(1) {
		// reset length
		len = (size_t)ifp->GetHeader().Time_to_Bytes(CVTLEN);
		if ((err = obuf->SetHeader(ifp->GetHeader())) 
		    != AUDIO_SUCCESS) {
			Err(T("Can't set buffer header: %s\n"), err.msg());
			return (-1);
		}
		obuf->SetSize(CVTLEN);
		
		// read a chunk
		if (ifp->ReadData(obuf->GetAddress(), len, pos) != 
		    AUDIO_SUCCESS) {
			// done.
			break;
		}
		
		// set real length of buffer 
		obuf->SetLength(ifp->GetHeader().Bytes_to_Time(len));
		
		// process each entry in the conversion list
		for (lp = list; lp; lp = lp->next) {
			if (lp->conv) {
				err = lp->conv->Convert(obuf, lp->hdr);
				if (err != AUDIO_SUCCESS) {
					Err(T("conversion failed: %s (%s)\n"),
					    lp->desc ? lp->desc : "???",
					    err.msg());
				}
			}
		}
		if ((err = write_output(obuf, ofp)) != AUDIO_SUCCESS) {
			Err(T("error writing to output file %s (%s)\n"), 
			    ofp->GetName(), err.msg());
			exit(1);
		}		
	}
	
	// now flush any left overs from conversions w/state
	obuf->SetLength(0.0);
	for (lp = list; lp; lp = lp->next) {
		if (lp->conv) {
			// first check if there's anything to convert.
			// if there is, do a convert to this type, then flush.
			// if not, just set the header to this type.
			if (obuf->GetLength() > 0.0) {
				err = lp->conv->Convert(obuf, lp->hdr);
				if (err != AUDIO_SUCCESS) {
					Err(T("conversion failed: %s (%s)\n"),
					    lp->desc ? lp->desc : "???",
					    err.msg());
				}
			} else {
				// XXX - lame
				hdr = lp->hdr;
				obuf->SetHeader(hdr);
			}

			err = lp->conv->Flush(obuf);
			if (err != AUDIO_SUCCESS) {
			       Err(T("convert Flush method failed: %s (%s)\n"),
				   lp->desc ? lp->desc : "???",
				   err.msg());
		       }
		}
	}
	if (obuf->GetLength() > 0.0) {
		if ((err = write_output(obuf, ofp)) != AUDIO_SUCCESS) {
			Err(T("error writing to output file %s (%s)\n"), 
			    ofp->GetName(), err.msg());
			exit(1);
		}		
	}
		
	delete(obuf);
	
	free_conv_list(list);
	
	return(0);
}

void
append_conv_list(struct conv_list*& list, AudioTypeConvert* conv, AudioHdr hdr, char* desc)
{
	struct conv_list *lp, *nlp;

	nlp = (struct conv_list *)calloc(1, sizeof(struct conv_list));
	if (!nlp) {
		Err(T("out of memory\n"));
		exit(1);
	}
	nlp->next = NULL;
	nlp->conv = conv;
	nlp->hdr = hdr;
	if (desc && *desc) {
		nlp->desc = strdup(desc);
	} else {
		nlp->desc = NULL;
	}
	
	if (!list) {
		list = nlp;
	} else {
		for(lp=list; lp; lp = lp->next) {
			if (!lp->next) {
				lp->next = nlp;
				break;
			}
		}
	}
}

// go to end of list and return ptr to link
struct conv_list*
get_last_conv(struct conv_list* list)
{
	struct conv_list *lp;

	for(lp=list; lp; lp = lp->next) {
		if (!lp->next) {
			break;
		}
	}
	return(lp);
}

void
free_conv_list(struct conv_list* list)
{
	struct conv_list* tlp;
	
	while (list) {
		if (list->conv) {
			delete (list->conv);
		}
		if (list->desc) {
			free(list->desc);
		}
		tlp = list->next;
		free((char*)list);
		list = tlp;
	}
}

#define GET_INHDR(list, ap, inhdr) { \
	struct conv_list *lp; \
	if (lp = get_last_conv(list)) { \
		inhdr = lp->hdr; \
	} else { \
		inhdr = ap->GetHeader(); \
	} \
}

// should enable different bit rates for PCM.... 
AudioError
add_ulaw_to_pcm(struct conv_list*& list, Audio* ap)
{
	AudioTypePcm*	conv;	// conversion object
	AudioHdr	hdr;
	
	GET_INHDR(list, ap, hdr);

	hdr.encoding = LINEAR;
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 2;
	
	conv = new AudioTypePcm();
	append_conv_list(list, conv, hdr, "ULAW to PCM");

	return (AUDIO_SUCCESS);
}

AudioError
add_alaw_to_pcm(struct conv_list*& list, Audio* ap)
{
	AudioTypePcm*	conv;	// conversion object
	AudioHdr	hdr;
	
	GET_INHDR(list, ap, hdr);

	hdr.encoding = LINEAR;
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 2;
	
	conv = new AudioTypePcm();
	append_conv_list(list, conv, hdr, "ALAW to PCM");

	return (AUDIO_SUCCESS);
}

AudioError
add_alaw_to_ulaw(struct conv_list*& list, Audio* ap)
{
	AudioTypePcm*	conv;	// conversion object
	AudioHdr	hdr;
	
	GET_INHDR(list, ap, hdr);

	hdr.encoding = ULAW;
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 1;
	
	conv = new AudioTypePcm();
	append_conv_list(list, conv, hdr, "ALAW to ULAW");

	return (AUDIO_SUCCESS);
}

AudioError
add_ulaw_to_alaw(struct conv_list*& list, Audio* ap)
{
	AudioTypePcm*	conv;	// conversion object
	AudioHdr	hdr;
	
	GET_INHDR(list, ap, hdr);

	hdr.encoding = ALAW;
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 1;
	
	conv = new AudioTypePcm();
	append_conv_list(list, conv, hdr, "ALAW to ULAW");

	return (AUDIO_SUCCESS);
}

AudioError
add_pcm_to_ulaw(struct conv_list*& list, Audio* ap)
{
	AudioTypePcm*	conv;	// conversion object
	AudioHdr	hdr;

	GET_INHDR(list, ap, hdr);
	
	hdr.encoding = ULAW;
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 1;
	
	conv = new AudioTypePcm();
	append_conv_list(list, conv, hdr, "PCM to ULAW");

	return(AUDIO_SUCCESS);
}

AudioError
add_pcm_to_alaw(struct conv_list*& list, Audio* ap)
{
	AudioTypePcm*	conv;	// conversion object
	AudioHdr	hdr;

	GET_INHDR(list, ap, hdr);
	
	hdr.encoding = ALAW;
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 1;
	
	conv = new AudioTypePcm();
	append_conv_list(list, conv, hdr, "PCM to ALAW");

	return(AUDIO_SUCCESS);
}

AudioError
add_ulaw_to_g721(struct conv_list*& list, Audio* ap)
{
	AudioTypeG721*	conv;	// conversion object
	AudioHdr	hdr;
	
	GET_INHDR(list, ap, hdr);

	// output header
	hdr.samples_per_unit = 2;
	hdr.bytes_per_unit = 1;
	hdr.encoding = G721;
	
	conv = new AudioTypeG721();
	append_conv_list(list, conv, hdr, "ULAW to G721");

	return(AUDIO_SUCCESS);
}

AudioError
add_g721_to_ulaw(struct conv_list*& list, Audio* ap)
{
	AudioTypeG721*	conv;	// conversion object
	AudioHdr	hdr;
	
	GET_INHDR(list, ap, hdr);

	// output header
	hdr.samples_per_unit = 1;
	hdr.bytes_per_unit = 1;
	hdr.encoding = ULAW;
	
	conv = new AudioTypeG721();
	append_conv_list(list, conv, hdr, "G721 to ULAW");

	return(AUDIO_SUCCESS);
}

AudioError
add_channel_convert(struct conv_list*& list, Audio* ap,  Audio* oap)
{
	AudioTypeChannel* conv;	// conversion object
	AudioHdr	hdr;
	char buf[BUFSIZ];
	
	// output header
	GET_INHDR(list, ap, hdr);

	hdr.channels = oap->GetHeader().channels;
	
	conv = new AudioTypeChannel();

	sprintf(buf, "CHANNELS: %d to %d\n", 
		ap->GetHeader().channels, oap->GetHeader().channels);
		
	append_conv_list(list, conv, hdr, buf);

	return(AUDIO_SUCCESS);
}

AudioError
add_rate_convert(struct conv_list*& list, Audio* ap, Audio* oap)
{
	AudioTypeSampleRate* conv; // conversion object
	AudioHdr	hdr;
	char buf[BUFSIZ];

	GET_INHDR(list, ap, hdr);
#ifdef notdef
	hdr.channels = 1;	// can only convert mono PCM 16
	hdr.bytes_per_unit = 2;
	hdr.samples_per_unit = 1;
	hdr.encoding = LINEAR;
#endif

	hdr.sample_rate = oap->GetHeader().sample_rate;
	
	conv = new AudioTypeSampleRate(ap->GetHeader().sample_rate, 
				       hdr.sample_rate);

	sprintf(buf, "SAMPLE RATE: %d to %d\n", 
		ap->GetHeader().sample_rate, oap->GetHeader().sample_rate);
		
	append_conv_list(list, conv, hdr, buf);

	return(AUDIO_SUCCESS);
}

