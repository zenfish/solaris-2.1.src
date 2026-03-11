#ifndef	lint
static char sccsid[] = "@(#)x_sunbuttons.c 1.7 92/04/17 Copyright 1991 Sun Micro";
#endif	lint

/*
 * "@(#)x_sunbuttons.c 1.1 8/13/91 Copyright Sun Microsystems"
 *
 * Sunbutton
 *
 * Date : 8/13/91
 * Sunbutton test is for the button box which is connected to the
 *	cpu board through the serial port.  This test verifies
 *	whether the box is functioning or not.  This test is for Xview only. 
 *
 */

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#ifdef SVR4
#include "/usr/ucbinclude/sys/ioctl.h"
#else
#define CTRL(c) ((c)&037)	/* ANSI C complains about non-ansi format */
#include <sys/ioctl.h>
#endif SVR4
#include <fcntl.h>
#include <sys/filio.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/xv_error.h>
#include <xview/svrimage.h>
#ifdef SVR4
#include <sgtty.h>
#include <sys/bdio.h>
#else
#include <sundev/dbio.h>
#endif SVR4
#include <math.h>
#include <errno.h>
#include <sys/stropts.h>

#ifdef SVR4
#include <sys/rusage.h>
#endif SVR4
#include "../../include/sdrtns.h"		/* sundiag standard include */
#include "../../../lib/include/libonline.h"   /* online library include */

extern int errno;

unsigned short button_bits[] =
{
#include "button_icon.h"
};

unsigned short button_mask_bits[] =
{
#include "button_mask_icon.h"
};
Icon    button_icon;
Server_image icon_image, mask_image;

#include "buttons.h"

#ifdef SVR4
#define DEVICE "/dev/dialbox"	/* driver name for 4.X sunbutton is dialbox */
#else
#define DEVICE "/dev/bd"	/* driver name for SVR4 sunbutton is bd */
#endif SVR4

#define BUTTON_DEVID		0x7A
#define NBUTTON			32
#define BLACK			0
#define WHITE			255

/* Routines */
Notify_value read_bb(Notify_client cli, int fd);
int button_error_proc(Xv_object obj,
	    Attr_attribute avlist[ATTR_STANDARD_SIZE]);
void button_on(int but_num);
void button_off(int but_num);
void init_buttons();
void draw_buttons();
void button_event_proc(Xv_Window window, Event *event, caddr_t arg);

extern int diag_notify();
static void generic_alert(char *msg1, char *msg2);

/*Global variables */

Xv_Window	frame = (Xv_Window) 0;
Xv_Window	panel;
Xv_Window	canvas;

Pixwin		*button_pixwin;
int		win_fd;
int		bb_fd;
int     	SpecialFlag;
int     	origsigs;
int		dummy();
struct sgttyb   ttybuf;
struct strioctl strioctl_dbiobutlite;
struct strioctl strioctl_vuid_format;
unsigned int 	vuid_format;
unsigned int 	led_mask;

Display *dpy;

int		dummy(){}

Notify_value
read_bb(Notify_client cli, int fd)
{
	int byt_cnt, bytes_read;
	char buf[16];

	if(ioctl(fd, FIONREAD, &byt_cnt) == -1)
	{
		perror("ioctl FIONREAD");
		return;
	}
	if(byt_cnt == 0)
	{
		return;
	}

	if((bytes_read = read(fd, buf, sizeof(buf))) == 16)
	{
		button_event_proc(0, (Event *)buf, 0);
	}
}

