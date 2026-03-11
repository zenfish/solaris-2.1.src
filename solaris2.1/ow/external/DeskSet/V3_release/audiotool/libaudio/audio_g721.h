/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_G721_H
#define	_MULTIMEDIA_G721_H

#ident	"@(#)audio_g721.h	1.5	91/04/10 SMI"

/* 
 * audio_g721.h
 *
 * Description:
 *
 * This file contains external declarations, type definitions and
 * macro definitions for use with the G721 routines.
 */
 
#include <c_varieties.h>
#include <multimedia/libaudio.h>
#include <multimedia/ulaw2linear.h>

/* Macro definitions. */

#define u2s(x) ((int)audio_u2s((x)) >> 2)
#define	ccitt_s2u(X)	(_linear2ulaw[((X) < -0x8000) ? -0x1000 : \
	((X) < 0) ? (X)>>3 : ((X) >=  0x7FFC) ? 0xFFF : ((X) + 4) >> 3])
#define s2u(x) ((unsigned char)ccitt_s2u((x) << 2))

/* Typedefs. */

/* 
 * The following is the definition of the state structure
 * used by the G721 encoder and decoder to preserve their internal
 * state between successive calls.  The meanings of the majority
 * of the state structure fields are explained in detail in the
 * CCITT Recommendation G.721.  The field names are essentially indentical
 * to variable names in the bit level description of the coding algorithm
 * included in this Recommendation.
 */
typedef struct {
	long yl;	/* Locked or steady state step size multiplier. */
	short yu;	/* Unlocked or non-steady state step size multiplier. */
	short dms;	/* Short term energy estimate. */
	short dml;	/* Long term energy estimate. */
	short ap;	/* Linear weighting coefficient of 'yl' and 'yu'. */

	short a[2];	/* Coefficients of pole portion of prediction filter. */
	short b[6];	/* Coefficients of zero portion of prediction filter. */
	short pk[2];	/*
			 * Signs of previous two samples of a partially
			 * reconstructed signal.
 			 */
	short dq[6];	/*
			 * Previous 6 samples of the quantized difference
			 * signal represented in an internal floating point
			 * format.
			 */
	short sr[2];	/*
			 * Previous 2 samples of the quantized difference
			 * signal represented in an internal floating point 
			 * format.
			 */
	char td;	/* delayed tone detect, new in 1988 version */
	char leftover;	/*
			 * Used only by the encoder portion of the 
			 * algorithm.  This variable is used to store the
			 * last unpackable code word in the event that the 
			 * number of codewords which must be packed into a 
			 * byte stream is odd.
			 */
	char leftover_flag;
			/*
			 * Flag indicating ( = 1) that 'leftover' needs
 			 * to be emptied. Reset to 0 upon packing
			 * of 'leftover'.
			 */
} G721_STATE;

/* External tables. */

/* Look-up table for performing fast log based 2. */
extern unsigned char _fmultanexp[];

/* Look-up table for perfoming fast 6bit by 6bit multiplication. */
extern unsigned char _fmultwanmant[]; 

/* Look-up table for performing fast quantization of the step size 
 * scale factor normalized log magnitude of the difference signal.
 */
extern unsigned char _quani[]; 

/* Maps G721 code word to reconstructed scale factor normalized log
 * magnitude values.
 */
extern short _dqlntab[];

/* Maps G721 code word to log of scale factor multiplier. */
extern long _witab[];

/* Maps G721 code words to a set of values whose long and short
 * term averages are computed and then compared to give an indication
 * how stationary (steady state) the signal is.
 */
extern short _fitab[];

/* External function definitions. */

EXTERN_FUNCTION( G721_STATE *g721_create_state, (void) );
EXTERN_FUNCTION( void g721_destroy_state, (G721_STATE *state_ptr) );
EXTERN_FUNCTION( void g721_init_state, (G721_STATE *state_ptr) );
EXTERN_FUNCTION( unsigned int g721_encode, (
			unsigned char *in_buf,
                        unsigned int data_size,
                        G721_STATE *state_ptr,
                        unsigned char *out_buf) );
EXTERN_FUNCTION( unsigned int g721_decode, (
			unsigned char *in_buf,
                        unsigned int data_size,
                        G721_STATE *state_ptr,
                        unsigned char *out_buf) );

#endif /* !_MULTIMEDIA_G721_H */



