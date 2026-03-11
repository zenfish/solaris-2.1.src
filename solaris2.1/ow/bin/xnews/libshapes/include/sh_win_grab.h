#ident "@(#)sh_win_grab.h	23.28 92/01/21 LIBSHAPES/INCLUDE SMI"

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


/*
 * WIN_GRAB.H Window Grabber
 *
 * NOTE:  The WXINFO structure is a public structure which is stored in
 * shared memory.  It needs to be both backward and forward compatible.
 * In particular, this means that nothing before the
 * "FLOATING INFO STARTS HERE" comment should ever be changed, although
 * additions are permissible.	-- falk
 *
 * Any changes made here should also be reflected in win_grab.h in the DGA
 * library.
 *
 * Note: there's a per-window private structure within winGrab.c, called
 * "WDEV".  Server-private additions should go there rather than into the
 * shared-memory info page.
 */

#ifndef _WGRAB

#include <sys/types.h>
#include "di/shapes.h"
#include "sh_SHAPE.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_scr_dev.h"
#include "sh_point.h"
#include "di/sh_SCR.h"
#include "di/shape.h"

#ifdef	WINDOWGRABBER

#ifndef	SH_RECT_FLAG
#define	SH_RECT_FLAG	1
#define	SH_SPECIAL_FLAG	2
#define	SH_WX_EMPTY	128
#endif	SH_RECT_FLAG

#define CURSOR_DOWN	0
#define CURSOR_UP	1

/* Big time kludge - i assume max cursor size 32x32x24 */
#define CURG_SAVE_UNDER_SZ	(sizeof(CURG_MPR) + 3072)
#define CURG_MAGIC		0x43555247

typedef Unsgn32			*WX_LOCKP_T;

typedef struct curg_mpr {
    Unsgn32			curg_linebytes;
    COORD_2D			curg_dim;
    Unsgn8			curg_depth;
/* image data floats under here */
} CURG_MPR;

typedef struct curg_info
{

    long	c_magic;		/* magic no, "CURG"=0x43555247 */
    u_int	c_filesuffix;		/* to derive cursor grabber filename */
    caddr_t	c_pad;			/* No longer used */
    int		c_scurgfd;		/* file descriptor for server */
    int		c_ref_cnt;		/* total number of cur-grabbers*/
    int		c_state_flag;		/* client/server can set this */
    int		c_chng_cnt;		/* Change count */
    int		c_index;		/* obsolete, unused */
    COORD_2D	c_org;			/* top left */
    COORD_2D	c_hot_spot;		/* why bother with this? */
    int		c_offset;		/* offset in bytes from top of
					   page to save_under info */
    CURG_MPR	*c_sptr;		/* server's ptr to save_unders*/
    Unsgn32 	c_cookie;		/* "cookie" for lock pages */
    WX_LOCKP_T  c_slockp;		/* all windows on this screen use */
    WX_LOCKP_T  c_sunlockp;		/* the same lock context */
    int		c_locktype;
    int		c_smemsize;		/* number of bytes for saved cursor */

  /* FLOATING INFO STARTS HERE, CLIENT DO NOT REFER DIRECTLY
     TO ANYTHING BELOW THIS LINE */
    CURG_MPR	c_saved_under;		/* this gets puts back up */
} CURGINFO;



typedef struct shared_retained_gx_info
{
    Sgn16	basex;			/* x offset in cache */
    Sgn16	basey;			/* y offset in cache */
    Unsgn8	mode;			/* DB mode when cached 0, 1, n */
    Unsgn8      pad2[15];		/* unused device dependent pad area */
} SHARED_RETAINED_GX_INFO;


typedef union shared_retained_device_info
{
    SHARED_RETAINED_GX_INFO gx;    
} SHARED_RETAINED_DEVICE_INFO;


