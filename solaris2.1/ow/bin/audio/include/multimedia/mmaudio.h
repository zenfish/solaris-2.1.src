/* @(#)mmaudio.h 2.32 89/09/29 Copyright 1988 Sun Microsystems	 */

#ifndef	_nmw_mmaudio_h
#define	_nmw_mmaudio_h


#include "c_varieties.h"

/*
 * This header describes the basic attributes of an audio sound stream.
 */


/*
 * The spatial location of multiple channels is described by the
 * Aud_chan_loc enumeration.
 *
 * The default channel interleave is:
 *	1-channel	MONO		no interleave
 *	2-channel	STEREO		Left , Right
 *	3-channel			Left , Right , Center
 *	4-channel	QUAD		Left , Right , ? , ?
 *
 * Other interleave types are described below.
 *
 * XXX - is this worthwhile or should all data be interleaved the same way?
 */
typedef enum {
	AUD_CHAN_DEFAULT,		/* default interleave */
	AUD_CHAN_IFF,			/* IFF interleave conventions */
} Aud_chan_loc;

/*
 * Certain standard audio filters in common use are described by the
 * following definitions.  Some combinations of these filters may be
 * ridiculous, but it is up to applications to keep these straight.
 */
#define AUD_FILTER_CD_EMPHASIS	0x0001	/* CD-DA and CD-I Emphasis */
#define AUD_FILTER_EIA_EMPHASIS	0x0002	/* another emphasis in AES/EBU */

/*
 * The header struct for audio files.  All audio files have this data.
 *
 *	sample_rate		Number of samples per second (per channel).
 *	samples_per_unit	Audio samples may be stored individually or,
 *				  in the case of compressed formats, grouped
 *				  in algorithm-specific ways.  This field
 *				  describes the number of samples represented
 *				  by each sample group.
 *	bytes_per_unit		Number of bytes stored for each sample group.
 *	channels		Number of interleaved sample groups.
 *				  If each sample group contains interleaved
 *				  channels, then this information must be
 *				  encoded in the data-specific subheader.
 *	channel_loc		Describes spatial location of interleaved
 *				  channels.
 *	filters			Describes standard filters applied to data.
 *				  Various bits, defined above, are OR'ed
 *				  together.
 *
 * The first four values are used to compute the byte offset given a
 * particular time, and vice versa.  Specifically:
 *
 *	seconds = offset / C
 *	offset = seconds * C
 * where:
 *	C = (channels * bytes_per_unit * sample_rate) / samples_per_unit
 */
typedef struct {
	unsigned long	sample_rate;		/* samples per secoond */
	unsigned short	samples_per_unit;	/* samples per unit */
	unsigned short	bytes_per_unit;		/* bytes per sample unit */
	unsigned short	channels;		/* # interleaved channels */
	Aud_chan_loc	channel_loc;		/* spatial loc of channels */
	unsigned	filters;		/* OR of 'standard' filters */
} Aud_basic_subhdr;


/*
 * PCM Audio:
 *
 * PCM audio files contain the basic audio subheader and:
 *
 *	encoding		Describes the data encoding used
 *
 * PCM audio files have samples_per_unit == 1.
 * The data must be padded to fill out the bytes_per_unit specification.
 * In the case of integer encodings, the data should be left-justified
 * (ie., the data should be stored in the most significant bits) in order
 * that all data may be processed identically.
 */

typedef enum {
	AUD_PCM_ENCODING_2C,		/* 2's complement integer (0-center) */
	AUD_PCM_ENCODING_FLOAT,		/* IEEE floating point (-1 <-> 1) */
	AUD_PCM_ENCODING_ULAW,		/* ISDN u-law companding. */
} Aud_pcm_encoding;

typedef struct {
	Aud_basic_subhdr	basic_info;	/* common audio info */
	Aud_pcm_encoding	encoding;	/* data encoding */
} Aud_pcm_subhdr;


/*
 * ADPCM Audio:
 *
 * ADPCM audio files contain the basic audio subheader and:
 *
 *	level			Describes the encoding level
 *
 * Note that AUD_ADPCM_UNKNOWN should never be set in a file.
 * It is reserved for use by routines that return an Aud_adpcm_level,
 * to indicate an error.
 */

