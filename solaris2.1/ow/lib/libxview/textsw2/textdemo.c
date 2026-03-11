#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)textdemo.c 1.5 90/10/22";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *
 *	textdemo.c	this is the test program that is used
 *			for the initial standalone package that
 *			is to become the new and improved text and
 *			ttysw package.
 *
 *	This program will provide the needed functionality to 
 *	drive the core of the engine and display processing
 *	package that is being implemented as a new XView package.
 *
 *	A supporting scrollbar has also been whipped up for this
 *	demo, which appears in the scroll.c file.
 *
 *	There is (finally) what appears to be correct focus management
 *	for the ICCCM window manager complient needs in this program.
 *	See what is done here if you are interested in this....
 *
 *	As of March 12th, 1990 there is support for changing a number
 *	of the possible colors that are used for rendering text and
 *	graphics. There are also the hooks to change the cursor, borders
 *	and the thumb, err. elevator, on the scrollbar.
 *
 *	Jim Becker
 */

/*	include files			*/
#include	<ctype.h>
#include	<stdio.h>
#include	<sys/types.h>
#include	<sys/timeb.h>
#include	<sys/time.h>
#include 	<X11/X.h>
#include 	<X11/Xlib.h>
#include 	<X11/Xutil.h>
#include 	<X11/Xatom.h>

#include 	"txt_int.h"

#define	OFF_X		100
#define	OFF_Y		100
#define	WIDE		800
#define	HIGH		500
#define	TSIZE		80

#define	LEFT		1
#define	RIGHT		2

#define	PROGRAM_VERSION	"textdemo_1.0k"

#define	S_WIDE		20
#define	T_WIDE		(WIDE-S_WIDE-4)


static	short		debug			= FALSE;
static	short		focus_debug		= FALSE;
static	short		file_to_load		= FALSE;
static	short		got_the_focus		= FALSE;
static	short		keyboard_active		= FALSE;
static	short		old_keyboard_active	= FALSE;
static	short		log			= FALSE;
static	short		replay			= FALSE;
static	short		save_file_changes	= FALSE;
static	short		synch_X_interaction	= FALSE;
static	short		tty_mode		= FALSE;
static	short		xfataltrap		= TRUE;


static	int		black, white;
static	int		scrollbar_side		= RIGHT;
static	char		applic_name	[]	= PROGRAM_VERSION;
static	char		fontname        [TSIZE]	= "8x13";
static	char		loadfilename    [TSIZE];
static	char		logfilename     [TSIZE]	= "log.file";
static	char		replayfilename  [TSIZE]	= "replay.file";
static	char		foreground      [TSIZE];
static	char		background      [TSIZE];
static	char		border	        [TSIZE];
static	char		pointer         [TSIZE];
static	char		thumb           [TSIZE];
static	char		banner_text	[TSIZE];
static	char		keystr          [TSIZE];

static	FILE		*logf			= NULL;
static	FILE		*replayf		= NULL;

static	Display		*display;
static	Window		mwindow, twindow, swindow, rootwin;
static	int		screen;
static	int		planes;

static	Textsw		*textsw;
static	SBar		*sbar;
static	XEvent		xevent;
static	XWMHints	whints;
static	int		mwin_wide, mwin_high;

static	short		atomic_world_initialized= FALSE;
static	Atom		atom_wm_protocols, 	atom_wm_delete_window,
			atom_wm_save_yourself, 	atom_wm_take_focus;

static	char	        *usage_msg[]	= {
  "\nUsage on ",PROGRAM_VERSION,":\n\n",

  "This is a demo program that uses the logic in the rewrite of the XView\n",
  "textsw/ttysw package as a standalone entity.  The  rewrite  is  mostly\n",
  "complete, but full completion and integration into the existing  XView\n",
  "toolkit is not available  at  this  time.  Therefore,  we  are  making\n",
  "available  this  standalone  program  to  demonstrate  the  speed  and\n",
  "functionality of the new package.\n\n",

  "There are two modes that can be used for the package, that of a textsw\n",
  "(textedit)  and  that  of  a ttysw terminal emulation program, such as\n",
  "cmdtool.  These  are  both in this package, and are specified when the\n",
  "user starts up the textdemo application.\n\n",

  "To  define the behaviour of the textdemo, one of the following options\n",
  "should be specified:\n\n",

  "  -textsw           to function as a text editor\n\n",
  "  -ttysw            to function as a terminal emulator\n\n",

  "The appearance can be specified with options:\n\n",

  "  -font <fontname>  where <fontname>  is a fixed point font\n",
  "  -fg   <colorname> where <colorname> is the foreground named color\n",
  "  -bg   <colorname> where <colorname> is the background named color\n",
  "  -bd   <colorname> where <colorname> is the border     named color\n",
  "  -ms   <colorname> where <colorname> is the cursor     named color\n",
  "  -me   <colorname> where <colorname> is the elevator   named color\n",
  "  -ss   to select slow scrolling; default is scroll text realtime\n",
  "  -sl   to put the scrollbar on the left (defaults to right side)\n\n",
  
  "If  running  as  a  textsw  the  file  to edit can be specified on the\n",
  "command  line.  Currently  the  file edited is not saved to disk after\n",
  "editing.\n\n",

  "Have  fun  with  the  demo.  There  is  a lot more to come but this is\n",
  "representative of the improvements that you will see in the future!\n\n",

  "Your XView Development Team\n",

  NULL};


