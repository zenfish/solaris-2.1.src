#ident "@(#)nosunview.c	1.2 91/08/08 LIBNPSISUN/LIBPIXRECT SMI"
 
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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  


static char *warning =
"This library used by OpenWindows in conjunction with the -nosunview option.";

nosunview()
{
    printf("SunView support is not available.\n");
    printf("OpenWindows was started with the -nosunview option.\n");
    exit(1);
}

