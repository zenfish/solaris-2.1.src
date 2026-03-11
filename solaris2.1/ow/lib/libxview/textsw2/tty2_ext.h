#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_ext.h 1.7 91/06/19";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 * 	tty_ext.h	-- stuff used by the tty part of the package
 */

#ifndef xview_ttysw_ext_defined
#define xview_ttysw_ext_defined

#include <xview/base.h>
#include <xview_private/tty2_sys.h>

/*	globally understood, locally defined... 	*/
#define	TRUE		1
#define	FALSE		0
#define	SYSERR	       -1
#define	TTY_SUCCESS	1
#define	TTY_FAILURE	0
#define	PNAME_LEN	32

/*	these need to be aligned in the textsw and ttysw objects */
#define	PTEXT_LEN	100
#define	PDATA_LEN	4

/*	current mode that the pty connection is set to	*/
typedef	enum	{
	pty_original,
	pty_normal,
	pty_remote,
	pty_local
} Tty_mode;

/*	used when decoding the stream of chars from pty	*/
typedef	enum	{
	normal,
	escape,
	mongo
} Tty_esc_state;


/* 	Structure declarations for the tty subwindow	*/
typedef	struct	tty_info_struct	{

	/* whoever made the names for the tty structures should be 
	 * banished to the land of teco macros... (IMHO)
	 */
	struct	sgttyb	tparam;		/* tty parameter mode		*/
	struct	tchars	tchars;		/* terminal characters		*/
	struct	ltchars	ltchars;	/* local special characters	*/
	int		lmode;		/* local modes			*/
	int		lined;		/* line discipline	        */
	int		remote;		/* TRUE in non-screen (ca) mode	*/
} Tty_info;

/*	this is the structure of the info the slave has access to	*/
typedef	struct	tty_slave_struct {
	Tty_info	cur;		/* current settings in effect	*/
	Tty_info	def;		/* defaults from when started 	*/
	Tty_mode	tmode;		/* our defined operational mode */
} Tty_slave_info;	

/*	the read the the write pty buffering uses this structure */
typedef	struct		tty_pbuf {
	struct tty_pbuf *next_buffer;	/* pointer to any more buffers	*/
	short		is_active;  	/* is this in use at all?	*/
	short		buf_number;	/* superfluous number in chain	*/
	int		max_buf_size;	/* total number of chars legal	*/
	int		num_used;	/* how many characters valid?	*/
	char	       *cur_char;	/* pointer to the current char	*/
	char	       *last_char;	/* pointer to last valid in buf	*/
	char	       *buffer;		/* buffer char array hangs here	*/
} Tty_pty_buf;

/* 	this is the major structure for the ttysw part	*/
typedef	struct	tty_struct	{
	Tty_slave_info	modes;		/* contains modal info of slave	*/
	char		pty[PNAME_LEN];	/* name of the pty we opened	*/
	char		tty[PNAME_LEN];	/* name of the tty we opened	*/
	int		tfd;		/* file descriptor to slave tty	*/
	int		pfd;		/* file descriptor to slave pty	*/
	int		slave_pid;	/* process id of the slave	*/

	Tty_pty_buf    *first_read;	/* pointer to first read buffer	*/
	Tty_pty_buf    *first_write;	/* pointer to first write buffer*/
	Tty_pty_buf    *cur_read;	/* the current read buffer	*/
	Tty_pty_buf    *cur_write;	/* the current write buffer	*/
	char	       *cur_read_char;	/* quick pointer to next char	*/

	Tty_esc_state	pty_state;	/* state from reading pty chars	*/
	short		is_alive;	/* true if all created and ok	*/
	short		ca_mode_count;	/* number of ca mode requests	*/
	short		quit_on_child_death; 	/* how we exit */

	Xv_opaque	parent_textsw;	/* pointer to the textsw parent	*/

	int		action;		/* current action to dispatch	*/
	int		subaction;	/* subaction for tty actions	*/
	char		action_text[PTEXT_LEN];
					/* text field to augment action	*/
 	int		action_data[PDATA_LEN];
					/* int field to augment action	*/
	int		status;		/* status of last error code	*/
	XEvent	       *xevent;		/* associated xevent for action	*/
} Ttysw;


extern	char	       *txt_calloc();
extern	void		txt_free();
extern	short		tty_exit_signalled;

#endif xview_ttysw_ext_defined
