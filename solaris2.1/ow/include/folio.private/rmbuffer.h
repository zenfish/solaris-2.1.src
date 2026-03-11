/*
 * @(#) rmbuffer.h 2.6 90/03/22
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

/*
    A RMBUFFER contains the definition of a sequence of rook moves derived
    from a segment between two points. Points, distances and displacements
    are all measured in grid coordinates. Each rook move sequence is restricted
    within the four cartesian quadrants. Given a strating point, ending point and
    one of the four possible directions the sequences will resemble the following
    depiction.
    

              end                   end
                |                    | 
                 --              ----
           UPLEFT  |            |   UPRIGHT
                    ---  start
                         |  |
           DOWNLEFT      |   ----- DOWNRIGHT
                    -----         |
                   |             end
                  end      
    	    	    	    
    The actual sequence is a series of moves along the X or the Y axis.
    In the case of the UPRIGHT direction, an X move is a move to the right
    and a Y move is a move upward etc. Using the convention of '0' for an 
    XMOVE and '1' for a YMOVE the rook move sequence for the UPLEFT example 
    above can be coded as '0001001' and the DOWNRIGHT example is '1000001'

*/  	    	     

#define rm_BUFFERAREASIZE   (2048)      /* > 2*seg_MAXBEZIERDIMENSION */

byte rm_bufferArea[rm_BUFFERAREASIZE];	    

#define rm_BUFFERAREAEND    (rm_bufferArea + rm_BUFFERAREASIZE)

#define rm_FINISHED 0
#define rm_YMOVE 1
#define rm_XMOVE 2

/*
    	Rook move Buffer Header definition 

        Given the starting and ending positions of the rook move sequence
        the bounding box can be calculated. Nevertheless, the bounding box
    	is stored in rook move buffer definition for ease of access
*/  

typedef struct _rm_bufferHeaderType{
    pair_iXY	startpos;   /* starting position of rook move sequence */
    pair_iXY	endpos;     /* ending position of rook move sequence */
} rm_bufferHeaderType, 
  *rm_bufferHandle;

#define rm_BUFFERHEADERSIZE 	sizeof(rm_bufferHeaderType)

/* Macros to PUT and GET information out of rook move buffers */
/* initialize byte pointer <*movesp> to sequence of rook moves */
#define rm_InitMovesp(bhdl)  ( ((byte *)bhdl + rm_BUFFERHEADERSIZE) )
#define rm_GetMove(movesp)	    (*(movesp)++)

/*
    Allocates one buffer including a header for storing rook move
    sequences in one of the four possible directions. 
    Returns pointer to allocated buffer header,
    or returns NULL if required <size> is too large for remaining buffer area
 */
extern rm_bufferHandle rm_AllocateBuffer(/* size */);
/*  int32   size;   */
