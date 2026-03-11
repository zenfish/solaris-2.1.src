#ident  "@(#)win_grab.c 1.9 92/10/02 LIBDGA SMI" 
 
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */ 
 
/* 
 * win_grab.c - the client side code for DGA window grabber
 */

/****
 *
 *
 *	Shared window synchronization routines - client side
 *
 *
 *	Code shamelessly stolen from server shapes code.
 *
 * Functions:
 *
 *    Dga_window
 *    dga_win_grab(devfd, token)
 *		int		devfd ;
 *		Dga_token	token ;
 *
 *	Grab a window.  'token' is the window-info handle returned by
 *	XDgaGrabWindow.  'devfd' is the file descriptor of the frame buffer
 *	if known, -1 otherwise.  If you specify -1, dga_win_grab will open the
 *	frame buffer.  The frame buffer fd may be inquired from the returned
 *	Dga_window structure via the dga_win_devfd() routine.
 *
 *	Returns a pointer to the a struct dga_window on success, NULL on
 *	failure.
 *
 *
 *
 *    dga_win_ungrab(infop, cflag)
 *		Dga_window	infop ;
 *		int		cflag ;
 *
 *	Ungrab a window.  All resources allocated by dga_win_grab are freed.
 *	If 'cflag' is nonzero, the framebuffer fd described for the device
 *	is also closed.
 *
 *	The application should call XDgaUnGrabWindow(dpy,win) after
 *	calling dga_win_ungrab() so that the server may free the window-info
 *	page at the other end.
 *
 *
 *
 *	short *
 *	dga_win_clipinfo(win)
 *		Dga_window	win ;
 *
 *	Returns pointer to cliplist.  Replaces old wx_sh_clipinfo_c() macro.
 *
 *
 *
 *	char *
 *	dga_win_fbname(win)
 *		Dga_window	win ;
 *
 *	Returns name of fb.  Replaces old wx_devname_c() macro.
 *
 *
 *
 *	int
 *	dga_win_clipchg(win)
 *		Dga_window	win ;
 *
 *	Returns 1 if cliplist changed since last call.  Replaces old
 *	wx_modif_c() and wx_seen_c() macros.
 *
 *
 *
 *	int
 *	dga_win_curschg(win)
 *		Dga_window	win ;
 *
 *	Returns 1 if cursor changed since last call.
 *
 *
 *
 *	int
 *	dga_win_rtnchg(win)
 *		Dga_window	win ;
 *
 *	Returns 1 if retained info changed since last call.
 *
 *
 *
 *	int
 *	dga_win_devfd(win)
 *		Dga_window	win ;
 *
 *	Returns framebuffer fd.
 *
 *
 *
 *	dga_win_bbox(win, xp, yp, widthp, heightp)
 *		Dga_window win;
 *		int *xp, *yp, *widthp, *heightp;
 *
 *	Returns window bounding box
 *
 *
 *
 *	int
 *	dga_win_singlerect(win)
 *		Dga_window win;
 *
 *	Returns nonzero if the window is a single rectangle.
 *
 *
 *
 *	int
 *	dga_win_empty(win)
 *		Dga_window win;
 *
 *	Returns nonzero if the window is empty.
 *
 *
 *
 *	int
 *	dga_win_obscured(win)
 *		Dga_window win;
 *
 *	Returns nonzero if the window is obscured.
 *
 *
 *
 *	int
 *	dga_win_cursactive(win)
 *		Dga_window win;
 *
 *	Returns nonzero if the cursor grabber is active.
 *
 *
 *
 *	void
 *	dga_win_cursupdate(win, func, data)
 *		Dga_window	win;
 *		void		(*func)();
 *		caddr_t		data;
 *
 *	Decide if the cursor needs to be taken down, and if so, call
 *		(*func)(data, win, x, y, mem)
 *			caddr_t		data ;
 *			Dga_window	win ;
 *			int		x,y ;
 *			Dga_curs_mpr	*mem ;
 *
 *
 *
 *	Dga_dbinfo *
 *	dga_win_dbinfop(win)
 *		Dga_window win;
 *
 *	Return dbinfo pointer.
 *
 *
 *
 *	Dga_widinfo *
 *	dga_win_widinfop(win)
 *		Dga_window win;
 *
 *	Return window id info pointer.
 *
 ****/
#include <stdio.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <X11/Xlib.h>

#include "win_grab.h"
#include "rtn_grab.h"


#ifdef SVR4
#include <sys/fbio.h>
#include <sys/fcntl.h>
#else
#include <sun/fbio.h>
#include <fcntl.h>
#endif
 
#define	GRABFILE	"/tmp/wg"
#define	CURGFILE	"/tmp/curg"
#define	NDIGITS		8

