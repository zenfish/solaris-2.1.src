#ifndef lint
static char sccsid[] = "@(#)dev_cg5_clip.c	23.1 3/22/90 SMI";
#endif

/*
 *  Copyright 1988 by Sun Microsystems,  Inc.
 */

/*
 *  dev_cg5 clipping routines
 */

#include	<sys/ioctl.h>
#include	"dev_cg5.h"
#include	<sun/cg5io.h>
#include	"dev_cg5.h"

void DEV_CG5_ENTRY(dev_cg5_set_clip_start,( cg5 ))
CG5	*cg5;
{
    /*
     * syncronize to insure none of the buffers
     * are currently being processed
     */
    DEV_CG5_SYNC( cg5 );
    while (cg5->clip_index > 0)
    {
	cg5->clip_buff = OFFSET_TO_ADDRESS(cg5,cg5->clip_offset[cg5->clip_index]);
	*(cg5->clip_buff)++ = CG5_EOCL|CG5_FREEBLKS;
	*(cg5->clip_buff)++ = cg5->clip_offset[cg5->clip_index];
	*(cg5->clip_buff) = 1;
	DEV_CG5_POST( cg5, cg5->clip_offset[cg5->clip_index] );
	cg5->clip_offset[cg5->clip_index] = 0;
	cg5->clip_index--;
    }
    DEV_CG5_SET_MULTI_CLIP_START(cg5,0);
}

void DEV_CG5_ENTRY(dev_cg5_set_multi_clip_start,( cg5,n ))
CG5	*cg5;
int	n;
{
    if (cg5->clip_offset[n] == 0)
    {
        cg5->clip_offset[n] = DEV_CG5_ALLOC1(cg5);
    }
    if (cg5->clip_offset[n] != 0)
    {
	cg5->clip_buff=OFFSET_TO_ADDRESS(cg5,cg5->clip_offset[n]);
	cg5->clip_count=0;
	*(cg5->clip_buff)++ =CG5_USE_CONTEX|cg5->context;
	*(cg5->clip_buff)++ =CG5_SET_CLIP_LIST;
	cg5->bound_table=cg5->clip_buff++;
    }
}

void DEV_CG5_ENTRY(dev_cg5_set_clip_rect,( cg5,x0,y0,x1,y1 ))
CG5	*cg5;
u_short	x0,x1,y0,y1;
{
    if (cg5->clip_offset[cg5->clip_index] != 0) 
    {
	if (cg5->clip_count >= cg5->clip_max)
        {
	    DEV_CG5_SET_MULTI_CLIP_END(cg5,cg5->clip_index);
            if (cg5->clip_index < (MAX_CLIP_BUFF-1))
            {
	        cg5->clip_index++;
	    }
	    DEV_CG5_SET_MULTI_CLIP_START(cg5,cg5->clip_index);
        }
	cg5->clip_count++;
	*(cg5->clip_buff)++ =x0;
	*(cg5->clip_buff)++ =y0;
	*(cg5->clip_buff)++ =x1;
	*(cg5->clip_buff)++ =y1;
    }
}

void DEV_CG5_ENTRY(dev_cg5_set_clip_end,( cg5 ))
CG5	*cg5;
{
    DEV_CG5_SET_MULTI_CLIP_END(cg5,cg5->clip_index);
}

void DEV_CG5_ENTRY(dev_cg5_set_multi_clip_end,( cg5,n ))
CG5	*cg5;
int	n;
{
    if (cg5->clip_offset[n] != 0)
    {
	*(cg5->bound_table)=cg5->clip_count;
	*(cg5->clip_buff)++ =CG5_EOCL;
	if (n == 0)
	{
	    DEV_CG5_POST( cg5, cg5->clip_offset[0]);
	}
    }
}

