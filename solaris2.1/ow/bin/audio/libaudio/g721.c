/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ident	"@(#)g721.c 1.9	91/04/19 SMI"	/* from libaudio. */

/* g721.c
 *
 * Description:
 *
 * g721_encode(),g721_decode(),_g721_fmult(),_g721_quantize(),_g721_reconstr(),
 * _g721_update()
 *
 * These routines comprise an implementation of the G721 ADPCM coding
 * algorithm.  Essentially, this implementation is identical to
 * the bit level description except for a few deviations which
 * take advantage of work station attributes, such as hardware 2's 
 * complement arithmetic and large memory. Specifically, certain time
 * consuming operations such as multiplications are replaced
 * with look up tables and software 2's complement operations are
 * replaced with hardware 2's complement.
 * 
 * The deviation (look up tables) from the bit level 
 * specification, preserves the bit level performance specifications.
 *
 * As outlined in the G.721 Recommendation, the algorithm is broken
 * down into modules.  Each section of code below is preceded by
 * the name of the module which it is implementing.
 *
 * Note : Only mu-law portion of G.721 is implemented.
 *	A-law can be added easily later by changing u2s() and s2u().
 *
 */
#include "audio_g721.h"

/*
 * _g721_fmult()
 *
 */
static
int _g721_fmult(
		int an,
		int srn)
{
	short	anmag, anexp, anmant, srnexp, srnmant;
	short	wanexp, wanmant, wanmag;

	anmag = abs(an >> 2) & 0x1FFF;
	anexp = _fmultanexp[anmag];
	anmant = (anmag == 0) ? 32 : (anmag << 6) >> anexp;

	srnexp = (srn >> 6) & 15;
	srnmant = srn & 63;

	wanexp = srnexp + anexp;
	wanmant = _fmultwanmant[(srnmant << 6) + anmant];

	if (wanexp <= 26)
		wanmag = (wanmant << 7) >> (26 - wanexp);
	else
		wanmag = ((wanmant << 7) << (wanexp - 26)) & 32767;

	return (((an ^ srn) < 0) ? -wanmag : wanmag);
}

/*
 * _g721_update()
 *
 */