/*
 *	and for a little creativity.. how about an icon!
 */
#define icon_width 64
#define icon_height 64
static char icon_bits[] = {
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
   0xff, 0xff, 0x1f, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x80, 0xfc, 0xff, 0xff, 0xff, 0xff, 0x27, 0x00, 0x80, 0x02, 0x00, 0x00,
   0x00, 0x00, 0x28, 0x00, 0x80, 0xf2, 0xff, 0xff, 0xff, 0xff, 0x29, 0x00,
   0x80, 0x5a, 0x55, 0x55, 0x55, 0x55, 0x2b, 0x00, 0x80, 0xb2, 0xaa, 0xaa,
   0xaa, 0xaa, 0x29, 0x00, 0x80, 0x5a, 0x55, 0x55, 0x55, 0x55, 0x2b, 0x00,
   0x80, 0xf2, 0xff, 0xbf, 0xff, 0xff, 0x29, 0x00, 0x80, 0x02, 0x00, 0x50,
   0x01, 0x00, 0x28, 0x00, 0x80, 0xfc, 0xff, 0xb7, 0xfd, 0xff, 0x27, 0x00,
   0x80, 0x00, 0x00, 0x54, 0x05, 0x00, 0x30, 0x00, 0x00, 0xff, 0xff, 0xb5,
   0xf5, 0xff, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x55, 0x15, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0xb5, 0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55,
   0x15, 0xf0, 0x03, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x15, 0x1c, 0x0e, 0x00,
   0x00, 0x00, 0x00, 0x55, 0x15, 0x07, 0x18, 0x00, 0x00, 0x00, 0x00, 0xb5,
   0x95, 0xf9, 0x33, 0x00, 0x00, 0x00, 0x00, 0x55, 0xd5, 0x0e, 0x26, 0x00,
   0x00, 0x00, 0x00, 0xb5, 0x55, 0x03, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x55,
   0xd5, 0x01, 0x48, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x15, 0x00, 0x48, 0x00,
   0x00, 0x00, 0x00, 0x55, 0x15, 0x00, 0x48, 0x00, 0x00, 0x00, 0x00, 0xb5,
   0x15, 0x00, 0x4c, 0x00, 0x00, 0x00, 0x00, 0x55, 0x15, 0x00, 0x66, 0x00,
   0x00, 0x00, 0x00, 0xb5, 0x15, 0x00, 0x33, 0x00, 0x00, 0x00, 0x00, 0x55,
   0x15, 0x80, 0x19, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x15, 0xc0, 0x0c, 0x00,
   0x00, 0x00, 0x00, 0x55, 0x15, 0x60, 0x06, 0x00, 0x00, 0x00, 0x00, 0xb5,
   0x15, 0x30, 0x03, 0x00, 0x00, 0x00, 0x00, 0x55, 0x15, 0x98, 0x01, 0x00,
   0x00, 0x00, 0x00, 0xb5, 0x15, 0xcc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55,
   0x15, 0x66, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x15, 0x33, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x55, 0x95, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5,
   0xd5, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0x55, 0x06, 0x00, 0x00,
   0x00, 0x00, 0x00, 0xb5, 0x55, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55,
   0x55, 0xfe, 0x3f, 0x00, 0x00, 0x00, 0x00, 0xb5, 0xd5, 0x00, 0x40, 0x00,
   0x00, 0x00, 0x00, 0xe5, 0x94, 0x01, 0x40, 0x00, 0x00, 0x00, 0x00, 0x05,
   0x14, 0xff, 0x3f, 0x00, 0x00, 0x00, 0x00, 0xf9, 0x13, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x01, 0x50, 0x55, 0x55, 0x00, 0x00, 0x00, 0x00, 0xfe,
   0x8f, 0xaa, 0x2a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

extern	char		*text_convert_key();
extern	void		text_perform_action();
static	void		change_banner();
static	void		change_named_colors();
static	void		change_the_focus();
static	void		xerror_handler();


Window	
make_window( parent, X, Y, W, H, border )
Window		parent;
int		X, Y, W, H;
int		border;
{
	Window		win;

	win	= XCreateSimpleWindow( display, parent, 
				X, Y, W, H, border,
				black, white );

	if( win == NULL ) {
		printf("Error creating minor window!!\n");
		exit(1);
	}

	XSelectInput( display, win, EVENT_MASK );

	XSetWMHints( display, win, &whints );
	
	return	win;
}


/*
 *	mock up the windows that we need for the interaction.
 *	this means that there is a window for the text stuff and
 *	the outer window that has the text window within it as well
 *	as being the place where the scrollbar is rendered.
 *
 */
init_text_world()
{
	XSizeHints		xsize;
	XWindowAttributes	wattr;
	Atom 			atomic_experience[3];
	int			status;

	display	= XOpenDisplay( NULL );

	if( display == NULL ) {
		printf("Error opening display!\n");
		exit(1);
	}

	/* use our own error handler */
	XSetErrorHandler( xerror_handler );

	/* see if we are synching up X stream */
	if( synch_X_interaction == TRUE )
		XSync( display, True );

	/* enable the debugger stream if defined */
	if( debug )
		text_debug_init();

	/* start with the standard colors, change later */
	screen	= DefaultScreen(display);
	planes	= DisplayPlanes(display,screen);

	rootwin	= RootWindow(display,screen);
	black	= BlackPixel(display,screen);
	white	= WhitePixel(display,screen);

	/* change the window hints to take input */
	whints.flags		= InputHint;
	whints.input		= False;

	mwindow	= make_window( rootwin,	OFF_X,	 OFF_Y,	WIDE,	HIGH,	1 );

	/* which side is the scrollbar to be on? */
	switch( scrollbar_side ) {
	case RIGHT:
		twindow	= make_window( mwindow,	0,       0,
				      T_WIDE,	HIGH,	 1 );
		swindow	= make_window( mwindow,	T_WIDE+1,0,
				      S_WIDE,	HIGH,	 1 );
		break;
	case LEFT:
		twindow	= make_window( mwindow,	S_WIDE+1,0,
				      T_WIDE,	HIGH,	 1 );
		swindow	= make_window( mwindow,	0,	 0,
				      S_WIDE,	HIGH,	 1 );
		break;
	}

	/* setup name and placement of the icon stuff */
 	XChangeProperty( display, mwindow, XA_WM_ICON_NAME, XA_STRING, 8, 
			 PropModeReplace, applic_name, 8 );

	xsize.x			= OFF_X;
	xsize.y			= OFF_Y;
	xsize.width		= WIDE;
	xsize.height		= HIGH;

	xsize.flags		= USPosition | USSize;

	XSetNormalHints( display, mwindow, &xsize );

	whints.flags		= IconPixmapHint | IconMaskHint;
	whints.icon_pixmap	= XCreateBitmapFromData( display, mwindow,
					icon_bits, icon_width, icon_height );
	whints.icon_mask	= whints.icon_pixmap;

	XSetWMHints( display, mwindow, &whints );

	/* need to also get stuff from the window manager */
	XSelectInput( display, mwindow, EVENT_MASK |
		     FocusChangeMask | EnterWindowMask	| LeaveWindowMask );

	change_banner( "Initializing data structures" );

	status	= text_alloc_textsw( &textsw );

	if( status != TEXT_SUCCESS ) {
		printf("can''t allocate textsw, status is %d\n", status );
		return FALSE;
	}

	/* have to pre-setup the font */
	textsw->font_name = txt_newstr( fontname );

	status	= text_init_textsw( textsw, display, twindow );
		
	if( status != TEXT_SUCCESS ) {
		printf("can''t init textsw, status is %d\n", status );
		return FALSE;
	}

	status	= sbar_init_scrollbar( &sbar, display, swindow, Vertical );

	if( status != TEXT_SUCCESS ) {
		printf("can''t init scrollbar, status is %d\n", status );
		return FALSE;
	}

	/* stuff for the textsw understanding of scrollbar */
	textsw->sbar		= sbar;

	/* make the scrollbar understand it's client */
	sbar->object_proc	= (void)text_perform_action;
	sbar->object_data	= (void)textsw;

	if( log )
		open_log_file( logfilename );
	
	if( replay )
		open_replay_file( replayfilename );

	/* this is the atomic age of X! (what happened to the good old days?) */
	atom_wm_protocols	= XInternAtom( display, "WM_PROTOCOLS",   FALSE );

	if( atom_wm_protocols != None ) {
		atomic_world_initialized= TRUE;

		atom_wm_delete_window	= XInternAtom( display, 
						      "WM_DELETE_WINDOW", FALSE );
		atom_wm_take_focus	= XInternAtom( display, 
						      "WM_TAKE_FOCUS",    FALSE );
		atom_wm_save_yourself	= XInternAtom( display, 
						      "WM_SAVE_YOURSELF", FALSE );
		
		atomic_experience[0]	= atom_wm_delete_window;
		atomic_experience[1]	= atom_wm_take_focus;
		atomic_experience[2]	= atom_wm_save_yourself;   /* not used */
		
		/* tell the window manager what we are interested in */
		XChangeProperty( display, mwindow, atom_wm_protocols, XA_ATOM, 32,
				PropModeReplace, (unsigned char *)atomic_experience, 
				2);
	}

	/* see if there are other colors expected by the user */
	change_named_colors();

	/* map the windows down here */
	XMapWindow( display, swindow );
	XMapWindow( display, twindow );
	XMapWindow( display, mwindow );

	return TRUE;
}

term_text_world()
{
	if( debug )
		printf("postmortem event reading\n");

	/* see if there is anything else pending */
	while( XPending(display) ) 
		get_event();

	/* this will clean up the mess we have made */
	XCloseDisplay( display );
}


/*	
 *	read the next event off the queue and return it back
 */
get_event()
{
	/* don't wait for anything */
	if( tty_mode ) {
		if( XPending(display) == 0 ) {
			usleep(100000);
			return FALSE;
		}
	}

	XNextEvent( display, &xevent );

	/* output what seems interesting */
	if( debug )
		print_event( &xevent );

	return TRUE;
}

 
int
process_textsw_event()
{
	int			action;
	short			retval	= FALSE;
	XButtonEvent		*bevent	= &xevent.xbutton;
	XExposeEvent		*eevent	= &xevent.xexpose;
	unsigned int		button;
	char			*p;

	action	= ACTION_NULL;

	switch( xevent.type ) {
	case ConfigureNotify:
		action		= ACTION_WIN_RESIZE;
		break;
	case ClientMessage:
		retval		= process_client_message();
	case UnmapNotify:
		action		= ACTION_WIN_UNMAP;
		break;
	case MapNotify:
		action		= ACTION_WIN_MAP;
		break;
	case GraphicsExpose:
	case Expose:
		/* only do the last one -- no clipping done yet */
		if( no_more_expose( display, xevent.xany.window ) )
			action	= ACTION_WIN_REPAINT;
		break;
	case KeyPress:
		/* this is a wrapper for XLookupKey() */
		p = text_convert_key( textsw, &xevent );		

		/* if there is a valid key then copy it to local buffer */
		if( p != NULL ) {
			strcpy( keystr, p );

			if( debug ) {
			  	printf("\r  %c (%x)   ", *p, (int)*p );
			 	fflush(stdout);
			}

			action			= convert_key_to_action( keystr[0] );
			textsw->action_char 	= keystr[0];
	        }
		else	/* no, zap the local buffer */
			bzero( keystr, sizeof(keystr) );
		break;
	case ButtonPress:
		/* determine what button and do it */
		button		= bevent->button;

		if( button == Button1 ) 
			action	= ACTION_SELECT;
		else if( button == Button2 ) 
			action	= ACTION_ADJUST;
		break;
	default:
		break;
	}


	/* dispatch the action */
	do_the_action( action );

	return retval;
}

/*
 *	dispatch the current action that is in the textsw object
 */
do_the_action( action )
int		action;
{
	/* this is the current quick bridge into all the text code */
	if( action != ACTION_NULL ) {

		if( log )
			log_the_action();

		/* dispatch the action, with the current event */
		text_perform_action( textsw, &xevent, action );
	}
}

process_sbar_event()
{
	short	retval	= FALSE;

	switch( xevent.type ) {
	case KeyPress:
		retval	= process_textsw_event();
		break;
	case ClientMessage:
		retval	= process_client_message();
		break;
	default:
		retval	= sbar_handle_event( sbar, &xevent );
		break;
	}

	return retval;
}


process_main_event()
{
	short	retval	= FALSE;

	/* do any setup work that is of interest */
	switch( xevent.type ) {
	case UnmapNotify:
	case MapNotify:
		break;
	case ConfigureNotify:
		resize_windows();
		break;
	case Expose:
		break;
	case KeyPress:
		process_textsw_event();
		break;
	case EnterNotify:
/*		the OW server doesn't get this right, so don't use it..
		if( xevent.xcrossing.focus && 
		   xevent.xcrossing.detail != NotifyInferior )
			keyboard_active	= TRUE;
		else
			keyboard_active	= FALSE;
*/
		change_the_focus( "enterwindow" );
		break;
	case LeaveNotify:
		if( got_the_focus )
			keyboard_active	= TRUE;
		else
			keyboard_active	= FALSE;

		change_the_focus( "leavewindow" );
		break;
	case FocusIn:
		got_the_focus	= TRUE;
		keyboard_active	= TRUE;

		change_the_focus( "focusin" );
		break;
	case FocusOut:
		got_the_focus	= FALSE;
		keyboard_active	= FALSE;

		change_the_focus( "focusout" );
		break;
	case ButtonPress:
		break;
	case ClientMessage:
		retval	= process_client_message();
		break;
	default:
		break;
	}

	return retval;
}

/* 	this handles client messages. it understands some of the stuff 
 *	that the Open Look (TM) window manager sends to it.
 */

process_client_message()
{
	XClientMessageEvent
		        *xclient	= &xevent.xclient;
	Atom	 	protocol;
	char		*p;			/* debugging output of what it is */
	short		retval	= FALSE;

	if( atomic_world_initialized  &&
	    xclient->message_type == atom_wm_protocols ) {
		
		protocol 	= xevent.xclient.data.l[0];
		
		if( protocol == atom_wm_delete_window ) {
			p		= "WM_DELETE_WINDOW";
			retval 	= TRUE;
		}
		else if( protocol == atom_wm_save_yourself ) {
			p		= "WM_SAVE_YOURSELF";
		}
		else if( protocol == atom_wm_take_focus ) {
			p		= "WM_TAKE_FOCUS";
			
			/* go change the focus */
			keyboard_active	= TRUE;
			change_the_focus( "clientmesg" );
		}
		else {
			p 		= "*Not Understood Atomically*";
		}
		
		if( debug )
			printf("atom of type %s came by..\n", p);
	}
	
	return retval;
}

/*
 *	primitive relayout of the windows. this understands their nature.
 */
resize_windows()
{
	XWindowAttributes	wattr;

	XGetWindowAttributes( display, mwindow, &wattr );

	if( wattr.width != mwin_wide || wattr.height != mwin_high ) {

		/* adjust values for border width of one */
		mwin_wide	= wattr.width  - 2;
		mwin_high	= wattr.height - 2;

		/* which side is the scrollbar on now? */
		switch( scrollbar_side ) {
		case RIGHT:
			XMoveResizeWindow( display, twindow, 
					  0, 0, mwin_wide - S_WIDE, mwin_high );

			XMoveResizeWindow( display, swindow, 
					  mwin_wide-S_WIDE, 0, S_WIDE, mwin_high );
			break;
		case LEFT:
			XMoveResizeWindow( display, twindow, 
					  S_WIDE, 0, mwin_wide - S_WIDE, mwin_high );

			XMoveResizeWindow( display, swindow, 
					  0,0, S_WIDE, mwin_high );
			break;
		}
	}
}


/*
 *	generic routine that gets some colors attached to user defined names
 */
static	int	
get_a_color( colorname, default_color )
char		*colorname;
int		default_color;
{
	XColor		xcolor;
	Colormap	colormap	= DefaultColormap(display,screen);
	int		retcolor	= default_color;

	/* if there is no color or illegal color return the default_color */
	if( planes > 1 && colorname[0] != '\0' ) {

		if( XParseColor( display, colormap, colorname, &xcolor ) == 0 ) {
			printf("Can't parse colorname color `%s'\n", 
			       colorname );
		}
		else {
			if( XAllocColor( display, colormap, &xcolor ) == 0 ) {
				printf("Can't allocate colorname color `%s'\n",
				       colorname );
			}
			else
				retcolor	= xcolor.pixel;
		}
	}

	return retcolor;
}

/*
 *	this routine is used to massage the colors that are used
 */
static	void
change_named_colors()
{
	int		fore, back, bord, thum, point;

	/* find colors to match what the user specified */
	fore	= get_a_color( foreground, black );
	back	= get_a_color( background, white );
	bord	= get_a_color( border,     fore  );
	point	= get_a_color( pointer,    fore  );
	thum	= get_a_color( thumb,      point );

	/* set the colors as looked up */
	text_set_colors( textsw, fore, back, bord, point );
	sbar_set_colors( sbar,   fore, back, bord, thum  );
}

/*
 *	our X debugging handler. this gives cleaner messages and allow trapping.
 */
static	void
xerror_handler( display, error )
Display			*display;
XErrorEvent		*error;
{
	char		msgtext[TSIZE];
	char		number[10];
static	int		error_count	= 0;

	/* skip problems from badmatch in focus */
	if( error->request_code == 42 )
		return;

	/* get and print major error problem */
	XGetErrorText(display, error->error_code, msgtext, TSIZE);

	fprintf(stderr, "XError(%2d): <%s>\n", ++error_count, msgtext);

	/* setup ASCII name for error fron X database and print message */

	/* create numeric string for the routine to parse */
	sprintf(number, "%d", error->request_code );

	XGetErrorDatabaseText( display, "XRequest", number, number, 
				msgtext, TSIZE);

	fprintf(stderr, " XID(%06x), Serial(%4d/%4d) Minor(%3d) Major(%s)\n",
			error->resourceid, error->serial, display->request,
			error->minor_code, msgtext );

	/* abort to core dump or global debug flag set.. */
	if( xfataltrap ) {
		fprintf( stderr, "Trapping error encountered\n");
		abort(0);
	}
}

/*
 *	poke down the queue to see if there are more expose events 
 * 	this looks down the display event queue to see if there is 
 *	another event that is of the exposure type. the content of
 *	the queue is not disturbed. somewhat questionable, but there
 *	is no mechanism that doesn't disturb the queue in Xlib.
 */
no_more_expose( display, window )
Display		*display;
Window		window;
{
struct	_XSQEvent	*qevent;
        Window		ewin;
        int		etype;
	short		found	= FALSE;

        for( qevent  = display->head;
	     qevent != NULL && !found;
	     qevent  = qevent->next ) {

		etype	= qevent->event.xany.type;
		ewin	= qevent->event.xany.window;

		found	= ((etype == Expose) ||
			   (etype == GraphicsExpose)) &&
			   (ewin  == window);
	}

        return !found;
}

/*
 *	==== these are not used currently, and aren't working either ====
 *	     the intent is for record and playback of the session...
 */

/*
 *	routines that are used to save the user actions to a file
 */
open_log_file( filename )
char		*filename;
{
	logf	= fopen( filename, "w" );

	if( logf == NULL ) {
		printf("error opening log file %s\n",
			filename );
		exit(1);
	}
}

log_the_action()
{
	/* avoid null characters */
	if( textsw->action_char == '\0' )
		textsw->action_char = ' ';

	fprintf( logf, "%d:%c:%s\n", textsw->action, textsw->action_char,
			textsw->action_text );
}

close_log_file()
{
	if( logf != NULL ) {
		fclose( logf );
		logf	= NULL;
	}
}

/*
 *	routines that are used to replay stored actions
 */
open_replay_file( filename )
char		*filename;
{
	replayf	= fopen( filename, "r");

	if( replayf == NULL ) {
		printf("error opening replay file %s\n",
			filename );
		exit(1);
	}
}

load_next_action()
{
	int	result;

	result	= fscanf( replayf, "%d:%c:%s\n", 
			&textsw->action, 
			&textsw->action_char,
			 textsw->action_text );

	printf( "action %d, char %c : text %s\n",
			textsw->action, 
			textsw->action_char,
			textsw->action_text );

	if( result == EOF || result != 3 )
		return FALSE;
	else
		return TRUE;
}

close_replay_file()
{
	if( replayf != NULL ) {
		fclose( replayf );
		replayf	= NULL;
	}
}


/*
 *	this is used for debugging output of the event stream.
 *	it shows the change of the focus of the events and the
 *	event types that come along.
 */
print_event( xevent )
XAnyEvent	*xevent;
{
	char	*p, *w;
static	char	*lastp	= NULL;
static	Window	lw;	
static	int	count	= 0;

	/* is there a change of the window focus for event? */
	if( xevent->window != lw ) {


		lw = xevent->window;

		if( lw == mwindow )
			w = "main";
		else if( lw == swindow )
			w = "scroll";
		else if( lw == twindow )
			w = "textsw";
		else if( lw == rootwin )
			w = "root";
		else 
			w = "unknown";

		/* generate a <cr> when there is a change */
		if( count != 0 ) {
			printf("\n");
			count	= 0;
		}

		printf("<%s> ", w );
	}
			
	/* convert the event type to a string */
	p	= text_named_X_event_type( xevent->type );

	/* attempt to compress like events */
	if( lastp != p ) {
		/* stack four per line */
		if( count++ >= 4 ) {
			printf("\n");
			count	= 0;
		}

		/* output the event type */
		printf(" %-16s", p );

		lastp	= p;
	}
	else /* same as the last */
		printf(".");

	fflush(stdout);
}

/*
 *	this routine functions as a static key converter to
 *	take translated keys and convert them to a basic 
 *	function hardcoded and loosly based on emacs editing
 *	commands.
 *
 *	this is really ugly but effective for testing.
 */
int
convert_key_to_action( cchar )
char		cchar;
{
	int	action;

	if( isprint(cchar) || textsw->is_tty_mode )
		action	= ACTION_INSERT_CHAR;
	else {
		/* use nasty hex codes for the model.. */
		switch( cchar ) {
		case	0x18:	action = ACTION_CUT;
			break;
		case	0x03:	action = ACTION_COPY;
			break;
		case	0x08:
		case	0x7f:	action = ACTION_ERASE_CHAR_BACKWARD;
			break;
		case	0x04:	action = ACTION_ERASE_CHAR_FORWARD;
			break;
		case	0x15:	action = ACTION_ERASE_LINE_BACKWARD;
			break;
		case	0x0b:	action = ACTION_ERASE_LINE_END;
			break;
		case	0x17:	action = ACTION_ERASE_WORD_BACKWARD;
			break;
		case	0x11:	action = ACTION_ERASE_WORD_FORWARD;
			break;
/* not yet	case	'':	action = ACTION_FIND_AND_REPLACE;
			break;
		case	'':	action = ACTION_FIND_BACKWARD;
			break;
		case	'':	action = ACTION_FIND_FORWARD;
			break;
		case	'':	action = ACTION_FRONT;
			break;
*/		case	0x02:	action = ACTION_GO_CHAR_BACKWARD;
			break;
		case	0x06:	action = ACTION_GO_CHAR_FORWARD;
			break;
		case	0x10:	action = ACTION_GO_COLUMN_BACKWARD;
			break;
		case	0x0e:	action = ACTION_GO_COLUMN_FORWARD;
			break;
		case    0x19:	action = ACTION_GO_DOCUMENT_END;
			break;
		case	0x14:	action = ACTION_GO_DOCUMENT_START;
			break;
		case	0x01:	action = ACTION_GO_LINE_BACKWARD;
			break;
		case	0x05:	action = ACTION_GO_LINE_END;
			break;
/* not yet	case	'':	action = ACTION_GO_LINE_FORWARD;
			break;
		case	'':	action = ACTION_GO_WORD_BACKWARD;
			break;
		case	'':	action = ACTION_GO_WORD_END;
			break;
		case	'':	action = ACTION_GO_WORD_FORWARD;
			break;
		case	'':	action = ACTION_INCLUDE_FILE;
			break;
		case	'':	action = ACTION_INSERT;
			break;
*/		case	0x0d:	action = ACTION_INSERT_CHAR;
			break;
		case	0x16:	action = ACTION_PASTE;
			break;
		case	0x0c:	action = ACTION_WIN_REFRESH;
			break;
		default:	action = ACTION_NULL;
			break;
		}
	}

	return action;		
}

parse_args( argc, argv )
int		argc;
char		*argv[];
{
	char		*arg;
	int		i;
	short		error		= FALSE;
	short		got_a_mode	= FALSE;

	for( i = 1; i < argc; i++ ) {

		arg	= argv[i];

		if( arg[0] == '-' ) {
			switch( arg[1] ) {
			case	'l':
				log	= TRUE;
				if( arg[2] != '\0' )
					strcpy( logfilename, &arg[2] );
				break;
			case 	't':
				if( arg[2] == 'e' ) {
					/* default is text mode */
					got_a_mode	= TRUE;
				}
				else if( arg[2] == 't' )	 {
					tty_mode	= TRUE;
					got_a_mode	= TRUE;
				}
				else {
					printf("don't understand '%s'\n",
					       arg );
					error 		= TRUE;
				}
				break;
			case	'r':
 				replay	= TRUE;
				if( arg[2] != '\0' )
					strcpy( replayfilename, &arg[2] );
				break;
			case	'd':
				debug	= TRUE;
				break;
			case	'f':
				if( i < (argc-1) ) {
					if( arg[2] == 'o' ) {
						arg	= argv[++i];
						strcpy( fontname, arg );
					} 
					else if( arg[2] == 'g' ) {
						arg	= argv[++i];
						strcpy( foreground, arg );
					}
				}
				break;
			case	's':
				if( arg[2] == 'l' ) 
					scrollbar_side = LEFT;
				else if( arg[2] == 'r' ) 
					scrollbar_side = RIGHT;
				else if( arg[2] == 's' ) 
					sbar_set_hot_drag( FALSE );
				break;
			case	'b':
				if( i < (argc-1) ) {
					if( arg[2] == 'g' ) {
						arg	= argv[++i];
						strcpy( background, arg );
					}
					else if( arg[2] == 'd' ) {
						arg	= argv[++i];
						strcpy( border, arg );
					}
				}
				break;
			case	'm':
				if( i < (argc-1) ) {
					if( arg[2] == 's' ) {
						arg	= argv[++i];
						strcpy( pointer, arg );
					}
					else if( arg[2] == 'e' ) {
						arg	= argv[++i];
						strcpy( thumb, arg );
					}
				}
				break;
			case	'x':
				synch_X_interaction 	= TRUE;
				printf("Synching X interaction.\n");
				break;
			case	'v':
				printf("%s\n", applic_name );
				exit(0);
				break;
			default:
				printf("don't understand argument'%s'\n", 
				       arg );
				error			= TRUE;
			}
		}
		else {/* assume that this is the file to load */
			file_to_load	= TRUE;
			got_a_mode	= TRUE;
			strcpy( loadfilename, arg );
		}
	}

	return (got_a_mode && !error);
}


/*
 *	change the banner of the main window.
 */
static	void
change_banner( banner )
char		*banner;
{
	sprintf( banner_text, "%s -- %s", applic_name, banner );

 	XChangeProperty( display, mwindow, XA_WM_NAME, XA_STRING, 8, 
			 PropModeReplace, banner_text, strlen(banner_text) );
}

/*
 *	this is used to check to see if we have to force the input focus
 */
static	void
check_focus_change()
{
	/* more focus hell */
	if( xevent.type == ButtonPress || xevent.type == KeyPress) {

		keyboard_active	= TRUE;

		change_the_focus( "buttonprs" );
	}
}

/*
 *	this is used to check to see if we have to force the input focus
 */
static	void
change_the_focus( reason )
char		*reason;
{
	if( focus_debug )
		printf("%-12s %-10s %s\n", reason,
		       (keyboard_active ? "*ACTIVE*" : "<PASSIVE>" ),
		       (old_keyboard_active == keyboard_active ?
			"(r)" : "(i)"));

	if( old_keyboard_active != keyboard_active ) {
		if( keyboard_active ) {
			XSetInputFocus( display, mwindow,
				       RevertToPointerRoot, CurrentTime );
			
			do_the_action( ACTION_WIN_ENTER );
		}
		else {
			do_the_action( ACTION_WIN_EXIT );
		}
		old_keyboard_active	= keyboard_active;
	}
}


/*
 *	this spits out the message on how to use the demo program.
 */
static	void
usage()
{
	char		**string 	= usage_msg;

	while( *string != NULL )
		printf( *string++ );
}


/*
 *	=== mainline code ===
 */
main( argc, argv )
int		argc;
char		*argv[];
{
	Window		win;
	int		done	= FALSE;

	if( !parse_args( argc, argv ) ) {
		usage();
		exit(1);
	}
  
	if( !init_text_world() )
		exit(1);

	/* there two major modes that we operate in */
	if( tty_mode ) {
		change_banner( "Operating as a terminal emulator." );

		/* init the ttysw mode of the textsw */
		do_the_action( ACTION_TTY_INITIALIZE );
		do_the_action( ACTION_TTY_ENABLE );
	}
	else {
		change_banner( "Operating as a text editor (no saving yet)." );

		if( replay ) {
			while( load_next_action() )
				do_the_action( textsw->action );
		}
		else if( file_to_load ){

			strcpy( textsw->action_text, loadfilename );

			do_the_action( ACTION_INCLUDE_FILE );	
		}
	}

	/* debugging! */
	txt_paint_debug	= FALSE;

	while( !done ) {

		if( get_event() ) {

			if( got_the_focus == FALSE )
				check_focus_change();

			/* determine the window and branch */
			win	= xevent.xany.window;

			if( win == twindow )
				done = process_textsw_event();
			else
			if( win == swindow )
				done = process_sbar_event();
			else
			if( win == mwindow )
				done = process_main_event();
		}

		/* skip if we are done */
		if( !done ) {
			/* sneaky looking in textsw pty for right now.. */
			if( textsw->is_tty_mode ) {
				if( text_is_tty_pending( textsw ) )
					do_the_action( ACTION_TTY_PROCESS );
			}
			
			/* check to see if there is termination on input stream */
			if( textsw->is_tty_mode && text_is_tty_eof( textsw ) )
				done	= TRUE;
		}
	}

	/* potentially save the file */
	if( file_to_load ) {
		if( save_file_changes && !tty_mode ) {
/*			printf("saving changes to file `%s'\n", loadfilename ); */
			strcpy( textsw->action_text, loadfilename );
			do_the_action( ACTION_SAVE_FILE );	
		}
		else {
/*			printf("Changes to `%s' will not be saved.\n", 
			       loadfilename ); */
		}
	}

	term_text_world();

/*	printf("Normal program completion.\n"); */

	exit(0);
}

