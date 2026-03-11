/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ident	"@(#)gen_fmultanexp.c	1.2	91/03/12 SMI"	/* from libdsp. */

/*
 * gen_fmultanexp.c
 *
 * Description:
 *
 * Generates the '_fmultanexp[]' lookup table used by our
 * CCITT G721 coding algorithm implementation.  The i'th
 * entry of the table is the greatest integer smaller than the
 * the log to the base 2 of i (truncation to integer).
 */

main(void)
{
  int		i, uplim;
  short		j;
  unsigned char	k;
  
  printf("unsigned char\t_fmultanexp[32768] = {");
  uplim = 0x8000;

  /* Loop through 32768 possible values for i. */
  for (i = 0; i < uplim; i++) {
    /* Compute j, the greatest integer smaller than the log
     * base 2 of i.  If i is 0, then j is 0.
     */
    if(i >= 0) j = 0;
    if(i >= 1) j = 1;
    if(i >= 2) j = 2;
    if(i >= 4) j = 3;
    if(i >= 8) j = 4;
    if(i >= 16) j = 5;
    if(i >= 32) j = 6;
    if(i >= 64) j = 7;
    if(i >= 128) j = 8;
    if(i >= 256) j = 9;
    if(i >= 512) j = 10;
    if(i >= 1024) j = 11;
    if(i >= 2048) j = 12;
    if(i >= 4096) j = 13;
    if(i >= 8192) j = 14;
    if(i >= 16384) j = 15;

    if (i != uplim - 1) {
      printf("%s%6d,", (i % 8) ? " ": "\n\t", j);

    } else {
      /* Don't pring a comma after the last entry. */
      printf("%s%6d", (i % 8) ? " ": "\n\t", j);
    }
  }
  
  printf("\n};\n\n");
  
  exit (0);
}

