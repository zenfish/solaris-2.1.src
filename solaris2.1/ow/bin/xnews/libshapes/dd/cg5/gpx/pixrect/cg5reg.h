/* @(#)cg5reg.h	1.10 5/19/89 SMI */

/*
 * Copyright 1988 by Sun Microsystems, Inc.
 */

#ifndef	cg5reg_DEFINED
#define	cg5reg_DEFINED

/*
 *  Offsets are used in shared memory
 */
typedef u_short	Offset;

/*
 *  Lock macro
 */
#define cg5_lock( p, fd, err )					\
	if ( bts( p ) )						\
	{							\
		if ( cg5_restart( fd, 0 ) || bts( p ) )		\
			err;					\
	}

#define cg5_unlock( p )	(*(p) = 0)

/*
 * The following constants are in bytes
 */
#define	CG5_SIZE		(2048*1024)	/* 2kx1k bytes */
#define	CG5_MAPPED_OFFSET	0	/* Map the FB and shared mem. */
#define	CG5_MAPPED_SIZE		(CG5_FB_SIZE+CG5_SHMEM_SIZE)
#define	CG5_FB_OFFSET		0
#define	CG5_FB_SIZE		(2048*900)	/* 2048x900 bytes */
#define	CG5_FB_LINEBYTES	2048
#define	CG5_FB_DEPTH		8
#define	CG5_FB_MAX_W		1152
#define	CG5_SHMEM_OFFSET	(CG5_FB_SIZE)
#define	CG5_SHMEM_SIZE		(sizeof(struct cg5_shmem))
#define	CG5_UCODE_SIZE		(CG5_SIZE-(CG5_FB_SIZE+CG5_SHMEM_SIZE))

#define	CG5_MAX_ALLOC		16		/* max # blk for alloc*/
#define	CG5_N_BLK		128		/* # of buffer blocks	*/
#define	CG5_MAX_CONTEXT		100		/* max # of static blocks	*/
#define	CG5_BLK_SIZE		256		/* buffer block size in words */
#define BLOCKS(b)               (((b)/CG5_BLK_SIZE)+1) /* words to blocks */
#define	CG5_BUFF_SIZE		(CG5_N_BLK*CG5_BLK_SIZE)/* <32k for u_short offsets */
#define	CG5_POST_SLOTS		256		/* post ring buffer size */
#define	CG5_DATE_VERSION_SIZE	8

struct cg5_shmem
{
	u_short	post;				/* post count	*/
	u_short	processed;			/* processed count	*/
	u_short	alloc_sem;			/* buffer allocation sem. */
	u_short	post_sem;			/* post buffer sem.	*/
	u_short	offs_sem;			/* offscreen allocation sem. */
	u_short	offscreen_alloc;		/* offscreen scanline count */
	int	offscreen;			/* offset from cg5_shmem */
	int	font_list;			/* offset from cg5_shmem */
	u_short	post_buf[CG5_POST_SLOTS];	/* command buffers	*/
	int	last_free;			/* index of last freeed block */
	int	blk_id[CG5_N_BLK];		/* pid of blk owner	*/
	int	static_id[CG5_MAX_CONTEXT];	/* pid of context block owner */
	char	version[CG5_DATE_VERSION_SIZE];	/* u-code version string */
	char	date[CG5_DATE_VERSION_SIZE];	/* u-code date string */
	u_short	ucode_type;			/* u-code type code */
	u_short	options;			/* hardware options */
	int	lock_pid;			/* post lock owner for cont. buffers */
	u_short	n_context;			/* number of contexts */
	u_short	max_clip;			/* max number of clip rectangles */
	u_short	cur_enable;			/* cursor enable flag */
	short	cur_modify;			/* internal use */
	short   cur_loc_x;			/* cursor location */
	short	cur_loc_y;
	int	unused[19];			/* unused */
	u_short	buff[CG5_BUFF_SIZE];		/* must be =< 32768 words */
};

/* u-code type */
#define	TWOD_UCODE	0
#define	THREED_UCODE	1
/* options */
#define	MEMORY_EXP	0x0003
#define	EXP_1MEG	0x0001
#define	EXP_2MEG	0x0002
#define	EXP_4MEG	0x0003
#define	FP_OPTIONS	0x000c

/* CG5 board layout */
struct cg5dev
{
	u_char	fb[CG5_FB_SIZE];	/* frame buffer */
	struct cg5_shmem	shmem;	/* shared memory area */
	u_char	ucode[CG5_UCODE_SIZE];	/* micro code area */
};

/* CG5 board revision */
struct cg5rev
{
    u_char type;
    u_char filler[3];
    u_char rev;
};

/*
 *	Colormap and control info
 */

#define CG5_CMAP_ENTRIES        256	/* number of colormap entries */

#define CG5_NTYPES              1	/* number of known cg5 types */

#define CG5_ID                  0xF7000000
#define CG5HRID			0x84	/* 1152x900	*/
#define CG5LRID			0x85	/* 1024x768	*/
#define CG5_STATMAP             0xA0000000
#define CG5_VIDEOENABLEMASK     0x0001
#define CG5_SCINTENABLEMASK     0x0002

struct cg5_statmap
{
        u_int	control;	/* FB control	*/
        u_int	status;		/* FB status	*/
        u_int	filler1[2];
        u_int	addr;		/* RAMDAC address reg	*/
        u_int	color;		/* RAMDAC Color LUT	*/
        u_int	ctlreg;		/* RAMDAC control reg	*/
        u_int	overlay;	/* not used	*/
        u_int	filler2[4];
	u_short	haddrl;		/* host interface address low	*/
	u_short	filler3;
	u_short	haddrh;		/* host interface address high	*/
	u_short	filler4;
	u_short	hdata;		/* host interface data	*/
	u_short	filler5;
	u_short	hctrl;		/* host control	*/
	u_short	filler6;
};

/* Host control register bit masks */
#define INCR     0x1000         /* Increment on read cycles             */
#define INCW     0x0800         /* Increment on write cycles            */

#endif	cg5reg_DEFINED