static void _g721_update(
			int y,
                        int i,
                        int dq,
                        int sr,
                        int pk0,
                        G721_STATE *state_ptr,
                        int sigpk)
{
	register long cnt;

	/*
	 * Adaptation speed control
	 */

	/* FUNCTF */
	long	fi;

	/*
	 * Adaptive predictor.
	 * FLOAT A 
	 */
	short	mag, exp, mant;

	/* LIMC */
	short	a2p;

	/* UPA1 */
	short	a1ul;

	/* UPA2 */
	short	ua2;
	short	pks1, uga2a, fa1;
	short	uga2b;

	/* tone and transition detector, new in 1988 version */
	char	tr;
	short	ylint, thr2, dqthr;

	/* tone and transition detector, new in 1988 version */
	/* TRANS */
	if (state_ptr->td == 0)
		tr = 0;
	else {
		ylint= state_ptr->yl >> 15;
		thr2 = (ylint > 8) ? 0x3E00 :
		    (0x20 + ((state_ptr->yl >> 10) & 0x1F)) << ylint;
		dqthr = (thr2 + (thr2 >> 1)) >> 1;
		if ((dq & 0x3FFF) <= dqthr)
			tr = 0;
		else
			tr = 1;
	}

	/*
	 * Quantizer scale factor adaptation.
	 */

	/* FUNCTW & FILTD & DELAY */
	state_ptr->yu = y + ((_witab[i] - y) >> 5);

	/* LIMB */
	if (state_ptr->yu < 544)
		state_ptr->yu = 544;
	else if (state_ptr->yu > 5120)
		state_ptr->yu = 5120;

	/* FILTE & DELAY */
	state_ptr->yl += state_ptr->yu + ((-state_ptr->yl) >> 6);

	/*
	 * Adaptive predictor.
	 */

	if (tr == 1) {
		state_ptr->a[0] = 0;
		state_ptr->a[1] = 0;
		state_ptr->b[0] = 0;
		state_ptr->b[1] = 0;
		state_ptr->b[2] = 0;
		state_ptr->b[3] = 0;
		state_ptr->b[4] = 0;
		state_ptr->b[5] = 0;
	} else {

		/* UPA2 */
		pks1 = pk0 ^ state_ptr->pk[0];

		a2p = state_ptr->a[1] - (state_ptr->a[1] >> 7);
		if (sigpk == 0) {
			uga2a = (pk0 ^ state_ptr->pk[1] == 0) ? 4096 : -4096;	
			fa1 = state_ptr->a[0];
			if (fa1 < -8191)
				fa1 = -8191;
			else if (fa1 > 8191)
				fa1 = 8191;
			uga2b = (pks1 == 1) ? uga2a + fa1 : uga2a - fa1;
			a2p += uga2b >> 5;
		}

		/* LIMC */
		if (a2p < -12288)
			a2p = -12288;
		else if (a2p > 12288)
			a2p = 12288;
		
		/* TRIGB & DELAY */
		state_ptr->a[1] = a2p;

		/* UPA1 */
		state_ptr->a[0] -= state_ptr->a[0] >> 8;
		if (sigpk == 0)
			if (pks1 == 0)
				state_ptr->a[0] += 192;
			else
				state_ptr->a[0] -= 192;

		/* LIMD */
		a1ul = 15360 - a2p;
		if (state_ptr->a[0] < -a1ul)
			state_ptr->a[0] = -a1ul;
		else if (state_ptr->a[0] > a1ul)
			state_ptr->a[0] = a1ul;

		/* UPB : update of b's */
		for (cnt = 0; cnt < 6; cnt++) {
			state_ptr->b[cnt] -= state_ptr->b[cnt] >> 8;
			if (dq & 0x3FFF) {
				/* XOR */
				if ((dq ^ state_ptr->dq[cnt]) >= 0)
					state_ptr->b[cnt] += 128;
				else
					state_ptr->b[cnt] -= 128;
			}
		}
	}

	for (cnt = 5; cnt > 0; cnt--)
		state_ptr->dq[cnt] = state_ptr->dq[cnt-1];
	/* FLOAT A */
	mag = dq & 0x3FFF;
	exp =  _fmultanexp[mag];
	mant = (mag == 0) ? 0x20 : (mag << 6) >> exp;
	state_ptr->dq[0] = (exp << 6) + mant;
	if (dq < 0)
		state_ptr->dq[0] -= 0x400;

	state_ptr->sr[1] = state_ptr->sr[0];
	/* FLOAT B */
	mag = abs(sr);
	exp = _fmultanexp[mag];
	mant = (mag == 0) ? 0x20 : (mag << 6) >> exp;
	state_ptr->sr[0] = (exp << 6) + mant;
	if (sr < 0)
		state_ptr->sr[0] -= 0x400;

	/* DELAY A */
	state_ptr->pk[1] = state_ptr->pk[0];
	state_ptr->pk[0] = pk0;

	/* TONE */
	if (tr == 1)
		state_ptr->td = 0;
	else if (a2p < -11776)
		state_ptr->td = 1;
	else
		state_ptr->td = 0;

	/* 
	 * Adaptation speed control.
	 */

	/* FUNCTF */
	fi = _fitab[i];
  
	/* FILTA */
	state_ptr->dms += (fi - state_ptr->dms) >> 5;

	/* FILTB */
	state_ptr->dml += (((fi << 2) - state_ptr->dml) >> 7);

	if (tr == 1)
		state_ptr->ap = 256;
	else {
		/* SUBTC */
		if (y < 1536)
			state_ptr->ap += (0x200 - state_ptr->ap) >> 4;
		else if (state_ptr->td == 1)
			state_ptr->ap += (0x200 - state_ptr->ap) >> 4;
		else if (abs((state_ptr->dms << 2) - state_ptr->dml)
		    >= (state_ptr->dml >> 3))
			state_ptr->ap += (0x200 - state_ptr->ap) >> 4;
		else
			state_ptr->ap += (-state_ptr->ap) >> 4;
	}
}

/*
 * _g721_quantize()
 *
 * Description:
 *
 * Given a raw sample, 'd', of the difference signal and a
 * quantization step size scale factor, 'y', this routine returns the
 * G721 codeword to which that sample gets quantized.  The step
 * size scale factor division operation is done in the log base 2 domain
 * as a subtraction.
 */
