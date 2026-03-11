#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_idata.h 1.7 90/11/27";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*	
 *	txt_idata.h	-- global data structures and elements
 *			   that are used internal to the package
 */


/*	defines and data definitions	*/
#define	LEFT_MARGIN	15
#define	RIGHT_MARGIN	15
#define	TOP_MARGIN	10
#define	BOTTOM_MARGIN	10
#define	BUF_SIZE	256
#define	MAX_SIZE	1024
#define	MAX_LINES	100
#define	BELL_PERCENT	100
#define	LINE_LEN	128
#define	CSIZE		7
#define	CLICK_TIMEOUT	300
#define	DEFAULT_FONT	"9x15"
#define	DEF_ERR_OUTPUT	"/dev/console"
#define	DEF_ERR_OUTPUT2	"/dev/tty"

/* 	the X event mask that we use	*/
#define	EVENT_MASK	(KeyPressMask	/*| KeyReleaseMask*/	|\
			ButtonPressMask	| ButtonReleaseMask     |\
			StructureNotifyMask	|\
			ExposureMask 	| ClientMessage	)

/*			EnterWindowMask	| LeaveWindowMask	|\ */

/*
 *	routines that we know are external in nature
 */
extern	char	*txt_newstr();
extern	TLine	*txt_create_line();
extern	TLine	*txt_tline_for_line();
extern	char	*text_named_X_event_type();

extern	void	txt_strcpy(),  txt_strncpy(), txt_strcat(), txt_bzero(), txt_strncat();
extern	int	txt_strncmp(), txt_strcmp(),  txt_strlen();

/*
 *	data structures that are defined in txt_idata.c
 */
extern	GC		txt_gcb, txt_gcx, txt_gci, txt_gct, txt_gcc;
						/* GCs used in the rendering	*/
extern	FILE	       *txt_debug_fd;		/* debugging output stream 	*/
extern	FILE	       *txt_error_fd;		/* error output stream 		*/
extern	Pixmap   	txt_ghost, txt_normal;	/* caret bitmaps for rendering	*/
extern	char		txt_scratch[MAX_SIZE];	/* scratch buffer for strcpy()	*/

extern	short		txt_query_user_debug;	/* asks the user about debugging*/
extern	short		txt_initialize_debug;	/* change this to enable debug	*/
extern	short		txt_pty_debug;		/* outputs the pty/tty stream	*/
extern	short		txt_action_debug;	/* outputs the txt main actions	*/
extern	short		txt_subaction_debug;	/* outputs the tty subcommands	*/
extern	short		txt_paint_debug;	/* outputs the lines painted	*/
extern	short		txt_resize_debug;	/* outputs resize changes	*/
extern	short		txt_get_call_debug;	/* debug all the xv_get()'s	*/
extern	short		txt_set_call_debug;	/* debug all the xv_set()'s	*/
extern	short		txt_defaults_debug;	/* debug loading of the defaults*/
extern	short		txt_popup_debug;	/* debug popup event stream	*/
extern	short		txt_view_debug;		/* debug view creation/managemnt*/
extern	short		txt_trace_int_checks;	/* debug the tracking of obj int*/