typedef struct shared_retained_info
{
    Unsgn32	magic;			/* magic number, "RTND"=0x52544E44 */
    Unsgn8	version;		/* version, currently 0 */
    Unsgn8	obsolete;		/* file obsolete information flag */
    Unsgn8	device;			/* device type identifier from fbio.h*/
    Unsgn8	cached;			/* pixels currently cached on device */
    Unsgn32	s_cacheseq;		/* server's cache sequence count */
    Unsgn32	s_modified;		/*server has changed this data struct*/
    Unsgn8	*s_wxlink;		/* server's link to WXINFO struct */
    Unsgn32	first_mmap_offset;	/* mmap offset to next file section */
    Unsgn32	device_offset;		/* offset to device specific section */
    Sgn16	width;			/* raster width */
    Sgn16	height;			/* raster height */
    Unsgn32	linebytes;		/* bytes per scanline */
    Unsgn32	s_fd;			/* server's file descriptor */
    Unsgn32	s_size;			/* server's size of pixel array */
    Unsgn8	*s_pixels;		/* server shared pixel memory pointer*/
    Unsgn8	fn[256];		/* shared file name */ 
    Unsgn8	scr_name[32];		/* screen name for cached rasters */
    Unsgn32	c_fd;			/* client's file descriptor */
    Unsgn32	c_size;			/* client's size of pixel array */
    Unsgn8	*c_pixels;		/* client shared pixel memory pointer*/
    Unsgn32	c_modified;		/* client noticed server mods */
    Unsgn32	c_cacheseq;		/* client noticed server cache mods */
    Unsgn8	pad1[156];		/* unused pad area up to 512 bytes */
    SHARED_RETAINED_DEVICE_INFO dev_info; /* device specific information */
} SHARED_RETAINED_INFO;


typedef struct  shrx_client
{
    Unsgn32	c_fd;			/* client's file descriptor */
    Unsgn32	c_size;			/* client's size of pixel array */
    Unsgn8	*c_pixels;		/* client shared pixel memory pointer*/
    Unsgn32	c_modified;		/* client noticed server mods */
    Unsgn32	c_cacheseq;		/* client noticed server cache mods */
} SHRX_CLIENT;


/*
 * Shared pixmap stuff
 */

#define	SHPX_MAX_CLIENTS 	64
#define	SHPX_MAX_PIXMAPS 	341

typedef struct shpx_entry_0
{
    Unsgn32	s_fd;			/* server's file descriptor */
    Unsgn32     offset;			/* offset to first pixmap info struct*/
    Unsgn32	s_size;			/* current total file size */
} SHPX_ENTRY_0;


typedef struct shpx_entry_1
{
    Sgn32	s_num_shpx;		/* current number of shared pixmaps */
    Unsgn32     s_dir_seq;		/* server's shpx directory change cnt*/
    Unsgn32	s_next_offset;		/* server's next avail offset */
} SHPX_ENTRY_1;


typedef struct shpx_entry
{
    Unsgn32	xid;			/* xid of shared pixmap */
    Unsgn32	offset;			/* offset to info struct */
    Unsgn32	size;			/* total size of this pixmap */
} SHPX_ENTRY;


typedef union shpx_directory
{
    SHPX_ENTRY_0 shpx_entry_0;
    SHPX_ENTRY_1 shpx_entry_1;
    SHPX_ENTRY shpx_entry;
} SHPX_DIRECTORY;


typedef struct shpx_client_entry
{
    Unsgn32		cid;		 /* client id */
    SHPX_DIRECTORY 	*shpx_directory; /* server's per client shpx dir */
    Unsgn32		fd;		 /* server's per client file descrptr*/
    Unsgn32		size;		 /* client file size */
} SHPX_CLIENT_ENTRY;



