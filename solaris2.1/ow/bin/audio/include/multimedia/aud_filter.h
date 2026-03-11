/* @(#)aud_filter.h 1.10 89/09/27 Copyright 1988 Sun Microsystems	*/

#ifndef _nmw_aud_filter_h
#define _nmw_aud_filter_h

#include "c_varieties.h"

/*
 * This header defines structures and routines for simple audio filter programs
 */

typedef enum {
#ifdef OSK
	/* XXX - is this valid?  Does AUD_PCM_UNKNOWN ever get written to a
	 * file?
	 */
	AUD_PCM_UNKNOWN=9999,
#else
	AUD_PCM_UNKNOWN=-1,
#endif
	AUD_PCM_BYTE,
	AUD_PCM_WORD,
	AUD_PCM_LONG,
	AUD_PCM_FLOAT,
	AUD_PCM_DOUBLE,
	AUD_PCM_ULAW
} Aud_pcmtype;

/* Define user-level entries for global routines */
#define aud_init_pcminput(A,B,C,D,E,F)		\
	_aud_init_input(A,B,C,D,E,AUD_PCM_FT,F)
#define aud_init_adpcminput(A,B,C,D,E,F)	\
	_aud_init_input(A,B,C,D,E,AUD_ADPCM_FT,F)


/* Define global routines */
/* Need mmerrno.h for Mm_user_err_func typedef */
#include "mmerrno.h"
EXTERN_FUNCTION( int _aud_init_input,	(MM_FILE *, unsigned, Mm_property **,
	Aud_chan **, void ***, unsigned, Mm_user_err_func));
EXTERN_FUNCTION( int aud_init_pcmoutput,	(MM_FILE *, Aud_subhdr *, int,
	Aud_pcmtype, unsigned, Mm_property *, Aud_chan **, void ***,
	Mm_user_err_func));
EXTERN_FUNCTION( Aud_pcmtype	aud_pcm_outputoption,	(char *));
EXTERN_FUNCTION( Aud_pcmtype	aud_pcm_gettype,	(Aud_subhdr *));

EXTERN_FUNCTION( int aud_pcm_setoutput,	(Aud_subhdr *, Aud_pcmtype));

EXTERN_FUNCTION( int aud_init_adpcmoutput,	(MM_FILE *, Aud_subhdr *,
	int, Aud_pcmtype, unsigned, Mm_property *, Aud_chan **, void ***,
	Mm_user_err_func));
EXTERN_FUNCTION( Aud_adpcm_level aud_adpcm_option,	(char *));
EXTERN_FUNCTION( int aud_adpcm_setoutput,	(Aud_subhdr *, Aud_adpcm_level));

#endif /*!_nmw_aud_filter_h*/
