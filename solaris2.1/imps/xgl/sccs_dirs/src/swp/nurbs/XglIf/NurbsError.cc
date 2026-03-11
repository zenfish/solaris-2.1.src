/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)NurbsError.cc 1.5     92/10/23 SMI"        /* SOURCE       */

#include "NurbsError.h"

XglSwpNurbsErr::XglSwpNurbsErr()
{	
}

XglSwpNurbsErr::~XglSwpNurbsErr()
{}

void XglSwpNurbsErr::init_tessellation () 
{
}

void XglSwpNurbsErr::error(
	Xgl_nu_error_enum msg_no,
	char* , 
	char* , char*,  char* , char* )
{
   if (! do_check ()) return;
   XglNuError::error_handler (msg_no);
   
   // TODO: error processing, the mapping from nurbs internal errors
   // to di- numbers should be made more fine grained, e.g the trimming
   // errors are all mapped to the same di- number right now
   // 
   // Also, the trimming errors (XGL_NE_TRIMMING*) should be swp- errors
   // not di- errors
   // Finally, the XGL_OBJ should be changed to XGL_2D_CTX or XGL_3D_CTX

   // The current mapping is as follows :
  
   // XGL_NE_* are the possible values of msg_no

   // XGL_NE_SURF_ORDER_LT_1  maps to di-130
   // XGL_NE_SURF_ORDER_INCONSISTENT  maps to di-130
   // XGL_NE_CURV_ORDER_LT_1  maps to di-130
   // XGL_NE_CURV_ORDER_INCONSISTENT  maps to di-130
   // XGL_NE_CURV_MAX_RAT_ORDER_EXCEEDED  maps to di-130
   // XGL_NE_CURV_MAX_POLY_ORDER_EXCEEDED  maps to di-130
   // XGL_NE_SURF_MAX_RAT_ORDER_EXCEEDED  maps to di-130
   // XGL_NE_SURF_MAX_POLY_ORDER_EXCEEDED  maps to di-130
   // XGL_NE_CURV_ORDER_HIGH_FOR_DYNAM_CRIT  maps to di-130
   // XGL_NE_SURF_ORDER_HIGH_FOR_DYNAM_CRIT  maps to di-130

   // XGL_NE_SURF_NCTRL  maps to di-134
   // XGL_NE_CURV_NCTRL  maps to di-134

   // XGL_NE_SURF_KNOT_DEC maps to 	di-222
   // XGL_NE_CURV_KNOT_DEC maps to  di-222

   // XGL_NE_SURF_SIGN_WEIGHTS maps to  di-223
   // XGL_NE_CURV_SIGN_WEIGHTS maps to  di-223

   // XGL_NE_CURV_PARAM_INCONSISTENT maps to  di-224

   // XGL_NE_SURF_INVALID_FLAT_SURF maps to  di-229
   // XGL_NE_SURF_INVALID_SPHERE_SURF maps to  di-229
   // XGL_NE_SURF_INVALID_CYL_SURF maps to  di-229
   // XGL_NE_SURF_INVALID_CONE_SURF maps to  di-229


   // XGL_NE_TRIMCURVE_ORDER_LT_2 maps to di-228
   // XGL_NE_TRIMCURVE_NCTRL maps to di-228
   // XGL_NE_TRIMCURVE_ORDER_INCONSISTENT maps to di-228
   // XGL_NE_TRIMCURVE_KNOT_DEC maps to di-228
   // XGL_NE_TRIMCURVE_PARAM_INCONSISTENT maps to di-228
   // XGL_NE_TRIMCURVE_SIGN_WEIGHTS maps to di-228
   // XGL_NE_TRIMCURVE_MAX_RAT_ORDER_EXCEEDED maps to di-228
   // XGL_NE_TRIMCURVE_MAX_POLY_ORDER_EXCEEDED maps to di-228
   // XGL_NE_TRIMCURVE_OUT_OF_01 maps to di-228
   // XGL_NE_TRIMCURVE_LOOP_NOT_CONT maps to di-228
   // XGL_NE_TRIMCURVE_LOOP_DEGEN maps to di-228
   // XGL_NE_TRIMCURVE_INTERSECT maps to di-228
   // XGL_NE_TRIMCURVE_INVALID maps to di-228
   // XGL_NE_TRIMCURVE_ORDER_HIGH_FOR_DYNAM_CRIT maps to di-228


   if (msg_no == XGL_NE_INTERNAL_ERROR) {
     XGLI_DI_ERROR(sysState, "di-2", XGL_OBJ,
		   "XglSwpNurbsErr::error()", "XGL_NE_INTERNAL_ERROR");
     return;
   }
   if (msg_no >= XGL_NE_TRIMCURVE_ORDER_LT_2 &&
       msg_no <= XGL_NE_TRIMCURVE_ORDER_HIGH_FOR_DYNAM_CRIT) {
     XGLI_DI_ERROR(sysState, "di-228", XGL_OBJ, NULL, NULL);
     return;
   }
   if (msg_no == XGL_NE_CURV_ORDER_HIGH_FOR_DYNAM_CRIT ||
       XGL_NE_SURF_ORDER_HIGH_FOR_DYNAM_CRIT) {
     XGLI_DI_ERROR(sysState, "di-130", XGL_OBJ, NULL, NULL);     
     return;
   }
}

void XglSwpNurbsErr::recover(Xgl_nu_warning_enum msg_no)
{
  if (! do_check()) return;
  XglNuError::recover_handler (msg_no);
}

void XglSwpNurbsErr::panic(
    Xgl_nu_panic_enum msg_no,
    char* f, char* c1, char* c2, char* c3, char* c4)
{
   if (! do_check ()) return;
   XglNuError::panic_handler (msg_no);

   error (XGL_NE_INTERNAL_ERROR, f, c1, c2, c3, c4);
}








