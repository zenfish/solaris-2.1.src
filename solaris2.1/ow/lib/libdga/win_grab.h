/*
 * @(#)win_grab.h 1.8 91/07/07
 */

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * win_grab.h - DGA Window Grabber definitions
 */

#ifndef _WIN_GRAB_H
#define _WIN_GRAB_H


/****
 *
 * WIN_GRAB.H Window Grabber
 *
 * This file describes the shared memory info page used by the window
 * grabber.  Many of the structures are shapes specific, and their
 * definitions are copied from shapes #include files.  If the shapes
 * structures are changed, then this file would be messed up; but
 * if that happens, a lot of other things would get messed up too, so
 * let's hope that it never happens.
 *
 * This structure is defined in such a way as to allow expansion.  In
 * particular, the field 'w_clipoff' contains the offset, in bytes, of
 * the clip data relative to the start of the window information area.
 * Do not attempt to refer directly to the 'w_shape_hdr' element of
 * this structure, as that can cause old executables to break with new
 * servers.
 *
 * It is anticipated that other "offset" fields will be added to this
 * structure as the information in the window-info area expands.
 *
 *
 * MACROS: These return info from the client page.
 *
 *	wx_infop(clientp)	the info page.
 *	wx_devname_c(clientp)	returns the w_devname field.
 *	wx_version_c(clientp)	the version
 *	wx_lock_c(clientp)	locks the info page.
 *	wx_unlock_c(clientp)	unlocks the info page.
 *
 * These return info from the info page.
 *
 *	wx_devname(infop)	returns the w_devname field.
 *	wx_version(infop)	the version
 *
 *	wx_shape_flags(infop)	Shapes flag
 *
 * Here is a brief description of the WXINFO structure elements
 * which are relavent to the client:
 *
 *	w_flag		set to WMODIF by the server whenever any field
 *			in the window info area is changed.  Set back to
 *			WSEEN by the client once the info has been read.
 *			The window-info area should be locked while examining
 *			this flag and copying information from the
 *			window-info area.
 *	w_magic		Set to 0x47524142 ("GRAB").
 *	w_version	version of window-info area.  This header file
 *			currently describes version 1.	Programs should
 *			check the version number and either refuse to run
 *			with older versions or at least be careful not to
 *			use fields not defined in older versions.  The
 *			comments in the WXINFO structure definition will
 *			show you which these are.
 *	w_devname	Ascii device name.  Let's hope there's never a
 *			framebuffer with a filename larger than 20 characters.
 *	w_cinfofd	File descriptor of wininfo file.  This file has
 *			been mmap'ed, so there is no reason for the
 *			application to need to use this.
 *	w_cdevfd	File descriptor of the framebuffer named in w_devname.
 *	w_crefcnt	Lock count for nested locking.
 *	w_cookie	Internal use only.  NOT related to the window cookie
 *			that was returned by X_GrabWindow().
 *	w_clockp	pointer to lockpage, used by wx_lock().
 *	w_clipoff	Byte offset from start of info page to start of
 *			clip list.
 *	w_clipsize	size of cliplist.
 *	w_org, w_dim	window dimensions, i.e. bounding box of whole window
 *			In 16-bit signed fract format.
 *	w_shape		cliplist info
 *
 *
 * Interpreting the clip info:
 *
 *  The client is interested in the following structures:
 *    w_shape_hdr	pointed to via the wx_clipinfo macro.
 *    w_shape		contains flags and a bounding-box for the cliplist.
 *    cliparray		follows w_shape.  Contains the clip list.
 *
 *  w_shape.SHAPE_FLAGS contains flags that describe the cliplist.  If
 *  DGA_SH_EMPTY_FLAG is set, then the clip list is empty (window obscured or
 *  something).
 *
 *  If DGA_SH_RECT_FLAG is set, the clip list is a single rectangle
 *  described by w_shape->SHAPE_{XMIN,YMIN,XMAX,YMAX}.
 *
 *  For non-empty cliplists, use the dga_win_clipinfo(win) routine to get
 *  a pointer to the cliplist.
 *
 *  "Normal" cliplists are a sequence of signed shorts which describes
 *  a sequence of rectangles.  The data consists of a sequence of one
 *  or more ymin,ymax pairs, each of which is followed by a sequence of
 *  one or more xmin,xmax pairs.  xmin,xmax sequences are terminated by
 *  a single value of DGA_X_EOL.  ymin,ymax sequences are terminated by a
 *  single value of DGA_Y_EOL.  This is best described with some sample
 *  code:
 *
 *	short x0,y0,x1,y1 ;
 *
 *	ptr = dga_win_clipinfo(win) ;
 *	while( (y0=*ptr++) != DGA_Y_EOL )
 *	{
 *	  y1 = *ptr++ ;
 *	  while( (x0=*ptr++) != DGA_X_EOL )
 *	  {
 *	    x1 = *ptr++ ;
 *	    printf("rectangle from (%d,%d) to (%d,%d)\n",x0,y0,x1-1,y1-1) ;
 *	  }
 *	}
 *
 *  Note that the xmax,ymax values are actually one pixel too high.  This
 *  may be a bug or a feature, I don't know.
 *
 ****/