typedef struct shared_pixmap_info
{
    Unsgn32	magic;			/* magic number, "PXMP"=0x50584D50 */
    Unsgn8	version;		/* version, currently 0 */
    Unsgn8	obsolete;		/* pixmap info obsolete flag */
    Unsgn8	device;			/* device type identifier from fbio.h*/
    Unsgn8	cached;			/* pixels currently cached on device */
    Unsgn32	s_cacheseq;		/* server's cache sequence count */
    Unsgn32	s_modified;		/*server has changed this data struct*/
    Unsgn32	data_offset;		/* offset to pixel data */
    Unsgn32	device_offset;		/* offset to device specific section */
    Sgn16	width;			/* raster width */
    Sgn16	height;			/* raster height */
    Unsgn32	linebytes;		/* bytes per scanline */
    Unsgn32	s_fd;			/* server's file descriptor */
    Unsgn32	s_size;			/* server's size of pixel array */
    Unsgn32	s_dir_index;		/* server's shpx directory index */
    SHPX_DIRECTORY 	*s_shpx_dir; 	/* server's pointer to shpx dir */
    Unsgn8	*s_pixels;		/* server shared pixel memory pointer*/
    Unsgn8	scr_name[32];		/* screen name for cached rasters */
    Unsgn8	pad1[16];		/* unused pad area */
    SHARED_RETAINED_DEVICE_INFO dev_info; /* device specific information */
} SHARED_PIXMAP_INFO;


typedef struct  shpx_client
{
    Unsgn32	c_fd;			/* client's file descriptor */
    Unsgn32	c_size;			/* client's size of pixel array */
    Unsgn8	*c_pixels;		/* client shared pixel memory pointer*/
    Unsgn32	c_modified;		/* client noticed server mods */
    Unsgn32	c_cacheseq;		/* client noticed server cache mods */
    Unsgn32	c_dir_index;		/* client's shpx directory index */
    Unsgn32	c_dir_seq;		/* client noticed server's dir mods */
    SHPX_DIRECTORY 	*c_shpx_dir; 	/* client's pointer to shpx dir */
} SHPX_CLIENT;


/* Defines for double buffering information state. Used
** in shared memory and in the multiple plane group
** information structures.
*/

#define WX_DB_EXISTS    1
#define WX_DB_A		2
#define WX_DB_B		3
#define WX_DB_NONE      4
#define WX_DB_SINGLE    5
#define WX_DB_DOUBLE    6
#define WX_DB_BOTH      7
 
/* Planegroup ID's used in the Hawk specific portion of
** the double buffer information structure DBINFO.
*/

#define GT_RED_A        0  /* Red buffer A */
#define GT_RED_B        1  /* Red buffer B */
#define GT_GREEN_A      2  /* Green buffer A */
#define GT_GREEN_B      3  /* Green buffer B */
#define GT_BLUE_A       4  /* Blue buffer A */
#define GT_BLUE_B       5  /* Blue buffer B */
#define GT_OVL_A        6  /* Overlay buffer A */
#define GT_OVL_B        7  /* Overlay buffer B */
#define GT_IMAGE_A      8  /* Image buffer A */
#define GT_IMAGE_B      9  /* Image buffer B */
 
#define GT_MAX_BUF 8    /* up to 8 8 bit indexed buffers available */
#define GT_MAX_BUF_32 2 /* 2 32 bit direct color buffers available */
#define GT_MAX_FCS 4    /* up to 4 sets of fast clear planes */
 

/* Planegroup ID's used in the Campus2 specific portion of
** the double buffer information structure DBINFO.
*/

#define	CAMPUS2_RED	0  /* Red channel */
#define	CAMPUS2_GREEN	1  /* Green channel */
#define	CAMPUS2_BLUE	2  /* Blue channel */
#define	CAMPUS2_ALL	3  /* All RGB channels */
#define	CAMPUS2_X	4  /* The X channel */

typedef struct wx_gt {
        char    gt_buf_pg[GT_MAX_BUF];  /* planegroup id for each buffer */
        char    gt_nfcs;                /* number fast clear sets allocated */
        char    gt_fcs[GT_MAX_FCS];     /* ids of fast clear sets allocated */
        char    gt_buf_fcs[GT_MAX_BUF]; /* fcs to use for each buffer */
        union {
            Unsgn32     c_32[GT_MAX_BUF_32];
            Unsgn8      c_8[GT_MAX_BUF];
        } gt_fc_col;
} GT;


typedef struct wx_egret
{
	short   number_wids;      /* Number of contiguous wids alloc */
	short	start_wid;	  /* starting wid */
	short	wid;		  /* Current wid. */
	char	buf_gids[2];	  /* A12 or B12, use this to get masks */
} EGRET;

