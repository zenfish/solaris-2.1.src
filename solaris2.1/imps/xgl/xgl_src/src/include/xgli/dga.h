/*
 * @(#)dga.h 1.6 92/10/23
 */

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * dga.h - Sun Direct Graphics Access interface
 */


#ifndef _DGA_H
#define _DGA_H

#include <sys/types.h>

#define	DGA_X_EOL		(-32767)
#define	DGA_Y_EOL		(-32768)

#define DGA_DB_DEV_INFO_SZ 132

#define DGA_RTN_NOT_CACHED      0
#define DGA_RTN_SAME_DEV        1
#define DGA_RTN_NEW_DEV         2

#ifndef SUNOS41
#define DGA_CLIENT_VERSION	1
#endif


#ifndef	NeedProto
#if defined(FUNCPROTO) || defined(__STDC__) || defined(__cplusplus)
#define	NeedProto
#endif
#endif

#ifdef	NeedProto
#define	P(list)	list
#else
#define	P(list)	()
#endif

typedef u_int   *Dga_lockp;

typedef u_int Dga_token;

typedef struct dga_curs_memimage {
	u_int		width;
	u_int		height;
	u_int		depth;
	u_int		linebytes;
	caddr_t		memptr;
} Dga_curs_memimage;

typedef struct dga_dbinfo {
	short		number_buffers;
	short		read_buffer;
	short		write_buffer;
	short		display_buffer;
	u_int		reserved_1;	/* for the future */
	u_int		reserved_2;	/* for the future */
	u_int		reserved_3;	/* for the future */
	u_int		reserved_4;	/* for the future */
	u_int		reserved_5;	/* for the future */
	u_int		wid;		/* db window id. */
	u_int		reserved_6;	/* for the future */
	u_char		device_info[DGA_DB_DEV_INFO_SZ];
} Dga_dbinfo;

typedef struct dga_widinfo {
	short		number_wids;	/* number of contiguous wids alloc */
	short		start_wid;	/* starting wid */
	short		wid;		/* current wid */
	short		reserved_1;	/* for the future */
	} Dga_widinfo;

typedef	struct dga_window {
	caddr_t		w_info;		/* pointer to shared memory */
	u_int		c_chngcnt;	/* last recorded global change count */
	u_int		*s_chngcnt_p;	/* ptr to server's global change cnt */
	int		w_lockcnt;	/* lock count for nested locks */
	Dga_lockp	w_lockp;	/* pointer to lock page */
	Dga_lockp	w_unlockp;	/* points to unlock page */
	int		(*w_lock_func)(); /* alternate function for locking */
					/* alternate func for unlocking */
	int		(*w_unlock_func)P((struct dga_window *));
					/* function to call for updates */
	int		(*w_update_func)P((struct dga_window *));
	int		w_modif;	/* cached result of update check */
	u_int		c_clipseq;	/* last recorded clip change count */
	u_int		*s_clipseq_p;	/* ptr to server's clip change count */
	short		*w_clipptr;	/* client virtual pointer to */
					/* clip array. */
	u_int		w_cliplen;	/* client's size of clip list */
					/* in bytes. */
	Dga_token	w_token;	/* token used to grab window */
	int		w_infofd;	/* fd of shared memory file */
	int		w_devfd;	/* fd of framebuffer */
	int		w_grab_count;	/* how many times we've grabbed it */
	struct dga_window *w_next;	/* used to link all grabbed windows */
	caddr_t		w_lib_private;	/* library private data */
	caddr_t		w_client;	/* for client use */

	/* cursor grabber info */
	caddr_t		curs_info;	/* pointer to client's cursor info */
	int		curs_fd;	/* Client side file descriptor */
	u_int		c_curseq;	/* last recorded cursor change count */
	u_int		*s_curseq_p;	/* ptr to server's cursor change cnt */

	/* double buffering info */
	u_int		db_enabled;	/* flag to tell if initialized */
	u_int		*db_vrtcntrp;	/* Client's ptr to VRT counter */
	u_int		db_lastvrtcntr;	/* VRT counter value at last flip */
	u_int		db_swapint;	/* number of intervals between flips */

	/* retained window grabber info */
	int		rtn_fd;		/* Client side fd for shared memory */
	u_int		rtn_size;	/* Client size of pixel block */
					/* in bytes */
	u_int		c_rtnseq;	/* Client rtn modification counter */
	u_int		*s_rtnseq_p;	/* Ptr to server's rtn mod counter */
	u_int		c_rtncachseq;	/* Client device cache */
					/* modification counter */
	u_int		*s_rtncachseq_p; /* Ptr to server's device cache */
					/* modification counter */
	caddr_t		rtn_info;	/* Ptr to Shared memory structure */
	caddr_t		rtn_pixels;	/* Client ptr to Client pixel mapping */
	u_int		rtn_flags;	/* to record state of retained grab */

} *Dga_window;


