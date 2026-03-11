#ident "@(#)cmap.h	23.5 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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
 * CMAP_INT.H - Private CMAP object info
 * (This file is only included in sh_cmap.c)
 */

#ifndef _SH_CMAP_INT

extern	Unsgn8	sh_red_map[];
extern	Unsgn8	sh_green_map[];
extern	Unsgn8	sh_blue_map[];
extern	Unsgn16	sh_start_map;
extern	Unsgn16	sh_size_map;

#define	APPLY_CMAP_1(cmap, col) (Get_Col_Index(col))

#define	APPLY_CMAP_8(cmap, col) (Get_Col_Index(col))

#define	APPLY_CMAP_32(cmap, col) (Get_Col_Index(col))

#define _SH_CMAP_INT
#endif	/* _SH_CMAP_INT */