typedef struct wx_quadro 
{	
	short legocb;     /* Single or multiple db clients */
	caddr_t	bufaddr[2];	  /* client virtual address of buffer n */
} QUADRO;

typedef struct wx_campus2 
{	
	short campus2cb;  		  /* Copy mode multibuffering */
	short xvalue;	  		  /* Our Current xvalue */
	char	buf_pgids[4];		  /* client virtual address of buffer n */
} CAMPUS2;

typedef struct wx_dbinfo
{
	short   number_buffers;
	short   read_buffer;
	short   write_buffer;
	short   display_buffer;
	off_t   wx_vrtctroff;	  /* device file offset to VRT counter */
	Unsgn32 wx_vert_ctr;	  /* Client's VRT counter */
	Unsgn32 *wx_cvrtcntr;	  /* Client's ptr to VRT counter */
	Unsgn32 *wx_svrtcntr;	  /* Window system's ptr to VRT counter */
	Unsgn32	wx_db_token;      /* Dbuf token, changed to ptr w/wid's */
	Unsgn32 WID;		  /* Mpg window id. */
	Unsgn32 UNIQUE;		  /* = 0; unique, =1, shared */
	union {
		struct wx_gt hawk;
		struct wx_egret egret;
		struct wx_quadro quadro;
		struct wx_campus2 campus2;
		char		pad[128] ;	/* try to keep union size
						   from changing in future */
	} device;
	Unsgn32	wx_db_swapint; 
} DBINFO;

typedef struct	wx_winfo
{
  /* VERSION 0 INFO STARTS HERE */
	unsigned long w_flag;		/* cliplist flag */
	long          w_magic;		/* magic number, "GRAB"=0x47524142 */
	long          w_version;	/* version, currently 2 */
	WX_LOCKP_T    w_cunlockp;	/* used to be w_list */
					/* points to unlock page */

	/* server info, meaningless to client */
	int           w_sinfofd;	/* fd of wxinfo file */
	int           w_sdevfd;		/* fd of framebuffer */
	WX_LOCKP_T    w_slockp;		/* pointer to lockpage */
	int           w_srefcnt;	/* lock count for nested locks */

	/* client info */
	char          w_devname[20];	/* framebuffer device name */
	int           w_cinfofd;	/* [1] fd of wxinfo file */
	int           w_cdevfd;		/* [1] fd of framebuffer */
	int           w_crefcnt;	/* [1] lock count for nested locks */
	Unsgn32 	w_cookie;	/* "cookie" for lock pages */
	Unsgn32 	w_filesuffix;	/* "cookie" for info file */
	WX_LOCKP_T	w_clockp;       /* [1] pointer to lock page */

	/* clipping info */
	ENTRY		*w_cclipptr;	/* [1] client virtual pointer to */
					/* clip array.			*/
	u_int		w_scliplen;	/* server's size of cliplist	*/
					/* in bytes.  Meaningless for	*/
					/* empty or rectangular shapes	*/
	/* shapes stuff */
	POINT_B2D     w_org;		/* origin of window */
	POINT_B2D     w_dim;		/* size of window */

    /* VERSION 1 INFO STARTS HERE */
	long    w_clipoff;      /* byte offset from wx_info to  */
				/* w_cliparray.                 */
	long    w_shapeoff;     /* byte offset from wx_info to  */
				/* w_shape.                     */
	long    w_clipseq;      /* clip sequence number         */
	long    w_ccliplen;     /* [1] client's size of clip list   */
				/* in bytes.                    */
	ENTRY	*w_sclipptr;	/* server virtual pointer to	*/
				/* extended clip array		*/
	u_long	filler[2] ;	/* v0 info used to be 8 bytes longer */

    /* VERSION 2 INFO STARTS HERE */

	/* cursor grabber info */
	u_int	  c_filesuffix;	/* info to derive shared cursor filename */
	CURGINFO *c_sinfo;	/* pointer to server's cursor info */
	CURGINFO *c_cinfo;	/* [1] pointer to client's cursor info */
	int	  c_cfd;	/* [1] Client side file descriptor */

	/* window id info */
	/* Note: this is treated as a struct of 4 shorts on client side */
	short   w_number_wids;		/* Number of contiguous wids alloc */
	short	w_start_wid;		/* starting wid */
	short	w_wid;			/* current wid */
	short	w_wid_pad ;		/* for the future */

	/* integer version of window bounds (hawk wants this, but it's
	   generic in nature) */

	struct {
	  int	xleft, ytop ;		/* upper-left corner, in pixels */
	  int	width, height ;		/* dimensions, in pixels */
	} w_window_boundary ;

	struct wx_dbinfo wx_dbuf;  /* double buffer info structure */

        int     w_auxdevfd;             /* Aux fd for asynch devices */
        char    w_auxdevname[20];       /* Asynch device name */
        short   w_auxdevid;             /* ID number for aux dev type */
        short   w_auxserveronly;        /* To keep SERVER_ONLY's in sync */

	WX_LOCKP_T    w_sunlockp;	/* pointer to unlockpage */
	int	w_extnd_seq ;		/* cliplist extension counter */
	int	w_clientcnt ;		/* # of clients */
	int	w_oldproto ;		/* client used old protocol */
	int	w_locktype ;		/* what type of locking */

	struct wdev	*wdev ;		/* pointer to server-internal data  */
	char	*w_srtndlink;		/* server's retained struct pointer */

	u_int	w_chng_cnt;		/* bumped when anything changes */


  /* FLOATING INFO STARTS HERE, CLIENT DO NOT REFER DIRECTLY
     TO ANYTHING BELOW THIS LINE */
	Static_Obj(w_shape,struct class_SHAPE);
	ENTRY	w_cliparray;
} WXINFO ;


