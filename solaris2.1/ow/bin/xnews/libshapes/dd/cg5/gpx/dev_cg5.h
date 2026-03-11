/* @(#)dev_cg5.h	23.1 3/22/90 SMI */

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ifndef	dev_cg5_DEFINED
#define	dev_cg5_DEFINED

/*
 *	dev_cg5 macro package
 */

#ifdef	PIXWIN
#include	"ident.h"
#endif
#include	<sys/types.h>
#ifdef	DEV_CG5_SUNVIEW
#include	<suntool/sunview.h>
#include	<sunwindow/rect.h>
#endif	DEV_CG5_SUNVIEW

#include	<pixrect/cg5reg.h>
#include	<pixrect/cg5cmds.h>

#ifndef	_PREFIX
#define	_PREFIX()
#endif
#undef	_CAT
#define	_CAT(a)	_PREFIX()a
#undef	DEV_CG5_ENTRY
#define	DEV_CG5_ENTRY(name,args)	_CAT(name)args

#define	OFFSET_TO_ADDRESS(cg5,offset)	((short *)((cg5)->shmem)+(offset))
#define	ADDRESS_TO_OFFSET(cg5,addr)	((int)((caddr_t)(addr)-((cg5)->shmem))>>1)

#define MAX_CLIP_BUFF	20			/* maximum number of clip buffers */
#define MIN(n,m)			(n>m)?m:n

typedef struct
{
    int	x,y;
} POINT_I2D;					/* 2d point in shorts */

typedef struct
{
    int	x,y,z;
} POINT_I3D;					/* 3d point in shorts */

typedef struct
{
    int	x,y,z,i;
} POINT_I3D_I;					/* 3d pt in shorts w/intensity */

typedef struct	_CG5
{
    short	*buff;				/* current buffer ptr */
    int		nshorts;			/* number of shorts left in buffer */
    int	offset;					/* buffer offset */
    short	nvert;				/* number of verticies in bound */
    short	total_vert;			/* total verticies */
    short	*bound_table;			/* pointer to bound table of polygon command */
    short	*pick_flag;			/* pointer to pick flag */
    short	continuation;			/* continuation flag */
    short	context;			/* context block */
    caddr_t	shmem;				/* pointer to shared memory */
    int		fd;				/* file descriptor for ioctl */
    int		ioctl_flag;			/* ioctl flag */
    int		pid;				/* process id */
    POINT_I3D	vp_offset;			/* viewport offset */
    POINT_I3D_I	save;				/* temp point save area */
    int		clip_offset[MAX_CLIP_BUFF];	/* clip block offset */
    short	*clip_buff;			/* current clip buffer ptr */
    short	clip_count;			/* number of clip rect. */
    short	max_clip;			/* max number of clip rect. */
#ifdef	DEV_CG5_SUNVIEW
    Pixwin	*pw;				/* pixwin for this window (SunView) */
    int		clip_id;			/* window clip id (SunView) */
    int		win_fd;				/* window fd (SunView) */
    Rect	win_size;			/* size of the window (SunView) */
    int		win_org_x,win_org_y;		/* origin of window (SunView) (must be int) */
#endif	DEV_CG5_SUNVIEW
    int 	clip_max;			/* maximum clip rects per buffer */
    int 	clip_index;			/* active length of clip_offset array */
    int		debug;				/* debug flag */
} CG5;

typedef CG5	CG5_CUR;			/* create cursor context type to separate user concepts */

#define	DEV_CG5_SET_DEBUG(cg5,f)	(cg5)->debug=f;

#define	NBLKS	4

/*	errors from init and create	*/
#define DEV_CG5_ERR_NO_GP		1	/* no GP */
#define DEV_CG5_ERR_NO_CONTEXT		2	/* can't allocate a context */
#define DEV_CG5_ERR_NO_MEMORY		3	/* malloc failed */
#define	DEV_CG5_ERR_MMAP		4	/* mmap failed */
#define	DEV_CG5_ERR_VERSION		5	/* ucode version mismatch */

extern int	DEV_CG5_ENTRY(dev_cg5_init,());
extern caddr_t	DEV_CG5_ENTRY(dev_cg5_init_shmem,());
extern CG5	*DEV_CG5_ENTRY(dev_cg5_create,());
extern void	DEV_CG5_ENTRY(dev_cg5_destroy,());
extern void	DEV_CG5_ENTRY(dev_cg5_inquire,());
extern void	DEV_CG5_ENTRY(dev_cg5_flush,());
extern void	DEV_CG5_ENTRY(dev_cg5_sync,());
extern int	DEV_CG5_ENTRY(dev_cg5_alloc,());
extern int	DEV_CG5_ENTRY(dev_cg5_alloc1,());
extern int	DEV_CG5_ENTRY(dev_cg5_post,());
extern int	DEV_CG5_ENTRY(dev_cg5_post_cont,());
extern void	DEV_CG5_ENTRY(dev_cg5_fill_shape,());
extern void	DEV_CG5_ENTRY(dev_cg5_fill_z_shape,());
extern void	DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i2d,());
extern void	DEV_CG5_ENTRY(dev_cg5_marker_line_i2d,());
extern void	DEV_CG5_ENTRY(dev_cg5_marker_poly_i2d,());
extern void	DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i3d,());
extern void	DEV_CG5_ENTRY(dev_cg5_marker_line_i3d,());
extern void	DEV_CG5_ENTRY(dev_cg5_marker_poly_i3d,());
extern void	DEV_CG5_ENTRY(dev_cg5_set_defaults,());
extern int	DEV_CG5_ENTRY(dev_cg5_set_texture,());
/*
 *	Cursor commands
 */