#define	MINSHMEMSIZE	(8*1024)
#define	MAXSHMEMSIZE	(0x00040000)
#define WX_PAGESZ       (8*1024)

#ifdef DEBUG
extern	int	sys_nerr, errno ;
extern	char	*sys_errlist[] ;
#endif

/* Some structure definition for internal bookkeeping */
typedef struct dga_winlist {
 	Dga_token		w_token;	 /* Token associated with win */
	int 			num_clientp;
	struct dga_window	*dga_clientplist;/*List of client ptrs in win */
	struct dga_winlist	*next_winlist;  /* Next link in the dga list */
	
} *Dga_winlist;

static struct dga_winlist *dga_wlist = NULL;
static int dga_win_update();


/******************************************
 *
 * dga_win_grab:
 *
 *	create shared memory file for window information
 *	map to lock page
 *
 *	arguments:
 *
 *	int	devfd;	INPUT
 *		file descriptor of graphics device
 *
 *	Dga_token	token;	INPUT
 *		magic cookie supplied by the server
 *
 *	returns a user virtual address for a dga_window structure.
 *	returns NULL if anything goes awry.
 *
 *	'devfd' is the file descriptor of the frame buffer, if known,
 *	-1 otherwise.  If you specify -1, wx_grab will open the
 *	frame buffer.  The frame buffer fd may be inquired from the returned
 *	Dga_window ptr to the struct dga_window via the dga_win_devfd() routine.
 *
 *****************************************/

