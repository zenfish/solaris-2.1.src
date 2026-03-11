/*	@(#)ulaw2pcm.h 1.4 89/12/07 SMI	*/
/* Copyright (c) 1989 by Sun Microsystems, Inc. */

#ifndef _nmw_ulaw2pcm_h
#define	_nmw_ulaw2pcm_h

/* PCM linear <-> u-law conversion tables */
extern short		_ulaw2pcm[];		/* 8-bit ulaw to 16-bit PCM */
extern unsigned char	*_pcm2ulaw;		/* 13-bit PCM to 8-bit ulaw */

/* PCM linear <-> u-law conversion macros */
#define	audio_u2c(X)	((char)(_ulaw2pcm[X] >> 8))	/* ulaw to 8-bit PCM */
#define	audio_u2s(X)	(_ulaw2pcm[X])			/* ulaw to 16-bit PCM */
#define	audio_u2l(X)	(((long)_ulaw2pcm[X]) << 16)	/* ulaw to 32-bit PCM */
#define	audio_c2u(X)	(_pcm2ulaw[(((short)(X)) << 5) + 0xf])	/* 8 to ulaw */
#define	audio_s2u(X)	(_pcm2ulaw[(X) >> 3])		/* 16-bit PCM to ulaw */
#define	audio_l2u(X)	(_pcm2ulaw[(X) >> 19])		/* 32-bit PCM to ulaw */

#endif /*!_nmw_ulaw2pcm_h*/