extern	CG5_CUR	*DEV_CG5_ENTRY(dev_cg5_cursor_create,());
extern	void	DEV_CG5_ENTRY(dev_cg5_cursor_enable,());
extern	void	DEV_CG5_ENTRY(dev_cg5_cursor_color,());
extern	void	DEV_CG5_ENTRY(dev_cg5_cursor_position,());
extern	int	DEV_CG5_ENTRY(dev_cg5_cursor_load,());
/*
 *	Clip commands
 */
extern void	DEV_CG5_ENTRY(dev_cg5_set_clip_start,());
extern void	DEV_CG5_ENTRY(dev_cg5_set_multi_clip_start,());
extern void	DEV_CG5_ENTRY(dev_cg5_set_clip_rect,());
extern void	DEV_CG5_ENTRY(dev_cg5_set_clip_end,());
extern void	DEV_CG5_ENTRY(dev_cg5_set_multi_clip_end,());

#define	DEV_CG5_INIT(s,error)		DEV_CG5_ENTRY(dev_cg5_init,(s,error))
#define	DEV_CG5_INIT_SHMEM(f,error)	DEV_CG5_ENTRY(dev_cg5_init_shmem,(f,error))
#define	DEV_CG5_CREATE(x,error)		DEV_CG5_ENTRY(dev_cg5_create,(x,error))
#define	DEV_CG5_DESTROY(cg5)		DEV_CG5_ENTRY(dev_cg5_destroy,(cg5))
#define	DEV_CG5_INQUIRE(cg5,item,value)	DEV_CG5_ENTRY(dev_cg5_inquire,(cg5,item,value))
#define	DEV_CG5_FLUSH(cg5)		DEV_CG5_ENTRY(dev_cg5_flush,(cg5))
#define	DEV_CG5_SYNC(cg5)		DEV_CG5_ENTRY(dev_cg5_sync,(cg5))
#define	DEV_CG5_ALLOC(cg5)		DEV_CG5_ENTRY(dev_cg5_alloc,(cg5))
#define	DEV_CG5_ALLOC1(cg5)		DEV_CG5_ENTRY(dev_cg5_alloc1,(cg5))
#define	DEV_CG5_POST(cg5,offset)	DEV_CG5_ENTRY(dev_cg5_post,(cg5,offset))
#define	DEV_CG5_POST_CONT(cg5)		DEV_CG5_ENTRY(dev_cg5_post_cont,(cg5))

#define	DEV_CG5_FILL_SHAPE(cg5)		DEV_CG5_ENTRY(dev_cg5_fill_shape,(cg5))
#define	DEV_CG5_FILL_Z_SHAPE(cg5)	DEV_CG5_ENTRY(dev_cg5_fill_z_shape,(cg5))
#define DEV_CG5_MARKER_ELLIPSE_I2D(cg5,scale,offset,radius,nloc,loc)		\
DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i2d,(cg5,scale,offset,radius,nloc,loc,CG5_MARKER_ELLIPSE))
#define DEV_CG5_MARKER_ELLIPSE_FILL_I2D(cg5,scale,offset,radius,nloc,loc)\
DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i2d,(cg5,scale,offset,radius,nloc,loc,CG5_MARKER_ELLIPSE_FILL))
#define DEV_CG5_MARKER_LINE_I2D(cg5,scale,offset,npts,pts,mvlist,nloc,loc)	\
DEV_CG5_ENTRY(dev_cg5_marker_line_i2d,(cg5,scale,offset,npts,pts,mvlist,nloc,loc))
#define DEV_CG5_MARKER_POLY_I2D(cg5,scale,offset,bnds,npts,pts,nloc,loc)	\
DEV_CG5_ENTRY(dev_cg5_marker_poly_i2d,(cg5,scale,offset,bnds,npts,pts,nloc,loc))
#define DEV_CG5_MARKER_ELLIPSE_I3D(cg5,scale,offset,radius,nloc,loc)		\
DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i3d,(cg5,scale,offset,radius,nloc,loc,CG5_MARKER_ELLIPSE))
#define DEV_CG5_MARKER_ELLIPSE_FILL_I3D(cg5,scale,offset,radius,nloc,loc)\
DEV_CG5_ENTRY(dev_cg5_marker_ellipse_i3d,(cg5,scale,offset,radius,nloc,loc,CG5_MARKER_ELLIPSE_FILL))
#define DEV_CG5_MARKER_LINE_I3D(cg5,scale,offset,npts,pts,mvlist,nloc,loc)	\
DEV_CG5_ENTRY(dev_cg5_marker_line_i3d,(cg5,scale,offset,npts,pts,mvlist,nloc,loc))
#define DEV_CG5_MARKER_POLY_I3D(cg5,scale,offset,bnds,npts,pts,nloc,loc)	\
DEV_CG5_ENTRY(dev_cg5_marker_poly_i3d,(cg5,scale,offset,bnds,npts,pts,nloc,loc))
#define	DEV_CG5_SET_DEFAULTS(cg5)	DEV_CG5_ENTRY(dev_cg5_set_defaults,(cg5))
#define	DEV_CG5_SET_TEXTURE(cg5,w,h,d,l,data)					\
DEV_CG5_ENTRY(dev_cg5_set_texture,(cg5,w,h,d,l,data))


