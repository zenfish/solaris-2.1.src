/*
 * @(#)tile.h 4.2 92/06/01
 *
 */
/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1989, 1987 by Sun Microsystems, Inc.      *
 *                                                           *
 *   This program is protected by Federal Copyright Law.     *
 *   No part of this program may be reproduced, stored in    *
 *   a retrieval system, translated, transcribed, or         *
 *   transmitted, in any form or by any means manual,        *
 *   electric, electronic, electro-magnetic, mechanical,     *
 *   optical, or otherwise, without prior explicit written   *
 *   permission from Sun Microsystems, Inc.                  *
 *                                                           *
 *************************************************************
 */

#ifdef COMMENT

    COORDINATE SYSTEMS:
    ------------------

    let GRID coordinates have origin at lower left corner where 
            X increases to the right and Y increases upward.
    	    This is the coordinate system used for rookmoves, bboxes etc.

    let MEMORY coordinates have origin at upper left corner where
    	    X increases to the right and Y increases downward.
    	    This is the row-major coordinate system useful when a 
    	    rectangular region is declared as contiguous memory.


    TILE DEFINITION:
    ---------------

    A tile is defined to be a square of BITDIMENSION X BITDIMENSION
    representing an equivalent area of pixels in raster space.  Once
    allocated, a tile has a specific location in raster space and
    an associated bounding box.  Any pixel within the bounding box
    of the tile belongs to this and only this tile.


    TILE HANDLER:
    ------------

    Given a specific location for the tile in raster space and rook
    move segments affecting the tile, tile handler will mark and fill
    the tile according to the current mode.  A typical calling sequence
    for a path affecting one or more tiles is as follows:

    for (each tile affected by path) {
      ...AllocateTile(...);	     allocate tile, set position and mode 
      for (each path segment) {
    	if (...TileIsTouched(...))   check if path segment affects the tile
    	    ...MarkTile(...);	     mark the tile given a rook move sequence
      }
      tileptr = ...FillTile(..);     fill tile and get pointer to it
    	...
    }

    (see below for detail on procedure calls)

    FILLING/MARKING MODES:
    --------------------
    
    The mode is a combination of the filling type and floobie dust control:
    	    FILLTYPES    	    	    	    FLOOBIE DUST TYPES
    EOFILL  - 	parity fill 	    	    NOFDUST  	- no fdust
    NZFILL  - 	non-zero winding fill	    RIGHTFDUST	- right handed
    STROKE1 -	one pixel stroking  	    LEFTFDUST	- left handed

    The possible combinations for mode [FILLTYPE/FDUST] are :
        [EOFILL/NOFDUST]
    	[EOFILL/RIGHTFDUST]
    	[EOFILL/LEFTFDUST]
        [NZFILL/NOFDUST]
    	[NZFILL/RIGHTFDUST]
    	[NZFILL/LEFTFDUST]
        [STROKE1/NOFDUST]

    EOFILL and NZFILL both mark the tile and then scanfill horizontally between
    marks according to parity fill or non-zero fill respectively. STROKE1 on the
    other hand simply marks the tile for one pixel wide stroking.
    Floobie dust control (righthanded or lefthanded) if used, helps to add
    missing pixels when EOFILL and NZFILL operations are used when filling
    paths with almost tangent contours.  The outcome of the floobie dust control
    marking is simply ORed with the outcome of the filling operations on
    a given tile to obtain the final tile.

    The following examples depict Marking and Filling for various modes listed above. 
    The actual tile position will affect the following examples in that, only pixels 
    that fall inside the bounding box of the tile will be turned on.


    [EOFILL or NZFILL]  showing marks only 
    	    	    	Upward mark is <+1> downward mark is <-1>
    	    	    	Even-odd mark present if count is odd !
    	    	    	non-zero winding mark present if count is non-zero !
    	    	    	(Filling is done by horizontal scan filling between marks)

    	    	    	:           	    
                        :   	    	    	
                        :  	    	    	
   UPRIGHT          +- - -+ 	  DOWNRIGHT	  	    	
                    |X    |X      
    +-->        +- -+     +- -+     ---+        
    |           |X            |X       |    	
    |         +-+             +-+      |    	
              |X                |X     V    	
            +-+                 +-+ 	    	
            |X                    |X 	    	
    	  +-+                     +-+	        
          |X                        |X	        
          +                         +	       
          |X                        |X       
        +-+                         +-+                   
        |X                            |X    	    
        +                             +	    	    
  ......|X                            |X ....  	    
        +                             +	    	    
        |X                            |X     	    	
        +-+                         +-+	    	    
          |X                        |X	    	    
          +                         +	    	    
          |X                       |X	    	    
          +-+                     +-+	    	    
            |X                    |X 	    	    
    ^       +-+                 +-+    |    	    
    |         |X                |X     |    	    	
    |         +-+             +-+      |    	    	
    +--         |X            |X    <--+    	    	
                +- -+     +- -+    	    	      
  UPLEFT            |X    |X     DOWNLEFT   	    	
                    +- - -+ 	    	    	    
                      :	    	    	    	
                      :	    	    	    	
                      :	    	    	    	

    [STROKE1]	   the marks for stroking is <1> as is the same for
    	    	   any direction. There is no scan filling for
    	    	   one pixel stroking.

    	    	    	:  
                        : 
                       X:X X
   UPRIGHT          +- - -+        DOWNRIGHT	
                   X|X    |  X X  
    +-->        +- -+     +- -+     ---+
    |           |X            |  X     |
    |         +-+             +-+      |
              |X                |  X   V
            +-+                 +-+
            |X                    |  X 
    	  +-+                     +-+
          |X                        |X
          +                         +
          |X                        |  X
        +-+                         +-+                   
        |X                            |X
        +                             +
  ......|X                            |X ....  
        +                             +
        |X                           X| 
        +-+                         +-+
          |X                        |X
          +                         +
          |X                       X|
          +-+                     +-+
            |X                   X|
    ^       +-+                 +-+    |
    |         |X               X|      |
    |         +-+             +-+      |
    +--         |X X       X X|     <--+
                +- -+     +- -+    	    	      
  UPLEFT            |X X X|      DOWNLEFT
                    +- - -+
                      :
                      :
                      :


    [RIGHTHANDED FLOOBIE DUST]   showing the floobie dust tile only
    	    	    	    	this tile should be ORed with the
    	    	    	    	result from NZFILL and EOFILL operations.
                       :  
                       : 
                       : 
   UPRIGHT          +- - -+       DOWNRIGHT
                    |X X  |
    +-->        +- -+     +- -+     ---+
    |           |X X          |        |
    |         +-+             +-+      |
              |X                |      V
            +-+                 +-+
            |X                    |    
    	  +-+                     +-+
          |X                        |
          +                         +
          |X                        |  
        +-+                         +-+                   
        |X                            |
        +                             +
  ......|X                            | ....  
        +                             +
        |X                            | 
        +-+                         +-+
          |X                        |
          +                         +
          |X                        |
          +-+                     +-+
            |X                    |
    ^       +-+                 +-+    |
    |         |X                |      |
    |         +-+             +-+      |
    +--         |X X          |     <--+
                +- -+     +- -+    	    	      
  UPLEFT            |X    |      DOWNLEFT
                    +- - -+
                      :
                      :
                      :


    [LEFTHANDED FLOOBIE DUST]    showing the floobie dust tile only
    	    	    	    	this tile should be ORed with the
    	    	    	    	result from NZFILL and EOFILL operations.
                       :  
                       : 
                       : 
    DOWNLEFT        +- - -+        UPLEFT
                    |  X X|
    +---        +- -+     +- -+     <--+
    |           |          X X|        |
    |         +-+             +-+      |
    V         |                X|      |
            +-+                 +-+
            |                    X|    
    	  +-+                     +-+
          |                        X|
          +                         +
          |                        X|  
        +-+                         +-+                   
        |                            X|
        +                             +
  ......|                            X| ....  
        +                             +
        |                            X| 
        +-+                         +-+
          |                        X|
          +                         +
          |                        X|
          +-+                     +-+
            |                    X|
    |       +-+                 +-+    ^
    |         |                X|      |
    |         +-+             +-+      |
    +-->        |          X X|     ---+
                +- -+     +- -+    	    	      
  DOWNRIGHT         |  X X|      UPRIGHT
                    +- - -+
                      :
                      :
                      :



