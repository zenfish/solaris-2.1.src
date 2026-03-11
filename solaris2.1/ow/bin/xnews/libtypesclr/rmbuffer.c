#pragma ident "@(#)rmbuffer.c	1.2 92/07/16 LIBTYPESCLR SMI"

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
#include    "rmbuffer.h"


/*
    Allocates one buffer including a header for storing rook move
    sequences in one of the four possible directions. 
    Returns pointer to allocated buffer header,
    or returns NULL if required size is too large for remaining buffer area
 */
rm_bufferHandle rm_AllocateBuffer( size )
int32   size;
{
    if ( (size + rm_BUFFERHEADERSIZE) < rm_BUFFERAREASIZE )
        return( (rm_bufferHandle) rm_bufferArea);
    else  
        return( NULL);
}