/* [1] NOTE: these fields are obsolete.  Client programs should keep this
 * information in a private location so that more than one client may
 * grab the same window.  The WXCLIENT structure below is provided for
 * this purpose.
 */

#define	WG_LOCKDEV	0	/* use GRABPAGEALLOC from fb */
#define	WG_WINLOCK	1	/* use winlock functions */



	/* client-private data.  By using this structure instead of
	 * the wx_info structure above, multiple clients can grab the
	 * same window.  There will be a new protocol request to let
	 * the server know that we will be using this private structure.
	 * The server can only permit one client to grab using the old
	 * protocol.
	 */


typedef	struct wx_client
{
	WXINFO		*w_info ;	/* pointer to shared memory */
	struct wx_client *w_next ;	/* for client use */
	caddr_t		w_client ;	/* for client use */
	int		w_clip_seq ;	/* last recorded change count */
	int		w_extnd_seq ;	/* last recorded extension count */
	int		w_cinfofd;	/* fd of wxinfo file */
	int		w_cdevfd;	/* fd of framebuffer */
	int		w_crefcnt;	/* lock count for nested locks */
	Unsgn32 	w_cookie;	/* "cookie" for lock pages */
	WX_LOCKP_T	w_clockp;	/* pointer to lock page */
	WX_LOCKP_T	w_cunlockp;	/* points to unlock page */
	ENTRY		*w_cclipptr;	/* client virtual pointer to	*/
					/* clip array.			*/
	long		w_ccliplen;	/* client's size of clip list	*/
					/* in bytes.			*/

	/* cursor grabber info */
	CURGINFO *c_cinfo;	/* pointer to client's cursor info */
	int	  c_cfd;	/* Client side file descriptor */
} WXCLIENT ;

typedef	struct wx_winlist
{
	WXINFO		*w_info ;	/* pointer to shared memory */
	char		*clientp;	/* pointer to Dga_window */
	struct wx_winlist *w_next;	/* next in list */
	Unsgn32		w_cookie;	/* "cookie" for lock pages */
	int		w_refcnt;	/* reference count */
} WXWINLIST;


#ifndef	WMODIF
#define	WMODIF	1
#endif	/* WMODIF */

#define WX_PAGESZ	(8*1024)
#define WXINFO_OFF	(2*WX_PAGESZ)
#define WG_LOCK(x)	(*(int *)(x)) = 1
#define WG_UNLOCK(x)	(*(int *)(x)) = 0

