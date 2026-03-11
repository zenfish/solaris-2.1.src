/*
 * @(#) showtile.h 2.3 90/01/18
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

extern int32	stile_magpower;
extern bool	stile_usegrid;
extern bool 	stile_showrm;

/* display types */
extern int32	stile_display;
#define stile_NULLTILE	    	0
#ifdef FULLBLOWN
#define stile_WORKTILE  	1
#define stile_FDUSTTILE 	2
#define stile_FINALTILE 	3
#define stile_EMPTYTILE	    	4
#endif /*FULLBLOWN*/
