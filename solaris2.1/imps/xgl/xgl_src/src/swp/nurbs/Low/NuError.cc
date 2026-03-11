/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuError.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuError.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Sep 13 12:22:12 1992 by Srikanth Subramaniam
 * Last Modified: Fri Jun 12 18:30:43 1992 by Srikanth Subramaniam
 *
 * Implementation of XglNuError class
 *
 ************************************************************************/

#include "NuError.h"


// 
// constructors
// 


XglNuError::XglNuError ()
  : error_status (XGL_NE_NONE), error_flag (FALSE),
    do_check_flag (TRUE)
{
}

XglNuError::~XglNuError ()
{
}



// 
// Initialize before every tessellation
// 

void
XglNuError::init_tessellation ()
{
   error_status = XGL_NE_NONE;
   error_flag = FALSE;
}




// 
// These "handler" routines are called by the sub-class, which then prints
// out the appropriate message
//

void
XglNuError::error_handler (Xgl_nu_error_enum /* msg_no */)
{
   if (! do_check()) return;
   
   // The error status become NONRECOVERABLE, and will remain so until
   // recover() is called

   error_status = XGL_NE_NONRECOVERABLE;
   error_flag = TRUE;
}


void
XglNuError::recover_handler (Xgl_nu_warning_enum /* msg_no */)
{
   if (! do_check()) return;
   
   // Recover from an error. Reset the error flag, and set the error status
   // to RECOVERABLE
   
   error_flag = FALSE;
   error_status = XGL_NE_RECOVERABLE;
}


void
XglNuError::panic_handler (Xgl_nu_panic_enum /* msg_no */)
{
   if (! do_check()) return;
   
   error_flag = TRUE;
   error_status = XGL_NE_NONRECOVERABLE;
}