#define MINSHMEMSIZE	(8*1024)
#define	WXCLIPSIZE(infop)	\
	(MINSHMEMSIZE-(int)((char *)&(infop)->w_cliparray-(char *)(infop)))

extern	Unsgn32 *sh_wg_dummy;

#define wg_init()		sh_wg_init()

#define wg_get_grab(ras)	sh_wg_get_grab(ras)

#ifdef SH_USER

#define wg_initras(ras)		((ras)->ras_infop = sh_wg_dummy)
#define	wg_winfop(ras)		((WXINFO *)(ras)->ras_infop)
#define	wg_cinfop(ras)		((WXCLIENT *)(ras)->ras_cinfop)
#define	shrtndp(ras)		((SHARED_RETAINED_INFO *)(ras)->ras_infop)
#define	shpxp(ras)		((SHARED_PIXMAP_INFO *)(ras)->ras_infop)
#define	cshrtndp(ras)		((SHRX_CLIENT *)(ras)->ras_cinfop)
#define	cshpxp(ras)		((SHPX_CLIENT *)(ras)->ras_cinfop)
#define	wg_check_grab(ras)	((ras)->ras_infop != sh_wg_dummy)

#define wg_lock(ras)				\
    do {					\
    if( (!Get_Raster(ras, RAS_SHARED)) && \
	wg_check_grab(ras)  &&			\
	(wg_cinfop(ras)->w_crefcnt)++ == 0) {	\
	    WG_LOCK(wg_cinfop(ras)->w_clockp);	\
	    if ((wg_winfop(ras)->w_flag) ||	\
	         (wg_cinfop(ras)->w_clip_seq != \
		 wg_winfop(ras)->w_clipseq))    \
	        sh_wg_get_clip(ras);		\
        }					\
    } while (0)

#define wg_unlock(ras)				\
    do {					\
    if( (!Get_Raster(ras, RAS_SHARED)) && \
	wg_check_grab(ras)  &&			\
	--(wg_cinfop(ras)->w_crefcnt) == 0)	\
	WG_UNLOCK(wg_cinfop(ras)->w_cunlockp);	\
    } while (0)

#define wg_lock_all(sras,rras,win)				\
    do {							\
	if( (!Get_Raster(sras, RAS_SHARED)) && 			\
	wg_check_grab(sras)  &&					\
	(wg_cinfop(sras)->w_crefcnt)++ == 0) {			\
	    WG_LOCK(wg_cinfop(sras)->w_clockp);			\
	    if (*(Unsgn32 *)(sras)->ras_infop) {		\
		if ((wg_winfop(sras)->w_flag & WMODIF) ||	\
	            (wg_cinfop(sras)->w_clip_seq != 		\
		     wg_winfop(sras)->w_clipseq)) {		\
	                sh_wg_get_clip(sras);			\
    		    if( Get_Raster(rras, RAS_SHARED_RETAINED) &&\
 		    wg_check_grab(rras))			\
	    	    sh_wg_get_shared_retained(sras, rras, win, WMODIF);\
		} else {					\
    		    if( Get_Raster(rras, RAS_SHARED_RETAINED) &&\
 		    wg_check_grab(rras))			\
		    if ((shrtndp(rras)->s_modified) !=		\
			 (cshrtndp(rras)->c_modified))		\
	    	        sh_wg_get_shared_retained(sras, rras, win, 0);\
		}						\
	    }							\
	}							\
    } while (0)

#define wg_unlock_all(sras,rras,win)		\
    do {					\
        wg_unlock(sras);			\
    } while (0)