static unsigned
long _g721_quantize(
		int d,	/* Raw difference signal sample. */
		int y)	/* Step size multiplier. */
{
	/* LOG */
	short	dqm;	/* Magnitude of 'd'. */
	short	exp;	/* Integer part of base 2 log of magnitude of 'd'. */
	short	mant;	/* Fractional part of base 2 log. */
	short	dl;	/* Log of magnitude of 'd'. */

	/* SUBTB */
	short	dln;	/* Step size scale factor normalized log. */

	/* QUAN */
	char	i;	/* G721 codeword. */

	/* 
	 * LOG 
	 *
	 * Compute base 2 log of 'd', and store in 'dln'.
	 *
	 */
	dqm = abs(d);
	exp = _fmultanexp[dqm >> 1];
	mant = ((dqm << 7) >> exp) & 0x7F;	/* Fractional portion. */
	dl = (exp << 7) + mant;

	/*  
	 * SUBTB
	 *
	 * "Divide" by step size multiplier.
	 */
	dln = dl - (y >> 2); 
	
	/* 
	 * QUAN
	 * 
	 * Obtain codword for 'd'.
	 */
	i = _quani[dln & 0xFFF]; 
	if (d < 0)
		i ^= 0xF;	/* Stuff in sign of 'd'. */
	else if (i == 0)
		i = 0xF;	/* New in 1988 revision */

	return (i);
}

/* 
 * _g721_reconstr()
 * 
 * Description:
 *
 * Returns reconstructed difference signal 'dq' obtained from 
 * G721 codeword 'i' and quantization step size scale factor 'y'.
 * Multiplication is performed in log base 2 domain as addition.
 */
static unsigned long
_g721_reconstr(
		int i,	  		/* G721 codeword. */
		long unsigned int y)	/* Step size multiplier. */
{
	/* ADD A */
	short	dql;	/* Log of 'dq' magnitude. */

	/* ANTILOG */
	short	dex;	/* Integer part of log. */
	short	dqt;
	short	dq;	/* Reconstructed difference signal sample. */

	/* ADDA */
	dql = _dqlntab[i] + (y >> 2);

	if (dql < 0)
		dq = 0;
	else {
		/* ANTILOG */
		dex = (dql >> 7) & 15;
		dqt = 128 + (dql & 127);
		dq = (dqt << 7) >> (14 - dex);
	}
	if (i & 8)
		dq -= 0x4000;

	return (dq);
}

/*
 * _tandem_adjust(sr, se, y, i)
 *
 * Description:
 *
 * At the end of ADPCM decoding, it simulates an encoder which may be receiving
 * the output of this decoder as a tandem process. If the output of the
 * simulated encoder differs from the input to this decoder, the decoder output
 * is adjusted by one level of mu-law codes.
 *
 * Input:
 *	sr	decoder output linear PCM sample,
 *	se	predictor estimate sample,
 *	y	quantizer step size,
 *	i	decoder input code
 *
 * Return:
 *	adjusted mu-law compressed sample.
 */
static int
_tandem_adjust(
		int sr,		/* decoder output linear PCM sample */
		int se,		/* predictor estimate sample */
		int y,		/* quantizer step size */
		int i)		/* decoder input code */
{
	unsigned char	sp;	/* mu-law compressed 8-bit code */
	short	slx;		/* mu-law expanded linear PCM sample */
	short	dx;		/* prediction error */
	char	id;		/* quantized prediction error */
	int	sd;		/* adjusted mu-law decoded sample value */
	int	im;		/* biased magnitude of i */
	int	imx;		/* biased magnitude of id */
	
	sp = s2u(sr); 			/* short to mu-law compression */
	slx = u2s(sp);			/* mu-law to short expansion */
	dx = slx - se;			/* 16-bit prediction error */
	id = _g721_quantize(dx, y);
	
	if (id == i) {			/* no adjustment on sp */
		sd = sp;
	} else {			/* sp adjustment needed */
		/* ADPCM codes : 8, 9, ... F, 0, 1, ... , 6, 7 */
		im = i ^ 8;		/* 2's complement to biased unsigned */
		imx = id ^ 8;

		/* mu-law codes : 0, 1, ... 7E, 7F, FF, FE, ... 81, 80 */
		if (imx > im) {		/* sp adjusted to next lower value */
			if (sp & 0x80)
				sd = (sp == 0xFF)? 0x7F : sp + 1;
			else
				sd = (sp == 0)? 0 : sp - 1;

		} else {		/* sp adjusted to next higher value */
			if (sp & 0x80)
				sd = (sp == 0x80)? 0x80 : sp - 1;
			else
				sd = (sp == 0x7F)? 0xFF : sp + 1;
		}
	}

	return (sd);
}

