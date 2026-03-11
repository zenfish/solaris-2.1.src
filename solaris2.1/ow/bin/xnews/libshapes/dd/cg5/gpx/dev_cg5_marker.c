#ifndef lint
static char sccsid[] = "@(#)dev_cg5_marker.c	23.1 3/22/90 SMI";
#endif

#include	"dev_cg5.h"

void DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i2d,( cg5, scale, offset, radius, nloc, loc, TYPE ))

CG5	*cg5;
int	scale;
POINT_I2D	*offset;
POINT_I2D	*radius;
int	nloc;
register POINT_I2D	loc[];
int	TYPE;

{
	register short	*ptr;
	register int	n;

	do
	{
		DEV_CG5_IF_NO_ROOM( cg5, 8 + nloc*2 )
			DEV_CG5_FLUSH( cg5 );
		cg5->nshorts -= 8;
		ptr = cg5->buff;
		*ptr++ = CG5_MARKER_I2D;
		*ptr++ = scale;
		*ptr++ = offset->x;
		*ptr++ = offset->y;
		*ptr++ = TYPE;
		*ptr++ = radius->x;
		*ptr++ = radius->y;
		n = cg5->nshorts / 2;
		if ( n > nloc ) n = nloc;
		*ptr++ = n;
		nloc -= n;
		cg5->nshorts -= n*2;

		while ( n-- )
		{
			*ptr++ = loc->x;
			*ptr++ = loc->y;
			loc++;
		}
	} while ( nloc );
	cg5->buff = ptr;
}

void DEV_CG5_ENTRY(dev_cg5_marker_line_i2d,( cg5, scale, offset, npts, pts, mvlist, nloc, loc ))

CG5	*cg5;
int	scale;
POINT_I2D	*offset;
int	npts;
POINT_I2D	pts[];
int	mvlist[];
int	nloc;
POINT_I2D	loc[];

{
	register int	n;
	register short	*ptr;
	int	size;
	register POINT_I2D	*pts_ptr;
	int	*mvlist_ptr;

	size = 8 + npts*3;	/* Size of header and marker definition */

	do
	{
		DEV_CG5_IF_NO_ROOM( cg5, size + nloc*2 )
		{
			DEV_CG5_FLUSH( cg5 );

			/*
			 *  If there is still no room for the header and one location
			 *  we can't do it
			 */
			DEV_CG5_IF_NO_ROOM( cg5, size+2 )
				return;
		}
		cg5->nshorts -= size;
		ptr = cg5->buff;
		*ptr++ = CG5_MARKER_I2D;
		*ptr++ = scale;
		*ptr++ = offset->x;
		*ptr++ = offset->y;
		*ptr++ = CG5_MARKER_LINE;
		*ptr++ = npts;

		n = npts;
		pts_ptr = pts;
		if ( mvlist )
		{
			mvlist_ptr = mvlist;
			while ( n-- )
			{
				*ptr++ = *mvlist_ptr;
				*ptr++ = pts_ptr->x;
				*ptr++ = pts_ptr->y;
				mvlist_ptr++;
				pts_ptr++;
			}
		}
		else
		{
			while ( n-- )
			{
				*ptr++ = CG5_LINE_DRAW;
				*ptr++ = pts_ptr->x;
				*ptr++ = pts_ptr->y;
				pts_ptr++;
			}
		}
		*(ptr-3) |= CG5_TERMINATE;
		n = cg5->nshorts / 2;
		if ( n > nloc ) n = nloc;
		*ptr++ = n;
		nloc -= n;
		cg5->nshorts -= n*2;

		while ( n-- )
		{
			*ptr++ = loc->x;
			*ptr++ = loc->y;
			loc++;
		}
	} while ( nloc );
	cg5->buff = ptr;
}

void DEV_CG5_ENTRY(dev_cg5_marker_poly_i2d,( cg5, scale, offset, nbds, npts, pts, nloc, loc ))

CG5	*cg5;
int	scale;
POINT_I2D	*offset;
int	nbds;
int	npts[];
POINT_I2D	pts[];
int	nloc;
POINT_I2D	loc[];

{
	register int	n, i;
	register short	*ptr;
	int	size;

	size = 0;
	for ( i = 0; i < nbds; i++ )
		size += npts[i];

	size = 7 + nbds + size*2;

	do
	{
		DEV_CG5_IF_NO_ROOM( cg5, size + nloc*2 )
		{
			DEV_CG5_FLUSH( cg5 );

			/*
			 *  If there is still no room for the header and one location
			 *  we can't do it
			 */
			DEV_CG5_IF_NO_ROOM( cg5, size+2 )
				return;
		}
		cg5->nshorts -= size;
		ptr = cg5->buff;
		*ptr++ = CG5_MARKER_I2D;
		*ptr++ = scale;
		*ptr++ = offset->x;
		*ptr++ = offset->y;
		*ptr++ = CG5_MARKER_PGON;

		for ( n = 0; n < nbds; n++ )
		{
			*ptr++ = npts[n];
			for ( i = 0; i < npts[n]; i++ )
			{
				*ptr++ = pts[i].x;
				*ptr++ = pts[i].y;
			}
		}
		*ptr++ = 0;
		n = cg5->nshorts / 2;
		if ( n > nloc ) n = nloc;
		*ptr++ = n;
		nloc -= n;
		cg5->nshorts -= n*2;

		while ( n-- )
		{
			*ptr++ = loc->x;
			*ptr++ = loc->y;
			loc++;
		}
	} while ( nloc );
	cg5->buff = ptr;
}
void DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i3d,( cg5, scale, offset, radius, nloc, loc, TYPE ))

