/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)agc.c	1.5	91/07/09 SMI"

#include <stdio.h>
#include <malloc.h>
#include <math.h>
#include <errno.h>
#include <memory.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <multimedia/libaudio.h>
#include <multimedia/audio_device.h>

#include "agc.h"

static unsigned	SRATE = 8000;		/* XXX - calculate at runtime */

/* some useful values for analysing the sound */
double	P_HiSigRange	= .48;
double	P_LoSigRange	= .008;

/* for simple amplitude calculation ... */
unsigned char e_high   	= 250;
unsigned char e_low	= 5;

int debug_agc = 0;

/*
 * return a single amplitude value averaged from an input buffer of
 * u-law samples
 */
double
audio_energy(
	unsigned char*	buf,
	int		size)
{
	int		i;
	double		ratio;
	int		sum;
	int		ival;
	double		val;

	if (!buf)		/* sanity check */
		return (0);
	
	ratio = 1.0 / ((double)e_high - (double)e_low);

	/* loop through the input buffer */
	for (sum = i = 0; i < size; i++) {
		/* sum u-law values */
		ival = 0x7f & (~buf[i]);
		sum += ival;
	}
	ival = sum / size;	/* avg */

	/* normalize ... */
	if (ival <= (int)e_low) {
		val = 0.0;
	} else if (ival >= (int)e_high) {
		val = 1.0;
	} else {
		val = ((double)ival - (double)e_low) * ratio;
	}

	if (debug_agc) {
		printf("energy = %7.5f\n", val);
		fflush(stdout);
	}

	return (val);
}


/*
 * return a single energy value averaged from an input buffer of
 * u-law samples
 */
double
audio_amplitude(
	unsigned char*	buf,
	int		size)
{
	int		i;
	double		val = 0.0;
	double		sum = 0.0;
	double		peak = 0.0;
	int		lastpeak = FALSE;

	if (!buf)		/* sanity check */
		return (0.0);
	
	/* loop through the input buffer */
	for (i = 0; i < size; i++) {
		/* convert samples to double */
		val = fabs(audio_s2d(audio_u2s(buf[i])));
		if (val > peak) {
			peak = val;	/* save peak value */
		}
		if (val >= _PEAK_VALUE_) {
			if (lastpeak) {
				peak = 1.0;
			} else {
				lastpeak = TRUE;
			}
		} else {
			lastpeak = FALSE;
		}
		sum += val;
	}

	/* calculate level meter value (between 0 & 1) */
	val = log10(1. + (9. * sum / (double)size));

	if (debug_agc) {
		printf("audio_amplitude: avg = %7.5f  log value = %7.5f, ",
		    sum / (double) size, val);
	}

	val -= P_LoSigRange;
	if (val > P_HiSigRange)
		val = 1.;
	else if (val < 0.)
		val = 0.;
	else
		val *= (1. / P_HiSigRange);

	if (debug_agc) {
		printf("adjusted = %7.5f\n", val);
		fflush(stdout);
	}

	return (val);
}

/*
 * audio_agcwindow
 * Processes the input data buffer, producing a sum of squares output
 * buffer using a moving window of 'ap->size' samples.  Sums are normalized
 * to the buffer size.  The first 'ap->size - 1' sums are naturally going
 * to be of little interest.
 *
 * Returns the peak value in the input buffer (1.0 if there were two
 * consecutive values greater than _PEAK_VALUE_ (the max ulaw value)).
 */

double
audio_agcwindow(
	Audio_agc*	ap,
	double*		in,
	double*		out)
{
	int		i;
	int		lastpeak;
	double		val;
	double		peak;

	lastpeak = FALSE;
	ap->clipcnt = 0;
	peak = 0.;

	/* loop through the input buffer */
	for (i = 0; i < ap->size; i++) {
		val = fabs(*in++);

		if (val > peak) {
			peak = val;	/* save peak value */
		}
		if (val >= _PEAK_VALUE_) {
			if (lastpeak) {
				peak = 1.0;
				ap->clipcnt++;
			} else {
				lastpeak = TRUE;
			}
		} else {
			lastpeak = FALSE;
		}

		val *= val;
		ap->sum += val;
		ap->sum -= ap->samps[i];
		ap->samps[i] = val;	/* save value to subtract later */
		*out = (ap->sum / (double)ap->size);
		if (*out > ap->peaksum)
			ap->peaksum = *out;	/* save peak sum of squares */
		out++;
	}
	return (peak);
}

Audio_agc *
audio_agcinit(int size)
{
	Audio_agc	*ap;

	/* Allocate structure and buffer */
	ap = (Audio_agc *)calloc(1, sizeof (*ap));
	if (ap == NULL)
		return (NULL);
	ap->samps = (double *)calloc(size, sizeof (*ap->samps));
	if (ap->samps == NULL) {
		(void) free((char *)ap);
		return (NULL);
	}

	ap->size = size;
	return (ap);
}

double
audio_agcspp(Audio_agc *ap)
{
	return (double)ap->size / (double)SRATE;
}

void
audio_agcfree(Audio_agc *ap)
{
	(void) free((char *)ap->samps);
	(void) free((char *)ap);
}

