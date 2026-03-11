#ifndef	lint
static char sccsid[] = "@(#)dev_cg5.c	23.1 3/22/90 SMI";
#endif

#include	<sys/file.h>
#include	<sys/ioctl.h>
#include	<sys/mman.h>
#include	<sun/fbio.h>
#ifdef	DEV_CG5_SUNVIEW
#include	<sunwindow/window_hs.h>
#include	<pixrect/pixrect_hs.h>
#endif	DEV_CG5_SUNVIEW
#include	"dev_cg5.h"

#ifdef	DEV_CG5_SUNVIEW
static void	update_clip_list();
static void	lock();
#define unlock( cg5 ) pw_unlock( (cg5)->pw );
static short	*load_texture();
#endif	DEV_CG5_SUNVIEW

extern int	DEV_CG5_ENTRY(dev_cg5_get_context,());
extern void	DEV_CG5_ENTRY(dev_cg5_free_context,());

#define	DEV_CG5_GET_CONTEXT( cg5 )	DEV_CG5_ENTRY(dev_cg5_get_context,( cg5 ))
#define	DEV_CG5_FREE_CONTEXT( cg5 )	DEV_CG5_ENTRY(dev_cg5_free_context,( cg5 ))

extern caddr_t	mmap();
static caddr_t	shmem = (caddr_t)-1;
static POINT_I2D	fbsize;

#undef	roundup
#define roundup(val, gran)      ((val) + (gran) - 1 & ~((gran) - 1))

#define	CURRENT_VERSION	1

#ifdef DEV_CG5_SUNVIEW

