/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)atool_xv.c	1.111	92/09/04 SMI"

#include <stdio.h>
#include <ctype.h>
#include <sys/param.h>
#include <sys/types.h>
#include <math.h>
#include <fcntl.h>
#include <string.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>
#include <xview/cms.h>
#include <xview/notice.h>
#include <xview/svrimage.h>

#ifndef PROFILED
#include <desktop/ce.h>
#endif

#include <multimedia/libaudio.h>

#include "atool_i18n.h"
#include "atool_panel.h"
#include "atool_panel_impl.h"
#include "atool_debug.h"
#include "version.h"

#include "atool_ui.h"
#include "loadsave/loadsave_panel.h"
#include "segment/segment_canvas.h"
#include "playctl/playctl_panel.h"
#include "reclevel/reclevel_panel.h"
#include "config/config_panel.h"
#include "meter.h"
#include "holdbutton.h"

#include "atool_sel.h"
#include "atool_ttce.h"

Attr_attribute	INSTANCE;
Attr_attribute	AUD_TOOL_KEY;	/* global key for local audio panel storage */

Notify_value	sigio_async(Notify_client client,
            	        int sig,
            	        Notify_signal_mode when);
Notify_value	sigio_sync(Notify_client client,
            	        Notify_event event,
            	        Notify_arg arg,
            	        Notify_event_type when);
Notify_value	timer_sync_handler(Notify_client client, int which);
Notify_value	sigint_sync(Notify_client client,
            	        int sig,
            	        Notify_signal_mode when);
Notify_value	sigpipe_sync(Notify_client client,
            	        Notify_event event,
            	        Notify_arg arg,
            	        Notify_event_type when);

Notify_value	atool_canvas_event(Xv_window win,
            	        Event *event,
            	        Notify_arg arg,
            	        Notify_event_type type);

int		rubberband_select_proc(ptr_t spd);
int		pointer_proc(ptr_t spd);

void		atool_usage_proc();

/* this formats is for sprintf's that are called frequently. need to
 * do dgettext() once and store results here because dgettext calls
 * are EXPENSIVE!.
 */
static char *time_fmt = NULL;

/* 
 * set up signal catchers with notifier 
 */
init_intr(Xv_opaque Base_frame, ptr_t ap)
{
	/* set up asychronous catcher for SIGIO */
	(void) notify_set_signal_func((Xv_opaque)ap, 
	    (Notify_func)sigio_async, SIGIO, NOTIFY_SYNC);

        /* Set up to a synchronous handler to post events to */
        (void) notify_set_event_func((Xv_opaque)ap,
            (Notify_func)sigio_sync, NOTIFY_SAFE);

	/* set up to catch ^C - so we can clean up ... */
	(void) notify_set_signal_func(Base_frame, 
	    (Notify_func)sigint_sync, SIGINT, NOTIFY_SAFE);

	/* set up to catch SIGPIPE (will be ignored for now) */
	(void) notify_set_signal_func(Base_frame, 
	    (Notify_func)sigpipe_sync, SIGPIPE, NOTIFY_SAFE);
}


/* Asynchronous SIGIO handler */
/*ARGSUSED*/
Notify_value
sigio_async(Notify_client client, int sig, Notify_signal_mode when)
{
        struct atool_panel_data *ap;

        ap = (struct atool_panel_data *) client;

	/* If handler returns TRUE, schedule the synchronous handler */
	if (async_handler(ap) == TRUE) {
		DBGOUT((3, "*** async handler returns TRUE, posting event\n"));
		(void) notify_post_event((Xv_opaque)ap, SIGIO, NOTIFY_SAFE);
	}

	return (NOTIFY_DONE);
}

/* Synchronous SIGIO event handler */
/*ARGSUSED*/
Notify_value
sigio_sync(Notify_client client,
           Notify_event event,
           Notify_arg arg,
           Notify_event_type when)
{
        struct atool_panel_data *ap;
 
        ap = (struct atool_panel_data *) client;

	if (event == SIGIO) {
		DBGOUT((3, "got sync SIGIO event!\n"));
	}

	sync_handler(ap);

	return (NOTIFY_DONE);
}

/* catch broken pipe, and throw it back. :-) */
/*ARGSUSED*/
Notify_value
sigpipe_sync(Notify_client client,
	Notify_event event,
	Notify_arg arg,
	Notify_event_type when)
{
	fprintf(stderr,MGET("warning: broken pipe\n"));
	return (NOTIFY_DONE);
}

/* Synchronous timer handler */
/*ARGSUSED*/
Notify_value
timer_sync_handler(Notify_client client, int which)
{
        struct atool_panel_data *ap;

        ap = (struct atool_panel_data *) client;

	sync_handler(ap);
	return (NOTIFY_DONE);
}

/* Schedule timer */
AudPanel_START_TIMER(ptr_t sp)
{
	struct itimerval	timer;

	timer.it_value.tv_usec = 50000;
	timer.it_value.tv_sec = 0;
	timer.it_interval.tv_usec = 50000;
	timer.it_interval.tv_sec = 0;
	(void) notify_set_itimer_func((Xv_opaque)sp,
	    timer_sync_handler, ITIMER_REAL,
	    &timer, ((struct itimerval *)0));
}

AudPanel_STOP_TIMER(ptr_t sp)
{
	struct itimerval	timer;

	DBGOUT((3, "AudPanel_STOP_TIMER: called\n"));

	timer.it_value.tv_usec = 0;
	timer.it_value.tv_sec = 0;
	timer.it_interval.tv_usec = 0;
	timer.it_interval.tv_sec = 0;
	notify_set_itimer_func((Xv_opaque)sp, NOTIFY_FUNC_NULL, ITIMER_REAL,
			NULL, NULL);
}

/* catch ^C and clean up ... */

Notify_value
sigint_sync(Notify_client client, int sig, Notify_signal_mode when)
{
        atool_Bframe_objects    *ip;
        struct atool_panel_data *ap;
 
        ip = (atool_Bframe_objects *) xv_get(client, XV_KEY_DATA, INSTANCE);
        ap = (struct atool_panel_data *) 
                xv_get(ip->Bframe, XV_KEY_DATA, AUD_TOOL_KEY);

	fprintf(stderr,MGET("Interrupt\n"));
	
	/* AudPanel_Cleanup(ap, FALSE); */
	notify_post_destroy(ip->Bframe, DESTROY_PROCESS_DEATH, NOTIFY_SAFE);

	return (NOTIFY_DONE);
}

