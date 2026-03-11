/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ident	"@(#)parse.cc	1.7	92/07/21 SMI"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include <math.h>

#include <multimedia/Audio.h>
#include <multimedia/AudioHdr.h>

#include "parse.h"
#include "convert.h"

// XXX - pthht. only in SC2.0.1 under 4.x
#ifndef SUNOS41
extern "C" { int strcasecmp(char*, char*); };
#endif

/*
 * parse a format spec and return an audio header that describes it.
 * format is in the form of: [keyword=]value[,[keyword=]value ...].
 */

// this list probably won't expand
static struct keyword_table Keywords[] = {
	"encoding",		K_ENCODING,
	"rate",			K_RATE,
	"channels",		K_CHANNELS,
	"offset",		K_OFFSET,
	"format",		K_FORMAT,
#ifdef NOTYET
	"info",			K_INFO,
#endif
	NULL,			K_NULL,
};

// this list will expand
static struct keyword_table Values[] = {
	"ulaw",			K_ENCODING,
	"alaw",			K_ENCODING,
	"pcm",			K_ENCODING,
	"pcm8",			K_ENCODING,
	"pcm16",		K_ENCODING,
	"pcm24",		K_ENCODING,
	"pcm32",		K_ENCODING,
#ifdef NOTYET
	"float",		K_ENCODING,
	"float32",		K_ENCODING,
	"float64",		K_ENCODING,
#endif
	"g721",			K_ENCODING,
	"sun",			K_FORMAT,
	"aiff",			K_FORMAT,
	"raw",			K_FORMAT,
	"mono",			K_CHANNELS,
	"stereo",		K_CHANNELS,
	"cd",			K_RATE,
	"dat",			K_RATE,
	"voice",		K_RATE,
	NULL,			K_NULL,
};

keyword_type do_lookup(char *, struct keyword_table *);

int
parse_format(char *s, AudioHdr& hdr, format_type& format, off_t& offset)
{
	char *cp, *buf, *key, *val, *cp2;
	keyword_type kt;

	offset = 0;
	format = F_SUN;

	// if no string provided, just init the header and return ...
	if (!(s &&*s)) {
		return(0);
	}

	buf = strdup(s);	// save a copy of the string

	// XXX - bug alert: if someone has info="xxx,yyy", strtok will
	// break unless we snarf properly snarf the info. punt for now,
	// fix later (since no info supported yet)....
	for (cp = strtok(buf, ","); cp; cp = strtok(NULL, ",")) {
		// check if there's a '='. if so, left side is keyowrd,
		// right side is value. if not, entire string is value.
		if (cp2 = strchr(cp, '=')) {
			*cp2++ = NULL;
			key = cp;
			val = cp2;
		} else {
			key = NULL;
			val = cp;
		}

		// now do the lookup in the apropriate table
		if (key) {
			kt = do_lookup(key, Keywords);
		} else {
			kt = do_lookup(val, Values);
		}

		switch(kt) {
		case K_ENCODING:
			if (set_encoding(val, hdr) == -1) {
				return(-1);
			}
			break;
		case K_RATE:
			if (set_sample_rate(val, hdr) == -1) {
				return(-1);
			}
			break;
		case K_CHANNELS:
			if (strcasecmp(val, "mono") == 0) {
				hdr.channels = 1;
			} else if (strcasecmp(val, "stereo") == 0) {
				hdr.channels = 2;
			} else if (isdigit(*val)){
				hdr.channels = atoi(val);
			} else {
				Err(T("invalid channels specifcation %s\n"),
				      val);
				return(-1);
			}
			break;
		case K_FORMAT:
			// XXX - other formats later ...
			if (strcasecmp(val, "sun") == 0) {
				format = F_SUN;
			} else if (strcasecmp(val, "raw") == 0) {
				format = F_RAW;
			} else if (strcasecmp(val, "aiff") == 0) {
				Err(T("AIFF not yet supported\n"));
				return(-1);
			} else {
				Err(T("unknown format: %s\n"), val);
				return(-1);
			}
			break;

		case K_AMBIG:
			Err(T("%s: ambiguous\n"), key ? key : val);
			return(-1);
		// XXX these aren't supported yet, so fall through
		case K_INFO:
			// XXX - got to figure out where to put this.... 
			break;
		case K_OFFSET:
			offset = (off_t)atoi(val);
			break;
		case K_NULL:
		default:
			// see if it's a valid sample rate ...
			Err(T("%s: no such keyword\n"), key ? key : val);
			return(-1);
		}
	}
	if (buf) {
		free(buf);
	}
	return (0);
}

