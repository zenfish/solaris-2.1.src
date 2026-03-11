/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#ident	"@(#)bitmap.c	1.8	92/07/14 SMI"	/* from SVR4.0 1.4 */

/*
 * Operations on bitmaps of arbitrary size
 * A bitmap is a vector of 1 or more ulongs.
 * The user of the package is responsible for range checks and keeping
 * track of sizes.
 */

#include <sys/types.h>
#include <sys/bitmap.h>

int	highbit(ulong i);		/* find highest bit set */

/*
 * Return index of first available bit in denoted bitmap, or -1 for
 * failure.  Size is the cardinality of the bitmap; that is, the
 * number of bits.
 * No side-effects.  In particular, does not update bitmap.
 * Caller is responsible for range checks.
 */
index_t
bt_availbit(bitmap, nbits)
	register ulong		*bitmap;
	size_t			nbits;
{
	register index_t	maxword;	/* index of last in map */
	register index_t	wx;		/* word index in map */

	/*
	 * Look for a word with a bit off.
	 * Subtract one from nbits because we're converting it to a
	 * a range of indices.
	 */
	nbits -= 1;
	maxword = nbits >> BT_ULSHIFT;
	for (wx = 0; wx <= maxword; wx++) {
		if (bitmap[wx] != ~0) {
			break;
		}
	}
	if (wx <= maxword) {
		/*
		 * Found a word with a bit off.  Now find the bit in the word.
		 */
		register index_t	bx;	/* bit index in word */
		register index_t	maxbit; /* last bit to look at */
		register ulong		word;
		register ulong		bit;

		maxbit = wx == maxword ? nbits & BT_ULMASK : BT_NBIPUL - 1;
		word = bitmap[wx];
		bit = 1;
		for (bx = 0; bx <= maxbit; bx++, bit <<= 1) {
			if (!(word & bit)) {
				return (wx << BT_ULSHIFT | bx);
			}
		}
	}
	return (-1);
}


/*
 * Find highest order bit that is on, and is within or below
 * the word specified by wx.
 */
void
bt_gethighbit(mapp, wx, bitposp)
	register ulong	*mapp;
	register int	wx;
	int		*bitposp;
{
	register ulong	word;

	while ((word = mapp[wx]) == 0) {
		wx--;
		if (wx < 0) {
			*bitposp = -1;
			return;
		}
	}
	*bitposp = wx << BT_ULSHIFT | (highbit(word) - 1);
	return;
}


/*
 * Search the bitmap for a consecutive pattern of 1's.
 * Search starts at position pos1.
 * Returns 1 on success and 0 on failure.
 * Side effects.
 * Returns indices to the first bit (pos1)
 * and the last bit (pos2) in the pattern.
 */
int
bt_range(bitmap, pos1, pos2, nbits)
	register ulong *bitmap;
	register size_t *pos1;
	register size_t *pos2;
	size_t	nbits;
{
	register size_t inx;

	for (inx = *pos1; inx < nbits; inx++)
		if (BT_TEST(bitmap, inx))
			break;

	if (inx == nbits)
		return (0);

	*pos1 = inx;

	for (; inx < nbits; inx++)
		if (!BT_TEST(bitmap, inx))
			break;

	*pos2 = inx - 1;

	return (1);
}

/*
 * Table of highest bit number set in 8-bit mask that is used as an index.
 *   highbit_table[i] will have the return value of highbit(i) for i < 256.
 */
static unsigned char	highbit_table[256] = {
	0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4,
	5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
	6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
	6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};


/*
 * Find highest one bit set.
 *	Returns bit number + 1 of highest bit that is set, otherwise returns 0.
 * High order bit is 31.
 */
int
highbit(ulong i)
{
	register int	byte_offset;
	register unsigned long	j;

	/*
	 * Heavily optimized for SPARC compiler.
	 * The compare with 256 is just as cheap as a compare to zero.
	 * Assumes zero is a common case, so check that first.
	 */
	j = i >> 16;
	if (i < 0x100) {
		byte_offset = 0;
	} else if (j > 0) {
		if (j >= 0x100)
			byte_offset = 24;
		else
			byte_offset = 16;
	} else {
		byte_offset = 8;
	}
	return (highbit_table[i >> byte_offset] + byte_offset);
}
