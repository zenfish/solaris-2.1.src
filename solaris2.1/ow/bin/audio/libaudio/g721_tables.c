/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ident	"@(#)g721_tables.c	1.3	91/03/05 SMI"

/*
 * g721_tables.c
 *
 * Description:
 *
 * This file contains statically defined lookup tables for
 * use with the G721 coding routines.
 */

/*
 * Maps G721 code word to reconstructed scale factor normalized log
 * magnitude values.
 */
short	_dqlntab[] = {
	-2048, 4, 135, 213, 273, 323, 373, 425,
	425, 373, 323, 273, 213, 135, 4, -2048
};

/* Maps G721 code word to log of scale factor multiplier. */
long	_witab[] = {
	-384, 576, 1312, 2048, 3584, 6336, 11360, 35904,
	35904, 11360, 6336, 3584, 2048, 1312, 576, -384
};

/*
 * Maps G721 code words to a set of values whose long and short
 * term averages are computed and then compared to give an indication
 * how stationary (steady state) the signal is.
 */
short	_fitab[] = {
	0, 0, 0, 0x200, 0x200, 0x200, 0x600, 0xE00,
	0xE00, 0x600, 0x200, 0x200, 0x200, 0, 0, 0
};