Notify_value
AudPanel_DESTROY_FUNC(Notify_client client, Destroy_status status)
{
        atool_Bframe_objects    *ip;
	struct atool_panel_data		*ap;
	int exit_status = 0;

        ip = (atool_Bframe_objects *) xv_get(client, XV_KEY_DATA, INSTANCE);
        ap = (struct atool_panel_data *) 
                xv_get(ip->Bframe, XV_KEY_DATA, AUD_TOOL_KEY);

	/* NOTE: AudPanel_Cleanup (and AudPanel_Stop) will get called
	 * twice: once for DESTORY_CHECKING, once for DESTROY_CLEANUP.
	 * this should not be a problem.
	 */

	if (status == DESTROY_CHECKING) {
		/* check if it's ok to exit ... */

		/* cleanup (ask for confirmation if file modified) */
		if (!AudPanel_Cleanup(ap, TRUE))
			return notify_veto_destroy(client);
		/*
		 * for tooltalk launched tool, just hide & sleep for a while 
		 * in case we get another tooltalk launch. to make this
		 * work, go in to hiding and veto the destroy request.
		 */
		if (ap->tt_started) {
			set_tt_quit_timer(TRUE);
			AudPanel_Hide(ap);
			return notify_veto_destroy(client);
		}

		/* if not any of the above fall through & really exit */
		return NOTIFY_DONE;
	}

	/* hide ourself so users can't see how long this takes. ;-) */
	if (status == DESTROY_SAVE_YOURSELF) {
		/* XXX - save default menu items, etc. ... */
		return NOTIFY_DONE;
	}

	xv_set((Xv_opaque)ap->panel, XV_SHOW, FALSE, 0);

	if (status == DESTROY_CLEANUP) {
		/* XXX - close /dev/audio, etc ... */
		AudPanel_Cleanup(ap, FALSE);
	} else if (status == DESTROY_PROCESS_DEATH) {
		/* XXX - process death -- do cleanup */
		exit_status = 1;
		AudPanel_Cleanup(ap, FALSE);
	} else {
		/* XXX - reason for being called unknown... */
		exit_status = 1;
		AudPanel_Cleanup(ap, FALSE);
	}

	/* if we've gotten this far, we're outta here ... */

	/* always call this, just in case ... */
	quit_tt();

	exit(exit_status);
}

void
AudPanel_SETLEVEL(ptr_t sp, double val)
{
	atool_Bframe_objects		*ip;
	struct atool_panel_data		*ap;
	int				ival;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp, 
					     XV_KEY_DATA, INSTANCE);
	ap = (struct atool_panel_data *) xv_get((Xv_opaque)sp, 
						XV_KEY_DATA, AUD_TOOL_KEY);

	if (! (ip && ap))	/* just in case ... */
	    return;

	ival = irint( ((double)xv_get(ip->VuMeter, PANEL_MAX_VALUE)) * val);

	xv_set(ip->VuMeter, PANEL_VALUE, ival, NULL);
}

/* Set the Audio Panel Pointer Label */
void
AudPanel_POINTERLABEL(ptr_t sp, char *str)
{
	atool_Bframe_objects	*ip;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	xv_set(ip->Time_label, PANEL_LABEL_STRING, str, NULL);
}

/* Set the Audio Panel Pointer Time */
void
AudPanel_POINTERTIME(ptr_t sp, char *time_str)
{
	atool_Bframe_objects	*ip;
	char			str[40];	/* right adusted string */

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	/* right adjust time and truncate to 10 characters */
	/* STRING_EXTRACTION atool_labels : 
	 * format string for pointer time string 
	 * truncates length to 10 chars
	 */
	(void) sprintf(str, time_fmt, time_str);
	xv_set(ip->Time_val, PANEL_LABEL_STRING, str, NULL);
}

