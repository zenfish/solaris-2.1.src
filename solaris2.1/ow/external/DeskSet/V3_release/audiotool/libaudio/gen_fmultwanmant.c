/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ident	"@(#)gen_fmultwanmant.c	1.2	91/03/12 SMI"	/* from libdsp. */

/*
 * gen_fmultwanmant.c
 *
 * Description:
 *
 * Generates the '_fmultwanmant[]' lookup table used by the CCITT 
 * G721 coding algorithm.  The i'th entry in the table contains:
 *
 *	j = ((i&63) * (i>>6) + 48) >> 4
 *
 * The table is used to speed the computation of the truncated
 * biased product of the 6 bit mantissas of the floating point
 * representations of the filter coefficient and delayed signal sample
 * in the routines '_g721_fmult()' in 'g721.c' and '_g721_tsms_fmult()'
 * in 'g721_tsms.c'.  To compute the truncated biased product, j, of
 * two 6 bit integers, w and l, simply do:
 *
 *	j = _fmultwanmant[w<<6|l].
 */

main(void)
{
  int		i, uplim, l, m;
  long		j;
  unsigned char	k;
  
  printf("unsigned char\t_fmultwanmant[4096] = {");
  uplim = 0x2000;
  for (i = 0; i < 0x1000; i++) {
    l = i & 63;
    m = i >> 6;
    j = ((l * m) + 48) >> 4;

    if(i != uplim - 1) {
      printf("%s%6d,", (i % 8) ? " ": "\n\t", j);
    } else {
      printf("%s%6d", (i % 8) ? " ": "\n\t", j);
    }
  }
  
  printf("\n};\n\n");
  
  exit (0);
}


