#pragma ident "@(#)tilelcl.h	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *	from
 * tilelcl.h 2.3 90/01/18
 */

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


/* ----------- P O S I T I O N   D E F I N I T I O N S -----------
    see COORDINATE SYSTEMS definition in tile.h 

    Convert GRID oordinates to MEMory coordinates for marking and filling
    various representations of the tile.
    The convention for the pixel location given a point GRID(X,Y) is 
    above and to the right of the point.
*/

#define tile_NULL   0
#define tile_UP	    1
#define tile_DOWN   2
#define tile_RIGHT  3
#define tile_LEFT   4
    
#define GridToMY(y)  	    	    (tilebbox.hiy - (y) - 1)
#define GridYToFinalArrayPtr(y)  \
    (FinalArray + GridToMY(y)*tile_BITTILEWIDTHINLONGS)

/* -----------  P O S I T I O N   D E F I N I T I O N S -------------- */  
#define MEMHEIGHT	    ((int32)(tile_BITDIMENSION+4))
#define MEMWIDTHINBYTES	    ((int32)(tile_BYTETILEWIDTHINBYTES+4))
#define MEMWIDTHINLONGS	    ((int32)(tile_BYTETILEWIDTHINLONGS+1))
#define MEMAREAINLONGS	    ((int32)(MEMHEIGHT * MEMWIDTHINLONGS))

#define GridToMemX(x)			(((x) - tilebbox.lox)+1)
#define GridToMemY(y)			( tilebbox.hiy - (y) )
#define GridYToMPtr(aptr,width,y)	(aptr + (GridToMemY(y)* width))
#define GridXYToMPtr(aptr,width,x,y)	(GridYToMPtr(aptr,width,(y)) + GridToMemX(x))

#define GridYToFDHptr(y) \
	(GridYToMPtr((int8 *)FDHorMem, MEMWIDTHINBYTES, (y)) +1)
#define GridYToFDVptr(y) \
	(GridYToMPtr((int8 *)FDVerMem, MEMWIDTHINBYTES, (y)) +1)
#define GridXYToFDHptr(x,y) \
	(GridXYToMPtr((int8 *)FDHorMem, MEMWIDTHINBYTES,(x),(y)))
#define GridXYToFDVptr(x,y) \
	(GridXYToMPtr((int8 *)FDVerMem, MEMWIDTHINBYTES,(x),(y)))
#define GridYToWorkArrayPtr(y) \
	(GridYToMPtr((int8 *)WorkArray, MEMWIDTHINBYTES, (y) ) + 1)
#define GridXYToWorkArrayPtr(x,y) \
	(GridXYToMPtr((int8 *)WorkArray, MEMWIDTHINBYTES, (x), (y)))