Dga_window
dga_win_grab(devfd, token)
	int		devfd;
	Dga_token	token;
{
	register WXINFO	*infop;
	register Dga_window clientp ;
	register Dga_winlist wlist;
	int	lockfd ;
	Dga_lockp	lockp, unlockp ;
	char	*lock ;
	char	filename[sizeof(GRABFILE)+NDIGITS+1];
	int	filefd;
	int	locktype ;

	/* First, check if already grabbed by this client */
	for(wlist = dga_wlist;wlist != NULL;wlist = wlist->next_winlist) {
		if (wlist->w_token == token) {
			Dga_window orig_clientp,new_clientp;

			/* Fix for bug#1103235 
			 * If multiple clients are grabbing the same
			 * window, then we duplicate the per client info
			 * structure and return that instead of the original
			 * allocated clientp structure. Also remember to add
			 * this new info structure to the linked list. This 
			 * change obsoletes the w_grab_count field which
			 * will always be equal to 1
			*/
			if ((new_clientp =  
			(Dga_window) malloc(sizeof(struct dga_window))) == NULL)
		            	return NULL ;
			orig_clientp = dga_wlist->dga_clientplist;
			*new_clientp = *orig_clientp;
			new_clientp->w_lockcnt =0;
			new_clientp->w_grab_count =1;

			++(dga_wlist->num_clientp);

			/* Add it to the list of clientp structure associated
			 * with this window
			*/	
			new_clientp->w_next = orig_clientp;
			dga_wlist->dga_clientplist = new_clientp;
			return new_clientp;
		}
	}

	if( (clientp = (Dga_window) malloc(sizeof(struct dga_window))) == NULL )
	    return NULL ;

	sprintf(filename, "%s%08x", GRABFILE, token);

        if ((filefd = open(filename,O_RDWR,0666))<0) {
	    return((Dga_window)NULL);
	}

	/* map the wx_winfo area */
        infop = (WXINFO *)mmap(0,
			    MAXSHMEMSIZE,
			    PROT_READ|PROT_WRITE,
			    MAP_SHARED,
			    filefd,
			    (off_t)0);

	if (infop == (WXINFO *)-1) {
	    close(filefd);
	    free(clientp) ;
	    return((Dga_window)NULL);
	}

	/* open the frame buffer if not already opened by client */
	if( devfd >= 0 )
	  lockfd = devfd ;
	else
	{
	  lockfd = open(infop->w_devname, O_RDWR,0666) ;
	  if( lockfd < 0 )
	  {
#ifdef DEBUG
	    fprintf(stderr, "wx_grab: cannot open %s, %s\n",
		infop->w_devname, sys_errlist[errno]) ;
#endif
	    munmap((caddr_t)infop, MAXSHMEMSIZE) ;
	    close(filefd) ;
	    free(clientp) ;
	    return NULL ;
	  }
	}

	clientp->w_info = (caddr_t)infop ;
	clientp->w_devfd = lockfd ;
	clientp->w_infofd = 0; /* no longer needed */

	clientp->curs_info = NULL; /* must set up here, may be changed below */
	clientp->curs_fd = -1;

	lockp = NULL; /* init to NULL for check below */
	unlockp = NULL;

	/* On cursor-grabbed devices, find out if we already have a
	 * lockp, unlockp, and cursor page mapping for this device.
	 * We don't want to grab the same lockpage, etc. twice.
	 */
	if (infop->w_version >= 2  &&  infop->c_sinfo) {
	    Dga_window winp, check_other_curg_windows();

	    winp = check_other_curg_windows(infop);
	    if (winp) {
		clientp->curs_fd = winp->curs_fd;
		clientp->curs_info = winp->curs_info;
		lockp = winp->w_lockp;
		unlockp = winp->w_unlockp;
		}
	    }

	if (lockp == NULL) { /* only get new lock pages if necessary */
	locktype = infop->w_version >= 2 ? infop->w_locktype : WG_LOCKDEV ;
	switch( locktype )
	  {
	  case WG_LOCKDEV:
	    /* map the lock page */
	    lockp = (Dga_lockp)mmap(0,
			WX_PAGESZ,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			lockfd,(off_t)infop->w_cookie);

	    if (lockp == (Dga_lockp)-1) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: cannot map lock page, %s\n",
		    sys_errlist[errno]) ;
#endif
		munmap((caddr_t)infop, MAXSHMEMSIZE) ;
		close(filefd);
		if( devfd < 0 )
		  close(lockfd) ;
		free(clientp) ;
		return(NULL);
	    }

	    /* map the unlock page */
	    unlockp = (Dga_lockp)mmap(0,
			WX_PAGESZ,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			lockfd,(off_t)infop->w_cookie) ;

	    if(unlockp == (Dga_lockp)-1) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: cannot map unlock page\n") ;
#endif
		munmap((caddr_t)lockp, WX_PAGESZ) ;
		munmap((caddr_t)infop, MAXSHMEMSIZE) ;
		close(filefd);
		if( devfd < 0 )
		  close(lockfd) ;
		free(clientp) ;
		return(NULL);
	    }
	    break ;

	  case WG_WINLOCK:
	    if( _dga_winlockat(infop->w_cookie, &lockp, &unlockp) != 0 ) {
		munmap((caddr_t)infop, MAXSHMEMSIZE);
		close(filefd);
		if( devfd < 0 )
		    close(lockfd) ;
		free(clientp) ;
		return(NULL);
		}
	    break ;
	  }
	}

	clientp->w_lockp = lockp ;
	clientp->w_unlockp = unlockp ;

	/* cursor grabber stuff */
	if ((infop->w_version >= 2)  &&  (infop->c_sinfo) &&
	  ((clientp->curs_fd == -1) || (clientp->curs_info == NULL))) {
	    char    cfn[sizeof(CURGFILE)+NDIGITS+1];
	    int	    curs_fd;
	    
	    strcpy(cfn,CURGFILE);
	    sprintf(cfn+sizeof(CURGFILE)-1,"%08x", infop->c_filesuffix);
	    
	    /* open the shared cursor page */
	    if ((curs_fd = open(cfn, O_RDWR,0666))<0) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: cannot open cursor grabber page\n") ;
#endif		
		release_lockpages(devfd, clientp);
		return((Dga_window)NULL);
	    }
	    clientp->curs_fd = curs_fd;

	    /* Map it */
	    clientp->curs_info = (caddr_t) mmap(0,
			MINSHMEMSIZE,	
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			curs_fd,
			(off_t)0);
			
	    if (clientp->curs_info == (caddr_t) -1) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: cannot map cursor page, %s\n",
		    sys_errlist[errno]) ;
#endif
		close(curs_fd);
		release_lockpages(devfd, clientp);
		return(NULL);
	    }
	    /* check to see if you have a good magic number */
	    if (((Dga_cursinfo *) (clientp->curs_info))->c_magic !=
		DGA_CURG_MAGIC) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: wrong cursor page mapped, %s\n",
		    sys_errlist[errno]) ;
