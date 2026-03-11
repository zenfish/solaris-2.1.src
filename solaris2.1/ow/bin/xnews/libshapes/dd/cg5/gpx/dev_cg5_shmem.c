#ifndef lint
static char sccsid[] = "@(#)dev_cg5_shmem.c	23.1 3/22/90 SMI";
#endif

/*
 *  Copyright 1988 by Sun Microsystems,  Inc.
 */

/*
 *  dev_cg5 shared memory operations
 */

#include	<sys/ioctl.h>
#include	"dev_cg5.h"
#include	<sun/cg5io.h>

#define	TIMECONST	2000
#define	SPIN		7500

static int	restart();

#define	LOCK( p, s, err )				\
	if ( bts( p ) )					\
	{						\
		if ( restart( s ) || bts( p ) )		\
			err;				\
	}
#define	UNLOCK( p )	(*(p) = 0)

/* 
 *	dev_cg5_sync -- wait for the GP to finish executing all pending commands 
 */
void DEV_CG5_ENTRY(dev_cg5_sync,( cg5 ))

CG5	*cg5;

{
	register struct cg5_shmem	*shp;
	register int	timeout;
	register u_short	post;
	int	spin;

	shp = (struct cg5_shmem *)cg5->shmem;
#ifdef  DEV_CG5_DEBUG 
	cg5->ioctl_flag = CG5_SYNC;
#endif  DEV_CG5_DEBUG 

	cg5->ioctl_flag |= CG5_TIMEOUT;

	do
	{
		post = shp->post;
		timeout = TIMECONST;

		do
		{
			if ( shp->processed >= post )
				return;

			spin = SPIN;
			while( spin-- );

		} while( --timeout );

	} while ( !restart( cg5 ) );

	return;
}

/*
 *	dev_cg5_post -- post a command
 */
DEV_CG5_ENTRY(dev_cg5_post,( cg5, offset ))

CG5	*cg5;
int	offset;

{
	register struct cg5_shmem	*shp;
	register u_short *p;
	register int	timeout;
	u_short	post;

#ifdef  DEV_CG5_DEBUG 
	cg5->ioctl_flag = CG5_POST;
#endif  DEV_CG5_DEBUG 

	shp = (struct cg5_shmem *)cg5->shmem;
	cg5->ioctl_flag |= CG5_POST_LOCK;
	LOCK( &shp->post_sem, cg5, return -1 );
	cg5->ioctl_flag &= ~CG5_POST_LOCK;
	shp->lock_pid = cg5->pid;

	post = shp->post;
	p = &shp->post_buf[ post & 0xff ];

	if ( *p )
	{
		int	spin;

		timeout = TIMECONST;

		cg5->ioctl_flag |= CG5_TIMEOUT;

		while ( *p )
		{
			if ( timeout == 0 )
			{
				UNLOCK( &shp->post_sem );

				if ( restart( cg5 ) )
					return -1;

				cg5->ioctl_flag |= CG5_POST_LOCK;
				LOCK( &shp->post_sem, cg5, return -1 );
				cg5->ioctl_flag &= ~CG5_POST_LOCK;
				post = shp->post;
				p = &shp->post_buf[ post & 0xff ];
				timeout = TIMECONST;

			}
			timeout--;
			spin = SPIN;
			while ( spin-- );
		}
	}
	*p = (u_short)offset;
	post++;
	shp->post = post;
	UNLOCK( &shp->post_sem );

	return 0;
}

DEV_CG5_ENTRY(dev_cg5_post_cont,( cg5 ))

register CG5	*cg5;

