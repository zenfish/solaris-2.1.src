/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ident	"@(#)gen_quani.c	1.3	91/03/12 SMI"	/* from libdsp. */

/*
 * gen_quani.c
 *
 * Description:
 *
 * Generates the table in the QUAN module description
 * in CCITT Recommendation G721.
 */
main(void)
{
  int		i, uplim;
  short		j;
  unsigned char	k;
  
  printf("unsigned char\t_quani[8192] = {");
  uplim = 0x1000;

  for (i = 0; i < uplim; i++) {
/*    if (i >= 0) j = 1;
    if (i >= 123) j = 2;
    if (i >= 202) j = 3;
    if (i >= 261) j = 4;
    if (i >= 310) j = 5;
    if (i >= 356) j = 6;
    if (i >= 405) j = 7;
    if (i >= 2048) j = 0;
    if (i >= 4089) j = 1; */
    if (i <= 79)
	j = 1;
    else if (i <= 177)
	j = 2;
    else if (i <= 245)
	j = 3;
    else if (i <= 299)
	j = 4;
    else if (i <= 348)
	j = 5;
    else if (i <= 399)
	j = 6;
    else if (i <= 2047)
	j = 7;
    else if (i <= 3971)
	j = 0;
    else
	j = 1;

    if (i != uplim - 1) {
      printf("%s%6d,", (i % 8) ? " ": "\n\t", j);
    } else {
      printf("%s%6d", (i % 8) ? " ": "\n\t", j);
    }
  }
  
  printf("\n};\n\n");
  
  exit (0);
}