/* INQUIRE command */
#define	DEV_CG5_INQ_MAJOR_ID	0
#define	DEV_CG5_INQ_MINOR_ID	1
#define	DEV_CG5_INQ_Z_BUFFER	2
#define	DEV_CG5_INQ_CONTEXTS	3
#define	DEV_CG5_INQ_MAX_CLIP	4

#define	DEV_CG5_IF_NO_ROOM(cg5,n)						\
    if ((n)>(cg5)->nshorts)

#define	DEV_CG5_MAKE_ROOM(cg5,n)						\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),n)							\
	DEV_CG5_FLUSH(cg5);							\
    (cg5)->nshorts -=(n);							\
}

#define	DEV_CG5_FILL(cg5,color)							\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_FILL|((color)&0xff);					\
}

#define	DEV_CG5_FILL_Z(cg5,depth)						\
{										\
    DEV_CG5_MAKE_ROOM((cg5),2);							\
    *((cg5)->buff)++ =CG5_FILL_Z;						\
    *((cg5)->buff)++ =(depth);							\
}

#define	DEV_CG5_SET_AREA_STYLE(cg5,style)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_AREA_STYLE|((style)&0xff);			\
}

#define	DEV_CG5_SET_BACKGROUND_COLOR(cg5,color)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_BACKGROUND_COLOR|((color)&0xff);			\
}

#define	DEV_CG5_SET_BIT_PLANES(cg5,planes)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_BIT_PLANES|((planes)&0xff);			\
}

#define	DEV_CG5_SET_COLOR(cg5,color)						\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_COLOR|((color)&0xff);				\
}

#define	DEV_CG5_SET_FILL_STYLE(cg5,style)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_FILL_STYLE|((style)&0xff);			\
}

#define	DEV_CG5_SET_HIDDEN_SURF(cg5,flag)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_HIDDEN_SURF|((flag)&0xff);			\
}

#define	DEV_CG5_SET_LINE_PATTERN(cg5,options,offset,pattern,length)		\
{										\
    int	i,l;									\
										\
    DEV_CG5_MAKE_ROOM((cg5),CG5_PAT_MAX_SIZE+4);				\
    *((cg5)->buff)++ =CG5_SET_LINE_PATTERN;					\
    *((cg5)->buff)++ =options;							\
    *((cg5)->buff)++ =offset;							\
    if ((l=(length)) > 0)							\
    {										\
	if (l>CG5_PAT_MAX_SIZE)							\
	    l=CG5_PAT_MAX_SIZE;							\
	for (i=0;i<length;i++)							\
	    *((cg5)->buff)++=pattern[i];					\
    }										\
    else									\
    {										\
	for (i=0;i<CG5_PAT_MAX_SIZE;i++)					\
	{									\
	    if ((*((cg5)->buff)=pattern[i])<=0)					\
	        break;								\
	    else								\
	        (cg5)->buff++;							\
	}									\
    }										\
    *((cg5)->buff)++ =0;							\
}

#define	DEV_CG5_SET_LINE_SIZE(cg5,width)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),2);							\
    *((cg5)->buff)++ =CG5_SET_LINE_SIZE;					\
    *((cg5)->buff)++ =width;							\
}

#define	DEV_CG5_SET_LINE_STYLE(cg5,style)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_LINE_STYLE|((style)&0xff);			\
}

#define	DEV_CG5_SET_ROP(cg5,rop)						\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_ROP|((rop)&0xff);					\
}

#define	DEV_CG5_SET_SHADE(cg5,mode)						\
{										\
    DEV_CG5_MAKE_ROOM((cg5),1);							\
    *((cg5)->buff)++ =CG5_SET_SHADE|((mode)&0xff);				\
}

#define	DEV_CG5_SET_TEXTURE_ORIGIN(cg5,x,y)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),3);							\
    *((cg5)->buff)++ =CG5_SET_TEXTURE_ORIGIN;					\
    *((cg5)->buff)++ =x;							\
    *((cg5)->buff)++ =y;							\
}

#define	DEV_CG5_SET_VP_OFFSET(cg5,x,y,z)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),4);							\
    *((cg5)->buff)++ =CG5_SET_VP_OFFSET;					\
    *((cg5)->buff)++ =x;							\
    *((cg5)->buff)++ =y;							\
    *((cg5)->buff)++ =z;							\
}

#define DEV_CG5_LINE_I2D(cg5)							\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),7)							\
	DEV_CG5_FLUSH(cg5);							\
    (cg5)->nshorts -=2;								\
    (cg5)->nvert=0; 								\
    *((cg5)->buff)++ =CG5_LINE_I2D;						\
    (cg5)->bound_table=(cg5)->buff++;		/* coord count		*/	\
}
 
