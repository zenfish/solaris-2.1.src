/*
 * @(#)arcommon.h 2.1 90/01/18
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
	The user needs to include "Cdefs.h", "common.h" and "newarchandler.h"
	before this file.
*/


/*-----------------------------------------------------------------------------*/
/*
	Finds the integer bounding box for the fixed point arc. This function will
	work if the bounding box is the one in the <frarc> itself.
*/

extern	void	arccommon_GetFrArcBBox(/*frarc,bbox*/);
/*arc_frSegment	*frarc;*/
/*bbox_iBBox		*bbox;*/

/*-----------------------------------------------------------------------------*/