/* Create a Audio Panel */
ptr_t
AudPanel_INIT(ptr_t owner, ptr_t ap, int *argcp, char **argv)
{
	atool_Bframe_objects		*ip = NULL;
	struct atool_panel_data		*sap;	/* struct data pointer */
	static unsigned short		Play_button_bits[] = {
#include "icon/play_wide.icon"
	};
	static unsigned short		Stop_Play_button_bits[] = {
#include "icon/stop_wide.icon"
	};
	static unsigned short		Stop_Record_button_bits[] = {
#include "icon/stop.icon"
	};
	register char 			**args;	/* scan ahead of argv */
	int				nargs;
	char bind_home[MAXPATHLEN];	/* international locale directory */
	int		height_delta;	/* change in top panel size */
	int		width_delta;
	Cms 		cms;
	Panel_item 	meter;

	sap = (struct atool_panel_data *) ap;

	/*
	 * do an initial scan of arguments to find things we need before
	 * startup. we'll make another pass later on to get the rest.
	 */
	for(args=argv, nargs=*argcp; nargs && args && *args; nargs--) {
		if (!strcmp(*args, "-v")) {
			atool_xv_version(argv[0]); /* print version & exit */
			exit(0);
		} else
                /* Check if we've been started by tooltalk */
                if (!strcmp(*args, "-tooltalk")) {
                        sap->tt_started = TRUE;
			scrunch_args(argcp, argv, args, 1);
#ifdef DEBUG_PRINT
		} else if (!strncmp(*args, "-d", 2)) {
			/* to enable debugging ... */
			if ((*args)[2]) {
				/* make sure this is -dN (N=0-9) */
				if (isdigit((*args)[2])) {
					/* set debug level */
					set_debug_level(atoi(&((*args)[2])));
					scrunch_args(argcp, argv, args, 1);
				} else {
					/* nope, skip this one */
					args++;
				}
			} else {
				/* no digit, set to level 1 */
				set_debug_level(1);
				scrunch_args(argcp, argv, args, 1);
			}
#endif
		} else
		    args++;
	}

        /* Initialize tooltalk.  Must be done before xv_init() */
	if (sap->tt_started) {
		/* reset this flag if it failed */
		if (start_tt_init(Progname, TRUE, *argcp, argv) == -1)
			sap->tt_started = FALSE;
	}

	/* for I18N init */
	ds_expand_pathname( "$OPENWINHOME/lib/locale" , bind_home);

	/*
         * Initialize XView.
         * As the default, use the current directory as a pointer to
         * the the Resource Database (.db) file. XView will search for
         * the file in the "./<current_locale>/app-defaults" directory.
         * Change the value of XV_LOCALE_DIR if the .db file resides
         * in some other location.
         */
	xv_init(XV_INIT_ARGC_PTR_ARGV, argcp, argv, 
		XV_USAGE_PROC, atool_usage_proc,
                XV_USE_LOCALE, TRUE,
#ifdef notdef
		XV_LOCALE_DIR, bind_home,
#endif
		0);

	bindtextdomain("atool_labels", bind_home);
	textdomain("atool_labels");

#ifndef PROFILED
	ce_begin(NULL);
#endif

	/* init the format string for cursor/ptr time */
	time_fmt = strdup(MGET("%10.10s"));

	/* Init global keys, if necessary */
	if (INSTANCE == 0)
		INSTANCE = xv_unique_key();
	if (AUD_TOOL_KEY == 0)
		AUD_TOOL_KEY = xv_unique_key();

	/* Initialize XView status panel */
	if ((ip = atool_Bframe_objects_initialize(NULL, (Xv_opaque)owner)) 
	   				 == NULL)
	    return (NULL);

#ifdef OW_I18N
	/*
	 * set WIN_USE_IM, FALSE an all panels that don't need text input
	 * (hack around for XView I18N bug 1092254). 
	 */
	xv_set(ip->Audio_file_controls, WIN_USE_IM, FALSE, NULL);
	xv_set(ip->Audio_tool_controls, WIN_USE_IM, FALSE, NULL);
	xv_set(ip->Left_border_controls, WIN_USE_IM, FALSE, NULL);
	xv_set(ip->Level_control_panel, WIN_USE_IM, FALSE, NULL);
#endif
	/* get menu handles */
	sap->file_menu = (ptr_t) xv_get(ip->File_button, PANEL_ITEM_MENU);
	sap->edit_menu = (ptr_t) xv_get(ip->Edit_button, PANEL_ITEM_MENU);

	/* All the layout is done relative to the top panel's width.  */
	window_fit_width(ip->Audio_tool_controls);

	/* adjust for poor height fit (window_fit done in guide ui)  */
	xv_set(ip->Audio_tool_controls, XV_HEIGHT, 
		xv_get(ip->Audio_tool_controls, XV_HEIGHT) - 10, NULL);

	/* Don't waste memory by saving canvas bitmap */
	xv_set(ip->Display_canvas, CANVAS_RETAINED, FALSE, NULL);

	/*
	 * Guide doesn't provide a way of specifying icon image size on 
	 * creation.  Work around Guide, by destroying 64 X 64 button it 
	 * created, and create a new one that's 64 X 32, using same image.
	 */
	sap->play_button_image = 
	    (ptr_t) xv_get(ip->Play_button, PANEL_LABEL_IMAGE);
	xv_destroy((Xv_opaque)sap->play_button_image);
	sap->play_button_image = (ptr_t) xv_create(XV_NULL, SERVER_IMAGE,
		SERVER_IMAGE_BITS, Play_button_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 64,
		XV_HEIGHT, 32,
		NULL);
	xv_set(ip->Play_button, PANEL_LABEL_IMAGE, 
	    (Xv_opaque) sap->play_button_image, NULL);

	/* call Fwd/RevButton_held proc when respective button is held down */
	Button_init(NULL, ip->Fwd_button, FwdButton_held, FwdButton_letgo);
	Button_init(NULL, ip->Rev_button, RevButton_held, RevButton_letgo);

	/* refit window for new icon size */
	window_fit(ip->Audio_file_controls);

	/* adjust for poor fit */
	xv_set(ip->Audio_file_controls, XV_HEIGHT, 
		xv_get(ip->Audio_file_controls, XV_HEIGHT) - 10, NULL);

	/* set canvas width */
	xv_set(ip->Display_canvas, XV_WIDTH, 
		xv_get(ip->Audio_tool_controls, XV_WIDTH) - 
		xv_get(ip->Level_control_panel, XV_WIDTH),
		NULL);
	xv_set(ip->Display_canvas, XV_HEIGHT, 
		xv_get(ip->Audio_file_controls, XV_Y) - 
		xv_get(ip->Audio_tool_controls, XV_HEIGHT),
		NULL);

	/* set canvas Y */
	xv_set(ip->Display_canvas, XV_Y, 
		xv_get(ip->Audio_tool_controls, XV_HEIGHT),
		NULL);

	/* move right panel to right edge of canvas */
	xv_set(ip->Level_control_panel, XV_X, 
		xv_get(ip->Display_canvas, XV_X) +
		xv_get(ip->Display_canvas, XV_WIDTH),
		NULL);
	sap->right_panel_x = xv_get(ip->Level_control_panel, XV_X);

	/* move right panel to bottom of top panel */
	xv_set(ip->Level_control_panel, XV_Y, 
		xv_get(ip->Audio_tool_controls, XV_HEIGHT),
		NULL);

	/* move lower panel to bottom of canvas */
	xv_set(ip->Audio_file_controls, XV_Y, 
		xv_get(ip->Display_canvas, XV_HEIGHT) +
		xv_get(ip->Display_canvas, XV_Y),
		NULL);

	/* extend the lower panel to edge of right panel */
	xv_set(ip->Audio_file_controls, XV_WIDTH, 
		xv_get(ip->Level_control_panel, XV_X) - 
		    xv_get(ip->Left_border_controls, XV_WIDTH) + 1,
		NULL);

	/* initialize layout variables */
	sap->frame_width = xv_get(ip->Audio_tool_controls, XV_WIDTH) +
			   xv_get(ip->Left_border_controls, XV_WIDTH);
						/* subtract 10 for tight fit */
	sap->frame_height = xv_get(ip->Audio_file_controls, XV_Y) + 
			    xv_get(ip->Audio_file_controls, XV_HEIGHT);
	sap->lower_panel_y = xv_get(ip->Audio_file_controls, XV_Y);
	sap->lower_panel_width = xv_get(ip->Audio_file_controls, XV_WIDTH);

	/* set frame width and height */
	xv_set(ip->Bframe, XV_WIDTH, sap->frame_width, NULL);
	xv_set(ip->Bframe, XV_HEIGHT, sap->frame_height, NULL);

	/* make panels extend automatically after resizes */
	xv_set(ip->Audio_tool_controls, XV_WIDTH, WIN_EXTEND_TO_EDGE, NULL);
	xv_set(ip->Level_control_panel,
		XV_WIDTH, WIN_EXTEND_TO_EDGE,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		NULL);
	xv_set(ip->Audio_file_controls,
		XV_HEIGHT, WIN_EXTEND_TO_EDGE,
		NULL);

	xv_set(ip->Bframe, FRAME_MIN_SIZE, 
		xv_get(ip->Bframe, XV_WIDTH),
		xv_get(ip->Bframe, XV_HEIGHT),
		NULL);
	
	/* XXX - devguide should do this ... */
	xv_set(xv_get(ip->Bframe, FRAME_ICON), ICON_TRANSPARENT, TRUE, 0);

	/* install the PANEL_METER_ITEM */
	
	cms = xv_create((Xv_screen) xv_get(ip->Level_control_panel,
					   XV_SCREEN),
			CMS,
			XV_VISUAL, 
			  (Visual*)xv_get(ip->Level_control_panel,
					  XV_VISUAL),
			CMS_CONTROL_CMS, TRUE,
			CMS_SIZE, CMS_CONTROL_COLORS + 3,
			CMS_NAMED_COLORS, "green", "red", "black", NULL,
			0);
	xv_set(ip->Level_control_panel,
	       WIN_CMS, cms,
	       NULL);

	/* save ptr to old one */
	meter = ip->VuMeter;

	ip->VuMeter = (Panel_meter) xv_create(ip->Level_control_panel, 
			PANEL_METER_ITEM, 
			XV_X, (int)xv_get(meter, XV_X),
			XV_Y, (int)xv_get(meter, XV_Y),
			PANEL_DIRECTION, PANEL_VERTICAL,
			PANEL_METER_HEIGHT, 
			  (int)xv_get(ip->Level_control_panel, XV_HEIGHT) -
			  (2 * (int) xv_get(meter, XV_Y)),
			PANEL_METER_WIDTH, (int)xv_get(meter, XV_WIDTH),
			PANEL_METER_LEDS, 10,
			PANEL_METER_LED_COLOR, CMS_CONTROL_COLORS,
			PANEL_METER_OVERLD_COLOR, CMS_CONTROL_COLORS +1,
#ifdef notdef
			PANEL_METER_DEBUG, TRUE, /* XXX - temp debugging */
#endif
			NULL);
	xv_destroy(meter);	/* don't need this anymore ... */

/*
#endif
*/

	/* interpose on the destroy func for cleanup. */
	notify_interpose_destroy_func(ip->Bframe, AudPanel_DESTROY_FUNC);

	/* initialize signal catchers */
	init_intr(ip->Bframe, ap);

	/* blank out time cursor display */
	(void) AudPanel_CURSORLABEL((ptr_t)ip->Bframe, "");
	(void) AudPanel_CURSORTIME((ptr_t)ip->Bframe, "");


	/* get handle to record button */
	sap->record_button_image = 
	    (ptr_t) xv_get(ip->Rec_button, PANEL_LABEL_IMAGE);

	/* create the stop buttons */
	sap->stop_play_button_image = (ptr_t) xv_create(XV_NULL, SERVER_IMAGE,
		SERVER_IMAGE_BITS, Stop_Play_button_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 64,
		XV_HEIGHT, 32,
		NULL);
	sap->stop_record_button_image = (ptr_t) xv_create(XV_NULL,SERVER_IMAGE,
		SERVER_IMAGE_BITS, Stop_Record_button_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 32,
		XV_HEIGHT, 32,
		NULL);

	/* set the tool state */
	sap->tstate = Unloaded;
	sap->modified = FALSE;
	sap->empty = TRUE;

	/* init V3 Drag N Drop/SelSvc */
	Audio_Sel_INIT(ap, ip->Bframe, ip->Display_canvas, ip->drop_target);

	/* Initialize sub panels */

	sap->subp.segment = SegCanvas_Init((ptr_t)ip->Bframe, 
					   (ptr_t)ip->Display_canvas,
					   cursor_proc, 
					   pointer_proc, 
					   insert_proc, 
					   rubberband_select_proc, 
					   select_proc);
	if (sap->subp.segment == NULL)
		return (NULL);

	/* interpose on the canvas paint win to get kbd events, etc., 
	 * before the segment code can get to 'em.
	 */
	notify_interpose_event_func(canvas_paint_window(ip->Display_canvas),
		(Notify_func) atool_canvas_event, NOTIFY_SAFE);


	if ((sap->subp.playctl = PlayctlPanel_Init((ptr_t)ip->Bframe, NULL)) == NULL)
		return (NULL);

	if ((sap->subp.reclevel = ReclevelPanel_Init((ptr_t)ip->Bframe, NULL)) == NULL)
		return (NULL);

	if ((sap->subp.file = FilePanel_Init((ptr_t)ip->Bframe, load_proc, save_proc, 
	    import_proc, atool_isaudiofile)) == NULL)
		return (NULL);

	if ((sap->subp.config = ConfigPanel_Init((ptr_t)ip->Bframe, 
		set_autoplay_load_proc,
		set_autoplay_sel_proc,
		set_confirm_proc,
		set_silence_proc,
		set_threshold_proc,
		set_tempdir_proc,
		config_apply_proc)) == NULL)
		return (NULL);

	/* clear pointer label and time */
	AudPanel_POINTERLABEL((ptr_t)ip->Bframe, "");
	AudPanel_POINTERTIME((ptr_t)ip->Bframe, "");

	/* Save the address of local storage */
	xv_set(ip->Bframe, XV_KEY_DATA, AUD_TOOL_KEY, sap, NULL);

	/* associate INSTANCE & AUD_TOOL_KEY with canvas paint window
	 * so we can get to it in the event handler.
	 */
	xv_set(canvas_paint_window(ip->Display_canvas),
	       XV_KEY_DATA, AUD_TOOL_KEY, sap, 
	       XV_KEY_DATA, INSTANCE, ip,
	       NULL);

	/* destroy (hide) it for now, will bring it up when needed */
	AudPanel_DESTROY_DONE_BUTTON((ptr_t)ip->Bframe);

        /* Complete tool talk initialization */
        if (sap->tt_started)
	    complete_tt_init(ip->Bframe);

	return ((ptr_t) ip->Bframe);
}