#define DEV_CG5_LINE_MOVE_I2D(cg5,x,y)						\
{										\
    if ((cg5)->nvert)				/* see if not 1st coord	*/	\
    {										\
	*((cg5)->bound_table)=(cg5)->nvert;	/* write out count 	*/	\
	DEV_CG5_IF_NO_ROOM((cg5),4)		/* room for cnt,x,y,term*/	\
	{									\
	    (cg5)->nshorts--;							\
	    *((cg5)->buff)++ =0;		/* terminate char	*/	\
	    DEV_CG5_FLUSH(cg5);							\
	    (cg5)->nshorts -=2;							\
	    *((cg5)->buff)++ =CG5_LINE_I2D;					\
	    (cg5)->bound_table=(cg5)->buff++;	/* coord count		*/	\
	}									\
	else									\
	{									\
	    (cg5)->nshorts--;							\
	    (cg5)->bound_table=(cg5)->buff++;	/* coord count		*/	\
	}									\
    }										\
						/* if first pt,memory	*/	\
						/* has been checked in  */	\
						/* line command,do not	*/	\
						/* need to here.	*/	\
    (cg5)->nshorts -=2;				/* decrement avail cnt	*/	\
    (cg5)->nvert=1; 								\
    *((cg5)->buff)++ =x;			/* write x value	*/	\
    *((cg5)->buff)++ =y;			/* write y value	*/	\
}

#define DEV_CG5_LINE_DRAW_I2D(cg5,X,Y)						\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),3)							\
    {										\
	(cg5)->save.x=*((cg5)->buff-2);						\
	(cg5)->save.y=*((cg5)->buff-1);						\
	DEV_CG5_LINE_END(cg5);			/* write out count & term */	\
	DEV_CG5_FLUSH(cg5);							\
	(cg5)->nshorts -=4;							\
	*((cg5)->buff)++ =CG5_LINE_I2D;						\
	(cg5)->bound_table=(cg5)->buff++;	/* coord count		*/	\
	(cg5)->nvert=1;								\
	*((cg5)->buff)++ =(cg5)->save.x;					\
	*((cg5)->buff)++ =(cg5)->save.y;					\
    }										\
    (cg5)->nvert++; 								\
    (cg5)->nshorts -=2;				/* decrement avail cnt	*/	\
    *((cg5)->buff)++ =X;			/* write x value	*/	\
    *((cg5)->buff)++ =Y;			/* write y value	*/	\
}
 
#define DEV_CG5_LINE_I3D(cg5)							\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),9)							\
	DEV_CG5_FLUSH(cg5);							\
    (cg5)->nvert=0;								\
    (cg5)->nshorts -=2;								\
    *((cg5)->buff)++ =CG5_LINE_I3D;						\
    (cg5)->bound_table=(cg5)->buff++;		/* coord count		*/	\
}
 
#define DEV_CG5_LINE_MOVE_I3D(cg5,x,y,z)					\
{										\
    if ((cg5)->nvert)				/* see if 1st coord	*/	\
    {										\
	*((cg5)->bound_table)=(cg5)->nvert;	/* write out count 	*/	\
	DEV_CG5_IF_NO_ROOM((cg5),5)		/* room for cnt,x,y,term*/	\
	{									\
	    (cg5)->nshorts--;							\
	    *((cg5)->buff)++ =0;		/* terminate char	*/	\
	    DEV_CG5_FLUSH(cg5);							\
	    (cg5)->nshorts -=2;							\
	    *((cg5)->buff)++ =CG5_LINE_I3D;					\
	    (cg5)->bound_table=(cg5)->buff++;	/* coord count		*/	\
	}									\
	else									\
	{									\
	    (cg5)->nshorts--;							\
	    (cg5)->bound_table=(cg5)->buff++;	/* coord count		*/	\
	}									\
    }										\
    (cg5)->nshorts -=3;				/* decrement avail cnt	*/	\
    (cg5)->nvert=1; 								\
    *((cg5)->buff)++ =x;			/* write x value	*/	\
    *((cg5)->buff)++ =y;			/* write y value	*/	\
    *((cg5)->buff)++ =z;			/* write z value	*/	\
}

#define DEV_CG5_LINE_DRAW_I3D(cg5,X,Y,Z)					\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),4)							\
    {										\
	(cg5)->save.x=*((cg5)->buff-3);						\
	(cg5)->save.y=*((cg5)->buff-2);						\
	(cg5)->save.z=*((cg5)->buff-1);						\
	DEV_CG5_LINE_END(cg5);			/* write out count & term */	\
	DEV_CG5_FLUSH(cg5);							\
	(cg5)->nshorts -=5;							\
	*((cg5)->buff)++ =CG5_LINE_I3D;						\
	(cg5)->bound_table=(cg5)->buff++;	/* coord count		*/	\
	*((cg5)->buff)++ =(cg5)->save.x;					\
	*((cg5)->buff)++ =(cg5)->save.y;					\
	*((cg5)->buff)++ =(cg5)->save.z;					\
	(cg5)->nvert=1;								\
    }										\
    (cg5)->nvert++; 								\
    (cg5)->nshorts -=3;								\
    *((cg5)->buff)++ =X;			/* write x value	*/	\
    *((cg5)->buff)++ =Y;			/* write y value	*/	\
    *((cg5)->buff)++ =Z;			/* write z value	*/	\
}