/* 
 * g721_encode()
 *
 * Description:
 *
 * Encodes a buffer of ulaw data pointed to by 'in_buf' according
 * the G721 encoding algorithm and packs the resulting code words
 * into bytes.  The bytes of codeword pairs are written to a buffer
 * pointed to by 'out_buf'.
 *
 * Notes:
 *
 * In the event that the total number of codewords which have to be
 * written is odd, the last unpairable codeword is saved till the next
 * call.  It is then paired off and packed again with the first codeword
 * of the next buffer.  The odd codeword is still written to 'out_buf'
 * on the original call, it's just that it is not paired (ie the higher
 * order nibble of the last byte of 'out_buf' is 0).  The number
 * of valid bytes in 'out_buf' is returned.  Note that
 * this will not always be equal to half of '*data_size' on input. On the
 * final call to 'g721_encode()' the calling program might want to
 * check if a codeword was left dangling, or left over.  This can be
 * done by calling 'g721_encode()' with data_size = 1, which returns a 
 * 0 if nothing was leftover and 1 if codeword was leftover.  This
 * leftover codeword would have been appended to the last
 * byte of 'out_buf'.
 * 
 * The 4 lower significant bits of an individual byte in the output byte 
 * stream is packed with a G721 codeword first.  Then the 4 higher order
 * bits are packed with the next codeword.
 *
 * Notes:
 *
 * 'data_size' is the size of 'in_buf' in bytes.
 */
unsigned int
g721_encode(
		unsigned char	*in_buf,
		unsigned int	data_size,
		G721_STATE	*state_ptr,
		unsigned char	*out_buf)
{
	/* EXPAND */
	short	sl;

	/* ACCUM */
	short	sei, sezi;
	short	se, sez;

	/* SUBTA */
	short	d;

	/* LIM */
	float	al;		/* use floating point for faster multiply */

	/* MIX */
	short	y;
	short	dif;
	/* ADDB */
	short sr;

	/* ADDC */
	short	pk0, sigpk;
	short	dqsez;

	short	dq, i;

	register int cnt, cnta;
	int			out_leng;
	register unsigned char *char_ptr1;
	register unsigned char *char_ptr2;

	if (data_size == 0) {
		if (state_ptr->leftover_flag == 0) {
			return 0;
		} else {
			*out_buf = state_ptr->leftover;
			state_ptr->leftover_flag = 0;
			return 1;
		}
	}

	char_ptr1 = in_buf;
	char_ptr2 = out_buf;
	if (state_ptr->leftover_flag) {
		*char_ptr2 = state_ptr->leftover; 
		data_size += 1;
		cnta = 1;
	} else
		cnta = 0;
	out_leng = data_size & 0xFFFFFFFE;
	for ( ; cnta < data_size; cnta++) {
		/*  EXPAND  */
		sl = u2s(*char_ptr1++);		/* mu-law to short conversion */

		/* ACCUM */
		sezi = _g721_fmult(state_ptr->b[0], state_ptr->dq[0]);
		for (cnt = 1; cnt < 6; cnt++)
			sezi = sezi + _g721_fmult(state_ptr->b[cnt], 
			    state_ptr->dq[cnt]);
		sei = sezi;
		for (cnt = 1; cnt > -1; cnt--)
			sei = sei + _g721_fmult(state_ptr->a[cnt],  
			    state_ptr->sr[cnt]);
	  	sez = sezi >> 1;
		se = sei >> 1;

		/* SUBTA */
		d = sl - se;

		if (state_ptr->ap >= 256)
			y = state_ptr->yu;
		else {
			y = state_ptr->yl >> 6;
			dif = state_ptr->yu - y;
			al = state_ptr->ap >> 2;
			if (dif > 0)
				y += ((int) (dif * al)) >> 6;
			else if (dif < 0)
				y += ((int) (dif * al) + 0x3F) >> 6;
		}

		i = _g721_quantize(d, y);
		dq = _g721_reconstr(i, y);

		/* ADDB */
		sr = (dq < 0) ? se - (dq & 0x3FFF) : se + dq;

		if (cnta & 1)
			*char_ptr2++ += i << 4;
		else if (cnta < out_leng)
			*char_ptr2 = i;
		else
			state_ptr->leftover = i;

		/* ADDC */
		dqsez = sr + sez - se;
		if (dqsez == 0) {
			pk0 = 0;
			sigpk = 1;
		} else {
			pk0 = (dqsez < 0) ? 1 : 0;
			sigpk = 0;
		}

		_g721_update(y, i, dq, sr, pk0, state_ptr, sigpk);
	}

	/* If the total number of code words which have been packed is odd,
	 * save the last code word which can not be paired into a byte till
	 * the next call and set 'leftover_flag'.
	 * Otherwise reset 'leftover_flag'.
	 */
	if (cnta & 1) {
		state_ptr->leftover_flag = 1;
	} else {
		state_ptr->leftover_flag = 0;
	}
	return (cnta >> 1);
}

