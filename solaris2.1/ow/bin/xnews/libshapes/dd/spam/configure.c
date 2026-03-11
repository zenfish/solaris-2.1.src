#ident "@(#)configure.c 1.3 91/07/08 LIBSHAPES_DD_SPAM SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 *-----------------------------------------------------------------------
 * configuration file reading
 * For now we assume a configuration file in the current directory
 * that the server is started from
 *
 * current format of the configuration file is:
 *  3 integers:
 *   number_of_bits_in_overlay
 *   number_of_overlay_colors
 *   use_24_bits
 *
 * returns 0 for success 1 for failure
 * 
 *  XXX - Need to get real configuration file in real format
 *-----------------------------------------------------------------------
 */
#include <stdio.h>

int 
smc_read_configuration(overlay_bits,num_colors,use_24)
    int *overlay_bits,*num_colors,*use_24;
{
    FILE	*file;

    if (file = fopen("c2_configuration","r")) 
      return 3!=fscanf(file,"%d %d %d",overlay_bits,num_colors,use_24);
    else
      return 1;
}

