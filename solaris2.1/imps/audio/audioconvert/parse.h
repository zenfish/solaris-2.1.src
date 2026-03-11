/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_PARSE_H
#define	_MULTIMEDIA_PARSE_H

#ident	"@(#)parse.h	1.4	92/02/26 SMI"

typedef enum {
	K_NULL = 0, K_ENCODING = 1, K_FORMAT, K_RATE, K_CHANNELS, 
	K_OFFSET, K_INFO, K_AMBIG = -1,
} keyword_type;

typedef enum {
	F_RAW = 0, F_SUN = 1, F_AIFF, F_UNKNOWN = -1,
} format_type;

struct keyword_table {
	char		*name;
	keyword_type	type;
};

extern int parse_format(char *, AudioHdr&, format_type& format, 
			off_t& offset);
extern char *encoding_to_string(AudioEncoding);
extern int set_encoding(char *s, AudioHdr& hdrp);
extern int set_sample_rate(char *s, AudioHdr& hdrp);
extern void init_header(AudioHdr&);

#endif /* !_MULTIMEDIA_PARSE_H */
