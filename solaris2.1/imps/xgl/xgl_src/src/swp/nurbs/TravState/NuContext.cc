/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuContext.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuContext.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  2 14:26:04 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 17 17:24:30 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/


#include "NuIsoParam.h"
#include "NuContext.h"
#include "NuStepCurve.h"
#include "NuStepSurf.h"
#include "NuView.h"


XglNuContext::XglNuContext ()
{
   step_anal_curve = new XglNuStepCurve;
   step_anal_surf = new XglNuStepSurf;

   nurbsview = new XglNuView;
}


// Some inquiry functions that call pure virtual functions

XglNuContext::do_silh ()
{
   return (do_silh_edge() || incr_silh_tess());
};

XglNuContext::do_normals ()
{
   return (do_lighting() || do_silh());
};


XglNuContext::~XglNuContext ()
{
   DELETE (step_anal_curve);
   DELETE (step_anal_surf);
   DELETE (nurbsview);
}