/* Set the Audio Panel Cursor Label */
void
AudPanel_CURSORLABEL(ptr_t sp, char *str)
{
	atool_Bframe_objects	*ip;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	xv_set(ip->Cursor_label, PANEL_LABEL_STRING, str, NULL);
}

/* Set the Audio Panel Cursor Time */
void
AudPanel_CURSORTIME(ptr_t sp, char *time_str)
{
	atool_Bframe_objects	*ip;
	char			str[40];	/* right adusted string */

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	/* right adjust time and truncate to 10 characters */
	/* STRING_EXTRACTION atool_labels : 
	 * format string for cursor time string 
	 * truncates length to 10 chars
	 */
	(void) sprintf(str, time_fmt, time_str);
	xv_set(ip->Cursor_val, PANEL_LABEL_STRING, str, NULL);
}

/* Set the Audio Panel Label */
void
AudPanel_SETLABEL(ptr_t sp, char *str)
{
	xv_set((Xv_opaque)sp, FRAME_LABEL, str, 0);
}

/* Set the Audio Panel Label */
void
AudPanel_SETICONLABEL(ptr_t sp, char *str)
{
	Icon icon;

	if (!(icon = (Icon) xv_get((Xv_opaque)sp, FRAME_ICON)))
	    return;		/* shouldn't happen ... */
	
	xv_set(icon, XV_LABEL, str, 0);
	xv_set((Xv_opaque)sp, FRAME_ICON, icon, NULL);
}

/* Set the Audio panel's left footer */
void
AudPanel_ERRORBELL(ptr_t sp)
{
	xv_set((Xv_opaque)sp, WIN_ALARM, 0);
}

/* Set the Audio panel's left footer */
void
AudPanel_SETLEFTFOOTER(ptr_t sp, char *str)
{
	xv_set((Xv_opaque)sp, FRAME_LEFT_FOOTER, str, 0);
}

/* Set the Audio panel's right footer */
void
AudPanel_SETRIGHTFOOTER(ptr_t sp, char *str)
{
	xv_set((Xv_opaque)sp, FRAME_RIGHT_FOOTER, str, 0);
}

/* is audiotool iconic? */
int
AudPanel_ISICON(ptr_t sp)
{
	return ((int)xv_get((Xv_opaque)sp, FRAME_CLOSED));
}

/* set record button image */
void
AudPanel_SETRECORDBUTTON(ptr_t sp, Xv_opaque button_image, char *label)
{
	atool_Bframe_objects	*ip;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	/* set button image */
	xv_set(ip->Rec_button, PANEL_LABEL_IMAGE, 
	    (Xv_opaque) button_image, NULL);
	/* and label */
	xv_set(ip->RecLabel, PANEL_LABEL_STRING, label, NULL);
}

/* (de)activate search buttons */
void
AudPanel_ACTIVATESEARCH(ptr_t sp, int activate)
{
	atool_Bframe_objects	*ip;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	xv_set(ip->Fwd_button, PANEL_INACTIVE, !activate, NULL);
	xv_set(ip->Rev_button, PANEL_INACTIVE, !activate, NULL);
}

/* set play button image */
void
AudPanel_SETPLAYBUTTON(ptr_t sp, Xv_opaque button_image, char *label)
{
	atool_Bframe_objects	*ip;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	/* set button image */
	xv_set(ip->Play_button, PANEL_LABEL_IMAGE, 
	    (Xv_opaque) button_image, NULL);
	/* and label */
	xv_set(ip->PlayLabel, PANEL_LABEL_STRING, label, NULL);
}

/* create include button for doing INSERT back to calling app */