button_error_proc(
	Xv_object obj, 
	Attr_attribute avlist[ATTR_STANDARD_SIZE])
{
	Attr_avlist attrs;
	Error_layer layer;
	Error_severity sev;
	int n = 0;
	char buf[7][64];
	char *bufp[7];

	for(n = 0; n < 7; n++) bufp[n] = &buf[n][0];

	n = 0;

	for(attrs = avlist; *attrs && n < 5; attrs = attr_next(attrs)) 
	{
		switch((int) attrs[0]) 
		{
		case ERROR_BAD_ATTR:
			sprintf(buf[n++], "bad attribute: %s", 
				attr_name(attrs[1]));
			break;

		case ERROR_BAD_VALUE:
			sprintf(buf[n++], 
				"bad value: 0x%x for attribute: %s",
				attrs[1], attr_name(attrs[2]));
			break;

		case ERROR_STRING:
			sprintf(buf[n++], "%s", (char*) (attrs[1]));
			break;

		case ERROR_SEVERITY:
			sev = attrs[1];
			break;

		case ERROR_SERVER_ERROR:
			sprintf(buf[n++], 
				"server error: %s", (char*) (attrs[1]));
			break;

		case ERROR_PKG:
			sprintf(buf[n++], 
				"package: %s", (char*) (attrs[1]));
			break;

		case ERROR_LAYER:
			sprintf(buf[n++], 
				"layer: %s", (char*) (attrs[1]));
			break;

		case ERROR_CANNOT_SET:
			sprintf(buf[n++], "cannot set error: %s", 
				(char*) (attrs[1]));
			break;

		case ERROR_CREATE_ONLY:
			sprintf(buf[n++], "create only error: %s", 
				(char*) (attrs[1]));
			break;

		case ERROR_CANNOT_GET:
			sprintf(buf[n++], "cannot get error: %s", 
				(char*) (attrs[1]));
			break;

		case ERROR_INVALID_OBJECT:
			sprintf(buf[n++], "invalid object: %s", 
				(char*) (attrs[1]));
			break;
		}
	}
	strcpy(buf[n++], "Core dump?");
	bufp[n] = (char *) 0;
	if(sev == ERROR_NON_RECOVERABLE) 
	{
		if(frame != (Xv_Window) 0 && 
			notice_prompt(frame, (Event *) NULL,
				NOTICE_MESSAGE_STRINGS_ARRAY_PTR, bufp,
				NOTICE_BUTTON_YES, "yes",
				NOTICE_BUTTON_NO, "no",
				0) == NOTICE_YES) 
		{
			abort();
		}
		exit(1);
	}
	return(XV_OK);
}


main(int argc, char **argv)
{
	int i;
    	extern int  process_sunbuttons_args();

    	static unsigned char diag_cmd[] = {0x10, 0, 0};
    	static unsigned char expected_response[] = {0x1, 0x2};
    	static unsigned char response[sizeof (expected_response)];
    	static unsigned char reset_cmd[] = {0x1f, 0, 0};

	/* added for button box IO */
	Notify_client client = (Notify_client) 0x1234;

	versionid = "1.7";		/* SCCS version id */
    	SpecialFlag = FALSE; 
				/* begin Sundiag test */
    	test_init(argc, argv, process_sunbuttons_args, dummy, (char *)NULL);
    	device_name = DEVICE;
    	setup_signals();

	/* 
	 * Set up to do the DBIOBUTLITE ioctl:
	 * These three values need be set up only once. 
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
#ifdef SVR4
	strioctl_dbiobutlite.ic_cmd	= BDIOBUTLITE;
#else
	strioctl_dbiobutlite.ic_cmd	= DBIOBUTLITE;
#endif SVR4
	strioctl_dbiobutlite.ic_timout	= 1;	/* 1 second */
	strioctl_dbiobutlite.ic_dp	= (char *)&led_mask;

	/* 
	 * Set up to do the VUIDSFORMAT ioctl:
	 * These three values need be set up only once. 
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_vuid_format.ic_cmd	= VUIDSFORMAT;
	strioctl_vuid_format.ic_timout	= 1;	/* 1 second */
	strioctl_vuid_format.ic_dp	= (char *)&vuid_format;
    
	xv_init(
		XV_INIT_ARGC_PTR_ARGV, &argc, argv,
		XV_ERROR_PROC, button_error_proc,
		0);

    icon_image = xv_create(0, SERVER_IMAGE,
		SERVER_IMAGE_BITS, button_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 64,
		XV_HEIGHT, 64,
		0);

    mask_image = xv_create(0, SERVER_IMAGE,
		SERVER_IMAGE_BITS, button_mask_bits,
		SERVER_IMAGE_DEPTH, 1,
		XV_WIDTH, 64,
		XV_HEIGHT, 64,
		0);

    button_icon = xv_create(NULL, ICON,
		ICON_IMAGE, icon_image,
		ICON_MASK_IMAGE, mask_image,
		ICON_TRANSPARENT, TRUE,
		0);

	frame = xv_create(NULL, FRAME,
		FRAME_ARGS, argc, argv,
		XV_LABEL, "Buttontool",
		FRAME_ICON, button_icon, 
		0);

	dpy = (Display *) xv_get(frame, XV_DISPLAY);

	panel = xv_create(frame, PANEL, 0);

	xv_create(panel, PANEL_BUTTON, 
		PANEL_LABEL_STRING, "Reset",
		PANEL_NOTIFY_PROC, init_buttons,
		XV_X, xv_col(panel, 0),
		XV_Y, xv_row(panel, 0),
		0);

	xv_create(panel, PANEL_BUTTON, 
		PANEL_LABEL_STRING, "Diagnostics",
		PANEL_NOTIFY_PROC, diag_notify,
		XV_X, xv_col(panel, 43),
		XV_Y, xv_row(panel, 0),
		0);

	window_fit_height(panel);

#ifdef SVR4
	if((bb_fd = open("/dev/bd", O_RDWR)) == -1) 
#else
	if((bb_fd = open("/dev/dialbox", O_RDWR)) == -1) 
#endif SVR4
	{
		perror("Open failed for /dev/buttonbox:");
		exit(1);
	}
	
	notify_set_input_func(client, read_bb, bb_fd);
	
	canvas = xv_create(frame, CANVAS,
		CANVAS_WIDTH, 448,
		CANVAS_HEIGHT, 448,
		XV_HEIGHT, 448,
		XV_WIDTH, 448,
		CANVAS_RETAINED, FALSE,
		CANVAS_REPAINT_PROC, draw_buttons,
		WIN_EVENT_PROC, button_event_proc,
		0);

	button_pixwin = canvas_pixwin(canvas);
	
	draw_buttons();

	window_fit_width(panel);

	window_fit_height(frame);
	window_fit_width(frame);
	window_fit(frame);

	init_buttons();
    	if (SpecialFlag) {
	    printf("\nSunbutton : Interactive Test.\n");
	    interactive_test();  /* interactive mode test */
    	} else {
	    send_message(0, VERBOSE, "Non-Interactive Test.");
	    if (diag_notify()) {
	     exit(2);
	    }
	send_message(0, VERBOSE, "Stopped.");
        }
        reset_signals();
        test_end();		/* Sundiag normal exit */
}

