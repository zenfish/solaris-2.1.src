/*
 * @(#) line.h 2.3 90/01/18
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

/*-------------------------------------------------------------------
  	MANIPULATION OF STRAIGHT LINES
-------------------------------------------------------------------*/

/*
    Simple manipulations on lines of the form mx+ny+p
*/


/* the lines */

typedef	struct _line_fLine{
    FLOAT   m,n,p;
} line_fLine;


typedef	struct _line_iLine{
    int32   m,n,p;
} line_iLine;


typedef	struct _line_dLine{
    FLOAT   m,n,p;
} line_dLine;

/*-----------------------------------------------------------------*/
/* particular case of the above */

extern	void	line_iLineFlip(/*l*/);
/*line_iLine	*l;*/

extern	void	line_dLineFlip(/*l*/);
/*line_dLine	*l;*/

