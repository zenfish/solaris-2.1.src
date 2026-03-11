/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_TSMS_H
#define	_MULTIMEDIA_TSMS_H

#ident	"@(#)tsms.h	1.5	90/10/24 SMI"

#include <c_varieties.h>

#include <multimedia/libaudio.h>
#include <multimedia/ulaw2linear.h>
#define u2s(x) ((int)audio_u2s(x))
#define s2u(x) ((unsigned char)audio_s2u(x))

#define TSMS_ERR_BUFFER_TOO_SMALL -1
#define BIGGEST_INT	2147483647
#define BLOCK_SIZE	0.032			/* block size is 32ms */
#define OVERLAP_SIZE	0.008			/* overlap size is 8ms */
#define SEARCH_SIZE	0.016			/* search size is 16ms */

extern unsigned char _cosmult64[];
/* 
 * Structure which maintains internal state of tsms() between calls.
 * Applications use tsms_init to create and initialize
 * a state structure for each channel processed by tsms().
 */
typedef struct {
  int block_size; /* Operating block size in samples of alogrithm. 32ms */
  int overlap_size; /* Overlap size in samples. 8ms */
  int search_size; /* Size of search interval in samples. 16ms */
  int m;  /*
	   * 1 + the address of the point about which search for
	   * the best match is done.  The address is computed relative
	   * to the start of the current buffer.
	   */
  short *olap;  /* 
		 * Trailing overlap portion of the last output
		 * block from the previous call.
		 */
  short *leftover; /* 
		    * Input data left over from previous
		    * call which has yet to be searched
		    * for possible best match.
		    */
  short *scratch; /*
		   * Scratch buffer used by algorithm.
		   * We put it in the state because its
		   * length depends on the sampling rate
		   * and this way it only has to be allocated
		   * once by 'tsms_init()'
		   */
  
} TSMS_STATE;

EXTERN_FUNCTION( TSMS_STATE* tsms_create_state, (unsigned int) );
EXTERN_FUNCTION( void tsms_init_state, (TSMS_STATE*) );
EXTERN_FUNCTION( void tsms_destroy_state, (TSMS_STATE*) );
EXTERN_FUNCTION( int tsms, (short*, short*, unsigned int*, double, TSMS_STATE*) );
EXTERN_FUNCTION( unsigned int tsms_outbuf_leng, (unsigned int, double, TSMS_STATE*) );

#endif /* !_MULTIMEDIA_TSMS_H */

