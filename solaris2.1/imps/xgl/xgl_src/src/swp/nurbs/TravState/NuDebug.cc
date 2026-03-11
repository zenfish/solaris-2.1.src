/************************************************************************
 *
 * File: NuDebug.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Aug 13 16:09:05 1992 by Leon Shirman
 * Last Modified: Thu Aug 20 11:44:02 1992 by Srikanth Subramaniam
 *
 * Dummy functions defined bcos virtual functions cannot be defined in
 * .h files
 *
 ************************************************************************/

#pragma ident "@(#)NuDebug.cc	1.6 92/10/23 SMI"


#ifdef XGL_DBG_NURBS

// includes
#include "NuDebug.h"


XglNuDebug::~XglNuDebug ()
{
}

void
XglNuDebug::vregion_draw (XglNuVregion *)
{
}

void
XglNuDebug::vertex_draw (XglNuVertex *)
{
}
   
void
XglNuDebug::patch_bnd_draw (XglNuParamPatch *)
{
}

void
XglNuDebug::patch_subdiv_draw (XglNuParamPatch *)
{
}

void
XglNuDebug::patch_combine_draw (XglNuParamPatch *, XglNuParamPatch *)
{
}

#endif /* XGL_DBG_NURBS */