#endif		
		munmap(clientp->curs_info, MINSHMEMSIZE) ;
		close(curs_fd);
		release_lockpages(devfd, clientp);
		return(NULL);
	    }
	}

	/* success, fill out rest of structure */
	clientp->w_token = token;
	clientp->w_client = 0 ;
	clientp->c_clipseq = 0 ;
	clientp->s_clipseq_p = &(infop->u.vn.w_clipseq) ;
	clientp->w_update_func = dga_win_update ;
	clientp->w_lock_func = NULL;
	clientp->w_unlock_func = NULL;
	clientp->w_lockcnt = 0;
	if (infop->w_version != 0)
	  clientp->w_clipptr = (short *)((char *)infop+infop->u.vn.w_clipoff);
	if (infop->w_version < 2) {
		clientp->c_chngcnt = 0;
		clientp->s_chngcnt_p = clientp->s_clipseq_p;
		}
	else if ((infop->u.vn.w_shapeoff - 12) <=
	    ((char *)&infop->w_srtndlink -(char *)infop)) {
					/* Hack to run correctly on OWV3 beta */
		if (clientp->curs_info == NULL) {
					/* Just like pre version 2 */
			clientp->c_chngcnt = 0;
			clientp->s_chngcnt_p = clientp->s_clipseq_p;
			}
		else {
					/*
					 * freeze chngcnt at zero,
					 * ptr points to non-zero, so
					 * DGA_WIN_MODIF will always call
					 * dga_win_update
					 */
			clientp->c_chngcnt = 0;
			clientp->s_chngcnt_p = (u_int *) &clientp->s_chngcnt_p;
			}
		}
	else {
		clientp->c_chngcnt = 0;
		clientp->s_chngcnt_p = &(infop->w_chng_cnt);
		}

	if ((infop->w_version < 2) || (clientp->curs_info == NULL)) {
		clientp->s_curseq_p = &clientp->c_curseq;
		clientp->c_curseq = 0;
		}
	else {
		clientp->s_curseq_p =
		    &(((Dga_cursinfo *) (clientp->curs_info))->c_chng_cnt);
		clientp->c_curseq =
		    ((Dga_cursinfo *) (clientp->curs_info))->c_chng_cnt - 1;
		/* so first test of dga_win_curschg will see a change */
		}

	clientp->db_enabled = 0;
	clientp->c_rtnseq = 0;
	clientp->s_rtnseq_p = &clientp->c_rtnseq;
	clientp->rtn_info = NULL;
	clientp->rtn_flags = 0;

	/* add to linked list of grabbed windows - for internal bookkeeping
	 * Note: this should be done last in order for other code, e.g.
	 * check_other_curg_windows() to work correctly
	 */
	if (!dga_wlist) {

	   if ((dga_wlist = 
		   (Dga_winlist) malloc(sizeof(struct dga_winlist))) == NULL )                     	return NULL ;
	   dga_wlist->w_token = token;
	   dga_wlist->num_clientp = 1;
	   dga_wlist->dga_clientplist = clientp;
	   dga_wlist->next_winlist = NULL;
	} else {
	   struct dga_winlist *new_wlist;
		
	   if ((new_wlist =
                   (Dga_winlist) malloc(sizeof(struct dga_winlist))) == NULL )
		return NULL;
	   new_wlist->w_token = token;
	   new_wlist->num_clientp = 1;
	   new_wlist->dga_clientplist = clientp;
	   new_wlist->next_winlist = dga_wlist;
	   dga_wlist = new_wlist;
	}
#ifdef COMMENT	
	clientp->w_next = grabbed_list;
	grabbed_list = clientp;
	clientp->w_grab_count = 1;
#endif COMMENT

	close(filefd) ;

	return(clientp);
}


static Dga_window
check_other_curg_windows(infop)
WXINFO *infop;
{
	Dga_winlist winp;
	Dga_window clientp;
	WXINFO *linfop;

	for(winp = dga_wlist; winp != NULL; winp = winp->next_winlist) {
		clientp = winp->dga_clientplist;
		linfop = (WXINFO *) clientp->w_info;
		if (strcmp(linfop->w_devname, infop->w_devname) == 0) {
			return(clientp);
			}
		}
	return NULL;
}


static
release_lockpages(devfd, clientp)
	int		devfd ;
	Dga_window	clientp ;
{
	int		lockfd = clientp->w_devfd ;
	WXINFO		*infop = (WXINFO *) clientp->w_info ;
	Dga_lockp	lockp = clientp->w_lockp ;
	Dga_lockp	unlockp = clientp->w_unlockp ;
	int		locktype ;

	if (((clientp->curs_info) ||
	     ((infop->w_version >= 2)  &&  (infop->c_sinfo))) &&
	    (check_other_curg_windows(infop) != NULL)) {
	    /* don't free lock pages
	     * Note: check both clientp->curs_info and infop->c_sinfo because
	     * this routine is called both at grab and ungrab time.  Client
	     * may not have set curs_info non-zero at grab time.  Server may
	     * set c_sinfo NULL at window destroy time.
	     */
	    }
	else {
	    locktype = infop->w_version >= 2 ? infop->w_locktype : WG_LOCKDEV ;
	    switch(locktype )
	      {
	      case WG_LOCKDEV:
	        munmap((caddr_t)lockp, WX_PAGESZ) ;
	        munmap((caddr_t)unlockp, WX_PAGESZ) ;
	        break ;

	      case WG_WINLOCK:
	        (void) _dga_winlockdt(infop->w_cookie, lockp, unlockp) ;
	        break ;
	      }
	    }
	if( devfd < 0 )
	     close(lockfd) ;
	munmap((caddr_t)infop, MAXSHMEMSIZE) ;
	free(clientp) ;
}


