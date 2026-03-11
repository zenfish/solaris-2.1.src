#ident "@(#)rec_typ.h	1.5 91/07/07 LIBSHAPES/INCLUDE SMI"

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


/*
 * rec_type.h
 *
 *        This file contains definitions for the data structures specific
 *        to the recorder raster rendering for the Shapes library.
 */

#include "sh_RAS.h"

/* recording RASTER has one more attribute than a standard RASTER */
typedef struct class_RECRAS
  {
#include "sh_RAS.ah"
  PSFILE *ras_recfile;    /* file associated with the recording */
  } *RECRASTER;