CG5	*cg5;
int	scale;
POINT_I3D	*offset;
POINT_I2D	*radius;
int	nloc;
register POINT_I3D	loc[];
int	TYPE;

{
	register short	*ptr;
	register int	n;

	do
	{
		DEV_CG5_IF_NO_ROOM( cg5, 9 + nloc*3 )
			DEV_CG5_FLUSH( cg5 );
		cg5->nshorts -= 9;
		ptr = cg5->buff;
		*ptr++ = CG5_MARKER_I3D;
		*ptr++ = scale;
		*ptr++ = offset->x;
		*ptr++ = offset->y;
		*ptr++ = offset->z;
		*ptr++ = TYPE;
		*ptr++ = radius->x;
		*ptr++ = radius->y;
		n = cg5->nshorts / 3;
		if ( n > nloc ) n = nloc;
		*ptr++ = n;
		nloc -= n;
		cg5->nshorts -= n*3;

		while ( n-- )
		{
			*ptr++ = loc->x;
			*ptr++ = loc->y;
			*ptr++ = loc->z;
			loc++;
		}
	} while ( nloc );
	cg5->buff = ptr;
}

void DEV_CG5_ENTRY(dev_cg5_marker_line_i3d,( cg5, scale, offset, npts, pts, mvlist, nloc, loc ))

CG5	*cg5;
int	scale;
POINT_I3D	*offset;
int	npts;
POINT_I2D	pts[];
int	mvlist[];
int	nloc;
POINT_I3D	loc[];

{
	register int	n;
	register short	*ptr;
	int	size;
	register POINT_I2D	*pts_ptr;
	int	*mvlist_ptr;

	size = 8 + npts*4;	/* Size of header and marker definition */

	do
	{
		DEV_CG5_IF_NO_ROOM( cg5, size + nloc*3 )
		{
			DEV_CG5_FLUSH( cg5 );

			/*
			 *  If there is still no room for the header and one location
			 *  we can't do it
			 */
			DEV_CG5_IF_NO_ROOM( cg5, size+3 )
				return;
		}
		cg5->nshorts -= size;
		ptr = cg5->buff;
		*ptr++ = CG5_MARKER_I3D;
		*ptr++ = scale;
		*ptr++ = offset->x;
		*ptr++ = offset->y;
		*ptr++ = offset->z;
		*ptr++ = CG5_MARKER_LINE;
		*ptr++ = npts;

		n = npts;
		pts_ptr = pts;
		if ( mvlist )
		{
			mvlist_ptr = mvlist;
			while ( n-- )
			{
				*ptr++ = *mvlist_ptr;
				*ptr++ = pts_ptr->x;
				*ptr++ = pts_ptr->y;
				*ptr++ = 0;
				mvlist_ptr++;
				pts_ptr++;
			}
		}
		else
		{
			while ( n-- )
			{
				*ptr++ = CG5_LINE_DRAW;
				*ptr++ = pts_ptr->x;
				*ptr++ = pts_ptr->y;
				*ptr++ = 0;
				pts_ptr++;
			}
		}
		*(ptr-4) |= CG5_TERMINATE;
		n = cg5->nshorts / 3;
		if ( n > nloc ) n = nloc;
		*ptr++ = n;
		nloc -= n;
		cg5->nshorts -= n*3;

		while ( n-- )
		{
			*ptr++ = loc->x;
			*ptr++ = loc->y;
			*ptr++ = loc->z;
			loc++;
		}
	} while ( nloc );
	cg5->buff = ptr;
}

void DEV_CG5_ENTRY(dev_cg5_marker_poly_i3d,( cg5, scale, offset, nbds, npts, pts, nloc, loc ))

CG5	*cg5;
int	scale;
POINT_I3D	*offset;
int	nbds;
int	npts[];
POINT_I2D	pts[];
int	nloc;
POINT_I3D	loc[];

{
	register int	n, i;
	register short	*ptr;
	int	size;

	size = 0;
	for ( i = 0; i < nbds; i++ )
		size += npts[i];

	size = 8 + nbds + size*3;

	do
	{
		DEV_CG5_IF_NO_ROOM( cg5, size + nloc*3 )
		{
			DEV_CG5_FLUSH( cg5 );

			/*
			 *  If there is still no room for the header and one location
			 *  we can't do it
			 */
			DEV_CG5_IF_NO_ROOM( cg5, size+3 )
				return;
		}
		cg5->nshorts -= size;
		ptr = cg5->buff;
		*ptr++ = CG5_MARKER_I3D;
		*ptr++ = scale;
		*ptr++ = offset->x;
		*ptr++ = offset->y;
		*ptr++ = offset->z;
		*ptr++ = CG5_MARKER_PGON;

		for ( n = 0; n < nbds; n++ )
		{
			*ptr++ = npts[n];
			for ( i = 0; i < npts[n]; i++ )
			{
				*ptr++ = pts[i].x;
				*ptr++ = pts[i].y;
				*ptr++ = 0;
			}
		}
		*ptr++ = 0;
		n = cg5->nshorts / 3;
		if ( n > nloc ) n = nloc;
		*ptr++ = n;
		nloc -= n;
		cg5->nshorts -= n*3;

		while ( n-- )
		{
			*ptr++ = loc->x;
			*ptr++ = loc->y;
			*ptr++ = loc->z;
			loc++;
		}
	} while ( nloc );
	cg5->buff = ptr;
}
