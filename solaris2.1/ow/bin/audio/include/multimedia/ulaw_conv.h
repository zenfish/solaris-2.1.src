/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_ULAW_CONV_H
#define	_MULTIMEDIA_ULAW_CONV_H

#ident	"@(#)ulaw_conv.h	1.5	90/09/28 SMI"	/* From libdsp	*/

/*
 * CCITT PCM linear <-> u-law conversion tables.  The tables are 
 * CCITT G.711 compliant.
 */
extern short		_ulaw2short[];	/* 8-bit u-law to 13-bit PCM */
extern unsigned char	_short2ulaw[];	/* 13-bit PCM to 8-bit u-law */

/*
 * CCITT PCM linear <-> u-law conversion macros. The conversions
 * are CCITT G.711 compliant.
 */

/*
 * U-law to linear.  U-law values are converted to shorts with a maximum 
 * value of +/- 8131.  U-law chars are expected to be inverted.
 */
#define	ulaw2linear(X)	(_ulaw2short[(unsigned char) (X)])

/*
 * Linear to u-law.  Input with a maximum value of +/- 8158 is converted 
 * to u-law chars.  U-law chars will be inverted.  Values exceeding the
 * limits will saturate to the inverted maximum u-law value of the same
 * polarity.  
 */
#define linear2ulaw(X)	((X) < -8158 ? 0 :\
			    ((X) < 0 ? _short2ulaw[(short) -(X)] & 0x7F :\
			    ((X) < 8158 ? _short2ulaw[(short) (X)] :\
					0x80)))

#endif /* _MULTIMEDIA_ULAW_CONV_H */
