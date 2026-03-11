#ifdef lint
#ifdef sccs
static char sccsid[]="@(#)tooltalk.c	2.19 24 Jun 1992 Copyright 1987-1990 Sun Microsystems, Inc.";
#endif   
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

/*
 * ToolTalk interface functions for Iconedit.
 */

#include <stdio.h>
#include <sys/param.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/cms.h>
#include <desktop/tt_c.h>
#include <ds_popup.h>
#include <ds_tooltalk.h>

#include "tooltalk.h"

#define RETURN_COLOR    3

extern int        tt_running;
extern void       select_color_from_rgb();
extern Colormap   cmap;
extern XColor     current_pen;
extern Display             *dpy;
extern base_window_objects *base_window;

static Notify_value    handle_message();
static void            handle_reply();
static int             waiting_for_launch_reply = FALSE;
static int             handler_started = FALSE;
static char           *tt_open_method;
static char           *tt_handler;


/*
 * Connect with Tooltalk.
 * This can be called after xv_init() because
 * the DISPLAY environment variable is not being set here.
 */
void
iconedit_tt_init( argc, argv )
    int   argc;
    char **argv;
{
  /*
   * Connect to the ToolTalk server and set flag.
   * Gray out color buttons if ToolTalk not active.
   */
  if ( ds_tooltalk_init( NULL, argc, argv ) != 0 ) {
    tt_running = FALSE;
    fputs( ( char * )gettext( "Warning: ToolTalk not initialized in Iconedit!\n" ) , stderr );
  }   
  else
    tt_running = TRUE;

  /*
   * Get the ToolTalk open method for the ColorChooser.
   */
#ifdef NEVER
  entry = ce_get_entry( ip->tns, 1, "colorchooser" );
  if ( entry == NULL )
    tt_open_method = ce_get_attribute( ip->tns, entry, ip->type_open_tt );
  else
    fprintf( stderr, gettext( "Iconedit: could not get open method for colorchooser\n" ) );
#endif
    
}

void
iconedit_tt_init_complete()
{
  /*
   * Register a callback when a reply to the  "get_color"  message comes in.
   */
  ds_tooltalk_set_callback( base_window->window, handle_message );

}

static void
request_color()
{
  Tt_message       request_msg;
  Xv_singlecolor   fg, bg;
  Tt_status        tt_status;
  XColor           current_color;

  /*
   * Send a DS_TT_NON_STD_MSG with appropriate data.
   */
  request_msg = ds_tooltalk_create_message( tt_handler, DS_TT_NO_STD_MSG, "get_color" );
  if ( request_msg == NULL )
    fprintf( stderr, gettext( "Iconedit: Couldn't create request message.\n" ) );
   
  /*
   * Requesting three new RGBs.
   */
  tt_message_arg_add( request_msg, TT_IN,   "string" , 
		     (void *) gettext("Choosing Color for Iconedit")); /* 0 */

  current_color.pixel = current_pen.pixel;
  XQueryColor( dpy, cmap, &current_color );
  fg.red   = current_color.red >> 8;
  fg.green = current_color.green >> 8;
  fg.blue  = current_color.blue >> 8;
  bg.red = 0;  bg.green = 0; bg.blue = 0;

  tt_message_arg_add( request_msg, TT_IN, "string" , ( void * )NULL );  /* 1 */
  tt_message_arg_add( request_msg, TT_IN, "string" , ( void * )NULL );  /* 2 */
  tt_message_barg_add( request_msg, TT_INOUT, "Xv_singlecolor",         /* 3 */
                       ( unsigned char * )&fg, sizeof( Xv_singlecolor ) );
  tt_message_barg_add( request_msg, TT_INOUT, "Xv_singlecolor" ,        /* 4 */
                       ( unsigned char * )&bg, sizeof( Xv_singlecolor ) );
  /*
   * Send out the request.
   */
  if ( tt_status = tt_message_send( request_msg ) != TT_OK ) 
    fprintf( stderr, gettext( "Iconedit: Couldn't sent message. Status: %d\n", tt_status ) );


}

static void
request_launch()
{
  Tt_message      request_msg;
  Tt_status       tt_status;
  int             ivalue;
  char           *value;

  /*
   * Get the handler of this message.
   */
#ifdef FIX_LATER
  tt_handler = ds_tooltalk_get_handler( open_method );
#else
  tt_handler = ds_tooltalk_get_handler( "colorchooser" );
#endif

  /*
   * Send a LAUNCH message to start the colorchooser.
   */
  request_msg = ds_tooltalk_create_message( tt_handler, DS_TT_LAUNCH_MSG, NULL );
  if ( request_msg == NULL ) 
    fprintf( stderr, gettext( "Iconedit: Couldn't create request message.\n" ) );
  /*
   * Set the DISPLAY environment variable and locale.
   */
  value = ( char * )xv_get( base_window->window, XV_LC_DISPLAY_LANG );
  tt_message_arg_add( request_msg, TT_IN, "string", value );

  ivalue = ( int )xv_get( base_window->window, WIN_DEPTH );
  tt_message_iarg_add( request_msg, TT_IN, "int", ivalue );

  ivalue = ( int )xv_get( base_window->window, XV_VISUAL_CLASS );
  tt_message_iarg_add( request_msg, TT_IN, "int", ivalue );

  waiting_for_launch_reply = TRUE;
  /*
   * Send out the request.
   */
  if ( tt_status = tt_message_send( request_msg ) != TT_OK ) 
    fprintf( stderr, gettext( "Iconedit: Couldn't sent message. Status: %d\n", tt_status ) );

}