void
AudPanel_CREATE_DONE_BUTTON(ptr_t sp, char *file_type)
{
	atool_Bframe_objects		*ip;
	struct atool_panel_data		*ap;
	Server_image			img;

	ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp,
					     XV_KEY_DATA, INSTANCE);
	ap = (struct atool_panel_data *) xv_get((Xv_opaque)sp, 
						XV_KEY_DATA, AUD_TOOL_KEY);

	/* create the done button */
	if (!ip->done_button) {
		ip->done_button = atool_Bframe_done_button_create(ip,
						ip->Audio_file_controls);
		ip->done_label = atool_Bframe_done_label_create(ip,
						ip->Audio_file_controls);
	}
	if (img = get_ce_icon(file_type)) {
		xv_set(ip->done_button, PANEL_LABEL_IMAGE, img, NULL);
	}
	xv_set(ip->done_button, XV_SHOW, TRUE, PANEL_BUSY, FALSE, NULL);
	xv_set(ip->done_label, XV_SHOW, TRUE, NULL);

}

void
AudPanel_DESTROY_DONE_BUTTON(ptr_t sp)
{
	atool_Bframe_objects		*ip;
	struct atool_panel_data		*ap;

	if (!(ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp, 
						   XV_KEY_DATA, INSTANCE)))
	    return;
	ap = (struct atool_panel_data *) xv_get((Xv_opaque)sp, 
						XV_KEY_DATA, AUD_TOOL_KEY);

	if (ip->done_button) {
		
		/* make sure button's in normal state */
		xv_set(ip->done_button, 
		       PANEL_BUSY, TRUE, 
		       XV_SHOW, FALSE, 
		       NULL);

		xv_set(ip->done_label, XV_SHOW, FALSE, NULL);

#ifdef notdef
		/* XXX - having problems with this! */
		xv_destroy_safe(ip->done_button);
		ip->done_button = NULL;
		xv_destroy(ip->done_label);
#endif
	}
}

/* set the done button back to normal */
void
AudPanel_RESET_DONE_BUTTON(ptr_t sp)
{
	atool_Bframe_objects		*ip;
	struct atool_panel_data		*ap;

	if (!(ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp, 
						   XV_KEY_DATA, INSTANCE)))
	    return;
	ap = (struct atool_panel_data *) xv_get((Xv_opaque)sp, 
						XV_KEY_DATA, AUD_TOOL_KEY);

	if (ip->done_button) {
		xv_set(ip->done_button, 
		       PANEL_BUSY, FALSE,
		       PANEL_INACTIVE, FALSE,
		       NULL);
	}
}

/* set the done button back to inactive */
void
AudPanel_INACTIVE_DONE_BUTTON(ptr_t sp)
{
	atool_Bframe_objects		*ip;
	struct atool_panel_data		*ap;

	if (!(ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp, 
						   XV_KEY_DATA, INSTANCE)))
	    return;
	ap = (struct atool_panel_data *) xv_get((Xv_opaque)sp,
						XV_KEY_DATA, AUD_TOOL_KEY);

	if (ip->done_button) {
		xv_set(ip->done_button, 
		       PANEL_BUSY, FALSE,
		       PANEL_INACTIVE, TRUE,
		       NULL);
	}
}

/*
 * Post an alert box with the question in str.
 * Return: True if the person responded with a yes.
 */
AudPanel_NOTICE(ptr_t sp, char *str)
{
	atool_Bframe_objects	*ip;
	int			result;	/* response to alert question */
	Rect			rect;

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	/* make notice pop out of middle of tool */
	frame_get_rect(ip->Bframe, &rect);

	/* generate the alert */
	result = notice_prompt(ip->Bframe, (Event *) 0,
            NOTICE_FOCUS_XY, rect.r_width/2, rect.r_height/2,
	    NOTICE_MESSAGE_STRINGS, str, 0,
	    NOTICE_BUTTON_YES, MGET("Yes"),
	    NOTICE_BUTTON_NO, MGET("No"),
	    NOTICE_NO_BEEPING, TRUE,
	    0);

	/* return result */
	return (result == NOTICE_YES);
}


/*
 * Post an alert box with a msg and a "continue" button.
 * Return: ignored.
 */
AudPanel_ALERT(ptr_t sp, char *str)
{
	atool_Bframe_objects	*ip;
	int			result;	/* response to alert question */

	/* get instance pointer to all the Xview objects */
	ip = (atool_Bframe_objects *) 
	    xv_get((Xv_opaque) sp, XV_KEY_DATA, INSTANCE);

	/* generate the alert */
	result = notice_prompt(ip->Bframe, (Event *) 0,
	    NOTICE_MESSAGE_STRINGS, str, 0,
	    NOTICE_BUTTON_YES, MGET("Continue"),
	    NOTICE_NO_BEEPING, TRUE,
	    0);

	/* return result */
	return (result == NOTICE_YES);
}


/* Pop up the Audio Panel */
void
AudPanel_SHOW(ptr_t sp)
{
	atool_Bframe_objects		*ip;
	struct atool_panel_data		*ap;

	ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);
	ap = (struct atool_panel_data *) xv_get((Xv_opaque)sp, XV_KEY_DATA, AUD_TOOL_KEY);

	xv_set((Xv_opaque)sp, 
	       XV_SHOW, TRUE, 
	       FRAME_CLOSED, FALSE,
	       0);
}

/* Dismiss the Audio Panel */
void
AudPanel_UNSHOW(ptr_t sp)
{
	xv_set((Xv_opaque)sp, XV_SHOW, FALSE, 0);
}

/* Busy the Audio Panel */
void
AudPanel_BUSY(ptr_t sp)
{
	xv_set((Xv_opaque)sp, FRAME_BUSY, TRUE, 0);
}

/* Un-Busy the Audio Panel */
void
AudPanel_UNBUSY(ptr_t sp)
{
	xv_set((Xv_opaque)sp, FRAME_BUSY, FALSE, 0);
}

/* Get audio panel data from an Xveiw object handle in Audiotool */
struct atool_panel_data  *
AudPanel_KEYDATA(ptr_t obj)
{
	atool_Bframe_objects	*ip; 	/* instance data */
	struct atool_panel_data	*ap;	/* audio tool panel data  */

	ip = (atool_Bframe_objects *) xv_get((Xv_opaque)obj,
					     XV_KEY_DATA, INSTANCE);
	ap = (struct atool_panel_data *) 
		xv_get(ip->Bframe, XV_KEY_DATA, AUD_TOOL_KEY);

	return(ap);
}

void
AudPanel_SETFILEMENU(ptr_t sp, int can_save, int can_saveas, int can_load)
{
	atool_Bframe_objects	*ip; 	/* instance data */
	struct atool_panel_data	*ap;	/* audio tool panel data  */
	Menu_item		mi;

	ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp,
					     XV_KEY_DATA, INSTANCE);
	ap = (struct atool_panel_data *) 
		xv_get(ip->Bframe, XV_KEY_DATA, AUD_TOOL_KEY);

	if (ap->file_menu) {
		/* first set save item */
		mi = (Menu_item) xv_find((Menu)ap->file_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					   MGET("Save"),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, can_save ? FALSE : TRUE, 0);
		}

		mi = (Menu_item) xv_find((Menu)ap->file_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					   MGET("Save As..."),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, can_saveas ? FALSE : TRUE, 0);
		}

		mi = (Menu_item) xv_find((Menu)ap->file_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					   MGET("Load..."),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, can_load ? FALSE : TRUE, 0);
		}
	}
}