{
	register struct cg5_shmem	*shp;
	register u_short *p;
	int	timeout;
	int	spin;
	u_short	post;

#ifdef  DEV_CG5_DEBUG 
	cg5->ioctl_flag = CG5_POST_CONT;
#endif  DEV_CG5_DEBUG 

	shp = (struct cg5_shmem *)cg5->shmem;

	p = (u_short *)cg5->buff;

	/*
	 *  If we are continuing this buffer don't deallocate it
	 */
	if ( cg5->continuation )
		*p = CG5_EOCL;
	else
	{
		*p++ = CG5_EOCL|CG5_FREEBLKS;
		*p++ = cg5->offset;
		*p++ = NBLKS;
	}

	/*
	 *  If it is locked but we locked it then ok
	 */
	if ( cg5->continuation )

		if ( !shp->post_sem || ( shp->lock_pid != cg5->pid ) )
		{
			cg5->ioctl_flag |= CG5_POST_LOCK;

			while ( bts( &shp->post_sem ) )
			{
				if ( restart( cg5 ) )
					return -1;
			}
			shp->lock_pid = cg5->pid;

			cg5->ioctl_flag &= ~CG5_POST_LOCK;
		}

	/*
	 *  Find the next post slot and wait for it to become free
	 */
	post = shp->post;
	p = &shp->post_buf[ post & 0xff ];

	timeout = TIMECONST;

	while ( *p )
	{
		if ( timeout-- == 0 )
		{
			shp->lock_pid = 0;
			UNLOCK( &shp->post_sem );
			return -1;
		}
		spin = SPIN;
		while ( spin-- );
	}
	*p = (u_short)cg5->offset;
	post++;
	shp->post = post;

	if ( cg5->continuation )
	{
		cg5->ioctl_flag |= CG5_TIMEOUT;

		/*
		 *  Wait for the buffer just posted to become free
		 */
		timeout = TIMECONST;

		do
		{
			spin = SPIN;
			while( spin-- );

			if ( --timeout == 0 )
			{
				if ( restart( cg5 ) )
					timeout = TIMECONST;
				else
				{
					shp->lock_pid = 0;
					UNLOCK( &shp->post_sem );
					return -1;
				}
			}

		} while ( !(shp->processed >= post) );

		/*
		 *  Set up the next buffer
		 */
		cg5->buff = OFFSET_TO_ADDRESS( cg5, cg5->offset );
		cg5->nshorts = ( NBLKS * CG5_BLK_SIZE ) - 4;
		*(cg5->buff)++ = CG5_USE_CONTEX | cg5->context;
	}
	else
	{
		shp->lock_pid = 0;
		UNLOCK( &shp->post_sem );
		cg5->buff = 0;
		cg5->nshorts = 0;
		cg5->offset = 0;
	}

	return 0;
}

/*
 *	dev_cg5_alloc
 *
 */
DEV_CG5_ENTRY(dev_cg5_alloc,( cg5 ))

CG5	*cg5;

{
	register struct cg5_shmem	*shp;
	register int	t;
	register int	*p;
	int	*end;
	int	spin;
	u_int	last_free;

#ifdef  DEV_CG5_DEBUG 
	cg5->ioctl_flag = CG5_ALLOC_4;
#endif  DEV_CG5_DEBUG 

	shp = (struct cg5_shmem *)cg5->shmem;
	t = 20000;
	spin = 0;

	if ( ( last_free = (u_int)shp->last_free ) >= CG5_N_BLK )
		shp->last_free = 0;

	end = &shp->blk_id[CG5_N_BLK-NBLKS];

	cg5->ioctl_flag |= CG5_MEMORY;

	do
	{
		p = &shp->blk_id[ last_free ];
		cg5->ioctl_flag |= CG5_ALLOC_LOCK;
		LOCK( &shp->alloc_sem, cg5, return 0 );
		cg5->ioctl_flag &= ~CG5_ALLOC_LOCK;

		while ( t )
		{
			while ( p <= end )
			{
				switch ( NBLKS )
				{
					case 4: if ( *p ) break; p++;
					case 3: if ( *p ) break; p++;
					case 2: if ( *p ) break; p++;
					case 1: if ( *p ) break;
					{
						t = cg5->pid;
						switch ( NBLKS )
						{
							case 4: *p = t; p--;
							case 3: *p = t; p--;
							case 2: *p = t; p--;
							case 1: *p = t;
						};
						UNLOCK( &shp->alloc_sem );
						return((((int)shp->buff-(int)shp)>>1)+(((int)p-(int)shp->blk_id)*(CG5_BLK_SIZE/4)));
					}
					default:
						UNLOCK( &shp->alloc_sem );
						return 0;
				}
				p++;
			}

			/*
		 	* give the accelerator a break from 386 accesses
		 	*/
			while( spin-- );
			spin = SPIN;

			/*
		 	*  Start at the top
		 	*/
			p = shp->blk_id;
			t--;
		}
		UNLOCK( &shp->alloc_sem );
	} while ( !restart( cg5 ) );

 	return 0;

}

