#ident "@(#)sh_clrlst.h	23.3 91/07/07 LIBSHAPES/INCLUDE SMI"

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


#ifndef COLORLIST_SIZE
/*
 * Data object describing the contents of a color map.  It's just a variable
 * length array of red, green and blue values.
 */

/* A single entry in a color map */

typedef struct {
    unsigned char red,
                green,
                blue;
}           COLORLIST_ENT;

/* a list of them */
typedef struct {
    unsigned short length;	/* number of colors */
    COLORLIST_ENT color[2];	/* flexible array */
}           COLORLIST;

#define COLORLIST_SIZE(length) ((length) * sizeof (COLORLIST_ENT) \
	+ (sizeof(COLORLIST) - sizeof ((COLORLIST *)0)->color))
#endif