void
AudPanel_SETEDITMENU(ptr_t sp, 
	int hassel,
	int can_paste, 
	int can_undo, 
	int can_redo)
{
	atool_Bframe_objects	*ip; 	/* instance data */
	struct atool_panel_data	*ap;	/* audio tool panel data  */
	Menu_item		mi;

	ip = (atool_Bframe_objects *) xv_get((Xv_opaque)sp,
					     XV_KEY_DATA, INSTANCE);
	ap = (struct atool_panel_data *) 
		xv_get(ip->Bframe, XV_KEY_DATA, AUD_TOOL_KEY);

	if (ap->edit_menu) {
		/* first set save item */
		mi = (Menu_item) xv_find((Menu)ap->edit_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					     MGET("Cut"),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, hassel ? FALSE : TRUE, 0);
		}

		mi = (Menu_item) xv_find((Menu)ap->edit_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					     MGET("Copy"),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, hassel ? FALSE : TRUE, 0);
		}

#ifdef notdef
		mi = (Menu_item) xv_find((Menu)ap->edit_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					     MGET("Delete"),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, hassel ? FALSE : TRUE, 0);
		}
#endif

		mi = (Menu_item) xv_find((Menu)ap->edit_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					     MGET("Undo"),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, can_undo ? FALSE : TRUE, 0);
		}
		mi = (Menu_item) xv_find((Menu)ap->edit_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					     MGET("Redo"),
					 NULL);
		if (mi) {
			xv_set(mi, MENU_INACTIVE, can_redo ? FALSE : TRUE, 0);
		}
		mi = (Menu_item) xv_find((Menu)ap->edit_menu, MENUITEM,
					 XV_AUTO_CREATE, FALSE,
					 MENU_STRING,
					     MGET("Paste"),
					 NULL);
		if (mi) {
			/*
			 * XXX - can always paste since there's no way of
			 * knowing if not clipboard exists (is there?)...
			 */
			xv_set(mi, MENU_INACTIVE, 
			       FALSE, /* can_paste ? FALSE : TRUE, */
			       0);
		}
	}
}

/*
 * Menu handler for `File_menu (Save as...)'.
 */
Menu_item
file_saveas_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);
	
	if (op == MENU_NOTIFY) {
		/*
		 * first set the filepanel encoding setting to whatever was set
		 * at loadtime.
		 */
		FilePanel_Setencoding(ap->subp.file,
			ap->Save_compressed ? AUDIO_ENCODING_G721 :
			    AUDIO_ENCODING_ULAW);
		FilePanel_Show(ap->subp.file, LS_Save);
	}
	return item;
}

/*
 * Menu handler for `File_menu (Save)'.
 */
Menu_item
file_save_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Savefile(ap, ap->cpath);

	return item;
}

/*
 * Menu handler for `File_menu (Load...)'.
 */
Menu_item
file_load_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		FilePanel_Show(ap->subp.file, LS_Load);

	return item;
}

/*
 * Menu handler for `File_menu (Insert...)'.
 */
Menu_item
file_insert_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	
	if (op == MENU_NOTIFY)
		FilePanel_Show(ap->subp.file, LS_Insert);

	return item;
}

/*
 * Menu handler for `Edit_menu (Clear)'.
 */
Menu_item
edit_clear_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	int savemod;
	int result;

	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY) {
		if (ap->Confirm_clear) {
			result = notice_prompt((Xv_opaque)ap->panel,
					       (Event *) 0,
					       NOTICE_MESSAGE_STRINGS,
					       MGET("This operation is NOT undoable."),
					       MGET("Do you wish to proceed?"),
					       NULL,
					       NOTICE_BUTTON_YES, MGET("No"),
					       NOTICE_BUTTON_NO, MGET("Yes"),
					       0);
			if (result == NOTICE_YES) {
				/* cancelled, return. */
				return item;
			}
		}
		unmodify(ap); /* to avoid another notice ... */
		AudPanel_Unloadfile(ap, FALSE); /* don't break link */
	}
	return item;
}

/*
 * Menu handler for `Edit_menu (Select All)'.
 */
Menu_item
edit_select_all_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Selectall(ap);

	return item;
}

/*
 * Menu handler for `Edit_menu (Undo)'.
 */
Menu_item
edit_undo_item_handler(Menu_item item, Menu_generate op)
{
	/* don't do anything - will be handled by submenu item... */

	return item;
}

/*
 * Menu handler for `Edit_menu (Undo)'.
 */
Menu_item
edit_undo_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	switch (op) {
	case MENU_DISPLAY:

	  	/* need to see if undo is possible */
	  	if (AudPanel_Canundo(ap))
		    xv_set(item, MENU_INACTIVE, FALSE, NULL);
		else
		    xv_set(item, MENU_INACTIVE, TRUE, NULL);
		break;

		break;

	case MENU_NOTIFY:
		AudPanel_Undo(ap);
		break;

	case MENU_DISPLAY_DONE:
	case MENU_NOTIFY_DONE:
		break;
	}
	return item;
}

/*
 * Menu handler for `Edit_menu (Redo)'.
 */
Menu_item
edit_redo_item_handler(Menu_item item, Menu_generate op)
{
	/* will be handled by submenu item ... */
	/* AudPanel_Redo(ap); */

	return item;
}

/*
 * Menu handler for `Edit_menu (Redo)'.
 */
Menu_item
edit_redo_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	switch (op) {
	case MENU_DISPLAY:
	  	/* see if redo is possible */
	  	if (AudPanel_Canredo(ap))
		    xv_set(item, MENU_INACTIVE, FALSE, NULL);
		else
		    xv_set(item, MENU_INACTIVE, TRUE, NULL);
		break;

	case MENU_NOTIFY:
		AudPanel_Redo(ap);
		break;

	case MENU_DISPLAY_DONE:
	case MENU_NOTIFY_DONE:
		break;
	}
	return item;
}

/*
 * Menu handler for `Edit_Undo_Menu (Undo All)'.
 */
Menu_item
edit_undo_all_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Undoall(ap);

	return item;
}

/*
 * Menu handler for `Edit_Redo_Menu (Redo All)'.
 */
Menu_item
edit_redo_all_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Redoall(ap);

	return item;
}

/*
 * Menu handler for `Edit_menu (Copy)'.
 */
Menu_item
edit_copy_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Copy(ap);

	return item;
}

/*
 * Menu handler for `Edit_menu (Paste)'.
 */
Menu_item
edit_paste_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Paste(ap);

	return item;
}


/*
 * Menu handler for `Edit_menu (Again)'.
 */
Menu_item
edit_again_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Again(ap);

	return item;
}

/*
 * Menu handler for `Edit_menu (Cut)'.
 */
Menu_item
edit_cut_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Cut(ap);

	return item;
}

/*
 * Menu handler for `Edit_Delete_menu (Delete Selection)'.
 */
Menu_item
edit_delete_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Delete(ap);

	return item;
}

/*
 * Menu handler for `Edit_Delete_menu (Cut Unselected)'.
 */
Menu_item
edit_delete_unselect_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Deleteunselected(ap);

	return item;
}

/*
 * Menu handler for `Edit_Delete_menu (Cut All Silence)'.
 */
Menu_item
edit_delete_all_silence_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Deleteallsilence(ap);

	return item;
}

/*
 * Menu handler for `Edit_Delete_menu (Cut Silent Ends)'.
 */