/*
 *
 * Process_sunbuttons_args                      
 * 
 * Check the command line for the      
 * argument 'diag'.  If diag is present 
 * the program will execute the manual 
 * intervention test.
 *
 */
process_sunbuttons_args(argv, arrcount)
    char          **argv;
    int           arrcount;

{
    if (strncmp(argv[arrcount], "diag", 4) == 0) {
        SpecialFlag = TRUE;
        return (TRUE);
    }
    return (FALSE);
}

interactive_test()
{
    window_main_loop(frame);
}

clean_up()
{
	reset_signals();
}

/*****************************************************/
/* Setup_signals                                     */
/* */
/* Catch all interrupts and determine if it is a   */
/* user interrupt, a buserror, or a segmentation     */  
/* violation.                                        */
/* */
/* INTERRUPT HANDLERS:                               */
/* */
/* Finish_it - User interrupts status OK           */
/* Bus       - Bus error status failed.            */
/* Segv      - Segmentation violation status failed */
/* */
/*****************************************************/
setup_signals()
{

    ioctl(0, TIOCGETP, &ttybuf);
    ttybuf.sg_flags |= CBREAK;                 /* non-block mode */
    ttybuf.sg_flags &= ~ECHO;                  /* no echo */
    ioctl(0, TIOCSETP, &ttybuf);

#ifdef SVR4
    origsigs = sighold(0);
#else
    origsigs = sigsetmask(0);
#endif SVR4
    signal(SIGINT, finish);
    signal(SIGQUIT, finish);
    signal(SIGHUP, finish);
}

/**********************************************************/
/* Reset_signals                                          */
/* */
/* Reset all interrupt routines back to the state before */
/* the test started.                                      */
/* */
/**********************************************************/
reset_signals()
{
    ioctl(0, TIOCGETP, &ttybuf);
    ttybuf.sg_flags &= ~CBREAK;
    ttybuf.sg_flags |= ECHO;
    ioctl(0, TIOCSETP, &ttybuf);
 
    /* set up original signals */
 
#ifdef SVR4
    sigrelse(origsigs);
#else
    sigsetmask(origsigs);
#endif SVR4
    signal ( SIGINT, SIG_IGN );
    signal ( SIGQUIT, SIG_IGN );
    signal ( SIGHUP, SIG_IGN );
}
 
