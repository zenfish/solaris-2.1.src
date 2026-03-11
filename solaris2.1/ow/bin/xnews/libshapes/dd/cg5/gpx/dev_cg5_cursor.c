#ifndef	lint
static char sccsid[] = "@(#)dev_cg5_cursor.c	23.1 3/22/90";
#endif

#include	"dev_cg5.h"

#define	MAX_CURSOR_X	64
#define	MAX_CURSOR_Y	64

#define CURSOR_SETUP( cg5 )							\
{										\
	(cg5)->offset = DEV_CG5_ALLOC( cg5 );					\
	(cg5)->buff = OFFSET_TO_ADDRESS( cg5, (cg5)->offset );			\
	(cg5)->bound_table = (cg5)->buff;					\
	(cg5)->nshorts -= 3;	/* make sure room for EOCL/FREE */		\
}

#define	CURSOR_FREE( cg5 )							\
{										\
	*((cg5)->buff)++ = CG5_EOCL|CG5_FREEBLKS;				\
	*((cg5)->buff)++ = cg5->offset;						\
	*((cg5)->buff)++ = NBLKS;						\
	DEV_CG5_POST( cg5, ADDRESS_TO_OFFSET( cg5, (cg5)->bound_table ) );	\
	CURSOR_SETUP( cg5 );							\
}

#define	CURSOR_END( cg5 )							\
{										\
	DEV_CG5_IF_NO_ROOM( cg5, 4 )	/* check ahead */			\
		CURSOR_FREE( cg5 )						\
	else									\
	{									\
		*((cg5)->buff)++ = CG5_EOCL;					\
		DEV_CG5_POST( cg5, ADDRESS_TO_OFFSET( cg5, (cg5)->bound_table));\
		(cg5)->bound_table = (cg5)->buff;				\
		(cg5)->nshorts--;						\
	}									\
}

/*
 * allocate and initialize cursor context structure
 */
CG5_CUR	*DEV_CG5_ENTRY(dev_cg5_cursor_create,( fd ))

int	fd;

{
	register CG5_CUR	*cg5;

	if ( ( cg5 = (CG5_CUR *)malloc( sizeof( CG5_CUR ) ) ) != (CG5_CUR *)0 )
	{
		DEV_CG5_ENTRY(dev_cg5_context_host,( cg5, fd ));
		CURSOR_SETUP( cg5 );
	}
	return cg5;
}

void DEV_CG5_ENTRY(dev_cg5_cursor_enable,( cg5, flag ))

register CG5_CUR	*cg5;
int	flag;

{
	DEV_CG5_IF_NO_ROOM( cg5, 1 )
		CURSOR_FREE( cg5 );
	*(cg5->buff)++ = CG5_SET_CURSOR_ENABLE|((flag)&0xff);
	(cg5)->nshorts--;
	CURSOR_END( cg5 );
}

void DEV_CG5_ENTRY(dev_cg5_cursor_color,( cg5, f_color, b_color ))

register CG5_CUR	*cg5;
int	f_color, b_color;

{
	DEV_CG5_IF_NO_ROOM( cg5, 3 )
		CURSOR_FREE( cg5 );
	*(cg5->buff)++ = CG5_SET_CURSOR_COLOR;
	*(cg5->buff)++ = f_color;
	*(cg5->buff)++ = b_color;
	(cg5)->nshorts -= 3;
	CURSOR_END( cg5 );
}

void DEV_CG5_ENTRY(dev_cg5_cursor_position,( cg5, loc_x, loc_y ))

register CG5_CUR	*cg5;
int	loc_x, loc_y;

{
	DEV_CG5_IF_NO_ROOM( cg5, 3 )
		CURSOR_FREE( cg5 );
	*(cg5->buff)++ = CG5_SET_CURSOR_POSITION;
	*(cg5->buff)++ = loc_x;
	*(cg5->buff)++ = loc_y;
	(cg5)->nshorts -= 3;
	CURSOR_END( cg5 );
}

int DEV_CG5_ENTRY(dev_cg5_cursor_load,( cg5, w, h, shorts, image, mask ))

CG5_CUR	*cg5;  
int	w, h, shorts;
register u_short	*image, *mask;

{
	register u_short	*ptr, *p1;
	int	i, size = 5 + (2 * (h * (w + 15)/16));

	if ( ( w > MAX_CURSOR_X ) || ( h > MAX_CURSOR_Y ) )
		return 1;

	/*
	 *  quick calc on size is overhead + max width * height
	 */
	DEV_CG5_IF_NO_ROOM( cg5, size)
		CURSOR_FREE( cg5 );

	ptr = (u_short *)cg5->buff;
	*ptr++ = CG5_SET_CURSOR_IMAGE;
	*ptr++ = 0;
	*ptr++ = 0;
	*ptr++ = w;
	*ptr++ = h;

	w = ( w + 15 ) / 16;
	shorts -= w;
	p1 = ptr;
	ptr += h * w;

	while ( h-- )
	{
		i = w;

		while ( i-- )
		{
			*p1++ = *image & *mask;
			*ptr++ = ~*image & *mask;
			image++;
			mask++;
		}
		image += shorts;
		mask += shorts;
	}
	cg5->buff = (short *)ptr;
	(cg5)->nshorts -= size;
	CURSOR_END(cg5);
}
