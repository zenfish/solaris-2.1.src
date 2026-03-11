#ident "@(#)sv_win_screenadj.c	1.2 91/07/07 LIBSUNWIN SMI"  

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
  

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#ifdef SYSV
#include <sys/types.h>
#include <sys/file.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/rect.h>
#include <sys/win_screen.h>
#include <sys/win_struct.h>

/*
 * Returns -1 if problem opening *rootname's.
 */
win_screenadj(base, neighbors, updateneighbors)
	register struct	screen *base, neighbors[SCR_POSITIONS];
	int	updateneighbors;
{
	int	numneighbors[SCR_POSITIONS], numbase, numtmp[SCR_POSITIONS];
	int	basefd, neighborfd;
	register int i, j;

	/*
	 * Initialize numneighbors
	 */
	for (i = 0; i < SCR_POSITIONS; ++i)
		numneighbors[i] = (neighbors[i].scr_rootname[0] == '\0')?
		    WIN_NULLLINK:
		    win_nametonumber(neighbors[i].scr_rootname);
	/*
	 * Set neighbors of base.
	 */
	numbase = win_nametonumber(base->scr_rootname);
	if ((basefd = open(base->scr_rootname, O_RDONLY, 0)) < 0)
		return(-1);
	(void)win_setscreenpositions(basefd, numneighbors);
	(void)close(basefd);
	/*
	 * Set base as neighbor of neighbors.
	 */
	if (updateneighbors) {
		for (i = 0; i < SCR_POSITIONS; ++i) {
			if (numneighbors[i] == WIN_NULLLINK)
				continue;
			if ((neighborfd = open(neighbors[i].scr_rootname,
			    O_RDONLY, 0)) < 0)
				return(-1);
			for (j = 0; j < SCR_POSITIONS; ++j)
				numtmp[j] = WIN_NULLLINK;
			switch (i) {
			case SCR_NORTH:
				numtmp[SCR_SOUTH] = numbase;
				break;
			case SCR_SOUTH:
				numtmp[SCR_NORTH] = numbase;
				break;
			case SCR_EAST:
				numtmp[SCR_WEST] = numbase;
				break;
			case SCR_WEST:
				numtmp[SCR_EAST] = numbase;
				break;
			}
			(void)win_setscreenpositions(neighborfd, numtmp);
			(void)close(neighborfd);
		}
	}
	return(0);
}

#endif /* SYSV */
