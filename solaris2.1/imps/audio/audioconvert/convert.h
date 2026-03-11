/* Copyright (c) 1992 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_CONVERT_H
#define	_MULTIMEDIA_CONVERT_H

#ident	"@(#)convert.h	1.5	92/06/24 SMI"

#include <locale.h>

#include <multimedia/Audio.h>
#include <multimedia/AudioUnixfile.h>
#include <multimedia/AudioBuffer.h>
#include <multimedia/AudioTypeConvert.h>

#include "parse.h"

/* for localizing strings */
#ifndef TEXT_DOMAIN		/* just in case ... */
#define TEXT_DOMAIN "audioconvert"
#endif

/* XXX */
/* for 4.x, don't bother (but if we did, use dgettext & link w/xview) */

#ifdef SUNOS41

#ifdef notdef
extern "C" { char* dgettext(char*, char*); };
# define T(s) dgettext(TEXT_DOMAIN, s);
#endif

# define T(s) s
#else
# define T(s) gettext(s)
#endif

// XXX - size of buffer to conver, in seconds...
#define CVTLEN	((double)5.0)

// maintain a list of conversions
struct conv_list {
	AudioTypeConvert*	conv;
	AudioHdr		hdr;	/* what to convert to */
	char			*desc;  /* describe conversion (for errs) */
	struct conv_list*	next;	/* next conversion in chain ... */
};

extern AudioBuffer *create_buffer(Audio *ap);
extern void get_realfile(char*& path, struct stat* st);
extern AudioUnixfile *open_input_file(const char *path,
				      const AudioHdr ihdr,
				      int israw, int fflag,
				      off_t offset, format_type& fmt);
extern AudioUnixfile *create_output_file(const char* path, 
					 const AudioHdr ohdr, 
					 format_type ofmt);
extern int verify_conversion(AudioHdr, AudioHdr);
extern int do_convert(AudioStream*, AudioStream*);
extern AudioError write_output(AudioBuffer* buf, AudioStream* ofp);

extern int noop_conversion(AudioHdr ihdr,
			   AudioHdr ohdr,
			   format_type i_fmt,
			   format_type o_fmt,
			   off_t i_offset,
			   off_t o_offset);

extern void Err(char *format, ...);

#endif /* !_MULTIMEDIA_CONVERT_H */