#define DEV_CG5_LINE_END(cg5)							\
{										\
    *((cg5)->bound_table)=(cg5)->nvert;		/* write out count & term */	\
    (cg5)->nshorts--;								\
    *((cg5)->buff)++ =0;			/* terminate char	*/	\
}

#define	DEV_CG5_POLY_I2D(cg5)							\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),100)						\
	DEV_CG5_FLUSH(cg5);							\
    (cg5)->nshorts -=2;								\
    *((cg5)->buff)++ =CG5_PGON_I2D;						\
    (cg5)->bound_table=(cg5)->buff++;						\
    (cg5)->nvert=0;								\
    (cg5)->total_vert=0;							\
    (cg5)->continuation=0;							\
}

#define	DEV_CG5_POLY_VERTEX_I2D(cg5,X,Y)					\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),3)							\
    {										\
	if ((cg5)->nvert)							\
	{									\
	    *((cg5)->bound_table)=(cg5)->nvert;					\
	    (cg5)->total_vert +=(cg5)->nvert;					\
	}									\
	else									\
	    (cg5)->buff--;							\
	*((cg5)->buff)++ =CG5_PGON_CONTINUE;					\
	(cg5)->save.x=*((cg5)->buff-3);						\
	(cg5)->save.y=*((cg5)->buff-2);						\
	(cg5)->continuation=1;							\
	DEV_CG5_POST_CONT(cg5);							\
	(cg5)->nshorts -=4;							\
	*((cg5)->buff)++ =CG5_PGON_I2D;						\
	(cg5)->bound_table=(cg5)->buff++;					\
	(cg5)->nvert=1;								\
	*((cg5)->buff)++ =(cg5)->save.x;					\
	*((cg5)->buff)++ =(cg5)->save.y;					\
    }										\
    (cg5)->nvert++;								\
    (cg5)->nshorts -=2;								\
    *((cg5)->buff)++ =X;							\
    *((cg5)->buff)++ =Y;							\
}

#define	DEV_CG5_POLY_P3D(cg5,n,ptr,A,B,C,D)					\
{										\
    DEV_CG5_MAKE_ROOM((cg5),((n+1)*2)+10)					\
    *((cg5)->buff)++ =(98<<8) /* CG5_PGON_P3D */;				\
    *((cg5)->buff)++ =(ptr)->x;							\
    *((cg5)->buff)++ =(ptr)->y;							\
    *((cg5)->buff)++ =(((A)*((ptr)->x)+(B)*((ptr)->y)+(D))/(-(C)));		\
    *((int *)((cg5)->buff))++ =(((-(A))*65536)/(C));				\
    *((int *)((cg5)->buff))++ =(((-(B))*65536)/(C));				\
    *((cg5)->buff)++ =(n)+1;							\
    {										\
	int i;									\
										\
	for(i=n;i>0;i--)							\
	{									\
		*((cg5)->buff)++ =(ptr)->x;					\
		*((cg5)->buff)++ =(ptr)->y;					\
		(ptr)++;							\
	}									\
	*((cg5)->buff)++ =((ptr)-(n))->x;					\
	*((cg5)->buff)++ =((ptr)-(n))->y;					\
    }										\
    *((cg5)->buff)++ =CG5_PGON_DRAW;						\
}

#define	DEV_CG5_POLY_I3D(cg5)							\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),100)						\
	DEV_CG5_FLUSH(cg5);							\
    (cg5)->nshorts -=2;								\
    *((cg5)->buff)++ =CG5_PGON_I3D;						\
    (cg5)->bound_table=(cg5)->buff++;						\
    (cg5)->nvert=0;								\
    (cg5)->total_vert=0;							\
    (cg5)->continuation=0;							\
}


#define	DEV_CG5_POLY_VERTEX_I3D(cg5,X,Y,Z)					\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),4)							\
    {										\
	*((cg5)->bound_table)=(cg5)->nvert;					\
	(cg5)->total_vert +=(cg5)->nvert;					\
	*((cg5)->buff)++ =CG5_PGON_CONTINUE;					\
	(cg5)->save.x=*((cg5)->buff-4);						\
	(cg5)->save.y=*((cg5)->buff-3);						\
	(cg5)->save.z=*((cg5)->buff-2);						\
	(cg5)->continuation=1;							\
	DEV_CG5_POST_CONT(cg5);							\
	(cg5)->nshorts -=5;							\
	*((cg5)->buff)++ =CG5_PGON_I3D;						\
	(cg5)->bound_table=(cg5)->buff++;					\
	(cg5)->nvert=1;								\
	*((cg5)->buff)++ =(cg5)->save.x;					\
	*((cg5)->buff)++ =(cg5)->save.y;					\
	*((cg5)->buff)++ =(cg5)->save.z;					\
    }										\
    (cg5)->nvert++;								\
    (cg5)->nshorts -=3;								\
    *((cg5)->buff)++ =X;							\
    *((cg5)->buff)++ =Y;							\
    *((cg5)->buff)++ =Z;							\
}

