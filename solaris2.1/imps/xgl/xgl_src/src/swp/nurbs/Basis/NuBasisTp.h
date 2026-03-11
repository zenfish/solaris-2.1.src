/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUBASISTP_H
#define _XGLI_NUBASISTP_H

#pragma ident	"@(#)NuBasisTp.h	1.1	92/05/12 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuBasisTp.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun  6 17:41:47 1992 by Srikanth Subramaniam
 * Last Modified: Thu Jan  9 11:18:35 1992 by Leon Shirman
 *
 * < General description goes here > 
 *
 ************************************************************************/

//
// Type definitions and constants specific to polynomial bases
//

#include "NuThresholds.h"

// Constants


// Type definitions

enum Xgl_nu_basis_conv_tp  { XGL_NU_BEZPOW = 0,
			     XGL_NU_POWFD,
			     XGL_NU_BEZSYMPOW };

typedef float Xgl_nu_basis_conv[XGL_NU_MAX_CONV_ORD][3][XGL_NU_MAX_CONV_ORD][XGL_NU_MAX_CONV_ORD];
typedef float Xgl_nu_binomial [XGL_NU_MAX_BINOM_ORD][XGL_NU_MAX_BINOM_ORD];


#endif  /* _XGLI_NUBASISTP_H */