#ifdef SVR4
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#include <dga.h>


#ifndef	WMODIF			/* cliplist flag, one of: */
#define	WMODIF	1		/* server has set a new cliplist */
#define	WEXTEND	2		/* extended cliplist present	*/
#define	WXMAGIC	0x47524142	/* "GRAB" */
#endif	WMODIF

#define	WX_PAGESZ	(8*1024)

typedef	struct { unsigned int t; int   x, y; } POINT_B2D;

#ifndef	_SH_CLASS
typedef	void	*OBJID ;
typedef	OBJID	(*CLASS_OPER)() ;

typedef	struct {
	  unsigned char	type ;
	  unsigned char	id ;
	} CLASS ;

struct	obj_hdr {
	  unsigned int	obj_flags : 8 ;
	  unsigned int	obj_size : 24 ;
	  CLASS		obj_class ;
	  unsigned short obj_use ;
	  CLASS_OPER	*obj_func ;
	} ;
#endif	_SH_CLASS

#ifndef	_SH_SHAPE_INT
struct	class_SHAPE_vn {
	  unsigned char	SHAPE_FLAGS ;
	  unsigned char	SHAPE_SIZE ;	/* new with 1.1 */
	  short		SHAPE_YMIN ;
	  short		SHAPE_YMAX ;
	  short		SHAPE_XMIN ;
	  short		SHAPE_XMAX ;
	  short		SHAPE_X_EOL ;
	  union {
	    short	SHAPE_Y_EOL ;
	    short	*obj ;		/* new with 1.1 */
	  } u ;
	} ;

struct	class_SHAPE_v0 {
	  unsigned char	SHAPE_FLAGS ;
	  short		SHAPE_YMIN ;
	  short		SHAPE_YMAX ;
	  short		SHAPE_XMIN ;
	  short		SHAPE_XMAX ;
	  short		SHAPE_X_EOL ;
	  short		SHAPE_Y_EOL ;
};

#endif	_SH_SHAPE_INT

#define	DGA_SH_RECT_FLAG	1
#define	DGA_SH_EMPTY_FLAG	128


/* Cursor Grabber defines and structures */

#define DGA_CURSOR_DOWN 0
#define DGA_CURSOR_UP   1
#define DGA_CURG_MAGIC  0x43555247

typedef struct { short   x, y; } Dga_coord_2d;

typedef struct dga_curs_mpr {
    u_int		curg_linebytes;
    Dga_coord_2d	curg_dim;
    u_char		curg_depth;
/* image data floats under here */
} Dga_curs_mpr;

typedef struct dga_cursinfo
{
	u_int		c_magic;	/* magic no, "CURG"=0x43555247 */
	u_int		c_filesuffix;	/* to derive cursor grabber filename */
	caddr_t		c_pad;		/* No longer used */
	int		c_scurgfd;	/* file descriptor for server */
	int		c_ref_cnt;	/* total number of cur-grabbers*/
	int		c_state_flag;	/* client/server can set this */
	u_int		c_chng_cnt;	/* Change count */
	int		c_index;	/* entry no. in global array */
	Dga_coord_2d	c_org;		/* top left */
	Dga_coord_2d	c_hot_spot;	/* why bother with this? */
	int		c_offset;	/* offset in bytes from top of
					   page to save_under info */
	Dga_curs_mpr	*c_sptr;	/* server's ptr to save_unders*/
	u_int		c_cookie;	/* "cookie" for lock pages */
	caddr_t		c_slockp;	/* all windows on this screen use */
	caddr_t		c_sunlockp;	/* the same lock context */
	int		c_locktype;
	int		c_smemsize;	/* number of bytes for saved cursor */ 

	/* FLOATING INFO STARTS HERE, CLIENT DO NOT REFER DIRECTLY
	 * TO ANYTHING BELOW THIS LINE
	 */

	Dga_curs_mpr	c_saved_under;	/* this gets puts back up */

} Dga_cursinfo;


