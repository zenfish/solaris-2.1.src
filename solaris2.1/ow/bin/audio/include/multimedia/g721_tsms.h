/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_G721_TSMS_H
#define	_MULTIMEDIA_G721_TSMS_H

#ident	"@(#)g721_tsms.h	1.3	90/10/23 SMI"

#include <nmw/g721.h>

#define G721_TSMS_ERR_BUFFER_TOO_SMALL -1
#define G721_TSMS_ERR_RATIO_TOO_BIG -2
#define	G721_TSMS_ERR_BUFFER_TOO_BIG	-3
#define OVERLAP_SIZE 64
#define BLOCK_SIZE 256
#define SEARCH_SIZE 96
#define MEMORY 6
#define SEARCH_BUF_SIZE (BLOCK_SIZE + SEARCH_SIZE + MEMORY - 1)
#define VALID_SIZE (BLOCK_SIZE - OVERLAP_SIZE)
#define BIGGEST_INT 2147483647

extern unsigned char _cosmult64[];

/* 
 * Structure which maintains internal state of g721_tsms() between calls.
 * Applications use g721_tsms_create to create and g721_tsms_init to initialize
 * a state structure for each channel processed by g721_tsms().
 */
typedef struct {
  /*
   * 1 + the address of the point about which search for
   * the best match is done.  The address is computed relative
   * to the start of the current buffer.
   */
  int m;  
  /* 
   * Input data left over from previous
   * call which has yet to be searched
   * for possible best match.
   */
  short *leftover; 
  /*
   * Trailing overlap portion of partially decoded
   * signal from previous call.
   */
  short *olap; 
  
  /*
   * This buffer is filled with the current
   * best block of decoded data, and is subsequently
   * overlap added into the output.
   */
  unsigned char *decoded;
  
  short *partial_decode_buf; /* Buffer for partially decoded data. */
  
  /* 
   * This flag indicates which state structure should
   * be used as the current state and which as the
   * save state for the next call of '_g721_partial_decode()'.
   */
  int adpcm_flag; 
  /* 
   * This variable is the address of the start of 
   * last best block relative to the start of 
   * the current in_buf.
   */
  int old_best_block_start; 
  
  /* State structure for 
   * '_g721_partial_decode_a()'.
   */
  G721_STATE *decode_a_state; 
  
  /* One of the state structures for
   * '_g721_partial_decode_b()'.
   */
  G721_STATE *decode_b_state_1; 
  
  /* Other state structure for
   * '_g721_partial_decode_b()'.
   */
  G721_STATE *decode_b_state_2; 

  unsigned int	nsamples;	/* number of samples in partial_decoded_buf */
} G721_TSMS_STATE;

extern int g721_tsms();
extern void g721_tsms_destroy_state();
extern G721_TSMS_STATE *g721_tsms_create_state();
extern void g721_tsms_init_state();
extern unsigned int g721_tsms_outbuf_leng();

#endif /* !_MULTIMEDIA_G721_TSMS_H */

