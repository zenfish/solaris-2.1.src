/* @(#)mm.h 2.15 89/07/25 Copyright 1988 Sun Microsystems	 */

#ifndef _nmw_mm_h
#define _nmw_mm_h

/*
 * This file includes most of the MM header files needed by any MM program.
 * It does *not* (and should not) include any of the type-specific header
 * files (mmimage.h or mmaudio.h).  Type-specific header files should be
 * included explicitly by the programmer.
 */

#include "mmport.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/file.h>
#ifdef OSK
#include <modes.h>
#else
#include <fcntl.h>
#endif
#include "mmgetopt.h"		/* The command-line parsing header file */

#include "mmfile.h"		/* MM_FILE definition */
#include "mmtype.h"		/* Mm_filetype definition */
#include "mmprops.h"		/* Mm_property definitions */
#include "mmerrno.h"		/* Macros defining error returns */
#include "mmextent.h"		/* Mm_extlist and Mm_extent definitions */

#include "mmprogs.h"		/* Externs for routines not already defined */

#ifndef TRUE
#define TRUE (1)
#endif

#ifndef FALSE
#define FALSE (0)
#endif

#endif /* ! _nmw_mm_h */
