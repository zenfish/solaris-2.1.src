#pragma ident "@(#)trans.c	1.2 92/07/16 LIBTYPESCLR SMI"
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

#include    "cdefs.h"
#include    "common.h"


/*----------------------------------------------------------------*/

/*
    Construction of transformation matrices
*/

void	trans_Identity(tm)
trans_dTrans  	*tm;
{
    tm->a = tm->d = 1.0;
    tm->b = tm->c = tm->dx = tm->dy = 0.0;
}
