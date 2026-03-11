/*
 * @(#) segment.h 2.3 90/01/18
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
    The tracing routines assume that the arcs they are given are "traceable".
    By that it is meant is that (i) they are contained in a quadrant and
    that (ii) they are contained in a bbox small enough not to overflow
    the 32-bit integer arithmetic used to trace the arcs. The first
    of the two conditions is intrinsic in the arc. The second depends
    on the implementation of the tracing code. The following two
    constants are used to determine what is small enough to be
    traceable... and they will change with different implementations
    of the segment handler.
*/

/*
    Given a <line> segment and a handle <bhdl> to a large enough rook move 
    buffer, traces the line and  fills the buffer accordingly.
*/
extern void seg_TraceLine(/* line */);
/* arc_frSegment   	    *line;  */

/*
    Given a <conic> segment that is already in a quadrant and a handle
    <bhdl> to a large enough rook move buffer, traces the conic and
    fills the buffer accordingly.
    Assumes that the conic is traceable.
*/
extern void seg_TraceConic(/* conic */);
/* arc_frSegment  	    *conic; */ 	

