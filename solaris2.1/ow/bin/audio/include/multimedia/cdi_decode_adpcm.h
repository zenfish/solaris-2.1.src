/*
 *  @(#)cdi_decode_adpcm.h 1.5 89/04/18 SMI Copyright 1988 Sun Microsystems
 */
#ifndef	_nmw_cdi_decode_adpcm_h
#define	_nmw_cdi_decode_adpcm_h

/*
 * cdi_decode_adpcm.h
 *
 * Description:
 *
 * This header provides definitions required for CD_I ADPCM decoding.
 */
#include <cdi_encode_adpcm.h>

#define	MAX_ADPCM_BITS	8			/* Maximum width of ADPCM. */
#define	HEADROOM_BITS	1			/* Margin for overflows. */
#define	DEC_COEF_BITS	6			/* Precision in filter. */
#define	DEC_COEF_MULT	(1 << DEC_COEF_BITS)	/* Coefficient factor. */

#define	MAX_BIT_SHIFT	(AVAIL_BITS - MAX_ADPCM_BITS - HEADROOM_BITS)
#define	QUANT_SHIFT	(AVAIL_BITS - PCM_BITS - DEC_COEF_BITS - HEADROOM_BITS)

#define	NIBL_SHIFT	4			/* Shift for a nibble. */

/*
 *  The predictor filter coefficients are stored as 2's complement
 *  binary numbers with the binary decimal point set six bits
 *  from the least significant bit (.xxxxxx).  The filters are
 *  defined as follows:
 *
 *	Filter	Type		Z-transform
 *
 *	0	Passthrough	H(z) = 1.0
 *	1	1st order	H(z) = 1.0 - 0.9375 z-1
 *	2	2nd order	H(z) = 1.0 - 1.796875 z-1 + 0.8125 z-2
 *	3	2nd order	H(z) = 1.0 - 1.53125 z-1 + 0.859375 z-2
 *
 *  Names of the filter coefficients are keyed to the member names of the
 *  structs containing the delays.  Thus DEC_COEF_0_D1 is the filter constant
 *  which will be multiplied times the delay register 'coef[0].d1'.  The array
 *  index refers to the filter number; 'd1' indicates a delay of 1. 
 */ 

#define	DEC_COEF_0_D1	(0 * DEC_COEF_MULT)	    /* Filter 0, delay 1. */
#define	DEC_COEF_0_D2	(0 * DEC_COEF_MULT)	    /* Filter 0, delay 2. */

#define	DEC_COEF_1_D1	(0.9375 * DEC_COEF_MULT)    /* Filter 1, delay 1. */
#define	DEC_COEF_1_D2	(0 * DEC_COEF_MULT)	    /* Filter 1, delay 2. */

#define	DEC_COEF_2_D1	(1.796875 * DEC_COEF_MULT)  /* Filter 2, delay 1. */
#define	DEC_COEF_2_D2	(-0.8125 * DEC_COEF_MULT)   /* Filter 2, delay 2. */

#define	DEC_COEF_3_D1	(1.53125 * DEC_COEF_MULT)   /* Filter 3, delay 1. */
#define	DEC_COEF_3_D2	(-0.859375 * DEC_COEF_MULT) /* Filter 3, delay 2. */

#endif  /*!_nmw_cdi_decode_adpcm_h*/
