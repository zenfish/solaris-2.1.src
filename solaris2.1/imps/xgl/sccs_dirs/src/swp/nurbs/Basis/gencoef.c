/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident  "@(#)gencoef.c 1.1     92/05/14 SMI"        /* SOURCE       */

/*
 * This file contains routines for automatic generation of 
 * binomial tables and tables for converstion between polynomial
 * bases (Bezier -> Power, Power -> FD, Bezier -> SymPower)
 */

#include <stdio.h>

static binom[25][25];

float Power_SymPower(), Bez_SymPower();

/*
 * Calculate the binomial coef n choose k 
 */
int
Binomial(n, k)
int n, k;
{
    int res;

    if ((k < 0) || (k > n))
        res = 0;

    else if (k == 0)
       res = 1;

    else if (n == 0)
       res =  0;

    else res = binom[n-1][k] + binom[n-1][k-1];

    binom[n][k] = res;
    return res;
}

/*
 * Calculate power of a to b
 */
int
Power (a, b)
int a, b;
{
    int i, pow = 1;

    for (i = 0; i < b; i++)
	pow *= a;

    return (pow);
}

/*
 * Bezier to Power coefficient
 */
int
Bez_Power (i, j, order)
int i, j, order;
{
    int res;

    res = Binomial (order - 1, i) * Binomial (i, j);
    if ((i + j) % 2 == 0)
	return (res);
    else
	return (-res);
}

/*
 * Power to Symmetric Power coefficient
 */
float
Power_SymPower (i, j, order)
int i, j, order;
{
    if ((i > j) || (i > order-1) || (j > order-1))
        return 0.0;
    else
        return (((float) Binomial (j, i)) / ((float) Power (2, j - i)));
}

/*
 * Bezier to SymPower
 */
float
Bez_SymPower (i, j, order)
int i, j, order;
{
    int k;
    float res = 0.0;

    for (k = 0; k <= order - 1; k++) 
        res += ((float) Power_SymPower (i, k, order)) * Bez_Power (k, j, order);

    return res;
}

/*
 * Power to FD conversion
 */
int
Power_FD (i, j, order)
int i, j, order;
{
    int k, res = 0;

    if (i == 0) {
	if (j == 0)
	    return 1;
	else 
	    return 0;
    }

    if (i >= order || j >= order || i > j)
	return 0;

    for (k = 1; k <= i; k++) {
	if ((i - k) % 2 == 0)
	    res += Binomial (i, k) * Power (k, j);
	else
	    res -= Binomial (i, k) * Power (k, j);
    }
    return (res);
}

/*
 * Generate Binomial table of size order x order
 */
genBinom (order)
int order;
{
	int i, j;

	for (i = 0; i < order; i++) {
	    printf("{%d",Binomial (i, 0));
	    for (j = 1; j < order; j++)
	        printf(",%d",Binomial (i, j));
	    if (i < order - 1)
	        printf("},\n");
	    else
	        printf("}\n");
	}
}

/*
 * Generate Conversion table for specified order
 */
genCoef (order)
int order;
{
	int i, j, k;

	for (k = 1; k <= order; k++) {
	    printf("{  /* order %d */\n", k);
	    printf("  {  /* Bezier to Power */\n");
	    for (i = 0; i < order; i++) {
		printf("    {%d",Bez_Power (i, 0, k));
		for (j = 1; j < order; j++)
		    printf(",%d",Bez_Power (i, j, k));
		if (i < order - 1)
		    printf("},\n");
		else
		    printf("}\n");
	    }
	    printf("  },\n");

	    printf("  { /* Power to FD */\n");
	    for (i = 0; i < order; i++) {
		printf("    {%d",Power_FD (i, 0, k));
		for (j = 1; j < order; j++)
		    printf(",%d",Power_FD (i, j, k));
		if (i < order - 1)
		    printf("},\n");
		else
		    printf("}\n");
	    }
	    printf("  },\n");

	    printf("  { /* Bezier to SymPower */\n");
	    for (i = 0; i < order; i++) {
		printf("    {%g",Bez_SymPower (i, 0, k));
		for (j = 1; j < order; j++)
		    printf(",%g",Bez_SymPower (i, j, k));
		if (i < order - 1)
		    printf("},\n");
		else
		    printf("}\n");
	    }
	    printf("  }\n");
	    
	    if (k < order)
		printf("}, /* end order %d */\n\n", k);
	    else
		printf("} /* end order %d */\n", k);
	}
}


/*
 * Print out the how to use this program
 */
usage()
{
    printf("Usage: gencoef -b <order>   Generate Binomial table\n");
    printf("       gencoef -c <order>   Generate Conversion table\n");
    exit (1);
}

main(argc, argv)
int argc;
char *argv[];
{
    int order;

    if (argc != 3)
	usage();

    sscanf (argv[2], "%d", &order);

    if (strcmp(argv[1],"-b") == 0)
	genBinom (order);
    else if (strcmp(argv[1],"-c") == 0)
	genCoef (order);
    else
	usage();
}
