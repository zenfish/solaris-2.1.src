/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUISOPARAM_H
#define _XGLI_NUISOPARAM_H

#pragma ident	"@(#)NuIsoParam.h	1.8	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuIsoParam.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jun 20 18:56:52 1992 by Srikanth Subramaniam
 * Last Modified: Thu Jun 20 18:57:56 1992 by Srikanth Subramaniam
 *
 * This is maintained by NuPcPatch so that it transmits new iso-lines
 * to its patches only if the iso-line attributes changed
 *
 ************************************************************************/

#include "NuSmallXgl.h"

typedef struct {

   Xgl_iso_curve_placement type;
   
   int u_num;
   int v_num;
   
} Xgl_nu_iso_param;


#endif  /* _XGLI_NUISOPARAM_H */