void
dga_win_ungrab(clientp, cflag)
	Dga_window	clientp ;
	int	cflag ;
{
	WXINFO	*infop = (WXINFO *) clientp->w_info ;
	int	infofd, devfd , curs_fd, match;
	struct dga_winlist	*prevwinp, *winp;


	/* remove from linked list of grabbed windows
	 * Note: this should be done first in order for other code, e.g.
	 * check_other_curg_windows() to work correctly
	 */
	match = 0;
	winp = dga_wlist;
	prevwinp = NULL;
	while (winp) {
		if (winp->w_token == clientp->w_token) {
			struct dga_window *clntp, *prevclntp;
			
			clntp = winp->dga_clientplist;
			prevclntp = NULL;
			while (clntp) {
				if (clntp == clientp) {
					--winp->num_clientp;
					match = 1;
					if (prevclntp) {
					    prevclntp->w_next = clntp->w_next;
					} 
					break;
				}
				prevclntp = clntp;
				clntp = clntp->w_next;
			}
		  
		}
		if (match) 
			break;
		winp = winp->next_winlist;
		prevwinp = winp;
	}
	if (!match)
		return;	/* error */

	if (clientp->rtn_flags & RTN_GRABBED)
		dga_rtn_ungrab(clientp);
	if (clientp->db_enabled)
		dga_db_release(clientp);
	devfd = clientp->w_devfd ;

	/* Cursor grabber stuff */
	if ((clientp->curs_info) && (check_other_curg_windows(infop) == NULL)) {
	    curs_fd = clientp->curs_fd;
	    munmap(clientp->curs_info, MINSHMEMSIZE) ;
	    close(curs_fd);
	}

	release_lockpages( cflag ? -1 : 0, clientp ) ;
	
	/* Now check to see  if all that needs to be freed has been freed */
	if (winp->num_clientp < 1) {
		/* Then free this node and unlink it from the list */	
		if (prevwinp && winp->next_winlist)
			prevwinp->next_winlist = winp->next_winlist;
		free(winp);
	}
}

short *
dga_win_clipinfo(win)
Dga_window	win ;
{
	WXINFO	*infop = (WXINFO *) win->w_info ;

	if (wx_shape_flags(infop) & DGA_SH_RECT_FLAG)
		  return((short *)&((struct class_SHAPE_vn *)((char *)(infop) +
		      (infop)->u.vn.w_shapeoff))->SHAPE_YMIN);
	return(win->w_clipptr);
}


char *
dga_win_fbname(win)
Dga_window win;
{
	return(((WXINFO *) (win->w_info))->w_devname);
}

int
dga_win_clipchg(win)
Dga_window win;
{
	if (win->c_clipseq != *(win->s_clipseq_p)) {
		((WXINFO *) win->w_info)->w_flag &= ~WMODIF;
		win->c_clipseq = *(win->s_clipseq_p);
		return 1;
		}
	return 0;
}

int
dga_win_curschg(win)
Dga_window win;
{
	if (win->c_curseq != *(win->s_curseq_p)) {
		win->c_curseq = *(win->s_curseq_p);
		return 1;
		}
	return 0;
}

int
dga_win_rtnchg(win)
Dga_window win;
{
	if ((win->rtn_flags & RTN_GRABBED) && !(win->rtn_flags & RTN_MAPPED)) {
		/* rtn grabbed, but not currently mapped */
		if (win->rtn_flags & RTN_MAPCHG) {
			/* just went unmapped */
			win->rtn_flags &= ~RTN_MAPCHG;
			return 1;
			}
		return 0;
		}

	/* otherwise either not rtn grabbed or have a rtn mapping */
	if (win->c_rtnseq != *(win->s_rtnseq_p)) {
		win->c_rtnseq = *(win->s_rtnseq_p);
		return 1;
		}
	return 0;
}

int
dga_win_devfd(win)
Dga_window win;
{
	return(win->w_devfd);
}

void
dga_win_bbox(win, xp, yp, widthp, heightp)
Dga_window win;
int *xp, *yp, *widthp, *heightp;
{
	register WXINFO *infop = (WXINFO *) win->w_info;

	if (infop->w_version < 2)
		{
		*xp = infop->w_org.x >> 16;
		*yp = infop->w_org.y >> 16;
		*widthp = infop->w_dim.x >> 16;
		*heightp = infop->w_dim.y >> 16;
		return;
		}
	*xp = infop->w_window_boundary.xleft;
	*yp = infop->w_window_boundary.ytop;
	*widthp = infop->w_window_boundary.width;
	*heightp = infop->w_window_boundary.height;
}