typedef	struct	wx_winfo
{
  /* VERSION 0 INFO STARTS HERE */
	  unsigned long	w_flag;		/* cliplist flag */
	  long		w_magic;	/* magic number, "GRAB"=0x47524142 */
	  long		w_version;	/* version, currently 2 */
	  Dga_lockp	w_cunlockp;	/* used to be w_list */
					/* points to unlock page */

	  /* server info, meaningless to client */
	  int		w_sinfofd;	/* fd of wxinfo file */
	  int		w_sdevfd;	/* fd of framebuffer */
	  Dga_lockp	w_slockp;	/* pointer to lockpage */
	  int		w_srefcnt;	/* lock count for nested locks */

	  /* client info */
	  char		w_devname[20];	/* framebuffer device name */
	  int		w_cinfofd;	/* fd of wxinfo file */
	  int		w_cdevfd;	/* fd of framebuffer */
	  int		w_crefcnt;	/* lock count for nested locks */

	  unsigned long	w_cookie;	/* "cookie" for lock pages */
	  unsigned long	w_filesuffix;	/* "cookie" for info file */
	  Dga_lockp	w_clockp;	/* pointer to lock page */

	  /* clipping info */
	  short		*w_cclipptr;	/* client virtual pointer to	*/
					/* clip array.			*/
	  unsigned int	w_scliplen;	/* server's size of cliplist	*/
					/* in bytes.			*/
	  /* shapes stuff */
	  POINT_B2D	w_org;		/* origin of window */
	  POINT_B2D	w_dim;		/* size of window */

	  /* VERSION 1 INFO STARTS HERE */

	  union {
	    struct {
		long	w_clipoff;	/* byte offset from wx_info to	*/
					/* w_cliparray.			*/
		long	w_shapeoff;	/* byte offset from wx_info to	*/
					/* w_shape.			*/
		u_int	w_clipseq;	/* clip sequence number		*/
		long	w_ccliplen;	/* client's size of clip list	*/
					/* in bytes.			*/
		int	*w_sclipptr;	/* server's pointer to clip array */
	    } vn;
	    struct {
		struct	obj_hdr w_shape_hdr ;	/* not useful to client */
		struct	class_SHAPE_v0 w_shape ;
		short	w_cliparray;
	    } v0;
	  } u;


	/* VERSION 2 INFO STARTS HERE */

	/* cursor grabber info */
	u_int		c_filesuffix;	/* to derive shared cursor filename */
	Dga_cursinfo	*c_sinfo;	/* pointer to server's cursor info */
	caddr_t		c_pad1;		/* obsolete */
	int		c_pad2;		/* obsolete */

	/* wid info */
	struct	dga_widinfo w_wid_info;	/* WID info structure */

	/* integer version of window bounds */
	struct {
	  int	xleft, ytop ;		/* upper-left corner, in pixels */
	  int	width, height ;		/* dimensions, in pixels */
	} w_window_boundary ;

	/* db info */
	struct	dga_dbinfo wx_dbuf;	/* double buffer info structure */

	int	w_auxdevfd;		/* Aux fd for asynch devices */
	char	w_auxdevname[20] ;	/* Asynch device name */
	short	w_auxdevid ;		/* ID number for aux dev type */
	short	w_auxserveronly;	/* To keep SERVER_ONLY's in sync */

	Dga_lockp	w_sunlockp;	/* pointer to unlockpage */
	int	w_extnd_seq ;		/* cliplist extension counter */
	int	w_clientcnt ;		/* # of clients using new protocol */
	int	w_oldproto ;		/* client used old protocol */
	int	w_locktype ;		/* what type of locking */

	caddr_t	wdev ;			/* pointer to server-internal data  */
	char	*w_srtndlink;		/* server's retained struct pointer */

	u_int	w_chng_cnt;		/* bumped when anything changes */


  /* FLOATING INFO STARTS HERE, DO NOT REFER DIRECTLY
     TO ANYTHING BELOW THIS LINE */

	  struct obj_hdr w_shape_hdr ;	/* not useful to client */
	  struct class_SHAPE_vn w_shape ;
	  short	w_cliparray;
} WXINFO ;


#define	WG_LOCKDEV	0	/* use GRABPAGEALLOC from fb */
#define	WG_WINLOCK	1	/* use winlock functions */


/*
 *  Window grabber info macros
 */


#define	wx_infop(clientp)	((WXINFO *) (clientp)->w_info)

#define	wx_version(infop)	((infop)->w_version)

#define wx_shape_flags(infop)			\
	(((struct class_SHAPE_vn *)		\
	    ((char *)(infop) +			\
	     (infop)->u.vn.w_shapeoff))->SHAPE_FLAGS)	\


#endif /* _WIN_GRAB_H */
