/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ISQRT_H
#define _XGLI_ISQRT_H

#ident	"@(#)Isqrt.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)Isqrt.h	1.1	92/05/12 SMI"	/* SOURCE	*/
//


/************************************************************************
 *
 * File: Isqrt.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 13:15:56 1992 by Srikanth Subramaniam
 * Last Modified: Mon Nov 18 16:09:57 1992 by Srikanth Subramaniam
 *
 * This class uses a lookup table for computing the inverse square root
 * of a floating point number. It is used for normal and lighting
 * computation.
 *
 ************************************************************************/

// includes
#include "NuGeomUtil.h"


typedef union {
    int                 i;
    float               f;
    unsigned long       u;
} Xgl_nu_number32;

const static unsigned XGL_NU_TABLE_SIZE = 128*1024;


enum Xgl_isqrt_lookup { XGL_NU_ISQRT_ACCURATE, XGL_NU_ISQRT_TABLE };



class XglIsqrt {

 public:

   // Compute sqrt and inverse sqrt from the table
   static float    isqrt(float fp);
   static float    sqrt(float fp);

   // Accurate values
   static float    accurate_isqrt(float fp);
   static float    accurate_sqrt(float fp);

   // Normalize a vector

   static void	    normalize(Xgl_pt_f3d& vec);
   static void	    normalize_exact(Xgl_pt_f3d& vec);
   
   // Set up the look up table
   
   static void     init_inv_sqrt_table (unsigned bi, unsigned bo);
    
   static void     set_isqrt_lookup (const Xgl_isqrt_lookup val)
       { isqrt_lookup = val; };


 protected:

    static unsigned    	    mant_rom[XGL_NU_TABLE_SIZE];
    static unsigned         exp_rom[256];
    
    static Xgl_isqrt_lookup isqrt_lookup;
    
    static unsigned BITS_IN ;
    static unsigned BITS_OUT;
    static unsigned TWO_TO_BI; // = (1 << BITS_IN);
    static unsigned TWO_TO_BO; // = (1 << BITS_OUT);

    static float inv_square_root (float fp);
   
};


#endif  /* _XGLI_ISQRT_H */
