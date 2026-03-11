/*
 * @(#)sr_conv.h 1.9 89/09/29 SMI
 *
 * Sample Rate Conversion
 */

/* Control structure for sample rate conversion
 *
 * The control, state, and coefs arrays are malloc'ed by aud_resample_init()
 * and aud_resample_dup().  They can also be allocated statically;
 * this is how mk_resample_filter(1MM) initializes the header file for
 * aud_resample.c.
 *
 * NOTE: If this structure is modified, sr_conv_init.c and mk_resample_filter.c
 * must also be modified!
 */
struct aud_resample_ctrl {
	int	l;		/* multiply sample rate by l/m */
	int	m;
	int	delay;		/* group delay of filter */
	int	ignore;		/* count of initial output samples to ignore */
	int	endpts;		/* count of extra input samples to generate */
	int	ssize;		/* size of state array */
	int	sindex;		/* state array index (init to ssize - 1) */
	int	ncoefs;		/* size of coefs array */
	int	*control;	/* ptr to control array of size (2 * l) */
	double	*state;		/* ptr to state array of size (2 * ssize) */
	double	*coefs;		/* ptr to (ncoefs) scrambled coefficients */
};

/* declare library resampling routines */
int	aud_resample();
int	aud_resample_init();
int	aud_resample_dup();
