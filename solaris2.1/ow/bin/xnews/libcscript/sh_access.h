#ident "@(#)sh_access.h	24.2 91/07/06 LIBCSCRIPT SMI"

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
 * Useful macros for accessing shapes data structures
 */

#define ras_rowaddr(ras, Y) ( \
	Get_Raster((ras), RAS_DATA) + \
        Get_Raster((ras), RAS_LINEBYTES) * \
	          ((ras)->RAS_ORG.y - (ras)->ras_base.y + (Y)))

#define ras_xoffset(ras, X) ((ras)->RAS_ORG.x - (ras)->ras_base.x + (X))
#define ras_pixeladdr1in16(ras, x, y) (ras_rowaddr(ras, y) + (ras_xoffset(ras,x)>>4<<1))
#define ras_pixeladdr4in8(ras, x, y) (ras_rowaddr(ras, y) + (ras_xoffset(ras,x)>>1))
#define ras_pixeladdr8(ras, x, y) (ras_rowaddr(ras,y) + ras_xoffset(ras, x))
#define ras_pixeladdr24(ras, x, y) (ras_rowaddr(ras,y) + ras_xoffset(ras, x)*3)
#define ras_pixelskew1in16(ras, x) (ras_xoffset(ras,x)&0xF)
#define ras_pixelskew4in8(ras, x) (ras_xoffset(ras,x)&1)

