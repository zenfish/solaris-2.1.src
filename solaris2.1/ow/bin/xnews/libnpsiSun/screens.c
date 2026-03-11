#ifndef lint
static char sccsid[] = "@(#) screens.c 24.3 90/09/29";
#endif

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#include <server/server.h>
#include <portable/portable.h>

#include <sys/types.h>
#include <sys/time.h>
#include <values.h>
#include <ctype.h>
#include <cscript/cscript.h>
#include <cscript/cs_screene.h>

#if defined(SYSVR4) && defined(sun)
#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif

#ifndef EVQ
#include "sunosi.h"
#else
#include "sungeneric.h"
#include "evq_data.h"
#include "evq_ioctl.h"
#include "evq_input.h"

extern int vsdev;
struct neighbor nbr;
#endif

struct	pos_struct {
	int x, y;
	int fd;
};

int	neighbor[SCR_POSITIONS];
	
extern RCANVAS GlobalRoot;

set_neighbors()
{

    int i, j, max_screens;
    int north, east, south, west;
    struct pos_struct  bourghs[10];
    REF cv;

    max_screens = 0;
    for(cv = GlobalRoot->topchild; !is_ref_zero(cv);
        cv = ((RCANVAS) entity_addr(cv))->prev) {
	bourghs[max_screens].x = cs_xrelpos(cv);
	bourghs[max_screens].y = cs_yrelpos(cv);
	bourghs[max_screens].fd = osprivate(cs_screeninfo(cv))->fd;
	max_screens++;
    }
	
    for (i = 0; i < max_screens; i++) {
   	    north = east = south = west = -1;
	    for (j = 0; j < SCR_POSITIONS; j++)
			neighbor[j] = -1;
        j = 0;
	while (j < max_screens) {
			/*
			 * Skip this screen.
			 */
            if (i == j) {
                j++;
                continue;
            }
            /*
             * Figure out West / East Positions
             */
            if (bourghs[i].x < bourghs[j].x) {
				if (east != -1) {
					if (bourghs[east].x > bourghs[j].x) {
						neighbor[SCR_EAST] = bourghs[j].fd;
						east = j;
					}
				} else {
					neighbor[SCR_EAST] = bourghs[j].fd;
					east = j;
				}
            } else if (bourghs[i].x != bourghs[j].x) {
				if (west != -1) {
					if (bourghs[j].x > bourghs[west].x) {
		                neighbor[SCR_WEST] = bourghs[j].fd;
						west = j;
					}
				} else {
	                neighbor[SCR_WEST] = bourghs[j].fd;
					west = j;
				}
            }
            /*
             * Figure out North / South Positions
             */
            if (bourghs[i].y > bourghs[j].y) {
				if (north != -1) {
					if (bourghs[j].y > bourghs[north].y) {
		                neighbor[SCR_NORTH] = bourghs[j].fd;
						north = j;
					}
				} else {
	                neighbor[SCR_NORTH] = bourghs[j].fd;
					north = j;
				}
            } else if (bourghs[i].y != bourghs[j].y) {
				if (south != -1) {
					if (bourghs[j].y < bourghs[south].y) {
		                neighbor[SCR_SOUTH] = bourghs[j].fd;
						south = j;
					}
				} else {
	                neighbor[SCR_SOUTH] = bourghs[j].fd;
					south = j;
				}
            }
            j++;
	}
	if (bourghs[i].fd != -1) {
#ifndef EVQ
	    for (j = 0; j < SCR_POSITIONS; j++)
		if (neighbor[j] != -1)
		    neighbor[j] = win_fdtonumber(neighbor[j]);
	    (void)win_setscreenpositions(bourghs[i].fd, neighbor);
#else
	    nbr.id = bourghs[i].fd;
	    for (j = 0; j < SCR_POSITIONS; j++) {
	        nbr.neighbors[j] = neighbor[j];
	    }
	    if (ioctl(vsdev, EVQSETSCREEN, &nbr) == -1) {
                perror("ioctl: EVQSETSCREEN");
                return;
	    }		
#endif
	}
    }
}
