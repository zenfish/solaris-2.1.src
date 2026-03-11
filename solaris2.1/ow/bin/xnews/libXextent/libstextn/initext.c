#ident "@(#)initext.c	24.9 91/07/06 LIBXEXTENT SMI"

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


#include <server/server.h> 	/* look here for the defines used below */
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

void
InitExtensions()
{
#ifdef OTHEREXTENSION
    OtherExtensionInit();
#endif OTHEREXTENSION
#ifdef XINPUT
    XInputExtensionInit();
#endif XINPUT
#ifdef MULTIBUF
    MultibufferExtensionInit();
#endif MULTIBUF
#ifdef SHAPEEXT
    ShapeExtensionInit();
#endif SHAPEEXT
#ifdef ALLPLANES
    AllPlanesExtensionInit();
#endif ALLPLANES
}
