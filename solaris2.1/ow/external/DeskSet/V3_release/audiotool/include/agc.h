/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AGC_H
#define	_MULTIMEDIA_AGC_H

#ident	"@(#)agc.h	1.2	92/04/01 SMI"

/* Define the 'peak' value as the peak ulaw value mapped to floating-point */
#include <multimedia/libaudio.h>
#include <multimedia/audio_encode.h>
#define	_PEAK_VALUE_	(audio_s2d(audio_u2s(~0x7f)))


typedef struct {
	int		size;
	int		clipcnt;
	double		peaksum;
	double		sum;
	double		*samps;
} Audio_agc;

extern double audio_amplitude(unsigned char *buf, int size);
extern double audio_agcwindow(Audio_agc *ap, double *in, double *out);
extern Audio_agc *audio_agcinit(int size);
extern double audio_agcspp(Audio_agc *ap);
extern void audio_agcfree(Audio_agc *ap);

#endif /* !_MULTIMEDIA_AGC_H */
