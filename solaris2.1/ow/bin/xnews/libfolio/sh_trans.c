#ident "@(#)sh_trans.c	23.4 91/07/06 LIBFOLIO SMI"

/* from trans.c 2.1 90/01/18 */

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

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
