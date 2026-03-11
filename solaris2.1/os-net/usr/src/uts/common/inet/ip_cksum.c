#pragma ident	"@(#)ip_cksum.c	1.6	92/07/14 SMI"

/*
 * Copyright (c) 1983 - 1992 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/stream.h>
#include	<sys/debug.h>
#include <sys/ddi.h>

extern unsigned int 	ip_ocsum(u_short *address, int halfword_count, 
				 unsigned int sum);
extern unsigned int	ip_ocsum_copy(u_short *address, int halfword_count, 
				      unsigned int sum, u_short *dest);

/*
 * Checksum routine for Internet Protocol family headers.
 * This routine is very heavily used in the network
 * code and should be modified for each CPU to be as fast as possible.
 */

#define mp_len(mp) ((mp)->b_wptr - (mp)->b_rptr)

/*
 * Note: this does not ones-complement the result since it is used
 * when computing partial checksums.
 * Assumes mp->b_rptr+offset is 16 bit alligned.
 */
unsigned int
ip_cksum(mp, offset, sum)
	register mblk_t *mp;
	register int offset;
	register unsigned int sum;
{
	register u_short *w;
	register int mlen;

	ASSERT(((int)(mp->b_rptr + offset) & 1) == 0);
	if (mp->b_cont == NULL && ((int)mp->b_wptr & 1) == 0) {
		w = (u_short *)(mp->b_rptr + offset);
		return (ip_ocsum(w, (mp->b_wptr - (u_char *)w) >> 1, sum));
	}
	mlen = 0;
	for (; ;) {
		/*
		 * Each trip around loop adds in
		 * word from one mbuf segment.
		 */
		w = (u_short *)(mp->b_rptr + offset);
		if (mlen == -1) {
			/*
			 * There is a byte left from the last segment;
			 * add it into the checksum.  Don't have to worry
			 * about a carry-out here because we make sure
			 * that high part of (32 bit) sum is small below.
			 */
#ifdef i386
			sum += *(u_char *)w << 8;
#else
			sum += *(u_char *)w;
#endif
			w = (u_short *)((char *)w + 1);
		}
		mlen = mp->b_wptr - (u_char *)w;
		mp = mp->b_cont;
		if (mlen > 0) {
			if (((int)w & 1) == 0) {
				sum = ip_ocsum(w, mlen>>1, sum);
				w += mlen>>1;
				/*
				 * If we had an odd number of bytes,
				 * then the last byte goes in the high
				 * part of the sum, and we take the
				 * first byte to the low part of the sum
				 * the next time around the loop.
				 */
				if (mlen & 1) {
#ifdef i386
					sum += *(u_char *)w;
#else
					sum += *(u_char *)w << 8;
#endif
					mlen = -1;
				}
			} else {
				u_short swsum;

#ifdef i386
				sum += *(u_char *)w;
#else
				sum += *(u_char *)w << 8;
#endif
				mlen--;
				w = (u_short *)(1 + (int)w);

				/* Do a separate checksum and copy operation */
				swsum = ip_ocsum(w, mlen>>1, 0);
				sum += (swsum << 8) & 0xffff | (swsum >> 8);
				w += mlen>>1;
				/*
				 * If we had an even number of bytes,
				 * then the last byte goes in the low
				 * part of the sum.  Otherwise we had an
				 * odd number of bytes and we take the first
				 * byte to the low part of the sum the
				 * next time around the loop.
				 */
				if (mlen & 1) {
#ifdef i386
					sum += *(u_char *)w << 8;
#else
					sum += *(u_char *)w;
#endif
				}
				else
					mlen = -1;
			}
		}
		/*
		 * Locate the next block with some data.
		 * If there is a word split across a boundary we
		 * will wrap to the top with mlen == -1 and
		 * then add it in shifted appropriately.
		 */
		offset = 0;
		for (; ;) {
			if (mp == 0) {
				goto done;
			}
			if (mp_len(mp))
				break;
			mp = mp->b_cont;
		}
	}
done:
	/*
	 * Add together high and low parts of sum
	 * and carry to get cksum.
	 * Have to be careful to not drop the last
	 * carry here.
	 */
	sum = (sum & 0xFFFF) + (sum >> 16);
	sum = (sum & 0xFFFF) + (sum >> 16);
	return (sum);
}