int
dga_win_singlerect(win)
Dga_window win;
{
	register WXINFO *infop = (WXINFO *) win->w_info;

	return(wx_shape_flags(infop) & DGA_SH_RECT_FLAG);
}

int
dga_win_empty(win)
Dga_window win; 
{ 
	register WXINFO *infop = (WXINFO *) win->w_info;

	return(wx_shape_flags(infop) & DGA_SH_EMPTY_FLAG);
}

int
dga_win_obscured(win)
Dga_window win;
{
	register WXINFO *infop = (WXINFO *) win->w_info;
	int xb, yb, wb, hb;
	int ytop, ybot, xleft, xright;
	int tmp;
	short *ptr;

	if (wx_shape_flags(infop) & DGA_SH_RECT_FLAG) {
		dga_win_bbox(win, &xb, &yb, &wb, &hb);
		ptr = dga_win_clipinfo(win);
		ytop = *ptr++; ybot = *ptr++; xleft = *ptr++; xright = *ptr++;
		if (ytop > ybot) {
			tmp = ytop; ytop = ybot; ybot = tmp;
			}
		if (xleft > xright) {
			tmp = xleft; xleft = xright; xright = tmp;
			}
		if ((yb == ytop) && (xb == xleft) &&
		    (hb == (ybot - ytop)) && (wb == (xright - xleft))) {
			return 1;
			}
		}
	return 0;
}

#define	ROUNDUP(i)	(((i)+WX_PAGESZ-1)&~(WX_PAGESZ-1))

static void
dga_clip_update(clientp)
Dga_window clientp;
{
/* Do anything here that may require unlock/relock, because
 * it takes so long.
 */

    WXINFO	*infop = (WXINFO *) clientp->w_info ;
    int		cliplen;
    short	*clipptr;
    short	*cmclip;
    char	filename[sizeof(GRABFILE)+NDIGITS+1];
    int		filefd;

    cmclip = (short *)((char *)infop+infop->u.vn.w_clipoff);

    while(1) {
	if (infop->w_flag & WEXTEND) { /* server has an extended mapping */
	    if (clientp->w_clipptr == cmclip) { /* ...and we don't. */
		cliplen = infop->w_scliplen;
		DGA_UNLOCK(clientp);
		sprintf(filename, "%s%08x", GRABFILE, clientp->w_token);

		if ((filefd = open(filename,O_RDWR,0666))<0) {
		    return;
		}
		if (ftruncate(filefd,MINSHMEMSIZE+cliplen)<0) {
		    close(filefd);
		    return;
		}

		close(filefd);

		clipptr = (short *)((char *)infop + MINSHMEMSIZE);

		DGA_LOCK(clientp);
		if ((int)clipptr != -1) {
		    clientp->w_cliplen = cliplen;
		    clientp->w_clipptr = clipptr;
		}
		continue;  /* at while */
	    }
	    if (clientp->w_cliplen != infop->w_scliplen) {
				/* ...and we do... but the wrong size. */
		cliplen = infop->w_scliplen;
		DGA_UNLOCK(clientp);
		sprintf(filename, "%s%08x", GRABFILE, clientp->w_token);

		if ((filefd = open(filename,O_RDWR,0666))<0) {
		    return;
		}
		if (ftruncate(filefd,MINSHMEMSIZE+cliplen)<0) {
		    close(filefd);
		    return;
		}

		close(filefd);

		clipptr = (short *)((char *)infop + MINSHMEMSIZE);

		DGA_LOCK(clientp);
		if ((int)clipptr == -1)
		    clientp->w_clipptr = cmclip;
		else {
		    clientp->w_cliplen = cliplen;
		    clientp->w_clipptr = clipptr;
		}
		continue;  /* at while */
	    }
	} else { 	/* server doesn't have an extended mapping */
            if (clientp->w_clipptr != cmclip) { /* ...and we do. */
                DGA_UNLOCK(clientp);
		sprintf(filename, "%s%08x", GRABFILE, clientp->w_token);

		if ((filefd = open(filename,O_RDWR,0666))<0) {
		    clientp->w_clipptr = cmclip;
		    return;
		}
		if (ftruncate(filefd,MINSHMEMSIZE)<0) {
		    clientp->w_clipptr = cmclip;
		    close(filefd);
		    return;
		}

		close(filefd);

                DGA_LOCK(clientp);
		clientp->w_clipptr = cmclip;
		continue;  /* at while */
	    }
	    /*
	    else {	 ...nor do we
		break;
	    }
	    */
	}
    break;
    }
}

static void
dga_curs_update(win)
Dga_window win;
{
/* Do anything here that may require unlock/relock, because
 * it takes so long.
 *
 * We can add code here in the future to remap the cursor page,
 * etc., if we want.
 */
	return;
}