/*
 * g721_decode()
 *
 * Description:
 *
 * Decodes a buffer of G721 encoded data pointed to by 'in_buf' and
 * writes the resulting ulaw words into a buffer pointed to by
 * 'out_buf'.
 *
 * Notes:
 *
 * 'data_size' is the size of 'in_buf' in bytes.
 * 
 */
unsigned int
g721_decode(
	unsigned char	*in_buf,	/* Buffer of g721 encoded data. */
	unsigned int	data_size,	/* Size in bytes of in_buf. */
	G721_STATE	*state_ptr,	/* the decoder's state structure. */
	unsigned char	*out_buf)	/* Decoded data buffer. */
{
	/* ACCUM */
	short	sezi, sei;
	short	sez, se;

	/* LIM */
	float	al;		/* use floating point for faster multiply */

	/* MIX */
	short	y;
	short	dif;

	/* ADDB */
	short sr;

	/* ADDC */
	char	pk0, i;
	short	dq;
	char	sigpk;
	short	dqsez;

	register unsigned char *char_ptr1;
	register unsigned char *char_ptr2;
	register int cnt, cnta;



	data_size <<= 1;
	char_ptr1 = in_buf;
	char_ptr2 = out_buf;
	for (cnta = 0; cnta < data_size; cnta++) {
		if (cnta & 1)
			i = *char_ptr1++ >> 4;
		else
			i = *char_ptr1 & 0xF;

		/* ACCUM */
		sezi = _g721_fmult(state_ptr->b[0], state_ptr->dq[0]);
		for (cnt = 1; cnt < 6; cnt++)
			sezi = sezi + _g721_fmult(state_ptr->b[cnt],
			    state_ptr->dq[cnt]);
		sei = sezi;
		for (cnt = 1; cnt >= 0; cnt--)
			sei = sei + _g721_fmult(state_ptr->a[cnt], 
			    state_ptr->sr[cnt]);

		sez = sezi >> 1;
		se = sei >> 1;

		if (state_ptr->ap >= 256)
			y = state_ptr->yu;
		else {
			y = state_ptr->yl >> 6;
			dif = state_ptr->yu - y;
			al = state_ptr->ap >> 2;
			if (dif > 0)
				y += ((int) (dif * al)) >> 6;
			else if (dif < 0)
				y += ((int) (dif * al) + 0x3F) >> 6;
		}

		dq = _g721_reconstr(i, y);

		/* ADDB */
		if (dq < 0)
			sr = se - (dq & 0x3FFF);
		else
			sr = se + dq;

		*char_ptr2++ = _tandem_adjust(sr, se, y, i);

		/* ADDC */
		dqsez = sr - se + sez;
		pk0 = (dqsez < 0) ? 1 : 0;
		sigpk = (dqsez) ? 0 : 1;

		_g721_update(y, i, dq, sr, pk0, state_ptr, sigpk);
	}
	return cnta;
}