/*
 * Create and send a message to request a color from the Color Editor.
 */
void
iconedit_tt_get_color( item, event )
    Panel_item  item;
    Event      *event;
{

  /*
   * Check in case tooltalk is not running.  The color 
   * button should be inactivated anyway.
   */
  if ( !tt_running ) 
    return;

  /*
   * First, find out if we've started the handling application (Colorchooser).
   * If not, start it first.
   */
  if ( handler_started == FALSE )
    request_launch();
  else 
    request_color();

}

void
iconedit_open_frame()
{
    Tt_message  move_msg;
    Tt_status   status;
    Rect        frame_rect;

    /*
     * Return if the handler is not started.
     */
    if ( !handler_started )
      return;

    /*
     * MOVE the handler back to its original coordinates.
     */
    frame_get_rect( base_window->window, &frame_rect );
    move_msg = ds_tooltalk_create_message( tt_handler, DS_TT_MOVE_MSG, NULL );
    
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_left );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_top );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_width );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_height );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void *)DS_POPUP_LOR );
    
    status = tt_message_send( move_msg );
    if ( status != TT_OK )
      fprintf( stderr, gettext( "Iconedit: Could not send move message: \n" ) );
    
}

void
iconedit_close_frame()
{
    Rect        frame_rect;
    int         width, height;
    Tt_message  move_msg;
    Tt_status   status;

    /*
     * Return if handler is not started.
     */
    if ( !handler_started )
      return;

    /*
     * Move the handler off the screen.
     * Save the original coordinates.
     */
    frame_get_rect( base_window->window, &frame_rect );
    ds_get_screen_size( base_window->window, &width, &height );
    frame_rect.r_top = height + frame_rect.r_height + 10;
    frame_rect.r_left = width + frame_rect.r_width + 10;

    move_msg = ds_tooltalk_create_message( tt_handler, DS_TT_MOVE_MSG, NULL );
    
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_left );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_top );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_width );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void * )frame_rect.r_height );
    tt_message_arg_add( move_msg, TT_IN, "int", ( void *)DS_POPUP_AOB );
    
    status = tt_message_send( move_msg );
    if ( status != TT_OK )
      fprintf( stderr, gettext( "Iconedit: Could not send move message: \n" ) );
        
}

/*
 * Receive incoming Tooltalk message and dispatch them 
 * to the appropriate routines.
 */
static Notify_value
handle_message( client, fd )
     Notify_client  client;
     int            fd;
{
  Tt_message  reply_msg;

  /*
   * There is a message awaiting from Tooltalk.
   */
  if (( reply_msg = tt_message_receive() ) != TT_OK ) 
    dispatch_message( reply_msg );
    
}


/*
 * This callback is called when a reply to a  "get_color"  message
 * comes in.  It passes the data to the application's receive-data 
 * callback.
 */
static void
handle_reply( reply_msg )
     Tt_message reply_msg;
{
  Xv_singlecolor *color; 
  int            mark, nbytes;

  tt_message_arg_bval( reply_msg, RETURN_COLOR, ( unsigned char ** )&color, &nbytes );  
  /*
   * Do something with the returned color. - Sean
   * change_icon_color( base_window.window, color, FALSE );
   */
#ifdef DEBUG
  printf( "Iconedit: Returned color is red=%d, green=%d, blue=%d\n" , color->red, color->green, color->blue );
#endif

  select_color_from_rgb( color->red, color->green, color->blue);
}


/*
 *
 */
static void
iconedit_send_move_msg( frame )
     Frame  frame;
{
  Rect        frame_rect;
  Tt_message  move_msg;
  Tt_status   status;

#ifdef FIX_LATER
  tt_handler = ds_tooltalk_get_handler( open_method );
#else
  tt_handler = ds_tooltalk_get_handler( "colorchooser" );
#endif

  frame_get_rect( frame, &frame_rect );
  move_msg = ds_tooltalk_create_message( tt_handler, DS_TT_MOVE_MSG, NULL );
  if ( move_msg == NULL )
    fprintf( stderr, gettext( "Iconedit: Couldn't create move message.\n" ) );

  tt_message_arg_add( move_msg, TT_IN, "int", frame_rect.r_left );
  tt_message_arg_add( move_msg, TT_IN, "int", frame_rect.r_top );
  tt_message_arg_add( move_msg, TT_IN, "int", frame_rect.r_width );
  tt_message_arg_add( move_msg, TT_IN, "int", frame_rect.r_height );
  tt_message_arg_add( move_msg, TT_IN, "int", DS_POPUP_LOR );

  if ( status = tt_message_send( move_msg ) != TT_OK ) 
    fprintf( stderr, gettext( "Iconedit: Could not send move message: \n" ) );


}