/*
 *
 *  dga_rtn_update()
 *
 *  Do anything here that may require unlock/relock, because
 *  it takes so long.  Remap retained info, etc.
 *
 *  DGA Retained Window Information Update.  This function checks that the
 *  shared retained information structure hasn't become obsolete.  If the
 *  structure is found to be obsolete, this routine attempts to free and
 *  re-allocate the resources associated with the retained window.  Nothing
 *  is done in the event that the shared retained information is not obsolete.
 *
 *  Inputs:     Dga_window - Pointer to the dga_window structure for which
 *                           the the shared retained info structure is to
 *                           be removed.
 *
 *  Outputs:    None.
 *
 *  Globals:    None.
 *
 *  Externals:  DGA_LOCK()              DGA MACRO
 *              DGA_UNLOCK()            DGA MACRO
 *              RTN_INFOP()             DGA MACRO
 *              _dga_rtn_map()
 *              _dga_rtn_unmap()
 *
 */
static void
dga_rtn_update(clientp)
    Dga_window  clientp;
{
    int         mapped;
 
    while (1) {
	mapped = clientp->rtn_flags & RTN_MAPPED;
        if (mapped && RTN_INFOP(clientp)->obsolete) {
	    /* mapped, but obsolete */
            DGA_UNLOCK(clientp);
            (void) _dga_rtn_unmap(clientp);
            (void)  _dga_rtn_map(clientp);
            DGA_LOCK(clientp);
            continue;
        } 
	if (!mapped && (((WXINFO *) clientp->w_info)->w_srtndlink != NULL)) {
	    /* unmapped on client side, but server has valid w_srtndlink */
	    DGA_UNLOCK(clientp);
	    (void) _dga_rtn_map(clientp);
	    DGA_LOCK(clientp);
	    continue;
	}
        break;
    }    
}

static int
dga_win_update(win)
Dga_window win;
{
/* Do anything here that may require unlock/relock, because
 * it takes so long.  Also, update win->c_chngcnt.
 */
	register WXINFO *infop = (WXINFO *) win->w_info;
	int sav_clipseq, sav_curseq, sav_rtnseq;

	sav_clipseq = win->c_clipseq;
	sav_curseq = win->c_curseq;
	sav_rtnseq = win->c_rtnseq;
	do {
					/* repeat update functions as needed
					 * through possible unlock/relocks
					 */
		if (sav_clipseq != *win->s_clipseq_p) {
			dga_clip_update(win);
			sav_clipseq = *win->s_clipseq_p;
			}
		if (sav_curseq != *win->s_curseq_p) {
			dga_curs_update(win);
			sav_curseq = *win->s_curseq_p;
			}
		if ((sav_rtnseq != *win->s_rtnseq_p) ||
		    ((win->rtn_flags & RTN_GRABBED) &&
		     !(win->rtn_flags & RTN_MAPPED))) {
			dga_rtn_update(win);
			sav_rtnseq = *win->s_rtnseq_p;
			}
	} while ((sav_clipseq != *win->s_clipseq_p) ||
		 (sav_curseq != *win->s_curseq_p) ||
		 (sav_rtnseq != *win->s_rtnseq_p));


	if (infop->w_version < 2) {	/* pre OWV3 */
		win->c_chngcnt = *win->s_chngcnt_p;
		return 1;
		}
	else if ((infop->u.vn.w_shapeoff -12) <=
	    ((char *)&infop->w_srtndlink -(char *)infop)) {
					/* Hack to run correctly on OWV3 beta */
		if (win->curs_info == NULL) {
					/* Just like pre OWV3 */
			win->c_chngcnt = *win->s_chngcnt_p;
			return 1;
			}
		else {
					/*
					 * freeze chngcnt at zero,
					 * ptr points to non-zero, so
					 * DGA_WIN_MODIF will always call
					 * dga_win_update
					 */
			return ((win->c_clipseq != *win->s_clipseq_p) ||
			    (win->c_curseq != *win->s_curseq_p));
			}
		}
	else {		/* post OWV3 beta */
		win->c_chngcnt = *win->s_chngcnt_p;
		return 1;
		}
}

int
dga_win_cursactive(win)
Dga_window win;
{
	if (win->curs_info)
		return 1;
	return 0;
}

