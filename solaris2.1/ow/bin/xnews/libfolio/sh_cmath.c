#ident "@(#)sh_cmath.c	23.4 91/07/06 LIBFOLIO SMI"

/* from cmath.c 1.2 89/03/10 */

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

#include "cdefs.h"
#include "common.h"

/*
    These routines are collected here for portability reasons
    and should be examined very carefully when moving the
    code to a different machine. The math functions of the
    raw machine should NOT be used, only the routines below.
*/

/* 
    rounding of a fixed point number <n> with <f> bits of fraction 
    returns result.
*/

int32	math_RoundFixedPoint(n, f)
int32	n, f;
{	    	    	    	    	    	    	    
    if ( (f) == 0 )
    	return( n );
    else if ( (f) == 1 ) {	    	    	    	    
    	if ( (n) > 0 ) 
    	    return( (((n)+1)&(~1)) );
    	else  
    	    return( ((n)&(~1)) );
    } else     	    	    	    	  
    	    return( (((n)+(1<<((f)-1)))&(~((1<<(f))-1))) );
}

int32	math_RoundFixedPointShort(n, f) 
int32	n, f;
{
    if ( (f) == 0 )
    	return( n );
    else if ( (f) == 1 ) {
    	if ( (n) > 0 )
    	     return( ((n)&(~1)) );
    	else  return( (((n)+1)&(~1)) );	  
    } else     	    	    	  
    	return( (((n)+((1<<((f)-1))-1))&(~((1<<(f))-1))) );
}

int32	math_FloorFixedPoint(n, f)
int32	n, f;
{ 	    	    	    	   
    if ( (f) == 0 )
    	return( n );
    else 
    	return( ((n)&(~((1<<(f))-1))) );
}  

int32 math_CeilingFixedPoint(n, f)  
int32	n, f;
{ 	    	    	    	    	
    if ( (f) == 0 )
    	return( n );
    else 
    	return( (((n)+((1<<(f))-1))&(~((1<<(f))-1))) );
}  