/*
 * Note: this does not ones-complement the result since it is used
 * when computing partial checksums.
 * Assumes mp->b_rptr+offset is 16 bit alligned.
 */
unsigned int
ip_cksum_copy(mp, offset, sum, dest)
	register mblk_t *mp;
	register int offset;
	register unsigned int sum;
	u_char	*dest;
{
	register u_short *w;
	register int mlen;

	ASSERT(((int)(mp->b_rptr + offset) & 1) == 0);
	if (mp->b_cont == NULL && ((int)mp->b_wptr & 1) == 0) {
		w = (u_short *)(mp->b_rptr + offset);
		if (((int)dest & 0x7) == ((int)w  & 0x7))
			return (ip_ocsum_copy(w, 
					      (mp->b_wptr - (u_char *)w) >> 1, 
					      sum, (u_short *)dest));
		else {
			mlen = mp->b_wptr - (u_char *)w;
			bcopy((char *)w, (char *)dest, (unsigned)mlen);
			return (ip_ocsum(w, mlen >> 1, sum));
		}
	}
	mlen = 0;
	for (; ;) {
		/*
		 * Each trip around loop adds in
		 * word from one mbuf segment.
		 */
		w = (u_short *)(mp->b_rptr + offset);
		if (mlen == -1) {
			/*
			 * There is a byte left from the last segment;
			 * add it into the checksum.  Don't have to worry
			 * about a carry-out here because we make sure
			 * that high part of (32 bit) sum is small below.
			 */
#ifdef i386
			sum += *(u_char *)w << 8;
#else
			sum += *(u_char *)w;
#endif
			*dest++ = *(u_char *)w;
			w = (u_short *)((char *)w + 1);
		}
		mlen = mp->b_wptr - (u_char *)w;
		mp = mp->b_cont;
		if (mlen > 0) {
			if (((int)w & 1) == 0) {
				if (((int)dest & 0x7) == ((int)w  & 0x7))
					sum = ip_ocsum_copy(w, mlen>>1, 
							    sum, 
							    (u_short *)dest);
				else {
					bcopy((char *)w, (char *)dest, 
					      (unsigned)mlen);
					sum = ip_ocsum(w, mlen>>1, sum);
				}
				w += mlen>>1;
				dest += mlen & ~1;
				/*
				 * If we had an odd number of bytes,
				 * then the last byte goes in the high
				 * part of the sum, and we take the
				 * first byte to the low part of the sum
				 * the next time around the loop.
				 */
				if (mlen & 1) {
#ifdef i386
					sum += *(u_char *)w;
#else
					sum += *(u_char *)w << 8;
#endif
					*dest++ = *(u_char *)w;
					mlen = -1;
				}
			} else {
				u_short swsum;

#ifdef i386
				sum += *(u_char *)w;
#else
				sum += *(u_char *)w << 8;
#endif
				*dest++ = *(u_char *)w;
				mlen--;
				w = (u_short *)(1 + (int)w);

				/* Do a separate checksum and copy operation */
				bcopy((char *)w, (char *)dest, (unsigned)mlen);
				swsum = ip_ocsum(w, mlen>>1, 0);
				sum += (swsum << 8) & 0xffff | (swsum >> 8);
				w += mlen>>1;
				dest += mlen & ~1;
				/*
				 * If we had an even number of bytes,
				 * then the last byte goes in the low
				 * part of the sum.  Otherwise we had an
				 * odd number of bytes and we take the first
				 * byte to the low part of the sum the
				 * next time around the loop.
				 */
				if (mlen & 1) {
#ifdef i386
					sum += *(u_char *)w << 8;
#else
					sum += *(u_char *)w;
#endif
					*dest++ = *(u_char *)w;
				}
				else
					mlen = -1;
			}
		}
		/*
		 * Locate the next block with some data.
		 * If there is a word split across a boundary we
		 * will wrap to the top with mlen == -1 and
		 * then add it in shifted appropriately.
		 */
		offset = 0;
		for (; ;) {
			if (mp == 0) {
				goto done;
			}
			if (mp_len(mp))
				break;
			mp = mp->b_cont;
		}
	}
done:
	/*
	 * Add together high and low parts of sum
	 * and carry to get cksum.
	 * Have to be careful to not drop the last
	 * carry here.
	 */
	sum = (sum & 0xFFFF) + (sum >> 16);
	sum = (sum & 0xFFFF) + (sum >> 16);
	return (sum);
}