/*
 * 
 */
static void
iconedit_send_expose_msg()
{
  Tt_message  expose_msg;
  Tt_status   status;

#ifdef FIX_LATER
  tt_handler = ds_tooltalk_get_handler( open_method );
#else
  tt_handler = ds_tooltalk_get_handler( "colorchooser" );
#endif

  if ( handler_started ) {
    expose_msg = ds_tooltalk_create_message( tt_handler, DS_TT_EXPOSE_MSG, NULL );
    if ( expose_msg == NULL ) {
      fprintf( stderr, gettext( "Iconedit: Couldn't create expose message.\n" ) );
      return;
    }

    if ( status = tt_message_send( expose_msg ) != TT_OK ) 
      fprintf( stderr, gettext( "Iconedit: Could not send expose message: \n" ) );

  }

}
/*
 * 
 */
static void
iconedit_send_quit_msg()
{
  Tt_message  quit_msg;
  Tt_status   status;

#ifdef FIX_LATER
  tt_handler = ds_tooltalk_get_handler( open_method );
#else
  tt_handler = ds_tooltalk_get_handler( "colorchooser" );
#endif

  if ( handler_started ) {
    quit_msg = ds_tooltalk_create_message( tt_handler, DS_TT_QUIT_MSG, NULL );
    if ( quit_msg == NULL ) {
      fprintf( stderr, gettext( "Iconedit: Couldn't create quit message.\n" ) );
      return;
    }

    if ( status = tt_message_send( quit_msg ) != TT_OK ) 
      fprintf( stderr, gettext( "Iconedit: Could not send quit message: \n" ) );

  }

}

/*
 * Shut down ToolTalk.
 * Called after xv_main_loop().
 */
void
iconedit_tt_quit()
{
  /*
   * Send a quit message to handling
   * application and quit.
   */
  if ( tt_running ) {
    iconedit_send_quit_msg();
    ds_tooltalk_quit();
    tt_running = FALSE;
  }

}

/*
 *
 */
static 
dispatch_message( message )
     Tt_message  message;
{
  Tt_state        state;
  ds_tt_msg_info  info;

  /*
   * Determine the state of the message.
   */
  state = tt_message_state( message );
  /*
   * Get information about this message.
   */
  info = ds_tooltalk_received_message( message );

  switch( state ) {
    case TT_HANDLED:
      switch ( info.ds_tt_msg_type ) {
        /*
         * We've been notified that the Colorchooser has been launched.
         * Clear the left footer.
         * Send a move message so the colorchooser is positioned to the correct spot.
         */
        case DS_TT_LAUNCH_MSG:
          if ( waiting_for_launch_reply == TRUE ) {
            iconedit_send_move_msg( base_window->window  );
            handler_started = TRUE;
            waiting_for_launch_reply = FALSE;
          }
          break;
        /* 
         * We've been notified that the ColorChooser is positioned correctly.  
         * Send an expose message then
         * send a request message to request a color.
         */
       case DS_TT_MOVE_MSG:
          iconedit_send_expose_msg();
          xv_set( base_window->window, FRAME_LEFT_FOOTER, "", NULL );
          iconedit_tt_get_color( base_window->palette_bt, ( Event * )NULL );
          break;

        case DS_TT_NO_STD_MSG:
          handle_reply( message );
          iconedit_tt_get_color();
          break;

        default:
          break;
      }
      break;

    case TT_SENT:
       switch ( info.ds_tt_msg_type ) {
         /*
          * The Color Chooser is departing. Reset the flag.
          */
         case DS_TT_DEPARTING_MSG:
           handler_started = FALSE;
           break;
         default:
           break;
       }
    case TT_STARTED:
      /*
       * We sent a launch and have been notified that ToolTalk is
       * starting up the colorchooser.  Set the footer message.
       */
      if ( info.ds_tt_msg_type == DS_TT_LAUNCH_MSG ) 
        xv_set( base_window->window, FRAME_LEFT_FOOTER, 
	       gettext("Starting Color Chooser..."), NULL );
      break;

    case TT_REJECTED:
      handler_started = FALSE;
      printf( gettext("Iconedit: Help! message rejected\n ") );
      break;

    case TT_FAILED:
      handler_started = FALSE;
#ifdef NEVER
      xv_set( base_window->window, FRAME_LEFT_FOOTER, 
	     gettext("Color Chooser Failed"), NULL );
#else
      xv_set( base_window->window, FRAME_LEFT_FOOTER, "", NULL );
#endif

      break;

    default:
#ifdef DEBUG
      printf( "Iconedit: default - %d\n" , ( int )tt_message_state( message ) );
#endif
      break;
  }

}