void
dga_win_cursupdate(win, func, data)
Dga_window	win;
void		(*func)();
caddr_t		data;
{
	/* assumes the window is already locked */

	Dga_cursinfo	*curgp = (Dga_cursinfo *) (win->curs_info);
	Dga_curs_mpr	*curg_mpr;
	Dga_curs_memimage curg_mem;
	int		x, y, w, h;

	if ((curgp == 0) || (curgp->c_state_flag != DGA_CURSOR_UP))
		return;

	curg_mpr = (Dga_curs_mpr *) ((char *) curgp + curgp->c_offset);

	dga_win_bbox(win, &x, &y, &w, &h);
	if (((curgp->c_org.x + curg_mpr->curg_dim.x) < x) ||
	    (curgp->c_org.x > (x + w)) ||
	    ((curgp->c_org.y + curg_mpr->curg_dim.y) < y) ||
	    (curgp->c_org.y > (y + h)))
		return;

	if (func) {
		curg_mem.width = curg_mpr->curg_dim.x;
		curg_mem.height = curg_mpr->curg_dim.y;
		curg_mem.depth = curg_mpr->curg_depth;
		curg_mem.linebytes = curg_mpr->curg_linebytes;
		curg_mem.memptr = ((caddr_t) curg_mpr) + sizeof(Dga_curs_mpr);
		(*func) (data, win, curgp->c_org.x, curgp->c_org.y, &curg_mem);
		curgp->c_state_flag = DGA_CURSOR_DOWN;
		win->c_curseq = ++(curgp->c_chng_cnt); /* have to bump the
							* shared memory counter,
							* so update the saved
							* version as well
							*/
		}
}

Dga_dbinfo *
dga_win_dbinfop(win)
Dga_window win;
{
	return (&(((WXINFO *) win->w_info)->wx_dbuf));
}

Dga_widinfo *
dga_win_widinfop(win)
Dga_window win;
{
	return (&(((WXINFO *) win->w_info)->w_wid_info));
}

#ifdef	DEBUG
dga_win_dump(clientp)
	Dga_window	clientp ;
{
register WXINFO	*infop = (WXINFO *) clientp->w_info ;

	printf("client page is %x\n", clientp) ;
	printf("  w_info = %x\n", (WXINFO *) clientp->w_info) ;
	printf("  w_next = %x\n", clientp->w_next) ;
	printf("  w_client = %x\n", clientp->w_client) ;
	printf("  c_clipseq = %d\n", clientp->c_clipseq) ;
	printf("  s_clipseq_p = %d\n", clientp->s_clipseq_p) ;
	printf("  w_update_func = %x\n", clientp->w_update_func) ;
	printf("  w_infofd = %d\n", clientp->w_infofd) ;
	printf("  w_devfd = %d\n", clientp->w_devfd) ;
	printf("  w_lockcnt = %d\n", clientp->w_lockcnt) ;
	printf("  w_lockp = %x\n", clientp->w_lockp) ;
	printf("  w_unlockp = %x\n", clientp->w_unlockp) ;
	printf("  w_clipptr = %x\n", clientp->w_clipptr) ;
	printf("  w_cliplen = %d\n", clientp->w_cliplen) ;

	printf("info page is %x\n", infop) ;
	printf("  w_flag = %x\n", infop->w_flag) ;
	printf("  w_magic = %x\n", infop->w_magic) ;
	printf("  w_version = %d\n", infop->w_version) ;
	printf("  w_cunlockp = %x\n", infop->w_cunlockp) ;
	printf("  w_devname = %s\n", infop->w_devname) ;
	printf("  w_cookie = %x\n", infop->w_cookie) ;
	printf("  w_clipoff = %x\n", infop->u.vn.w_clipoff) ;
	printf("  w_scliplen = %d\n", infop->w_scliplen) ;
	printf("  w_org = %d,(%f,%f)\n",
		infop->w_org.t, infop->w_org.x/65536., infop->w_org.y/65536.) ;
	printf("  w_dim = %d,(%f,%f)\n",
		infop->w_dim.t, infop->w_dim.x/65536., infop->w_dim.y/65536.) ;
	printf("  &w_shape_hdr = %x\n", &infop->w_shape_hdr) ;
	printf("  &w_shape = %x\n", &infop->w_shape) ;
	printf("  w_shape.SHAPE_FLAGS = %x\n", infop->w_shape.SHAPE_FLAGS) ;
	printf("  w_shape.SHAPE_YMIN = %d\n", infop->w_shape.SHAPE_YMIN) ;
	printf("  w_shape.SHAPE_YMAX = %d\n", infop->w_shape.SHAPE_YMAX) ;
	printf("  w_shape.SHAPE_XMIN = %d\n", infop->w_shape.SHAPE_XMIN) ;
	printf("  w_shape.SHAPE_XMAX = %d\n", infop->w_shape.SHAPE_XMAX) ;
	printf("  w_shape.SHAPE_X_EOL = %x\n", infop->w_shape.SHAPE_X_EOL) ;
	printf("  w_shape.SHAPE_Y_EOL = %x\n", infop->w_shape.u.SHAPE_Y_EOL) ;
	printf("  &w_cliparray = %x\n", &infop->w_cliparray) ;
}
#endif	DEBUG
