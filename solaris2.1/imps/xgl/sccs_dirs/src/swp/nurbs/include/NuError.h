/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUERROR_H
#define _XGLI_NUERROR_H

#ident	"@(#)NuError.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuError.h	1.5	92/07/20 SMI"	/* SOURCE	*/
//


/************************************************************************
 *
 * File: NuError.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Sep 13 12:22:06 1992 by Srikanth Subramaniam
 * Last Modified: Wed Dec 11 19:08:57 1992 by Srikanth Subramaniam
 *
 * This "global" base class handles errors for NURBS.
 * It should be sub-classed to print out the correct official messages
 *
 *    Normaly the error flag is unset, and the error status is NONE.
 *    When an error occurs, the system is in NONRECOVERABLE "error" status.
 *    The calling routines will have to explicitly check the error flag to
 *    see if an error has occured.
 *    If the system manages to recover from the error, the error flag is
 *    reset, and the "error status" is set to RECOVERABLE.
 *
 *    The general rule is to recover as much as possible. Eg: If there is
 *    an error in trimming input, the system recovers by ignoring trimming.
 *    The error status is stored in the compiled form of the B-spline.
 *    Therefore, when the B-spline is tessellated, if its error status is
 *    NON-RECOVERABLE, it cannot be tessellated. If it is RECOVERABLE, then
 *    the picture drawn is not guaranteed to be fully accurate.
 *
 *    Sometimes, after generating an error, the system may decide to go
 *    in "PANIC" mode. In that case, the system clean up, and does a quick
 *    exit without returning to the calling routine.
 *
 *    NuErrorEnum.h contains enumerations of errors, warning and panic msgs
 *    NuErrorMsgs.h contains sample strings to be printed out. The official
 *    messages should be similar to these.
 *
 ************************************************************************/


#include "NuGeomUtil.h"
#include "NuGlobal.h"
#include "NuErrorEnum.h"


enum Xgl_nu_error_status { XGL_NE_NONE = 0,
			   XGL_NE_RECOVERABLE,
			   XGL_NE_NONRECOVERABLE };


class XglNuError {

 public:

   XglNuError ();
   virtual ~XglNuError ();

   // Do we have to do error checking at all?
   void set_do_check (Xgl_boolean flag) { do_check_flag = flag; }
   Xgl_boolean do_check ()              { return do_check_flag; }

   
   // Initialize before every tessellation
   virtual void init_tessellation ();
   
   // Did an error occur? Query the current error flag
   Xgl_boolean occured () { return error_flag; }
   
   // Inquire current error status of NURBS system
   Xgl_nu_error_status inq_status() { return error_status; };


   // Report an ERROR, RECOVERY or PANIC. These should be provided by the
   // the sub-class. In each case, the sub-class
   // should call the base class handler method, and then does its own
   // message printing
   
   // Report an error
   virtual void error (Xgl_nu_error_enum msg_no,
		          // Index into table of message strings
		       char *funcname,        // Internal function name
		       char *msg1 = NULL,     // Internal messages
		       char *msg2 = NULL,
		       char *msg3 = NULL,
		       char *msg4 = NULL) = 0;
   void error_handler (Xgl_nu_error_enum msg_no);

   
   // Recover from an error
   virtual void recover (Xgl_nu_warning_enum msg_no) = 0;
                          // index for external warning message
   void recover_handler (Xgl_nu_warning_enum msg_no);

   
   // Panic ... report error, clean up and get out as ASAP!
   virtual void panic (Xgl_nu_panic_enum msg_no,
		       // Index into table of external messages
		       char *funcname,        // Internal function name
		       char *msg1 = NULL,     // Internal messages
		       char *msg2 = NULL,
		       char *msg3 = NULL,
		       char *msg4 = NULL) = 0;

   void panic_handler (Xgl_nu_panic_enum msg_no);
   
   
   
 protected:

   Xgl_boolean do_check_flag; // Do error processing?
   
   Xgl_boolean error_flag;    // Set when there is an error, and reset when
                              // the system has recovered
   
   Xgl_nu_error_status error_status;  // Global error status of system.
                                   // If non-recoverable, cannot draw picture.
                                   // If recoverable, picture could be wrong

};


// More readable code: ERROR refers to global XglNuError object.

#define ERROR XglNuGlobal::error

#endif  /* _XGLI_NUERROR_H */