void DEV_CG5_ENTRY(dev_cg5_context_host,( cg5, pw ))
register CG5	*cg5;
Pixwin	*pw;
{
	struct	pixrect	*pr = pw->pixrect;
	register struct	cg5_data	*prd;

#else

void DEV_CG5_ENTRY(dev_cg5_context_host,( cg5, fd ))
register CG5	*cg5;
int	fd;
{

#endif DEV_CG5_SUNVIEW

	short i;
	
	cg5->buff = 0;
	cg5->nshorts = 0;
	cg5->offset = 0;
	cg5->pick_flag = (short *)0;
	i = MAX_CLIP_BUFF;
	while (i)
		cg5->clip_offset[--i] = 0;
#ifdef	DEV_CG5_SUNVIEW
	cg5->pw = pw;
	prd = cg5_d( pr );
	cg5->shmem = (caddr_t)prd->shmem;
	cg5->fd = prd->ioctl_fd;
	cg5->clip_id = -1;
	cg5->win_fd = pw->pw_clipdata->pwcd_windowfd;
	win_getsize( cg5->win_fd, &cg5->win_size );
	win_getscreenposition( cg5->win_fd, &cg5->win_org_x, &cg5->win_org_y );
	cg5->pid = prd->pid;
	cg5->vp_offset.x = cg5->win_org_x;
	cg5->vp_offset.y = cg5->win_org_y;
#else
	cg5->shmem = (caddr_t)shmem;
	cg5->fd = fd;
	cg5->pid = getpid();
	cg5->vp_offset.x = 0;
	cg5->vp_offset.y = 0;
#endif	DEV_CG5_SUNVIEW
	cg5->max_clip = ((struct cg5_shmem *)cg5->shmem)->max_clip;
	cg5->vp_offset.z = 0;
	cg5->ioctl_flag = 0;
	cg5->debug = 0;
	cg5->clip_max = MIN(((CG5_BLK_SIZE-6)/4),cg5->max_clip);
	cg5->clip_index = 0;

}

int DEV_CG5_ENTRY(dev_cg5_context_shmem,( cg5, error ))

register CG5	*cg5;
int	*error;

{
	/*
	 *  Allocate a context
	 */
	if ( (short)DEV_CG5_GET_CONTEXT( cg5 ) == -1 )
	{
		return -1;
	}

	/*
	 *  Set the defaults up in the context
	 */
	DEV_CG5_SET_DEFAULTS( cg5 );

}

/*
 *	dev_cg5_init
 */
DEV_CG5_ENTRY(dev_cg5_init,( dev, error ))

char	*dev;
int	*error;

{
	int	fd;
	int	pagesize;
	int	majrel, minrel;
	struct fbgattr	attr;

	if ( ( fd = open( dev, O_RDWR ) ) < 0 )
		return -1;

	if ( ( ioctl( fd, FBIOGATTR, &attr) == -1 ) ||
	     ( attr.fbtype.fb_type != FBTYPE_SUN5COLOR ) )
	{
		*error = DEV_CG5_ERR_NO_GP;
		return -1;
	}

	fbsize.x = attr.fbtype.fb_width;
	fbsize.y = attr.fbtype.fb_height;
	pagesize = getpagesize();

	if ( ( shmem = mmap((caddr_t)0, roundup( CG5_MAPPED_SIZE, pagesize ),
			PROT_READ|PROT_WRITE, MAP_SHARED|_MAP_NEW,
			fd, CG5_MAPPED_OFFSET ) ) == (caddr_t)-1 )
	{
		*error = DEV_CG5_ERR_MMAP;
		return -1;
	}

	shmem += CG5_SHMEM_OFFSET;

	if ( ( sscanf( ((struct cg5_shmem *)shmem)->version, "%d.%d",
			 &majrel, &minrel ) != 2 ) ||
	     ( majrel != CURRENT_VERSION ) )
	{
		*error = DEV_CG5_ERR_VERSION;
		return -1;
	}

	return fd;
}

/*
 *	dev_cg5_init_shmem
 */
caddr_t DEV_CG5_ENTRY(dev_cg5_init_shmem,( fd, error ))

int	fd;
int	*error;

{
	int	pagesize;
	int	majrel, minrel;
	struct fbgattr	attr;

	if ( ( ioctl( fd, FBIOGATTR, &attr) == -1 ) ||
	     ( attr.fbtype.fb_type != FBTYPE_SUN5COLOR ) )
	{
		*error = DEV_CG5_ERR_NO_GP;
		return (caddr_t )-1;
	}

	fbsize.x = attr.fbtype.fb_width;
	fbsize.y = attr.fbtype.fb_height;
	pagesize = getpagesize();

	if ( ( shmem = mmap((caddr_t)0, roundup( CG5_MAPPED_SIZE, pagesize ),
			PROT_READ|PROT_WRITE, MAP_SHARED|_MAP_NEW,
			fd, CG5_MAPPED_OFFSET ) )
	    == (caddr_t)-1 )
	{
		*error = DEV_CG5_ERR_MMAP;
		return (caddr_t )-1;
	}

	shmem += CG5_SHMEM_OFFSET;

	if ( ( sscanf( ((struct cg5_shmem *)shmem)->version, "%d.%d",
			 &majrel, &minrel ) != 2 ) ||
	     ( majrel != CURRENT_VERSION ) )
	{
		*error = DEV_CG5_ERR_VERSION;
		return ((caddr_t )-1);
	}
	return (shmem - CG5_SHMEM_OFFSET);
}

/*
 *	dev_cg5_create
 *
 *	Create a dev_cg5 context, allocate and initialize accelerator context
 *
 *	Inputs:
 *		pw	- pointer to pixwin data structure for window being drawn to
 */
#ifdef	DEV_CG5_SUNVIEW

CG5 *DEV_CG5_ENTRY(dev_cg5_create,( pw, error ))
Pixwin	*pw;
int	*error;
{
	register CG5	*cg5;

	if ( ( cg5 = (CG5 *)malloc( sizeof( CG5 ) ) ) == 0 )
	{
		*error = DEV_CG5_ERR_NO_MEMORY;
		return 0;
	}
	DEV_CG5_ENTRY(dev_cg5_context_host,( cg5, pw ));
#else

CG5 *DEV_CG5_ENTRY(dev_cg5_create,( fd, error ))
int	fd;
int	*error;
{
	register CG5	*cg5;

	if ( ( cg5 = (CG5 *)malloc( sizeof( CG5 ) ) ) == 0 )
	{
		*error = DEV_CG5_ERR_NO_MEMORY;
		return 0;
	}
	DEV_CG5_ENTRY(dev_cg5_context_host,( cg5, fd ));

#endif	DEV_CG5_SUNVIEW

	if ((short )DEV_CG5_ENTRY(dev_cg5_context_shmem,( cg5, error )) == -1)
	{
		*error = DEV_CG5_ERR_NO_CONTEXT;
		free( cg5 );
		return 0;
	}
		
	return cg5;
}

/*
 *	dev_cg5_destroy
 *
 *	Delete the dev_cg5 context and accelerator context.
 */
void DEV_CG5_ENTRY(dev_cg5_destroy,( cg5 ))

register CG5	*cg5;

{
	register short	*ptr;
	int	offset;

	/*
	 *  Scrap the contents in the buffer and stuff and send down
	 *  an EOCL|FREEBLKS command
	 */
	if ( cg5->offset )
	{
		ptr = OFFSET_TO_ADDRESS( cg5, cg5->offset );
		*ptr++ = CG5_EOCL | CG5_FREEBLKS;
		*ptr++ = cg5->offset;
		*ptr   = NBLKS;
		DEV_CG5_POST( cg5, cg5->offset );
	}

	/*
	 *  Free the context and the cg5 structure it self
	 */
	DEV_CG5_FREE_CONTEXT( cg5 );
	free( cg5 );
}

/*
 *	dev_cg5_inquire
 *
 *	Inquire about the accelerator
 */
void DEV_CG5_ENTRY(dev_cg5_inquire,( cg5, item, value ))

register CG5	*cg5;
int	item;
int	*value;

{
	switch ( item )
	{
		case DEV_CG5_INQ_CONTEXTS :
			*value = ((struct cg5_shmem *)cg5->shmem)->n_context;
			break;

		case DEV_CG5_INQ_MAX_CLIP :
			*value = ((struct cg5_shmem *)cg5->shmem)->max_clip;
			break;

		case DEV_CG5_INQ_MAJOR_ID :
		case DEV_CG5_INQ_MINOR_ID :
		{
			int	majrel, minrel;

			sscanf( ((struct cg5_shmem *)cg5->shmem)->version, "%d.%d", &majrel, &minrel );

			if ( item == DEV_CG5_INQ_MAJOR_ID )
				*value = majrel;
			else
				*value = minrel;
			break;
		}
		case DEV_CG5_INQ_Z_BUFFER :
			*value = ((struct cg5_shmem *)cg5->shmem)->options & 1;
			break;

		default :
			break;
	}
}

/*
 *	dev_cg5_set_defaults
 *
 *	Set the drawing prameters in the dev_cg5 context to the following:
 *
 *		Color		- 1
 *		Plane mask	- window plane mask
 *		Z buffering	- Off
 *		Line pattern	- Null
 *		Line width	- 1
 *		Polygon texture	- Null
 *		Texture orign	- 0,0
 *		Rop		- PIX_SRC (replace)
 */
void DEV_CG5_ENTRY(dev_cg5_set_defaults,( cg5 ))

register CG5	*cg5;

{
	short	pat[1];
#ifdef	DEV_CG5_SUNVIEW
	int     plane;

	pw_getattributes( cg5->pw, &plane );
	DEV_CG5_SET_BIT_PLANES( cg5, plane );
#else
	DEV_CG5_SET_BIT_PLANES( cg5, 0xff );
	DEV_CG5_SET_CLIP_START( cg5 );
	DEV_CG5_SET_CLIP_RECT( cg5, 0, 0, fbsize.x, fbsize.y );
	DEV_CG5_SET_CLIP_END( cg5 );
	DEV_CG5_SET_VP_OFFSET( cg5, 0, 0, 0 );
#endif	DEV_CG5_SUNVIEW
	DEV_CG5_SET_COLOR( cg5, 1 );
	DEV_CG5_SET_BACKGROUND_COLOR( cg5, 0 );
	DEV_CG5_SET_FILL_STYLE( cg5, CG5_FILL_SOLID );
	DEV_CG5_SET_HIDDEN_SURF( cg5, CG5_HIDDEN_SURF_OFF );
	pat[0] = 0;
/*	DEV_CG5_SET_LINE_PATTERN( cg5, pat );	*/
	DEV_CG5_SET_LINE_SIZE( cg5, 1 );
	DEV_CG5_SET_LINE_STYLE( cg5, CG5_LINE_SOLID );
	DEV_CG5_SET_ROP( cg5, CG5_ROP_DRAW );
	DEV_CG5_SET_SHADE( cg5, CG5_SHADE_FLAT );
	DEV_CG5_SET_TEXTURE_ORIGIN( cg5, 0, 0 );
}


/*
 *	dev_cg5_flush
 *
 *	Post the current command buffer to the accelerator, if there is one, and
 *	allocate a new buffer for use
 *
 */
void DEV_CG5_ENTRY(dev_cg5_flush,( cg5 ))

register CG5	*cg5;

{
	register short   *ptr;
	register int     offset;
	int		 clip_buff_cnt = cg5->clip_index;

	/*
	 *  If there a buffer to be posted?
	 */
	if ( cg5->offset )
	{
#ifdef	DEV_CG5_SUNVIEW
		lock( cg5 );
#endif	DEV_CG5_SUNVIEW
		ptr = cg5->buff;

		if ( cg5->pick_flag )
			*ptr++ = CG5_EOCL;
		else
		{
			/*
			 * do not set free flag so we can
			 * cycle through clip lists.
			 */
			*ptr++ = CG5_EOCL;
			*ptr = CG5_EOCL|CG5_FREEBLKS;
			*(ptr+1) = cg5->offset;
			*(ptr+2) = NBLKS;
		}

		/*
		 * cycle through active cliplist buffers
		 */
		do
		{
		    DEV_CG5_POST(cg5,cg5->offset);

		    /*
		     * free command buffer if this is the last loop
		     */
		    if (clip_buff_cnt == 0)
		    {
			DEV_CG5_POST(cg5,ADDRESS_TO_OFFSET(cg5,ptr));
		    }

		    /*
		     * check if a clip buffer exists
		     */
		    if (cg5->clip_offset[clip_buff_cnt])
		    {
			DEV_CG5_POST(cg5,
				     cg5->clip_offset[clip_buff_cnt]);

		    }
		}while (clip_buff_cnt--);
			
#ifdef	DEV_CG5_SUNVIEW
		unlock( cg5 );
#endif	DEV_CG5_SUNVIEW
	}

	if ( cg5->pick_flag )

		/*
		 *  Wait for the pick flag to clear then we can reuse the buffer
		 *  (this is true because the USE_CONTEXT command is shorter
		 *  then the GET_PICK header)
		 */
		while( *cg5->pick_flag );
	else
		/*
		 *  Keep requesting for a buffer, we cant really return without one
		 */
		while ( ( cg5->offset = DEV_CG5_ALLOC( cg5 ) ) == 0 );

	cg5->buff = OFFSET_TO_ADDRESS( cg5, cg5->offset );

	/*
	 *  Set the size so that there is always space for a EOCL command,
	 *  and (EOCL | FREEBLKS) command,
	 *  also stuff a use context command in the front
	 */
	cg5->nshorts = ( NBLKS * CG5_BLK_SIZE ) - 5;
	*(cg5->buff)++ = CG5_USE_CONTEX | cg5->context;
}

DEV_CG5_ENTRY(dev_cg5_set_texture,( cg5, w, h, depth, line_bytes, data ))

register CG5	*cg5;
int	w, h, depth;
int	line_bytes;
register short	*data;

{
	int	shorts;
	int	row_shorts, line_shorts;
	short	*row_start;
	register short	*ptr;

	/*
	 *  Convert width into shorts
	 */
	if ( depth == 1 )
		row_shorts = ( w + 15 ) >> 4;
	else
		row_shorts = ( w + 1 ) >> 1;

	line_shorts = ( line_bytes + 1 ) >> 1;

	if ( ( shorts = row_shorts * h ) > CG5_MAX_TEXTURE_SHORTS )
		return -1;

	DEV_CG5_MAKE_ROOM( cg5, shorts );
	ptr = cg5->buff;
	*ptr++ = CG5_SET_TEXTURE;
	*ptr++ = depth;
	*ptr++ = w;
	*ptr++ = h;

	row_start = data;

	while ( h-- )
	{
		shorts = row_shorts;
		while ( shorts-- )
			*ptr++ = *data++;

		row_start += line_shorts;
		data = row_start;
	}
	cg5->buff = ptr;
	return 0;
}

#ifdef	DEV_CG5_SUNVIEW
/*
 *	lock
 *	unlock
 *
 *	Lock and unlock the window data base and update clipping if necessary
 */
static void lock( cg5 )

register CG5	*cg5;

{
	register int	new_clip_id;

	pw_lock( cg5->pw, &cg5->win_size );

	/*
	 *  If the window clipping has changed then update the clipping list in the
	 *  accelerator
	 */
	if ( cg5->clip_id != ( new_clip_id = cg5->pw->pw_clipdata->pwcd_clipid ) )
	{
		win_getsize( cg5->win_fd, &cg5->win_size );
		update_clip_list( cg5 );
		cg5->clip_id = new_clip_id;
	}
}

static void	update_clip_list( cg5 )

register CG5	*cg5;

{
	register struct pixwin_prlist	*prl;
	register struct cg5_data	*prd;

	/*
	 *  Update the cliplist
	 */
	DEV_CG5_SET_CLIP_START( cg5 );

	if ( prl = cg5->pw->pw_clipdata->pwcd_prl )

		do
        	{
                	prd = cg5_d( prl->prl_pixrect );
                	DEV_CG5_SET_CLIP_RECT( cg5, prd->mprp.mpr.md_offset.x,
                                        	prd->mprp.mpr.md_offset.y,
                	prl->prl_pixrect->pr_size.x + prd->mprp.mpr.md_offset.x -1,
                	prl->prl_pixrect->pr_size.y + prd->mprp.mpr.md_offset.y -1 );
                	prl = prl->prl_next;
        	} while ( prl );
	else
		DEV_CG5_SET_CLIP_RECT( cg5, 0, 0, 0, 0 );

	/*
	 *  Set the screen offset by using the viewport command
	 *  This is a hack big time! But we can stuff the viewport command in the
	 *  clip buffer before the clip_end command!
	 */
	if ( cg5->clip_offset )
	{
		cg5->vp_offset.x -= cg5->win_org_x;
		cg5->vp_offset.y -= cg5->win_org_y;
		win_getscreenposition( cg5->win_fd, &(cg5->win_org_x), &(cg5->win_org_y) );
		cg5->vp_offset.x += cg5->win_org_x;
		cg5->vp_offset.y += cg5->win_org_y;
		*(cg5->clip_buff)++ = CG5_SET_VP_OFFSET;
		*(cg5->clip_buff)++ = cg5->vp_offset.x;
		*(cg5->clip_buff)++ = cg5->vp_offset.y;
		*(cg5->clip_buff)++ = cg5->vp_offset.z;
	}
	DEV_CG5_SET_CLIP_END( cg5 );
}

/*
 *	dev_cg5_set_pixrect_texture
 *
 *	Load the texture specified by 'pr' into the accelerator texture block for
 *	the dev_cg5 context
 */
DEV_CG5_ENTRY(dev_cg5_set_pixrect_texture,( cg5, pr ))

register CG5	*cg5;  
register Pixrect	*pr;

{   
	short	*row_start;
	int	line_shorts;
	register struct mpr_data	*mprd;
	Pixrect		*new_pr;
	int	status;

	/* 
	 *  Given a memory pixrect and a pointer to shared memory,
	 *  stuff the contents of the pixrect into the shared memory. The pixrect
	 *  represents a texture that will be used to fill a polygon.
	 * 
	 *  It is up to the caller to make sure the pixrect is ONLY 1 or 8 bits deep.
	 */
	if (MP_NOTMPR(pr) || (mpr_d(pr)->md_offset.x != 0))
	{
		/* 
		 * There is an X offset, or the pixrect is not a memory pixrect.
		 * In either case, I do not want to deal with it. So, create
		 * a new memory pixrect which is easier to deal with.
		 */
		new_pr = mem_create( pr->pr_size.x, pr->pr_size.y, pr->pr_depth );
		pr_rop( new_pr, 0, 0, pr->pr_size.x, pr->pr_size.y,
		        PIX_SRC, 
		        pr, 0, 0);
		pr = new_pr;
	}
	else
		new_pr = 0;

	line_shorts = mprd->md_linebytes >> 1;

	mprd = mpr_d(pr);
    
	if ( mprd->md_offset.y == 0 ) 
		row_start = mprd->md_image;
	else 
		row_start = mprd->md_image + ( line_shorts * mprd->md_offset.y );
    
	status =  DEV_CG5_SET_TEXTURE( cg5, pr->pr_size.x, pr->pr_size.y,
					pr->pr_depth, mprd->md_linebytes, row_start );
 
	if ( new_pr )
		pr_destroy( new_pr );
    
	return status;
}
#endif	DEV_CG5_SUNVIEW