#define	DEV_CG5_POLY_I3D_I(cg5)							\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),100)						\
	DEV_CG5_FLUSH(cg5);							\
    (cg5)->nshorts -=2;								\
    *((cg5)->buff)++ =CG5_PGON_I3D_I;						\
    (cg5)->bound_table=(cg5)->buff++;						\
    (cg5)->nvert=0;								\
    (cg5)->total_vert=0;							\
    (cg5)->continuation=0;							\
}


#define	DEV_CG5_POLY_VERTEX_I3D_I(cg5,X,Y,Z,I)					\
{										\
    DEV_CG5_IF_NO_ROOM((cg5),5)							\
    {										\
	*((cg5)->bound_table)=(cg5)->nvert;					\
	(cg5)->total_vert +=(cg5)->nvert;					\
	*((cg5)->buff)++ =CG5_PGON_CONTINUE;					\
	(cg5)->save.x=*((cg5)->buff-5);						\
	(cg5)->save.y=*((cg5)->buff-4);						\
	(cg5)->save.z=*((cg5)->buff-3);						\
	(cg5)->save.i=*((cg5)->buff-2);						\
	(cg5)->continuation=1;							\
	DEV_CG5_POST_CONT(cg5);							\
	(cg5)->nshorts -=6;							\
	*((cg5)->buff)++ =CG5_PGON_I3D_I;					\
	(cg5)->bound_table=(cg5)->buff++;					\
	(cg5)->nvert=1;								\
	*((cg5)->buff)++ =(cg5)->save.x;					\
	*((cg5)->buff)++ =(cg5)->save.y;					\
	*((cg5)->buff)++ =(cg5)->save.z;					\
	*((cg5)->buff)++ =(cg5)->save.i;					\
    }										\
    (cg5)->nvert++;								\
    (cg5)->nshorts -=4;								\
    *((cg5)->buff)++ =X;							\
    *((cg5)->buff)++ =Y;							\
    *((cg5)->buff)++ =Z;							\
    *((cg5)->buff)++ =I;							\
}

#define	DEV_CG5_POLY_BOUND(cg5)							\
{										\
    if ((cg5)->nvert)								\
    {										\
	*((cg5)->bound_table)=(cg5)->nvert;					\
	(cg5)->total_vert +=(cg5)->nvert;					\
	(cg5)->nshorts--;							\
	(cg5)->bound_table=(cg5)->buff++;					\
	(cg5)->nvert=0;								\
    }										\
}

#define	DEV_CG5_POLY_END(cg5)							\
{										\
    *((cg5)->bound_table)=(cg5)->nvert;						\
    (cg5)->total_vert +=(cg5)->nvert;						\
    (cg5)->nshorts--;								\
    *((cg5)->buff)++ =CG5_PGON_DRAW;						\
    if ((cg5)->continuation)							\
    {										\
	(cg5)->continuation=0;							\
	DEV_CG5_POST_CONT(cg5);							\
    }										\
}

#define	DEV_CG5_POLY_ABORT(cg5)							\
{										\
    *((cg5)->bound_table)=(cg5)->nvert;						\
    (cg5)->nshorts--;								\
    *((cg5)->buff)++ =CG5_PGON_ABORT;						\
    if ((cg5)->continuation)							\
    {										\
	(cg5)->continuation=0;							\
	DEV_CG5_POST_CONT(cg5);							\
    }										\
}

#define	DEV_CG5_RASTER(cg5,offset_x,offset_y,x0,y0,x1,y1)			\
{										\
    DEV_CG5_MAKE_ROOM((cg5),8);							\
    *((cg5)->buff)++ =CG5_RASTER;						\
    *((cg5)->buff)++ =offset_x;							\
    *((cg5)->buff)++ =offset_y;							\
    *((cg5)->buff)++ =1;							\
    *((cg5)->buff)++ =x0;							\
    *((cg5)->buff)++ =y0;							\
    *((cg5)->buff)++ =x1;							\
    *((cg5)->buff)++ =y1;							\
}

#define	DEV_CG5_RASTER_BEGIN(cg5,offset_x,offset_y)				\
    DEV_CG5_IF_NO_ROOM((cg5),8)							\
        DEV_CG5_FLUSH((cg5));							\
    {										\
	(cg5)->nshorts -=4;							\
	*((cg5)->buff)++ =CG5_RASTER;						\
	*((cg5)->buff)++ =offset_x;						\
	*((cg5)->buff)++ =offset_y;						\
	(cg5)->bound_table=((cg5)->buff)++;					\
	(cg5)->nvert = 0;							\
    }

#define	DEV_CG5_RASTER_RECT(cg5,x0,y0,x1,y1)					\
	DEV_CG5_IF_NO_ROOM((cg5),4)						\
	{									\
	    short xoff, yoff;							\
										\
	    xoff = *(((cg5)->bound_table)-2);					\
	    yoff = *(((cg5)->bound_table)-1);					\
	    *((cg5)->bound_table)=(cg5)->nvert;					\
	    DEV_CG5_FLUSH((cg5));						\
	    (cg5)->nshorts -=4;							\
	    *((cg5)->buff)++ =CG5_RASTER;					\
	    *((cg5)->buff)++ =xoff;						\
	    *((cg5)->buff)++ =yoff;						\
	    (cg5)->bound_table=((cg5)->buff)++;					\
	    (cg5)->nvert = 0;							\
	}									\
	(cg5)->nvert++;								\
	(cg5)->nshorts -=4;							\
	*((cg5)->buff)++ =x0;							\
	*((cg5)->buff)++ =y0;							\
	*((cg5)->buff)++ =x1;							\
	*((cg5)->buff)++ =y1;