typedef	struct dga_cmap {
	caddr_t  	cm_info;	/* pointer to shared memory */
	u_int		c_chngcnt;	/* last recorded change count */
	u_int		*s_chngcnt_p;	/* last recorded change count */
	int		cm_lockcnt;	/* lock count for nested locks */
	u_int		*cm_lockp;	/* pointer to lock page */
	u_int		*cm_unlockp;	/* pointer to unlock page */
	int		cm_use_new_ioctl; /* use new hardware ioctl? */
	Dga_token	cm_token;	/* token used to grab cmap */
	int		cm_infofd;	/* fd of shared memory file */
	int		cm_devfd;	/* fd of framebuffer */
	int		cm_lockfd;	/* fd of lock device
					   (if not framebuffer) */
	int		cm_sunwindows_def_fd; /* client fd for server's
					   SunWindows default cmap window */
	int		cm_sunwindows_inst_fd; /* client fd for server's
					   SunWindows installed cmap window */
	int		cm_grab_count;	/* how many times we've grabbed it */
	struct dga_cmap *cm_next;	/* used to link all grabbed cmaps */
	caddr_t		cm_lib_private;	/* library private data */
	caddr_t		cm_client;	/* for client use */
} *Dga_cmap;


/*
 *  Window grabber info macros
 */

#define DGA_LOCK(x)	(*((x)->w_lockp)) = 1
#define DGA_UNLOCK(x)	(*((x)->w_unlockp)) = 0

#define	DGA_WIN_LOCK(win)						\
    do {								\
    if (((win)->w_lockcnt)++ == 0) {					\
	DGA_LOCK(win);							\
	win->w_modif = ((((win)->c_chngcnt) == (*((win)->s_chngcnt_p))) ? \
			   0 : (*((win)->w_update_func))(win));		\
	}								\
    } while (0)

#define DGA_WIN_UNLOCK(win)			\
    do {					\
    if (--((win)->w_lockcnt) == 0) { 		\
	DGA_UNLOCK(win);			\
	if ((win)->w_unlock_func)		\
		(*((win)->w_unlock_func))(win);	\
	}					\
    } while (0)

#define	DGA_WIN_MODIF(win)	(win->w_modif)

#ifndef SUNOS41
#define DGA_INIT()	dga_init_version(DGA_CLIENT_VERSION)
#endif



/*
 * General DGA functions
 */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 *  X protocol extension functions
 */

#ifndef SUNOS41
extern	void		dga_init_version P((int));
#endif