/*
 * lookup the string in a keyword table. return the token associated with it.
 */

keyword_type
do_lookup(char *s, struct keyword_table *kp)
{
	struct keyword_table *tkp = NULL;

	for (; kp && kp->name; kp++) {
		if (strncmp(s, kp->name, strlen(s)) == 0) {
			// check if exact match
			if (strlen(s) == strlen(kp->name)) {
				return (kp->type);
			} else {
				// already have another partial match, so
				// it's ambiguous
				if (tkp) {
					return (K_AMBIG);
				} else {
					tkp = kp;
				}
			}
		}
	}

	// at end of list. if there was a partial match, return it, if
	// not, there's no match....
	if (tkp) {
		return (tkp->type);
	} else {
		return (K_NULL);
	}
		
}

char *
encoding_to_string(AudioEncoding encoding)
{
	switch(encoding) {
	case NONE:
		return("NONE");
	case ULAW:
		return("ULAW");
	case ALAW:
		return("ALAW");
	case LINEAR:
		return("PCM");
	case FLOAT:
		return("FLOAT");
	case G721:
		return("G.721");
	default:
		return(T("UNKNOWN"));
	}
}

// the following routines are used to take a string value and
// set an AudioHdr member apropriately. they return 0 upon success
// or -1 upon error.

// this sets the encoding and precision.
int
set_encoding(char *s, AudioHdr& hdr)
{
	if (strcasecmp(s, "ulaw") == 0) {
		hdr.encoding = ULAW;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 1;
	} else if (strcasecmp(s, "alaw") == 0) {
		hdr.encoding = ALAW;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 1;
	} else if ((strcasecmp(s, "pcm") == 0) 
		   || (strcasecmp(s, "pcm16") == 0)) {
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 2;
	} else if (strcasecmp(s, "pcm24") == 0) {
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 3;
	} else if (strcasecmp(s, "pcm8") == 0) {
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 1;
	} else if (strcasecmp(s, "pcm32") == 0) {
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 4;
	} else if (strcasecmp(s, "g721") == 0) {
		hdr.encoding = G721;
		hdr.samples_per_unit = 2;
		hdr.bytes_per_unit = 1;
		// hdr.sample_rate = 8000;
#ifdef NOTYET
	} else if ((strcasecmp(s, "float") == 0) ||
		   (strcasecmp(s, "float32") == 0)) {
		hdr.encoding = FLOAT;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 4;
	} else if (strcasecmp(s, "float64") == 0) {
		hdr.encoding = FLOAT;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 8;
#endif
	} else { // bogus
		return(-1);
	}

	return(0);		// all's cool!
}

// set the sample rate. assume anything is ok. check later on to make sure 
// the sample rate is valid
int
set_sample_rate(char *s, AudioHdr& hdr)
{
	char *cp;
	double rate;

	// check if it's "cd" or "dat" or "voice". these also set
	// the precision and encoding, etc. 
	if (strcasecmp(s, "dat") == 0) {
		rate = 48000.0;
		hdr.channels = 2;
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 2;
	} else if (strcasecmp(s, "cd") == 0) {
		rate = 44100.0;
		hdr.channels = 2;
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 2;
	} else if (strcasecmp(s, "voice") == 0) {
		rate = 8000.0;
		hdr.channels = 1;
		hdr.encoding = ULAW;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = 1;
	} else {

		// just do an atof
		rate = atof(s);

		// if the first non-digit is a "k" multiply by 1000, 
		// if it's an "h", leave it alone. anything else, 
		// return an error.

		// XXX bug alert: could have multiple "." in string 
		// and mess things up.
		for(cp = s; *cp && (isdigit(*cp) || (*cp == '.')); cp++)
			;
		if (*cp != NULL) {
			if ((*cp == 'k') || (*cp == 'K')) {
				rate *= 1000.0;
			} else if ((*cp != 'h') || (*cp != 'H')) {
				// bogus!
				Err(T("invalid sample rate spec.: %s\n"), s);
				return(-1);
			}
		}

	}

	hdr.sample_rate = irint(rate);
	return(0);
}

// initialize audio hdr to default val's
void
init_header(AudioHdr& hdr)
{
	// init state is 8khz, u-law, etc.
	hdr.encoding = NONE;
	hdr.sample_rate = 0;
	hdr.samples_per_unit = 0;
	hdr.bytes_per_unit = 0;
	hdr.channels = 0;
}