#define wg_pxlock_all(sras,pras,win)				\
    do {							\
	if( (!Get_Raster(sras, RAS_SHARED)) && 			\
	wg_check_grab(sras)  &&					\
	(wg_cinfop(sras)->w_crefcnt)++ == 0) {			\
	    WG_LOCK(wg_cinfop(sras)->w_clockp);			\
	    if (*(Unsgn32 *)(sras)->ras_infop) {		\
		if ((wg_winfop(sras)->w_flag & WMODIF) ||	\
	            (wg_cinfop(sras)->w_clip_seq != 		\
		     wg_winfop(sras)->w_clipseq)) {		\
	                sh_wg_get_clip(sras);			\
    		    if( Get_Raster(pras, RAS_SHARED_PIXMAP) &&  \
 		    wg_check_grab(pras))			\
	    	    sh_wg_get_shared_pixmap(sras, pras, win);   \
		} else {					\
    		    if( Get_Raster(pras, RAS_SHARED_PIXMAP) &&  \
 		    wg_check_grab(pras))			\
		    if ((shpxp(pras)->s_modified) !=		\
			 (cshpxp(pras)->c_modified))		\
	    	        sh_wg_get_shared_pixmap(sras, pras, win);\
		}						\
	    }							\
	}							\
    } while (0)

#define wg_pxunlock_all(sras,pras,win)		\
    do {					\
        wg_unlock(sras);			\
    } while (0)


#define wg_set_grab(ras,val,f)	sh_wg_set_grab_usr(ras,val,f)
#define wg_set_clip(ras)

#define	ras_lock	ras_infop

#define wg_raster_exists	0

#else	/* SH_USER (System) */

#define wg_initras(ras)		((ras)->ras_infop = sh_wg_dummy)
#define	wg_winfop(ras)		((WXINFO *)(ras)->ras_infop)
#define	wg_check_grab(ras)	((ras)->ras_infop != sh_wg_dummy)

#define wg_lock(ras)				\
    do {					\
    if( (!Get_Raster(ras, RAS_SHARED)) && 	\
	wg_winfop(ras)->w_srefcnt++ == 0)	\
	WG_LOCK(wg_winfop(ras)->w_slockp);	\
    } while (0)

#define wg_unlock(ras)				\
    do {					\
    if( (!Get_Raster(ras, RAS_SHARED)) && 	\
	--wg_winfop(ras)->w_srefcnt == 0)	\
	WG_UNLOCK(wg_winfop(ras)->w_sunlockp);	\
    } while (0)

#define wg_set_grab(ras,val,f)	sh_wg_set_grab_sys(ras,val,f)
#define wg_set_clip(ras)			\
    do {					\
    if( (!Get_Raster(ras, RAS_SHARED)) && 	\
	ras->ras_infop != sh_wg_dummy)		\
	    sh_wg_set_clip(ras);		\
    } while (0)

#define wg_lockall(ras)		sh_wg_lockall(ras)
#define wg_unlockall(ras)	sh_wg_unlockall(ras)

#define	ras_lock	ras_infop

extern	caddr_t	sh_wg_wlist;
#define wg_raster_exists	sh_wg_wlist

#endif	/* SH_USER */

#else	/* WINDOWGRABBER */

#define wg_init()
#define wg_initras(r)
#define wg_set_clip(r)
#define wg_lock(r)
#define wg_unlock(r)
#define wg_get_grab(r)
#define wg_set_grab(r,v,f)
#define	wg_check_grab(ras)
#define wg_lockall(r)
#define wg_unlockall(r)

#define wg_raster_exists	0

#endif	/* WINDOWGRABBER */

#ifdef WGAUXDEV

#define SDOS_AUXID              42		/* Can be anything, really */
#define SDOS_NAME_ROOT          "/dev/sdos"	/* /dev/sdos[0-9] */
#define SDOS_NAME_ROOT_LEN      9		/* just the root len */
/* This macro is what gets put into the RAS_SERVER_ONLY in the cg*Ras.c files */
#define CheckAuxDevs(_ras, _val) \
{ extern int w_auxdevs_present, w_newwinsadded; \
            if (w_auxdevs_present || w_newwinsadded) \
              handle_auxdevs(_ras, _val); }

#ifndef FB_GRABHW	/* Take this out when GRABHW is in O/S */
#ifdef SYSV
#define FB_GRABHW       _IOR('t', 19, int)
#define FB_UNGRABHW     _IO('t', 20)
#else
#define FB_GRABHW       _IOR(t, 19, int)
#define FB_UNGRABHW     _IO(t, 20)
#endif /* SYSV */
#endif  FB_GRABHW

#endif  WGAUXDEV

#define _WGRAB
#endif	/* _WGRAB */