Menu_item
edit_delete_silent_ends_event(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Deletesilentends(ap);

	return item;
}

/*
 * Menu handler for `Edit_menu (Properties...)'.
 */
Menu_item
edit_menu_props_select(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		ConfigPanel_Show(ap->subp.config);

	return (item);
}

/*
 * Menu handler for `Volume_menu (Play...)'.
 */
Menu_item
volume_play_select(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		PlayctlPanel_Show(ap->subp.playctl);

	return (item);
}

/*
 * Menu handler for `Volume_menu (Record...)'.
 */
Menu_item
volume_record_select(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		ReclevelPanel_Show(ap->subp.reclevel);

	return (item);
}

/*
 * Event callback function for `Bframe'.
 */
Notify_value
bframe_event(Xv_window win,
	Event *event,
	Notify_arg arg,
	Notify_event_type type)
{
	struct atool_panel_data	*ap;
	atool_Bframe_objects	*ip = (atool_Bframe_objects *) xv_get(win, XV_KEY_DATA, INSTANCE);
	int			hdelta;		/* height delta */
	int			wdelta;		/* width delta */
	static int		first_time = 1;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)win);
	
	switch(event_action(event)) {
	case WIN_RESIZE:
#ifdef notdef
		/* 
		 * XXX - this was a "performance" hack suggested by the 
		 * deskset folks that has the side effect of causing resize
		 * problems with the level meters (may be due to new xview
		 * bug?)....
		 */
		/* ignore if it's a a synthetic resize event */
		if (event_xevent(event)->xconfigure.send_event)
			break;
#endif

		/* calculate the change in size */
		wdelta = xv_get(ip->Bframe, XV_WIDTH) - ap->frame_width;
		hdelta = xv_get(ip->Bframe, XV_HEIGHT) - ap->frame_height;

		/* save new frame size */
		ap->frame_width = xv_get(ip->Bframe, XV_WIDTH);
		ap->frame_height = xv_get(ip->Bframe, XV_HEIGHT);

#ifdef notdef
		/* this is a hack to get startup size & set FRAME_MIN_SIZE
		 * to that value.
		 */
		if (first_time) {
			xv_set(ip->Bframe, FRAME_MIN_SIZE, 
			       ap->frame_width,
			       ap->frame_height,
			       NULL);
			first_time = 0;
		}
#endif
		/* move right panel out, move bottom panel down and extend it */
		xv_set(ip->Level_control_panel, XV_X, 
			ap->right_panel_x + wdelta, NULL);
		xv_set(ip->VuMeter,
			PANEL_METER_HEIGHT, 
			  (int)xv_get(ip->Level_control_panel, XV_HEIGHT) -
			  (2 * (int) xv_get(ip->VuMeter, XV_Y)),
			NULL);

		xv_set(ip->Audio_file_controls, XV_Y, 
			ap->lower_panel_y + hdelta, NULL);
		xv_set(ip->Audio_file_controls, XV_WIDTH, 
			ap->lower_panel_width + wdelta, NULL);

		SegCanvas_Resize(ap->subp.segment, hdelta, wdelta);

		/* move time indicators and the drop target */
		xv_set(ip->Times, XV_X, 
			xv_get(ip->Times, XV_X) + wdelta, NULL);
		xv_set(ip->drop_target, XV_X, 
			xv_get(ip->drop_target, XV_X) + wdelta, NULL);

		/* reset the region of the dropsite item for the drop target */
		reset_drop_target(ip->Bframe); /* frame has key data ... */

		/* save new positions and dimension */
		ap->lower_panel_width = 
			(int)xv_get(ip->Audio_file_controls, XV_WIDTH);
		ap->lower_panel_y = 
			(int)xv_get(ip->Audio_file_controls, XV_Y);
		ap->right_panel_x = 
			(int)xv_get(ip->Level_control_panel, XV_X);
	break;
        case ACTION_STOP:
#ifdef notdef
		if (event_is_down(event)) /* do this one IMMEDIATELY */
#endif
			AudPanel_Stop(ap); /* XXX - stop DnD if in progress */

		break;

	}
	return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Event callback function for `Display_canvas'.
 */
Notify_value
display_canvas_event(Xv_window win,
	Event *event,
	Notify_arg arg,
	Notify_event_type type)
{
	return notify_next_event_func(win, (Notify_event) event, arg, type);
}

/*
 * Repaint callback function for `Display_canvas'.
 */
void
repaint_display(Canvas canvas,
	Xv_window paint_window,
	Display *display,
	Window xid,
	Xv_xrectlist *rects)
{
	/* Redraw canvas */
	fputs(MGET("atool: repaint_display\n"), stderr);
}

/*
 * Event callback function for `Rev_button'.
 */
void
rev_button_event(Panel_item item, Event *event)
{
	atool_Bframe_objects	*ip = (atool_Bframe_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	
	panel_default_handle_event(item, event);
}

/*
 * Notify callback function for `Rev_button'.
 */
void
rev_button_notify(Panel_item item, Event *event)
{
	struct atool_panel_data	*ap;
	struct Button_state	*bp;

	/* get button and audio panel data */
	bp = Button_data(item);
	ap = AudPanel_KEYDATA((ptr_t)item);

	/* button was held down, action done in *_held proc */
	if (Button_helddown(bp))
		return;

	/* move play pointer backwards to next marker */
	AudPanel_Findmarker(ap, FALSE);
}

/*
 * Notify callback function for `Rec_button'.
 */
void
Rec_button_notify(Panel_item item, Event *event)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	/* start recording or stop if already recording */
	AudPanel_Record(ap);

}


/*
 * Notify callback function for `Play_button'.
 */
void
play_button_notify(Panel_item item, Event *event)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (ap->tstate == Playing) {
		/* stop play, switch buttons back */
		AudPanel_Stop(ap);
	} else {
		/* start play, switch play button to stop button */
		AudPanel_Play(ap);
	}

}

/*
 * Event callback function for `Fwd_button'.
 */
void
fwd_button_event(Panel_item item, Event *event)
{
	atool_Bframe_objects	*ip = (atool_Bframe_objects *) xv_get(item, XV_KEY_DATA, INSTANCE);
	
	panel_default_handle_event(item, event);
}

/*
 * Notify callback function for `Fwd_button'.
 */
void
fwd_button_notify(Panel_item item, Event *event)
{
	struct atool_panel_data	*ap;
	struct Button_state	*bp;
	
	/* get button and audio panel data */
	bp = Button_data(item);
	ap = AudPanel_KEYDATA((ptr_t)item);

	/* button was held down, action done in *_held proc */
	if (Button_helddown(bp))
		return;

	/* move play pointer forward to next marker */
	AudPanel_Findmarker(ap, TRUE);
}


/*
 * Notify callback function for `done_button'.
 */
void
done_button_notify(Panel_item item, Event *event)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	AudPanel_Stop(ap);

	/* first check if there's data to send back. if not, just
	 * break link and unload.
	 */
	if (!ap->modified) {
		AudPanel_Finishsaveback(ap, TRUE);
	} else {
		/* this does the INSERT_SELECTION for DnD/SelSvc/ToolTalk */
		Audio_SAVEBACK((Xv_opaque)ap->panel, TRUE);
		/* make sure button stay busy 'till xfer is complete */
		xv_set(item, PANEL_BUSY, TRUE, NULL);
	}
}