/*
 *	dev_cg5_alloc1
 *
 *	Allocate one block of contigous memory from the pool.
 *
 *		offset = cg5_alloc( shp, fd, pid )
 *
 *
 */
DEV_CG5_ENTRY(dev_cg5_alloc1,( cg5 ))

CG5	*cg5;

{
	register struct cg5_shmem	*shp;
	register int	*p;
	register int	*end;
	int	t;
	u_int	last_free;

#ifdef  DEV_CG5_DEBUG 
	cg5->ioctl_flag = CG5_ALLOC_1;
#endif  DEV_CG5_DEBUG 

	shp = (struct cg5_shmem *)cg5->shmem;

	if ( ( last_free = (u_int)shp->last_free ) >= CG5_N_BLK )
		shp->last_free = 0;

	p = &shp->blk_id[ last_free ];
	end = &shp->blk_id[ CG5_N_BLK ];

	cg5->ioctl_flag |= CG5_ALLOC_LOCK;
	LOCK( &shp->alloc_sem, cg5, return 0 );
	cg5->ioctl_flag &= ~CG5_ALLOC_LOCK;

	/*
	 *  Run through the first block quickly then if necessary go into
	 *  a timeout loop
	 */
	do
	{
		if ( *p == 0 )
		{
			*p = cg5->pid;
			UNLOCK( &shp->alloc_sem );
			return((((int)shp->buff-(int)shp)>>1)+(((int)p-(int)shp->blk_id)*(CG5_BLK_SIZE/4)));
		}
		p++;
	} while ( p < end );

	/*
	 *  Start at the top
	 */
	t = 20000;

	do
	{
		int spin;

		p = shp->blk_id;
		do
		{
			if ( *p == 0 )
			{
				*p = cg5->pid;
				UNLOCK( &shp->alloc_sem );
				return((((int)shp->buff-(int)shp)>>1)+(((int)p-(int)shp->blk_id)*(CG5_BLK_SIZE/4)));
			}
			p++;
		} while ( p < end );

		/*
		 *  Give the accelerator a breather from 386 accesses
		 */
		spin = SPIN;
		while( spin-- );

	} while( t-- );

	UNLOCK( &shp->alloc_sem );

	cg5->ioctl_flag |= CG5_TIMEOUT;

	if ( !restart( cg5 ) )
		return dev_cg5_alloc1( cg5 );

	return 0;
}

DEV_CG5_ENTRY(dev_cg5_get_context,( cg5 ))

CG5	*cg5;

{
	register struct cg5_shmem	*shp;
	register int	i;
	register int	*p;

#ifdef  DEV_CG5_DEBUG 
	cg5->ioctl_flag = CG5_CONTEXT;
#endif  DEV_CG5_DEBUG 

	shp = (struct cg5_shmem *)cg5->shmem;

	cg5->ioctl_flag |= CG5_MEMORY;

	do
	{
		cg5->ioctl_flag |= CG5_OFFSET_LOCK;
		LOCK( &shp->offs_sem, cg5, return -1 );
		cg5->ioctl_flag &= ~CG5_OFFSET_LOCK;

		for ( i = 0, p = shp->static_id; i < shp->n_context; i++, p++ )
		{
			if ( *p == 0 )
			{
				*p = cg5->pid;
				UNLOCK( &shp->offs_sem );
				cg5->context = i;
				return	0;
			}
		}
		UNLOCK( &shp->offs_sem );
	} while ( !restart( cg5 ) );

 	return -1;
}

DEV_CG5_ENTRY(dev_cg5_free_context,( cg5 ))

register CG5	*cg5;

{
	register struct cg5_shmem	*shp;

	shp = (struct cg5_shmem *)cg5->shmem;

	if ( ( cg5->context >= 0 ) && ( cg5->context < shp->n_context ) )
		shp->static_id[cg5->context] = 0;
}

static	restart( cg5 )

CG5	*cg5;

{
	return ioctl( cg5->fd, CG5IO_RESTART_GP, &cg5->ioctl_flag );
}
