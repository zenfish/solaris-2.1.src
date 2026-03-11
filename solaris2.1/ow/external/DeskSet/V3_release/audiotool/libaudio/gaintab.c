/* @(#)gaintab.c 1.1 89/12/04 */

/*
 * NOTE: This file contains gain coefficient tables for the AM79C30A chip.
 *	 It only exists as a storage medium for the full typed-in tables,
 *	 since they are duplicated, in part, in the audio driver.
 *
 *	 These tables are more complete than the audio driver really needs.
 */
#define KERNEL
#include <sun/audioio.h>
#include <sbusdev/audio_79C30.h>

/*
 * AM79C30 gain coefficient tables
 *
 * The record and monitor levels can range from -18dB to +12dB.
 * The play level is the sum of both gr and ger and can range
 * from -28dB to +30dB.  Such low output levels are not particularly
 * useful, however, so the range supported by the driver is -13dB to +30dB.
 *
 * Further, since ger also amplifies the monitor path, it is held at +5dB
 * except at extremely high output levels.
 *
 * The gain tables have been chosen to give the most granularity in
 * the upper half of the dynamic range, since small changes at low
 * levels are virtually indistiguishable.  Since the maximum output
 * gains are only needed for extremely quiet recordings, less
 * granularity is provided at the extreme upper end as well.
 */

struct aud_gainset {
	unsigned char	coef[2];
};

/* This is the table for record, monitor, and 1st-stage play gains */
static struct aud_gainset gr_coefs[] = {
	/* Infinite attenuation is treated as a special case */
	{0x08, 0x90},			/* infinite attenuation */

	{0x7c, 0x8b},			/* -18.  dB */
	{0x35, 0x8b},			/* -17.  dB */
	{0x24, 0x8b},			/* -16.  dB */
	{0x23, 0x91},			/* -15.  dB */
	{0x2a, 0x91},			/* -14.  dB */
	{0x3b, 0x91},			/* -13.  dB */
	{0xf9, 0x91},			/* -12.  dB */
	{0xb6, 0x91},			/* -11.  dB */
	{0xa4, 0x91},			/* -10.  dB */
	{0x32, 0x92},			/*  -9.  dB */
	{0xaa, 0x92},			/*  -8.  dB */
	{0xb3, 0x93},			/*  -7.  dB */
	{0x91, 0x9f},			/*  -6.  dB */
	{0xf9, 0x9b},			/*  -5.  dB */
	{0x4a, 0x9a},			/*  -4.  dB */
	{0xa2, 0xa2},			/*  -3.  dB */
	{0xa3, 0xaa},			/*  -2.  dB */
	{0x52, 0xbb},			/*  -1.  dB */
	{0x08, 0x08},			/*   0.  dB */
	{0xb2, 0x4c},			/*   0.5 dB */
	{0xac, 0x3d},			/*   1.  dB */
	{0xe5, 0x2a},			/*   1.5 dB */
	{0x33, 0x25},			/*   2.  dB */
	{0x22, 0x22},			/*   2.5 dB */
	{0x22, 0x21},			/*   3.  dB */
	{0xd3, 0x1f},			/*   3.5 dB */
	{0xa2, 0x12},			/*   4.  dB */
	{0x1b, 0x12},			/*   4.5 dB */
	{0x3b, 0x11},			/*   5.  dB */
	{0xc3, 0x0b},			/*   5.5 dB */
	{0xf2, 0x10},			/*   6.  dB */
	{0xba, 0x03},			/*   6.5 dB */
	{0xca, 0x02},			/*   7.  dB */
	{0x1d, 0x02},			/*   7.5 dB */
	{0x5a, 0x01},			/*   8.  dB */
	{0x22, 0x01},			/*   8.5 dB */
	{0x12, 0x01},			/*   9.  dB */
	{0xec, 0x00},			/*   9.5 dB */
	{0x32, 0x00},			/*  10.  dB */
	{0x21, 0x00},			/*  10.5 dB */
	{0x13, 0x00},			/*  11.  dB */
	{0x11, 0x00},			/*  11.5 dB */
	{0x0e, 0x00},			/*  12.  dB */
};
static struct aud_gainset *grtab = &gr_coefs[1];

/*
 * This is the table for 2nd-stage play gain.
 * Note that this gain stage affects the monitor volume also.
 */
