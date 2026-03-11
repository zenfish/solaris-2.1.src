#ident   "@(#)audbri_fft.c 1.9 92/09/01 SMI"
#include <stdio.h>
#include <math.h>
#include "audioio.h"
#include "audbri.h"

/*
 *  derived from DBRI Eng group's:
 *	#ident	"@(#)fftmag.c	1.2	92/01/23 SMI"
 */

/*
 * fftmag.c
 *
 * Fast Fourier Transform magnitude routine
 *
 */

#define MINIMUM	-1000.0
#define	FULL_SCALE	32767
#define	INPUT_RMS	23170	/* RMS of sine = FULL_SCALE/sqrt(2)  */

int	dft_size = 0;
double	ccoef[FFT_SIZE],scoef[FFT_SIZE],hamming[FFT_SIZE];
static	double	spec_r[FFT_SIZE],spec_i[FFT_SIZE],temp[FFT_SIZE];
extern	int	Encoding,db_mult;
extern	int	gen_file;

void dft_done()
{
	dft_size = 0;
}

void dft_init(order)
unsigned int	order;
{
register int	i;
double		alpha;

    if (dft_size > 0)
	dft_done();
    dft_size = order;

    for (i = 0; i < dft_size; i++) {
	alpha = i * M_PI * 2.0;
	hamming[i] = 0.54 - 0.46 * cos(alpha / (dft_size - 1));
	alpha = -alpha / dft_size;
	ccoef[i] = cos(alpha);
	scoef[i] = sin(alpha);
    }
}

/*	An assemly language version of this subroutine can	*/
/*	be found in dft.s.  The equivalent routine is called	*/
/*	dft_asm(time_r,spec_r,spec_i)				*/
/*	dft_asm runs three to four times faster than the 	*/
/*	following C routine					*/

void dft(time_r, spec_r, spec_i)
double *time_r;			/* real data arrays */
double *spec_r, *spec_i;
{
unsigned register int	i,	/* input data array index */
			k,	/* output spectrum index */
			p;	/* coef. index */
int	j;

    for (k = 0; k < dft_size; k++) {
	spec_r[k] = 0.0;
	spec_i[k] = 0.0;
	p = 0;
	for (i = 0; i < dft_size; i++) {
	    spec_r[k] += ccoef[p] * time_r[i];
	    spec_i[k] += scoef[p] * time_r[i];
	    p += k;
	    if (p >= dft_size) p -= dft_size; 
	}
    }
}

int	bin_sel = LEFT;
double	lbins[FFT_SIZE/2+1],lrms,loffset;
double	rbins[FFT_SIZE/2+1],rrms,roffset;
extern	FILE	*deb_fp;

unsigned int fftmag(in_buf, size, out_mag)
short	*in_buf;
int	size;
double	*out_mag;
{
int	i, n;

	if (size <= 0) {
		if (dft_size > 0)
			dft_done();
		return 0;
	} else if (size != dft_size) {
		dft_init(size);
	}

	for (i = 0; i < size; i++)	/* apply Hamming window */
		temp[i] = hamming[i] * in_buf[i]; 

	/* Calculate rms and DC offset values */

	if (gen_file == 2) { /* Generate the time domain vaules */
	    fprintf(deb_fp,"in_buf :\n");
	    for (i = 0; i < size; i++) {
		fprintf(deb_fp,">%3d %6d %20.3f\n",i,in_buf[i],temp[i]);
	    }
	}

	dft_asm(temp, spec_r, spec_i);

	n = (dft_size >> 1) + 1;	/* log of magnitude */
	if (bin_sel == LEFT) {
	    lrms = 0;
	    loffset = 0;
	    i = 0;
	    while (i < n) {
	        out_mag[i] = spec_r[i]*spec_r[i] + spec_i[i]*spec_i[i];
		lbins[i] = out_mag[i];
	        lrms += in_buf[i]*in_buf[i];
		loffset += in_buf[i];
		i++;
	    }
	    while (i < size) {
	        lrms += in_buf[i]*in_buf[i];
		loffset += in_buf[i];
		i++;
	    }
	    lrms = lrms/size;
	    lrms = sqrt(lrms);		/* Take the sqaure root */
	    lrms = 20*log10(lrms/INPUT_RMS); 	/* Convert to dB */
	    loffset = (loffset/size);
	    loffset = (100*loffset)/FULL_SCALE; 
	}
	else {
	    rrms = 0;
	    roffset = 0;
	    i = 0;
	    while (i < n) {
	        out_mag[i] = spec_r[i]*spec_r[i] + spec_i[i]*spec_i[i];
		rbins[i] = out_mag[i];
	        rrms += in_buf[i]*in_buf[i];
		roffset += in_buf[i];
		i++;
	    }
	    while (i < size) {
	        rrms += in_buf[i]*in_buf[i];
		roffset += in_buf[i];
		i++;
	    }
	    rrms = rrms/size;
	    rrms = sqrt(rrms);		/* Take the sqaure root */
	    rrms = 20*log10(rrms/INPUT_RMS); 	/* Convert to dB */
	    roffset = (roffset/size);
	    roffset = (100*roffset)/FULL_SCALE; 
	}

	if (gen_file) { /* Generate the frequency domain values */
	    for (i = 0; i < n; i++) {
		fprintf(deb_fp,"#%3d  %18.3f  %18.3f\n",i,lbins[i],rbins[i]);
	    }
	}

	return n;
}