extern	Dga_token	XDgaGrabWindow P((Display *,Window));
extern	int		XDgaUnGrabWindow P((Display *,Window));
extern	Dga_token	XDgaGrabColormap P((Display *,Colormap));
extern	int		XDgaUnGrabColormap P((Display *,Colormap));
extern	int		XDgaGrabWids P((Display *,Window,int));
extern	int		XDgaGrabFCS P((Display *,Window,int));
extern	int		XDgaGrabZbuf P((Display *,Window,int));
extern	int		XDgaGrabStereo P((Display *,Window,int));
extern	int		XDgaGrabBuffers P((Display *,Window,int));
extern	int		XDgaUnGrabBuffers P((Display *,Window));
extern	int		XDgaGrabRetainedWindow P((Display *,Window));
extern	int		XDgaUnGrabRetainedWindow P((Display *,Window));
extern	int		XDgaGetRetainedPath P((Display *,Window, char *));
extern	int		XDgaQueryVersion P((Display *,int *,int *));
extern	int		XDgaGrabPixmap P((Display *,Pixmap));
extern	int		XDgaUnGrabPixmap P((Display *,Pixmap));


/*
 *  Window grabber functions
 */

extern	Dga_window	dga_win_grab P((int,Dga_token));
extern	void		dga_win_ungrab P((Dga_window, int));
extern	char		*dga_win_fbname P((Dga_window));
extern	int		dga_win_devfd P((Dga_window));
extern	int		dga_win_clipchg P((Dga_window));
extern	int		dga_win_curschg P((Dga_window));
extern	int		dga_win_rtnchg P((Dga_window));
extern	short		*dga_win_clipinfo P((Dga_window));
extern	void		dga_win_bbox P((Dga_window,int *,int *,int *, int *));
extern	int		dga_win_singlerect P((Dga_window));
extern	int		dga_win_empty P((Dga_window));
extern	int		dga_win_obscured P((Dga_window));
extern	int		dga_win_cursactive P((Dga_window));
extern	void	dga_win_cursupdate P((Dga_window,
		    void(*)(caddr_t, Dga_window,int,int,Dga_curs_memimage*),
		    caddr_t));
extern	Dga_dbinfo	*dga_win_dbinfop P((Dga_window));
extern	Dga_widinfo	*dga_win_widinfop P((Dga_window));


/*
 *  Colormap grabber functions
 */

extern	Dga_cmap	dga_cm_grab P((int, unsigned long));
extern	void		dga_cm_ungrab P((Dga_cmap, int));
extern	void	      dga_cm_get P((Dga_cmap,int,int,u_char*,u_char*,u_char*));
extern	void	      dga_cm_put P((Dga_cmap,int,int,u_char*,u_char*,u_char*));


/*
 *  double buffering functions
 */

extern	int		dga_db_access P((Dga_window));
extern	void		dga_db_release P((Dga_window));
extern	void		dga_db_write P((Dga_window,int,int (*)(), caddr_t));
extern	void		dga_db_read P((Dga_window,int,int (*)(), caddr_t));
extern	void		dga_db_display P((Dga_window,int,int (*)(), caddr_t));
extern	void		dga_db_interval P((Dga_window,int));
extern	void		dga_db_interval_wait P((Dga_window));
extern	int		dga_db_interval_check P((Dga_window));
extern	int		dga_db_write_inquire P((Dga_window));
extern	int		dga_db_read_inquire P((Dga_window));
extern	int		dga_db_display_inquire P((Dga_window));
extern	int		dga_db_display_complete P((Dga_window,int));


/*
 *  Retained window grabber functions
 */

extern	int		dga_rtn_grab P((Dga_window));
extern	int		dga_rtn_ungrab P((Dga_window));
extern	int		dga_rtn_active P((Dga_window));
extern	int		dga_rtn_cached P((Dga_window));
extern	caddr_t		dga_rtn_devinfo P((Dga_window));
extern	void		dga_rtn_devtype P((Dga_window, u_char *, char **));
extern	void	   dga_rtn_dimensions P((Dga_window,short *,short *, u_int *));
extern	caddr_t		dga_rtn_pixels P((Dga_window));


#ifdef	__cplusplus
}
#endif


#endif /* _DGA_H */