void
button_event_proc(Xv_Window window, Event *event, caddr_t arg)
{
	int button, down;

	if(event_is_32_button(event)) 
	{
		down = (int) event -> ie_locx & 1;	
		button = BUTTON_MAP(
			(event->ie_code - (BUTTON_DEVID << 8)));

		if(down) 
		{
			button_on(button);
		}
		else 
		{
			button_off(button);
		}
	}
}


struct pr_pos   origins_32[33] =
{
	{0, 0},
	{104, 40},
	{168, 40},
	{232, 40},
	{296, 40},
	{40, 104},
	{104, 104},
	{168, 104},
	{232, 104},
	{296, 104},
	{360, 104},
	{40, 168},
	{104, 168},
	{168, 168},
	{232, 168},
	{296, 168},
	{360, 168},
	{40, 232},
	{104, 232},
	{168, 232},
	{232, 232},
	{296, 232},
	{360, 232},
	{40, 296},
	{104, 296},
	{168, 296},
	{232, 296},
	{296, 296},
	{360, 296},
	{104, 360},
	{168, 360},
	{232, 360},
	{296, 360},
};


struct pr_pos  *but_origin = origins_32;
void
draw_buttons()
{
	int	i;

	for(i = 1; i < NBUTTON + 1; i++)
	{
		xv_rop( (Xv_opaque)button_pixwin,
			but_origin[i].x, but_origin[i].y,
			64, 64,
			PIX_SRC, &off_off_icon, 0, 0);
	}
}
void
init_buttons()
{
	led_mask = 0;
	/* 
	 * Do the DBIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_dbiobutlite.ic_len = sizeof(led_mask);
	if(ioctl(bb_fd, I_STR, &strioctl_dbiobutlite) == -1) 
	{
#ifdef SVR4
		if(errno == ENOTTY) 
		{
			generic_alert("bdconfig has not been run ", 
							"Continue?");
		}
		else perror("Ioctl(BDIOBUTLITE)");
#else

		if(errno == ENOTTY) 
		{
			generic_alert("dbconfig has not been run ", 
							"Continue?");
		}
		else perror("Ioctl(DBIOBUTLITE)");
#endif SVR4
	}	

	draw_buttons();
}

void
button_on(int but_num)
{
	led_mask |= LED_MAP(but_num);
	/* 
	 * Do the DBIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_dbiobutlite.ic_len = sizeof(led_mask);

	if(ioctl(bb_fd, I_STR, &strioctl_dbiobutlite) == -1) 
	{
#ifdef SVR4
		if(errno == ENOTTY) 
		{
			generic_alert("bdconfig has not been run ", 
				"Continue?");
		}
		else perror("Ioctl(BDIOBUTLITE)");
#else

		if(errno == ENOTTY) 
		{
			generic_alert("dbconfig has not been run ", 
				"Continue?");
		}
		else perror("Ioctl(DBIOBUTLITE)");
#endif SVR4
	}

	xv_rop( (Xv_opaque)button_pixwin,
		but_origin[but_num].x, but_origin[but_num].y,
		64, 64,
		PIX_SRC, 
		&on_on_icon, 0,
		0);

	XFlush(dpy);
}

void
button_off(int but_num)
{
	int x1, y1, x2, y2;

	led_mask &= (~LED_MAP(but_num));
	/* 
	 * Do the DBIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_dbiobutlite.ic_len = sizeof(led_mask);
	if(ioctl(bb_fd, I_STR, &strioctl_dbiobutlite) == -1) 
	{
#ifdef SVR4
		perror("Ioctl(BDIOBUTLITE)");
#else
		perror("Ioctl(DBIOBUTLITE)");
#endif SVR4
	}
	xv_rop( (Xv_opaque)button_pixwin, but_origin[but_num].x,
		but_origin[but_num].y, 64, 64,
		PIX_SRC, &off_off_icon, 0, 0);
	XFlush(dpy);
}

static void
generic_alert(char *msg1, char *msg2)
{
	int status;

	status = notice_prompt(frame, (Event *)NULL,
		NOTICE_MESSAGE_STRINGS,
			msg1,
			msg2, 
			0,
		NOTICE_BUTTON_YES, "Continue",
		NOTICE_BUTTON_NO, "Quit",
		0);
	
	if (status == NOTICE_NO) exit(0);
}