#define	DEV_CG5_RASTER_END(cg5)							\
    {										\
	*((cg5)->bound_table)=(cg5)->nvert;					\
    }

#define	DEV_CG5_GLYPH(cg5,x0,y0,w,h,ptr,lb)					\
{										\
    int numshorts,i,j;								\
    char *rowptr;								\
    short *bitptr;								\
										\
    numshorts = (((w)+15)>>4);							\
    DEV_CG5_MAKE_ROOM((cg5),(numshorts*(h)) + 5);				\
    *((cg5)->buff)++ =CG5_GLYPH;						\
    *((cg5)->buff)++ =x0;							\
    *((cg5)->buff)++ =y0;							\
    *((cg5)->buff)++ =w;							\
    *((cg5)->buff)++ =h;							\
    for(rowptr=(char *)(ptr),j=(h);j>0;rowptr+=(lb),j--)			\
	for(i=numshorts,bitptr=(short *)rowptr;i>0;i--)				\
	    *((cg5)->buff)++ =*bitptr++;					\
}

#define	DEV_CG5_SHAPE(cg5,x0,y0,x1,y1)						\
{										\
    DEV_CG5_MAKE_ROOM((cg5),6);							\
    *((cg5)->buff)++ =CG5_SHAPE;						\
    *((cg5)->buff)++ =1;							\
    *((cg5)->buff)++ =x0;							\
    *((cg5)->buff)++ =y0;							\
    *((cg5)->buff)++ =x1;							\
    *((cg5)->buff)++ =y1;							\
}

#define	DEV_CG5_SHAPE_BEGIN(cg5)						\
    DEV_CG5_IF_NO_ROOM((cg5),6)							\
        DEV_CG5_FLUSH((cg5));							\
    {										\
	(cg5)->nshorts -=2;							\
	*((cg5)->buff)++ =CG5_SHAPE;						\
	(cg5)->bound_table=((cg5)->buff)++;					\
	(cg5)->nvert = 0;

#define	DEV_CG5_SHAPE_RECT(cg5,x0,y0,x1,y1)					\
	DEV_CG5_IF_NO_ROOM((cg5),4)						\
	{									\
	    *((cg5)->bound_table)=(cg5)->nvert;					\
	    DEV_CG5_FLUSH((cg5));						\
	    (cg5)->nshorts -=2;							\
	    *((cg5)->buff)++ =CG5_SHAPE;					\
	    (cg5)->bound_table=((cg5)->buff)++;					\
	    (cg5)->nvert = 0;							\
	}									\
	(cg5)->nvert++;								\
	(cg5)->nshorts -=4;							\
	*((cg5)->buff)++ =x0;							\
	*((cg5)->buff)++ =y0;							\
	*((cg5)->buff)++ =x1;							\
	*((cg5)->buff)++ =y1;

#define	DEV_CG5_SHAPE_END(cg5)							\
	*((cg5)->bound_table)=(cg5)->nvert;					\
    }

#define	DEV_CG5_TRIANGLE_I3_I(cg5,x0,y0,z0,i0,x1,y1,z1,i1,x2,y2,z2,i2)		\
{										\
    DEV_CG5_MAKE_ROOM((cg5),14);						\
    *((cg5)->buff)++ =99<<8;			/* CG5_TRIANGLE_I3D_I */	\
    *((cg5)->buff)++ =x0;							\
    *((cg5)->buff)++ =y0;							\
    *((cg5)->buff)++ =z0;							\
    *((cg5)->buff)++ =i0;							\
    *((cg5)->buff)++ =x1;							\
    *((cg5)->buff)++ =y1;							\
    *((cg5)->buff)++ =z1;							\
    *((cg5)->buff)++ =i1;							\
    *((cg5)->buff)++ =x2;							\
    *((cg5)->buff)++ =y2;							\
    *((cg5)->buff)++ =z2;							\
    *((cg5)->buff)++ =i2;							\
    *((cg5)->buff)++ =0;							\
}

#define	DEV_CG5_LINE_2D(cg5,nvert,pts)						\
{										\
    while ((nvert)>0)								\
    {										\
	int	n;								\
										\
	DEV_CG5_MAKE_ROOM((cg5),4);						\
	*((cg5)->buff)++ =CG5_LINE_I2D;						\
	*((cg5)->buff)++ =nvert;						\
	*((cg5)->buff)++ =(pts)->x;						\
	*((cg5)->buff)++ =(pts)->y;						\
										\
	n=(cg5)->nshorts / 3;							\
										\
	if (n>(nvert))								\
	    n=(nvert);								\
	*((cg5)->buff - 3)=n;							\
										\
	(nvert) -=n;								\
	(cg5)->nshorts -=n*3;							\
										\
	while(--n>0)								\
	{									\
	    (pts)++;								\
	    *((cg5)->buff)++ =(pts)->x;						\
	    *((cg5)->buff)++ =(pts)->y;						\
	}									\
	*((cg5)->buff)++ =0;							\
    }										\
}