static struct aud_gainset gertab[] = {
	{0xaa, 0xaa},			/* -10.  dB */
	{0xac, 0x79},			/*  -9.  dB */
	/*{0x91, 0x41},			/*  -8 dB is wrong in the spec! */
	{0x99, 0x31},			/*  -7.5 dB */
	{0xde, 0x9c},			/*  -7.  dB */
	{0x9c, 0x74},			/*  -6.  dB */
	{0xae, 0x6a},			/*  -5.  dB */
	{0xdf, 0xab},			/*  -4.  dB */
	{0xab, 0x64},			/*  -3.  dB */
	{0xbd, 0x2a},			/*  -2.  dB */
	{0xce, 0x5c},			/*  -1.  dB */
	{0x99, 0x00},			/*   0.  dB */
	{0x4c, 0x55},			/*   0.5 dB */
	{0xdd, 0x43},			/*   1.  dB */
	{0xdd, 0x33},			/*   1.5 dB */
	{0xef, 0x52},			/*   2.  dB */
	{0x1b, 0x77},			/*   2.5 dB */
	{0x42, 0x55},			/*   3.  dB */
	{0xdd, 0x41},			/*   3.5 dB */
	{0xdd, 0x31},			/*   4.  dB */
	{0x1f, 0x44},			/*   4.5 dB */
	{0x1f, 0x43},			/*   5.  dB */
	{0x1f, 0x33},			/*   5.5 dB */
	{0xdd, 0x40},			/*   6.  dB */
	{0xdd, 0x11},			/*   6.5 dB */
	{0x0f, 0x44},			/*   7.  dB */
	{0x1f, 0x41},			/*   7.5 dB */
	{0x1f, 0x31},			/*   8.  dB */
	{0x20, 0x55},			/*   8.5 dB */
	{0xdd, 0x10},			/*   9.  dB */
	{0x11, 0x42},			/*   9.5 dB */
	{0x0f, 0x41},			/*  10.  dB */
	{0x1f, 0x11},			/*  10.5 dB */
	{0x0b, 0x60},			/*  11.  dB */
	{0xdd, 0x00},			/*  11.5 dB */
	{0x10, 0x42},			/*  12.  dB */
	{0x0f, 0x40},			/*  12.5 dB */
	{0x0f, 0x11},			/*  13.  dB */
	{0x10, 0x22},			/*  13.4 dB */
	{0x00, 0x72},			/*  14.  dB */
	{0x00, 0x42},			/*  14.5 dB */
	{0x10, 0x21},			/*  15.  dB */
	{0x0f, 0x10},			/*  15.5 dB */
	{0x00, 0x22},			/*  15.9 dB */
	{0x10, 0x11},			/*  16.6 dB */
	{0x0b, 0x00},			/*  16.9 dB */
	{0x00, 0x21},			/*  17.5 dB */
	{0x0f, 0x00},			/*  18.  dB */
};

#define	GR_GAINS	((sizeof (gr_coefs) / sizeof (gr_coefs[0])) - 1)
#define	GER_GAINS	(sizeof (gertab) / sizeof (gertab[0]))
#define	PLAY_GAINS	(GR_GAINS + GER_GAINS - 1)

/*
 * Convert gain to chip values and load them.
 * Return the closest appropriate gain value.
 */
static unsigned
audio_79C30_play_gain(chip, val)
	struct aud_79C30_chip	*chip;
	unsigned		val;
{
	int			gr;
	int			ger;

	int	oldval = val;	/*XXX*/

	ger = 0;		/* assume 0 dB for 2nd stage gain */
	if (val == 0) {
		gr = -1;	/* gain 0 is infinite attenuation */
	} else {
		/* Scale gain range to available values */
		gr = ((val * PLAY_GAINS) + (PLAY_GAINS / 2)) /
		    (AUDIO_MAX_GAIN + 1);

		/* Scale back to full range for return value */
		val = ((gr * AUDIO_MAX_GAIN) + (AUDIO_MAX_GAIN / 2)) /
		    PLAY_GAINS;

		/* If gr is off scale, increase 2nd stage gain */
		if (gr >= GR_GAINS) {
			ger = gr - GR_GAINS + 1;
			gr = GR_GAINS - 1;
		}
	}

	if (chip == 0)
		return (val);
	printf("Vol %d (->%d):  gr: %d (%x,%x)  ger: %d (%x,%x)\n",
		oldval, val,
		gr, grtab[gr].coef[0], grtab[gr].coef[1],
		ger, gertab[ger].coef[0], gertab[ger].coef[1]);

	/* Load output gain registers */
	chip->cr = AUDIO_UNPACK_REG(AUDIO_MAP_GR);
	chip->dr = grtab[gr].coef[0];
	chip->dr = grtab[gr].coef[1];
	chip->cr = AUDIO_UNPACK_REG(AUDIO_MAP_GER);
	chip->dr = gertab[ger].coef[0];
	chip->dr = gertab[ger].coef[1];
	return (val);
}

/*
 * Convert record and monitor gain to chip values and load them.
 */
static unsigned
audio_79C30_gx_gain(chip, reg, val)
	struct aud_79C30_chip	*chip;
	unsigned		reg;
	unsigned		val;
{
	int			gr;

	int	oldval = val;	/*XXX*/

	if (val == 0) {
		gr = -1;	/* gain 0 is infinite attenuation */
	} else {
		/* Scale gain range to available values */
		gr = ((val * GR_GAINS) + (GR_GAINS / 2)) /
		    (AUDIO_MAX_GAIN + 1);

		/* Scale back to full range for return value */
		val = ((gr * AUDIO_MAX_GAIN) + (AUDIO_MAX_GAIN / 2)) /
		    GR_GAINS;
	}

	if (chip == 0)
		return (val);
	printf("Vol %d (->%d):  gx/stg: %d (%x,%x)\n",
		oldval, val,
		gr, grtab[gr].coef[0], grtab[gr].coef[1]);

	/* Load input gain registers */
	chip->cr = reg;
	chip->dr = grtab[gr].coef[0];
	chip->dr = grtab[gr].coef[1];
	return (val);
}

/****************************************************************/
#include <stdio.h>


main()
{
	int			i, j;
	struct aud_79C30_chip	x;

	printf("Gr: 0 - %d   Ger: 0 - %d\n", GR_GAINS-1, GER_GAINS-1);
	for (i = 0; i < 256; i++) {
		j = audio_79C30_play_gain(&x, i);
		if (j != audio_79C30_play_gain(0, i))
			printf("Bad mapping for %d\n", j);
	}

	for (i = 0; i < 256; i++) {
		j = audio_79C30_gx_gain(&x, 0, i);
		if (j != audio_79C30_gx_gain(0, 0, i))
			printf("Bad mapping for %d\n", j);
	}
}
