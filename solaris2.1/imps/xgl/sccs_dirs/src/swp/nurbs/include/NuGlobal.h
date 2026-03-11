/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSGLOBAL_H
#define _XGLI_NURBSGLOBAL_H

#ident	"@(#)NuGlobal.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NurbsGlobal.h	1.4	92/04/09 SMI"
//

/************************************************************************
 *
 * File: NuGlobal.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jul  2 14:18:06 1991 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 16:02:03 1992 by Leon Shirman
 *
 * This is a static global class for the NURBS code. The components are
 * created once when NURBS are first used. The space is freed up when the
 * graphics system exits
 *
 * This class holds all the "global" classes for the NURBS system. In an
 * MT-safe system, there will be one instance each for each thread.
 *
 * The components are all public, and can be accessed directly.
 *
 ************************************************************************/

class XglNuGenTriStrip;
class XglNuQuadMesh;
class XglNuWireFrame;
class XglNuDevice;
class XglNuContext;
class XglNuPrimitive;
class XglNuError;
class XglNuPcPatch;
class XglNuDebug;


class XglNuGlobal {

 public:

   // Open: Should be called once before the NURBS code is used
   static void open (XglNuContext *context,
		     XglNuError *error,
		     XglNuGenTriStrip *g,
		     XglNuQuadMesh *q,
		     XglNuWireFrame *w);
		     

   // Set current piecepatch. Called before compiling PiecePatch
   // This is so that system can clean up if a panic error occured.
   static void set_curr_piecepatch (XglNuPcPatch *piecepatch)
       { curr_piecepatch = piecepatch; }
   static XglNuPcPatch *inq_curr_piecepatch ()
       { return curr_piecepatch; }
   
   // Perform some intialization before every tessellation. Called for   // each tessellation
   static void init_tessellation (XglNuPcPatch *piecepatch);

   // Send the signal that we done processing
   static void finish_tessellation ();

   // Set a new NURBS device. Called when a new device is loaded.
   static void set_device (XglNuDevice *device);

   // Close: Should be called when application stops using NURBS
   static void close ();

   
   // Components

   // 1. NURBS context. This is a subset of the general graphics context
   static XglNuContext *context;

   // 2. Object that handles output of primitives
   static XglNuPrimitive *primitive;

   // 3. Object that handles error reporting, cleanup and recovery
   static XglNuError *error;

   // 4. Object that handles construction of device-specific derived classes
   static XglNuDevice *device;

#ifdef XGL_DBG_NURBS
   // 5. Object to handle debugging output (only in DEBUG mode)
   static XglNuDebug *debug;

   // In debug mode, set global classes to special derived instances
   static void set_components (XglNuContext *context1,
			       XglNuGenTriStrip *g,
			       XglNuQuadMesh *q,
			       XglNuWireFrame *w,
			       XglNuError *error1,
			       XglNuDevice *device1,
			       XglNuDebug *debug1);
#endif XGL_DBG_NURBS

 protected:

   static XglNuPcPatch *curr_piecepatch;
       
}; 



#endif  /* _XGLI_NURBSGLOBAL_H */