#define	DEV_CG5_LINE_3D(cg5,nvert,pts)						\
{										\
    int	n;									\
										\
    while ((nvert)>0)								\
    {										\
	DEV_CG5_MAKE_ROOM((cg5),5);						\
	*((cg5)->buff)++ =CG5_LINE_I3D;						\
	*((cg5)->buff)++ =nvert;						\
	*((cg5)->buff)++ =(pts)->x;						\
	*((cg5)->buff)++ =(pts)->y;						\
	*((cg5)->buff)++ =(pts)->z;						\
										\
	n=(cg5)->nshorts / 4;							\
										\
	if (n>(nvert))								\
	    n=(nvert);								\
	*((cg5)->buff - 4)=n;							\
										\
	(nvert) -=n;								\
	(cg5)->nshorts -=n*4;							\
										\
	while(--n>0)								\
	{									\
	    (pts)++;								\
	    *((cg5)->buff)++ =(pts)->x;						\
	    *((cg5)->buff)++ =(pts)->y;						\
	    *((cg5)->buff)++ =(pts)->z;						\
	}									\
	*((cg5)->buff)++ =0;							\
    }										\
}

/*
 *	Cursor commands
 */
#define	DEV_CG5_CURSOR_CREATE(fd)	DEV_CG5_ENTRY(dev_cg5_cursor_create,(fd))

#define	DEV_CG5_CURSOR_ENABLE(cg5,flag) DEV_CG5_ENTRY(dev_cg5_cursor_enable,(cg5,flag))

#define	DEV_CG5_CURSOR_COLOR(cg5,fg,bg)	DEV_CG5_ENTRY(dev_cg5_cursor_color,(cg5,fg,bg))

#define	DEV_CG5_CURSOR_POSITION(cg5,x,y)	DEV_CG5_ENTRY(dev_cg5_cursor_position,(cg5,x,y))

#define	DEV_CG5_CURSOR_LOAD(cg5,w,h,s,i,m)	DEV_CG5_ENTRY(dev_cg5_cursor_load,(cg5,w,h,s,i,m))

/*
 *	Clip commands
 */
#define	DEV_CG5_SET_CLIP_START( cg5 )			DEV_CG5_ENTRY(dev_cg5_set_clip_start,( cg5 ))
#define	DEV_CG5_SET_MULTI_CLIP_START( cg5,n )		DEV_CG5_ENTRY(dev_cg5_set_multi_clip_start,( cg5,n ))
#define	DEV_CG5_SET_CLIP_RECT( cg5,x0,y0,x1,y1 )	DEV_CG5_ENTRY(dev_cg5_set_clip_rect,( cg5,x0,y0,x1,y1 ))
#define	DEV_CG5_SET_CLIP_END( cg5 )			DEV_CG5_ENTRY(dev_cg5_set_clip_end,( cg5 ))
#define	DEV_CG5_SET_MULTI_CLIP_END( cg5,n )		DEV_CG5_ENTRY(dev_cg5_set_multi_clip_end,( cg5,n ))

/*
 *	Pick commands
 */
#define	DEV_CG5_CLEAR_PICK(cg5)							\
{										\
    DEV_CG5_MAKE_ROOM(cg5,1);							\
    *((cg5)->buff)++ =CG5_CLEAR_PICK;						\
}

/*
 *  This is a strange command. When this command is flushed DEV_CG5_FLUSH
 *  will post the buffer with a no-FREEBLKS end of commands. It will then
 *  wait on the pick flag going to zero. It then returns and we can return
 *  the address of the pick information structure (one short after the
 *  pick flag).  Note the FLUSH reuses this buffer which means that posting
 *  new commands may(will) trash the pick information.
 */
#define	DEV_CG5_GET_PICK(cg5,n,ptr)						\
{										\
    DEV_CG5_MAKE_ROOM(cg5,2 + n*7);						\
    *((cg5)->buff)++ =CG5_GET_PICK|(n&0xff);					\
    (cg5)->pick_flag=(cg5)->buff;						\
    *((cg5)->buff)++ =1;							\
    DEV_CG5_FLUSH(cg5);								\
    (ptr)=(cg5)->pick_flag+1;							\
    (cg5)->pick_flag=(short *)0;						\
}

#define	DEV_CG5_SET_PICK(cg5,flag)						\
{										\
    DEV_CG5_MAKE_ROOM(cg5,1);							\
    *((cg5)->buff)++ =CG5_SET_PICK|(flag&0xff);					\
}

#define	DEV_CG5_SET_PICK_ID(cg5,n,id)						\
{										\
    DEV_CG5_MAKE_ROOM(cg5,3);							\
    *((cg5)->buff)++ =CG5_SET_PICK_ID|(n&0xff);					\
    *((int )(cg5)->buff)++ =id;							\
}

#define	DEV_CG5_SET_PICK_WINDOW(cg5,x0,y0,x1,y1)				\
{										\
    DEV_CG5_MAKE_ROOM(cg5,5);							\
    *((cg5)->buff)++ =CG5_SET_PICK_WINDOW;					\
    *((cg5)->buff)++ =x0;							\
    *((cg5)->buff)++ =y0;							\
    *((cg5)->buff)++ =x1;							\
    *((cg5)->buff)++ =y1;							\
}

#endif