/*
 * Menu handler for `Edit_menu (---------)'.
 */
Menu_item
menu_null_event(Menu_item item, Menu_generate op)
{
	/* for blank menu items */
	return item;
}


/*
 * Menu handler for `Canvas_menu (Reset)'.
 *
 * stop play, reset ptr to beginning, clear selection.
 */
Menu_item
reset_menu_notify(Menu_item item, Menu_generate op)
{
	struct atool_panel_data	*ap;
	
	/* get audio panel data struct */
	ap = AudPanel_KEYDATA((ptr_t)item);

	if (op == MENU_NOTIFY)
		AudPanel_Reset(ap);

        return item;
}

/* snagged from xview code.... */
scrunch_args(int *argcp, char **argv, char **remove, int n)
{	    
#ifdef notdef
	/* XXX slow version. not sure if this is the *right* way ... */

	int i, j;

	for (i=0;  i < *argcp; i++, argv++) {
		if (*argv == *remove) {
			DBGOUT((3,"-- found %s @ %d\n", *remove, i));
			break;
		}
	}
	if (i == *argcp) {
		DBGOUT((3, "at end, returning\n"));
		return;
	}
	for(j=0; (j<n) && ((j + i) < *argcp) ; j++, remove++) {
		DBGOUT((3, "-- skipping %s\n", *remove));
	}

	for(; i < *argcp; remove++, argv++, i++) {
		*argv = *remove;
		DBGOUT((3, "-- moving %s to %d\n", *remove, i));
	}
	*argcp = *argcp - n;
#endif

	/* snagged from XView */
	*argcp = *argcp - n;
	memmove((char *) (remove), (char *) (remove + n),
	      sizeof(*remove) * (*argcp - (remove - argv) + 1));
}

atool_xv_version(char *progname)
{
	/* extern char *xv_version; */
	
	/* STRING_EXTRACTION atool_labels : 
	 * format string for program version message
	 */
	printf(MGET("%s: version %s.%s (%s)\n"),
	       progname, ATOOL_VERSION, PATCHLEVEL, XV_VERSION_STRING);
}

/*
 * Events destined for segment canavs. we get the first crack.
 */
Notify_value
atool_canvas_event(Xv_window win,
	Event *event,
	Notify_arg arg,
	Notify_event_type type)
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */
	atool_Bframe_objects		*ip; 

	ip = (atool_Bframe_objects *) xv_get(win, XV_KEY_DATA, INSTANCE);
	ap = AudPanel_KEYDATA((ptr_t)win);

	switch (event_action(event)) {
	case ACTION_DRAG_PREVIEW:
		Audio_DRAG_PREVIEW(ip->Display_canvas);
	    break;

        case ACTION_DRAG_COPY:
        case ACTION_DRAG_MOVE:
		Audio_GETDROP(ip->Display_canvas, event);
	    break;
	case ACTION_MENU:
		if (event_is_down(event)) {
			Menu menu = (Menu) xv_get(win, WIN_MENU);

			if (menu) {
				menu_show(menu, win, event, 0);
			}
		}
	break;
	case ACTION_AGAIN:
		if (event_is_up(event)) {
			AudPanel_Again(ap);
		}
	break;
	case ACTION_STOP:
#ifdef notdef
		if (event_is_down(event)) /* do this one IMMEDIATELY */
#endif
			AudPanel_Stop(ap);
	break;
	case ACTION_UNDO:
		if (event_is_up(event)) {
			AudPanel_Undo(ap);
		}
	break;
	case ACTION_PASTE:
		if (event_is_up(event)) {
			AudPanel_Paste(ap);
		}
	break;
	case ACTION_COPY:
		if (event_is_up(event)) {
			AudPanel_Copy(ap);
		}
	break;
	case ACTION_CUT:
		if (event_is_up(event)) {
			AudPanel_Cut(ap);
		}
	break;
	case ACTION_PROPS:
		if (event_is_up(event)) {
			ConfigPanel_Show(ap->subp.config);
		}
	break;
	case LOC_WINENTER:
		if (ap->tstate != Unloaded && !ap->empty) {
			(void) AudPanel_CURSORLABEL(ap->panel, 
				    MGET("Cursor:")
				    );
		}
	break;
	case LOC_WINEXIT:
		/* blank out time cursor display */
		(void) AudPanel_CURSORLABEL(ap->panel, "");
		(void) AudPanel_CURSORTIME(ap->panel, "");
	break;
	default:
		break;		/* pass it up ... */
	}

	return notify_next_event_func(win, (Notify_event) event,
				      arg, type);

}

/*
 * Callback for the forward button letgo
 */
void
FwdButton_letgo(
	void*		bp)
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA((ptr_t)Button_xvid(bp));

	if (ap->laststate == Stopped)
		AudPanel_Stop(ap);

	/* change speed */
	AudPanel_Playspeed(ap, NORMAL_SPEED);
}

/*
 * Callback for the forward button being held down
 */
void
FwdButton_held(
	void*		bp)
{
	struct itimerval		timer;
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA((ptr_t)Button_xvid(bp));

	/* change speed */
	AudPanel_Playspeed(ap, FASTFWD_SPEED);


	/* switch to play mode */
	if ((ap->laststate = ap->tstate) == Stopped)
		AudPanel_Play(ap);
}


/*
 * Callback for the reverse button being let go
 */
void
RevButton_letgo(
	void*		bp)
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA((ptr_t)Button_xvid(bp));

	if (ap->laststate == Stopped)
		AudPanel_Stop(ap);

	/* change speed */
	AudPanel_Playspeed(ap, NORMAL_SPEED);
}

/*
 * Callback for the reverse button being held down
 */
void
RevButton_held(
	void*		bp)
{
	struct itimerval		timer;
	struct atool_panel_data		*ap;	/* audio tool panel data  */
	double				end;	/* end of play range */

	ap = AudPanel_KEYDATA((ptr_t)Button_xvid(bp));

	/* change speed */
	AudPanel_Playspeed(ap, FASTREV_SPEED);

	/* change tool to play mode */
	if ((ap->laststate = ap->tstate) == Stopped) {
		/* get end of play range */
		end = (SegCanvas_Selection(ap->subp.segment)) ?
		    ap->end : list_getlength(ap->lp);

		/*
		 * if we're at the end subtract a little so AudPanel_Play,
		 * won't reset pointer to start of play range.
		 */
		if (SECS_EQUAL(ap->insert, end)) {
			ap->insert = ap->insert - .1;
		} else if (ap->insert == 0.0) {
			/* there's no where to reverse to */
			return;
		}

		AudPanel_Play(ap);
	}
}

/* usage proc. */

void
atool_usage_proc()
{
	printf(MGET("Usage:   %s [-p] [XView options] [file ...]\n"),
	       Progname);
	printf(MGET("         If more than one file is specified on the\n"));
	printf(MGET("         command line, all files will be catenated\n"));
	printf(MGET("         together and treated as a single new\n"));
	printf(MGET("         (Untitled) audio file\n"));
	printf(MGET("\n"));
	printf(MGET("Options:\n"));
	printf(MGET("         -p\t Play files loaded on command line\n"));

	/* XXX - since this is called from xview, got to use global */
	xv_usage(Progname);
	exit(0);
}
