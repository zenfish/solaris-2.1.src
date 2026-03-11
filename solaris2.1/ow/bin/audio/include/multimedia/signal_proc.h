/*
 *  @(#)signal_proc.h 1.7 89/04/18 SMI Copyright 1988 Sun Microsystems
 */
#ifndef	nmw_signal_proc_h
#define	nmw_signal_proc_h

/*
 * signal_proc.h
 *
 * Description:
 *
 * This header provides definitions required for signal processing.
 */
#include "cdi_encode_adpcm.h"

#define PI		M_PI		/* Math lib definition. */
#define	TWOPI		(PI + PI)
#define	PCM_RANGE	32767.0	

/*
 * Definitions for boolean function return values.
 */
#define SUCCESS		1
#define FAILURE		0

/*
 *  The struct 'Complex' defines the representation of complex
 *  numbers. 
 */
typedef struct {
	double	re;	/* Real part of complex number. */
	double	im;	/* Imaginary part of complex number. */
} Complex;

/*
 *  'Sin_param' contains the parameters needed to generate
 *  a sine wave for a single channel.  These parameters are set up
 *  by 'init_sin()' and are used by 'gen_sin()'.
 */
typedef struct {
	double		omega;		/* 2. * pi * frequency. */
	double		theta;		/* Phase offset. */
	double		deltat;		/* Sample period. */
	double		kdeltat;	/* Sample period times index. */
	double		amplitude;	/* Gain * 32767. */
} Sin_param;

/*
 * Function declarations.
 */
extern	void		cdi_decode_adpcm();
extern	Cdi_adpcm	cdi_init_adpcm();
extern	void		cdi_encode_adpcm();
extern	int		cfft();
extern	int		icfft();
extern	void		init_sin();
extern	double		gen_sin();

#endif	/*!_nmw_signal_proc_h*/