typedef enum {
	AUD_ADPCM_UNKNOWN = -1,		/* unknown adpcm level */
	AUD_ADPCM_LEVEL_A,		/* 8 bit at 37800 Hz */
	AUD_ADPCM_LEVEL_B,		/* 4 bit at 37800 Hz */
	AUD_ADPCM_LEVEL_C,		/* 4 bit at 18900 Hz */
} Aud_adpcm_level;

typedef struct {
	Aud_basic_subhdr	basic_info;	/* common audio info */
	Aud_adpcm_level		level;		/* encoding level */
} Aud_adpcm_subhdr;

/* CD/I Adpcm sound unit */
typedef struct aud_cdi_adpcm_unit {
	unsigned char	range;			/* gain term */
	unsigned char	filter;			/* predictor */
	unsigned char	data[28];		/* signal data */
} Aud_cdi_adpcm_unit;

/*
 * XXX - other subheader types to implement some day:
 *	CCITT 32K-bps ADPCM (TI)
 *	TI Adaptive predictive coding
 *	TI LPC frame
 */


/*
 * The general audio subheader structure contains one of the
 * specific subheaders.
 *
 * The #defines below allow programs to see through the union construct.
 */
typedef struct aud_subhdr {
	unsigned	subtype;	/* subheader type */
	union {
	    Aud_basic_subhdr		basic;
	    Aud_pcm_subhdr		pcm;
	    Aud_adpcm_subhdr		adpcm;
	}		subhdr;
} Aud_subhdr;

#define aud_basic_subhdr	subhdr.basic
#define aud_pcm_subhdr		subhdr.pcm
#define aud_adpcm_subhdr	subhdr.adpcm


/* define the audio subtypes and version numbers */
#define AUD_BASIC_FT		0
#define AUD_PCM_FT		1
#define AUD_ADPCM_FT		2
#define AUD_MAX_FT		2	/* max value for subtype */

#define AUD_VERS 		1
#define AUD_PCM_VERS	 	1
#define AUD_ADPCM_VERS		1


/* define audio subheader manipulation routines */
EXTERN_FUNCTION ( int	aud_is_kind_of,			(Mm_filetype, unsigned));
EXTERN_FUNCTION ( int	_aud_vers_get_subhdr,		(MM_FILE *, Aud_subhdr *,
				int, va_tdcl(unsigned)));
EXTERN_FUNCTION ( int	_aud_vers_set_subhdr,		(MM_FILE *, Aud_subhdr *,
				int, va_tdcl(unsigned)));
EXTERN_FUNCTION ( double aud_init_constant,		(Aud_subhdr *));
EXTERN_FUNCTION ( double aud_offset_to_sec,		(off_t, Aud_subhdr *, double));
EXTERN_FUNCTION ( off_t	aud_sec_to_offset,		(double, Aud_subhdr *, double));
#define AUD_ALLVERS		AUD_MAX_FT, AUD_VERS, AUD_PCM_VERS, \
					AUD_ADPCM_VERS
#define aud_get_subhdr(fp, p) _aud_vers_get_subhdr(fp, p, AUD_ALLVERS)
#define aud_set_subhdr(fp, p) _aud_vers_set_subhdr(fp, p, AUD_ALLVERS)

#define aud_is_kind_of_audio(type)	aud_is_kind_of(type, AUD_BASIC_FT)
#define aud_is_kind_of_pcm(type)	aud_is_kind_of(type, AUD_PCM_FT)
#define aud_is_kind_of_adpcm(type)	aud_is_kind_of(type, AUD_ADPCM_FT)


/* define audio channel multiplex/demultiplex routines (aud_multiplex.c) */
EXTERN_FUNCTION ( int _aud_multiplex_bytepcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_multiplex_ulawpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_multiplex_shortpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_multiplex_longpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_multiplex_dblpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_multiplex_adpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_demultiplex_bytepcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_demultiplex_ulawpcm, (void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_demultiplex_shortpcm,(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_demultiplex_longpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_demultiplex_dblpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int _aud_demultiplex_adpcm,	(void *, int, void *, int,
							unsigned, Aud_subhdr *));

EXTERN_FUNCTION ( int aud_print_subhdr,		(FILE *, unsigned, Aud_subhdr *));
EXTERN_FUNCTION ( int aud_print,		(FILE *, MM_FILE *));

/* define u-law audio conversion routines */
EXTERN_FUNCTION ( char aud_pcm2ulaw,	(short));
EXTERN_FUNCTION ( short aud_ulaw2pcm, (char));

#endif /*!_nmw_mmaudio_h*/