#endif /*COMMENT*/

#ifdef DEBUG
extern int32 tile_debug;
#endif /*DEBUG*/


#ifdef	NEWSPLATE
#define tile_BITDIMENSIONLOG	((int32)7) /* 2^7 = 128 */
#else
#define tile_BITDIMENSIONLOG	((int32)6) /* 2^6 = 64 */
#endif	/* NEWSPLATE */
#define tile_BITDIMENSION   	((int32)(1<<tile_BITDIMENSIONLOG))

#define tile_LONGWORDDIMENSIONLOG   ((int32)(tile_BITDIMENSIONLOG-5))
#define tile_LONGWORDDIMENSION	    ((int32)(1<<tile_LONGWORDDIMENSIONLOG))

/* definitions for BYTE tiles --> byte/pixel */
#define tile_BYTETILEWIDTHINBYTES   	((int32)(tile_BITDIMENSION))
#define tile_BYTETILEWIDTHINLONGS   	((int32)(tile_BITDIMENSION/4))

/* definitions for BIT tiles --> bit/pixel */
#define tile_BITTILEWIDTHINLONGSLOG     ((int32)(tile_LONGWORDDIMENSIONLOG))
#define tile_BITTILEWIDTHINLONGS    	((int32)(tile_LONGWORDDIMENSION))
#define tile_BITTILEAREAINLONGS     	((int32)(tile_BITDIMENSION *  tile_BITTILEWIDTHINLONGS))

/* Fill types */
#define tile_NOFILL 	0	    	/* no filling */
#define tile_EOFILL  	1	    	/* parity fill */
#define	tile_NZFILL 	2	    	/* non-zero winding fill */

/* Floobie Dust	control types */
#define tile_NOFDUST 	0	    	/* no floobie dust control */
#define tile_RIGHTFDUST	1   	    	/* right handed */
#define tile_LEFTFDUST	2   	    	/* left handed */
#define tile_STROKE1 	3   	    	/* one pixel line */

extern void	tile_BootInit();
extern void	tile_StartContour();
extern void	tile_EndContour();
extern void	tile_InitandAllocate(/* origin, filltype, fdusttype */);
	/*    pair_iXY	*origin;  int32 filltype, fdusttype */
extern void	tile_MarkTile(/* bhdl */);
	/*    rm_bufferHandle 	bhdl;	*/
extern uint32 	*tile_FillTile();





