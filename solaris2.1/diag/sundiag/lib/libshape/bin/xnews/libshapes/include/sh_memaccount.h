#ident "@(#)sh_memaccount.h	1.2 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * SH_MEMACCOUNT.H - User Shapes memory accounting header
 * This header is used when compiling User Shapes to compile out memory
 * accounting.
 */

#define MA_family(fam, ntypes, name)

#define MA_create(fam, type, size)

#define MA_adjust(fam, type, size)

#define MA_destroy(fam, type, size)

#define MA_describe(fam, type, name)

