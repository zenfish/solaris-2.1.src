/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Isqrt.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: Isqrt.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 30 13:21:07 1992 by Srikanth Subramaniam
 * Last Modified: Wed Aug 19 11:53:25 1992 by Srikanth Subramaniam
 *
 * This class uses a lookup table for computing the inverse square root
 * of a floating point number. It is used for normal and lighting
 * computation.
 *
 ************************************************************************/

#include <math.h>
#include "Isqrt.h"


Xgl_isqrt_lookup XglIsqrt::isqrt_lookup = XGL_NU_ISQRT_TABLE;
const float XGL_NU_ISQRT_EPS = 1e-30;
unsigned XglIsqrt::mant_rom[];
unsigned XglIsqrt::exp_rom[];
unsigned XglIsqrt::BITS_IN;
unsigned XglIsqrt::BITS_OUT;
unsigned XglIsqrt::TWO_TO_BI;
unsigned XglIsqrt::TWO_TO_BO;

static inline Xgl_boolean
XGL_IS_ZERO_ISQRT (float fp)
{
   return XGL_IS_LESSER (fp, XGL_NU_ISQRT_EPS);
}

		   
float
XglIsqrt::accurate_isqrt(float fp)
{
   if (XGL_IS_ZERO_ISQRT (fp)) {
       ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglIsqrt::accurate_isqrt",
		     "Zero input for Isqrt");
       return 0.;
    }
   else
       return (float) 1./::sqrt((double) fp);
}

float
XglIsqrt::accurate_sqrt(float fp)
{
   return (float) ::sqrt((double) fp);
}


void
XglIsqrt::normalize (Xgl_pt_f3d& vector)
{
    float recip_magnitude;

    recip_magnitude = isqrt(vector.x * vector.x +
			    vector.y * vector.y +
			    vector.z * vector.z);

    vector.x *= recip_magnitude;
    vector.y *= recip_magnitude;
    vector.z *= recip_magnitude;
}


void
XglIsqrt::normalize_exact (Xgl_pt_f3d& vector)
{
    float recip_magnitude;

    recip_magnitude = accurate_isqrt(vector.x * vector.x +
				     vector.y * vector.y +
				     vector.z * vector.z);

    vector.x *= recip_magnitude;
    vector.y *= recip_magnitude;
    vector.z *= recip_magnitude;
}




void 
XglIsqrt::init_inv_sqrt_table (unsigned bi, unsigned bo)
{
   unsigned i, guard, value;
   int ea, er;
   double in;
   Xgl_nu_number32 out;


   BITS_IN = (bi <= 16) ? bi : 16;
    BITS_OUT = bo;
   
    TWO_TO_BI = (1 << BITS_IN);
    TWO_TO_BO = (1 << BITS_OUT);

//    printf("\n");
//    printf("Table size: %u %u-bit words\n", 2*TWO_TO_BI, BITS_OUT);
//    printf("\n");

   /* Create mantissa table for odd exponents */
   /* 1 <= in < 2 */
   /* out = 1.0/sqrt(in/2) */
   /* sqrt(2) >= out > 1 */
   for(i = 0; i < TWO_TO_BI; i++) {
      in = 1.0 + (i+0.5)/TWO_TO_BI;
      out.f = accurate_isqrt(0.5*in);
      value = ((out.i & 0x007FFFFF) >> (23 - BITS_OUT));
      /* Round table value */
      if(BITS_OUT < 23) {
	 guard = (out.i >> (22 - BITS_OUT)) & 0x01;
	 if(guard)
	     value++;
      }
      mant_rom[i] = value << (23 - BITS_OUT);
   }

   /* Create mantissa table for even exponents */
   /* 1 <= in < 2 */
   /* out = 2.0/sqrt(in) */
   /* 2 >= out > sqrt(2) */
   for(i = 0; i < TWO_TO_BI; i++) {
      in = 1.0 + (i+0.5)/TWO_TO_BI;
      out.f = 2.0 * accurate_isqrt(in);
      value = ((out.i & 0x007FFFFF) >> (23 - BITS_OUT));
      /* Round table value */
      if(BITS_OUT < 23) {
	 guard = (out.i >> (22 - BITS_OUT)) & 0x01;
	 if(guard)
	     value++;
      }
      mant_rom[i+TWO_TO_BI] = value << (23 - BITS_OUT);
   }

   /* Create exponent table */
   for(ea = 0; ea < 256; ea++) {
      if(ea & 0x01)
	  er = ((127 - ea) >> 1) + 126;    /* Even exponent */
      else
	  er = ((126 - ea) >> 1) + 127;    /* Odd exponent */

      if(ea == 0 || ea == 255)
	  exp_rom[ea] = 0x7FFFFFFF;
      else
	  exp_rom[ea] = (er << 23) & 0x7F800000;
   }


//    static float test_table[] = {
//        0.9, 1.0, 1.1, 1.5, 1.9,
//        2.0, 2.1, 2.5, 3.0, 3.5,
//        3.9, 3.99, 3.999, 0.999, 1.0001,
//        1.999, 2.0001, 2.0e36, 1.5e-36, 0.0,
//        -1.0, -2.0, 3.4e15, 2.3e-17, 23856.1654987438756
//    };
// 
//    for(i = 0; i < 25; i++) {
//        printf("%20.12g\t%20.12g\t%20.12g\n",
// 	      test_table[i],
// 	      XglIsqrt::schlapp_inv_square_root(test_table[i]),
//               (float(1.0/::sqrt(double(test_table[i])))));
//     }
}/*end-of-init_table*/



float
XglIsqrt::sqrt (float fp)
{
   if (XGL_IS_ZERO_EPS (fp, XGL_NU_ISQRT_EPS)) return 0.;
   else
       return 1./XglIsqrt::isqrt(fp);
}




float
XglIsqrt::inv_square_root (float a)
{

   if (XGL_IS_ZERO_ISQRT (a)) {
      ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglIsqrt::accurate_isqrt",
		    "Zero input for Isqrt");
      return 0.;
   }
   
   Xgl_nu_number32 in, out;
   unsigned long mant_rom_addr;
   unsigned er, mr;

   in.f = a;

   /* Look up mantissa */
   mant_rom_addr = (in.u >> (23 - BITS_IN)) & ((TWO_TO_BI << 1) - 1);
   mr = mant_rom[mant_rom_addr];

   /* Look up exponent */
   er = exp_rom[(in.u >> 23) & 0xFF];

   out.u = er | mr;
       return(out.f);

}



float
XglIsqrt::isqrt(float fp)
{
    
    switch (isqrt_lookup) {

     case XGL_NU_ISQRT_ACCURATE:
       return accurate_isqrt(fp);

     case XGL_NU_ISQRT_TABLE:
	return XglIsqrt::inv_square_root(fp);

     default:
	 return 0.;

    }
}

