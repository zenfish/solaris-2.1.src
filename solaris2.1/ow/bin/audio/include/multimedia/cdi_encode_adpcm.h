/*
 *  @(#)cdi_encode_adpcm.h 1.6 89/04/18 SMI Copyright 1988 Sun Microsystems
 */
#ifndef	_nmw_cdi_encode_adpcm_h
#define	_nmw_cdi_encode_adpcm_h

/*
 *  cdi_encode_adpcm.h
 *
 *  Description:
 *
 *  This header provides definitions required for CD_I ADPCM encoding.
 */
#define	NCODEWDS	28			/* Length of residual. */
#define	NPREDIC		4			/* Number of filters. */

#define	AVAIL_BITS	32			/* Bits in a word. */
#define	PCM_BITS	16			/* Bits in short PCM's. */
#define	LEVEL_A_BITS	8			/* Bits in level A. */
#define	LEVEL_BC_BITS	4			/* Bits in levels B & C. */

#define	ENC_MAX_BITS	(AVAIL_BITS - 2)	/* Max. encoding path width. */
#define	ENC_COEF_BITS	8			/* Bits to shift coefficient. */
#define	ENC_PCM_BITS	6			/* Bits to shift PCM. */
#define	ENC_COEF_MULT	(1 << ENC_COEF_BITS)	/* Coefficient factor. */
#define	RANGE_THRESH	(1 << (ENC_MAX_BITS-1))	/* Range threshold. */

#define NIBL_MASK	0x0F		/* Nibble mask. */

/*
 *  The predictor filter coefficients are stored as 2's complement
 *  binary numbers with the binary decimal point set eight bits
 *  from the least significant bit (.xxxxxxxx).  The filters are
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
 *  structs containing the delays.  Thus ENC_COEF_0_D1 is the filter constant
 *  which will be multiplied times the delay register 'coef[0].d1'.  The array
 *  index refers to the filter number; 'd1' indicates a delay of 1. 
 */  

#define	ENC_COEF_0_D1	(0 * ENC_COEF_MULT)	    /* Filter 0, delay 1. */
#define	ENC_COEF_0_D2	(0 * ENC_COEF_MULT)	    /* Filter 0, delay 2. */

#define	ENC_COEF_1_D1	(0.9375 * ENC_COEF_MULT)    /* Filter 1, delay 1. */
#define	ENC_COEF_1_D2	(0 * ENC_COEF_MULT)	    /* Filter 1, delay 2. */

#define	ENC_COEF_2_D1	(1.796875 * ENC_COEF_MULT)  /* Filter 2, delay 1. */
#define	ENC_COEF_2_D2	(-0.8125 * ENC_COEF_MULT)   /* Filter 2, delay 2. */

#define	ENC_COEF_3_D1	(1.53125 * ENC_COEF_MULT)   /* Filter 3, delay 1. */
#define	ENC_COEF_3_D2	(-0.859375 * ENC_COEF_MULT) /* Filter 3, delay 2. */

/*
 * The Cdi_stat_vctr struct holds a vector containing the state of the
 * delay registers for a second order filter.
 */
typedef	struct {
	long		d1;		/* Delay of one. */
	long		d2;		/* Delay of two. */
} Cdi_stat_vctr;

/* 
 * The Cdi_adpcm struct contains the information required to do CD-I 
 * ADPCM encoding for a single channel of PCM data.  It retains the state
 * of each predictor filter and the whitening filter.
 */ 
typedef struct {
        int             nbits;          /* Number of bits for quantization. */
        Cdi_stat_vctr	st[NPREDIC+1];  /* Delay state for each predictor. */
        Cdi_stat_vctr	qerr_st		/* Delay state for whitening filter. */
} Cdi_adpcm;
 
#endif  /*!_nmw_cdi_encode_adpcm_h*/
