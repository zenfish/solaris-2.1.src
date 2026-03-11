#ifndef	lint
static char sccsid[] = "@(#)x_sundials.c 1.4 92/04/17 Copyright 1991 Sun Micro";
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#ifdef SVR4
#include "/usr/ucbinclude/sys/ioctl.h"
#else
#include <sys/ioctl.h>
#endif SVR4
#include <fcntl.h>
#ifdef SVR4
#include <sgtty.h>
#endif SVR4
#include <sys/filio.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/xv_error.h>
#include <sys/stropts.h>
#include "math.h"
#include "../../include/sdrtns.h"		/* sundiag standard include */
#include "../../../lib/include/libonline.h"   /* online library include */

unsigned short dial_bits[] =
{
#include "dial_icon.h"
};
unsigned short dial_mask_bits[] =
{
#include "dial_mask_icon.h"
};
Icon    dial_icon;
Server_image icon_image, mask_image;

#define NDIALS 8
/* converts dial units (64th of degrees) to radians */
#define DIAL_TO_RADIANS(n) \
	((float)(n) * 2.0 * M_PI) / (float) DIAL_UNITS_PER_CYCLE

/* these are defined in <sundev/dbio.h>, but since that may not be installed */
/* they are also defined here */

#ifdef SVR4
#define DEVICE "/dev/bd"	/* driver name for SVR4 sundials is bd */
#else
#define DEVICE "/dev/dialbox"	/* driver name for 4.x sundials is dialbox */
#endif SVR4
#define DIAL_DEVID		0x7B
#define	event_is_dial(event)	(vuid_in_range(DIAL_DEVID, event->ie_code))
#define DIAL_NUMBER(event_code)	(event_code & 0xFF)
#define DIAL_UNITS_PER_CYCLE (64*360)


#define BLACK 0
#define WHITE 255


Pixwin *dial_pixwin;
Xv_Window frame;
Xv_Window panel;
Xv_Window canvas;

struct sgttyb   ttybuf;
struct strioctl   strioctl_vuid_format;
int     SpecialFlag;
int     origsigs;

void dial_reset();
void draw_dial(int dialnum, float angle, int color);
void dial_event_proc(Xv_Window window, Event *event, caddr_t arg);
void draw_dials();
int dial_error_proc(Xv_object obj,
		     Attr_attribute avlist[ATTR_STANDARD_SIZE]);
int	dummy();

Notify_value read_db(Notify_client cli, int fd);
extern int diag_notify();
int	dummy(){}

Notify_value
read_db(Notify_client cli, int fd)
{
    int byt_cnt, bytes_read;
    char buf[16];

    if(ioctl(fd, FIONREAD, &byt_cnt) == -1)
    {
	perror("ioctl FIONREAD");
	return;
    }
    if(byt_cnt == 0) 
	return;

    if((bytes_read = read(fd, buf, sizeof(buf))) == 16) 
	dial_event_proc(0, (Event *)buf, 0);
    else 
	fprintf(stderr, "read %d bytes\n", bytes_read);
}

int
dial_error_proc(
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
		switch((int) attrs[0]) {
		case ERROR_BAD_ATTR:
			sprintf(buf[n++], "bad attribute: %s", 
				attr_name(attrs[1]));
			break;

		case ERROR_BAD_VALUE:
			sprintf(buf[n++], "bad value: 0x%x for attribute: %s",
				attrs[1], attr_name(attrs[2]));
			break;

		case ERROR_STRING:
			sprintf(buf[n++], "%s", (char*) (attrs[1]));
			break;

		case ERROR_SEVERITY:
			sev = attrs[1];
			break;

		case ERROR_SERVER_ERROR:
			sprintf(buf[n++], "server error: %s", 
				(char*) (attrs[1]));
			break;

		case ERROR_PKG:
			sprintf(buf[n++], "package: %s", 
				(char*) (attrs[1]));
			break;

		case ERROR_LAYER:
			sprintf(buf[n++], "layer: %s", 
				(char*) (attrs[1]));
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
	int db_fd, i;
	extern int  process_sundials_args();

    	static unsigned char diag_cmd[] = {0x10, 0, 0};
    	static unsigned char expected_response[] = {0x1, 0x2};
    	static unsigned char response[sizeof (expected_response)];
    	static unsigned char reset_cmd[] = {0x1f, 0, 0};

    	Notify_client client = (Notify_client) 0x1235;

	versionid = "1.7";		/* SCCS version id */
    	SpecialFlag = FALSE; 
				/* begin Sundiag test */
    	test_init(argc, argv, process_sundials_args, dummy, (char *)NULL);
    	device_name = DEVICE;
    	setup_signals();

	dial_reset();

    icon_image = (Server_image) xv_create(0, SERVER_IMAGE,
        SERVER_IMAGE_BITS, dial_bits,
        SERVER_IMAGE_DEPTH, 1,
        XV_WIDTH, 64,
        XV_HEIGHT, 64,
        0);

    mask_image = (Server_image) xv_create(0, SERVER_IMAGE,
        SERVER_IMAGE_BITS, dial_mask_bits,
        SERVER_IMAGE_DEPTH, 1,
        XV_WIDTH, 64,
        XV_HEIGHT, 64,
        0);

    dial_icon = (Icon) xv_create(NULL, ICON,
        ICON_IMAGE, icon_image,
        ICON_MASK_IMAGE, mask_image,
        ICON_TRANSPARENT, TRUE,
        0);

	xv_init(
		XV_INIT_ARGC_PTR_ARGV, &argc, argv,
		XV_ERROR_PROC, dial_error_proc,
		0);
 
	frame = (Xv_Window) xv_create(NULL, FRAME,
		XV_LABEL, "Dialtool",
		FRAME_ICON, dial_icon,
		0);

	panel = (Xv_Window) xv_create(frame, PANEL, 0);

	xv_create(panel, PANEL_BUTTON, 
		PANEL_LABEL_STRING, "Diagnostics",
		PANEL_NOTIFY_PROC, diag_notify,
	        XV_X, xv_col(panel, 0),
	        XV_Y, xv_row(panel, 0),
		0);

	window_fit_height(panel);
	
#ifdef SVR4
	if ((db_fd = open("/dev/bd", O_RDWR)) == -1)  
	{
		perror("Open failed for /dev/bd:");
		exit(1);
	}
#else
	if ((db_fd = open("/dev/dialbox", O_RDWR)) == -1)  
	{
		perror("Open failed for /dev/dialbox:");
		exit(1);
	}
#endif SVR4
 
    notify_set_input_func(client, read_db, db_fd);
	
	canvas = xv_create(frame, CANVAS,
		CANVAS_WIDTH, 256,
		CANVAS_HEIGHT, 512,
		XV_HEIGHT, 512,
		XV_WIDTH, 262,
		CANVAS_RETAINED, FALSE,
		CANVAS_REPAINT_PROC, draw_dials,
		WIN_EVENT_PROC, dial_event_proc,
		0);

	dial_pixwin = canvas_pixwin(canvas);

	window_fit_width(panel);

	window_fit_height(frame);
	window_fit_width(frame);
	window_fit(frame);

	draw_dials();
    	if (SpecialFlag) {
	    printf("\nSundials : Interactive Test.\n");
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
 * Process_sundials_args                      
 * 
 * Check the command line for the      
 * argument 'diag'.  If diag is present 
 * the program will execute the manual 
 * intervention test.
 *
 */
process_sundials_args(argv, arrcount)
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
 
static float angle[9];

void
dial_reset()
{
	int i;
	for (i=0; i < NDIALS; i++) {
		angle[i] = M_PI;
	}
}

void
dial_event_proc(Xv_Window window, Event *event, caddr_t arg)
{
	int i;
	static int delta;

#ifdef DIALTEST_DEBUG
    printf("dep: c %04x f %04x m %04x x %04x y %04x\n",
        event -> ie_code, event -> ie_flags, event -> ie_shiftmask,
        event -> ie_locx, event -> ie_locy);
#endif DIALTEST_DEBUG

	if (event_is_dial(event)) {
		i = DIAL_NUMBER(event->ie_code);
		delta = (int) event -> ie_locx;

#ifdef DIALTEST_DEBUG
        printf("\td: %d b: %d\n", i, delta);
#endif DIALTEST_DEBUG
 
		draw_dial(i, angle[i], BLACK);
		angle[i] += DIAL_TO_RADIANS(delta);
		draw_dial(i, angle[i], WHITE);
	}
}

struct pr_pos origins_8[8] =
{
	{64,  64},	
	{64, 192},
	{64, 320},
	{64, 448},
	{192,  64},	
	{192, 192},
	{192, 320},
	{192, 448},
};

struct pr_pos origins_9[9] =
{
	{64,  64},	{192, 64}, {320, 64},
	{64, 192},	{192, 192}, {320, 192},
	{64, 320},	{192, 320}, {320, 320}
};

struct pr_pos *dial_origin = origins_8;

void
draw_dials()
{
	int i;
	for (i=0; i < 8; i++) {
		pw_circle(dial_pixwin, dial_origin[i].x, 
			dial_origin[i].y, 48, WHITE);
		draw_dial(i, angle[i], WHITE);
	}
}

void
draw_dial(int dialnum, float angle, int color)
{
	struct pr_pos to;

	to.x = dial_origin[dialnum].x + (int)(sin(-angle) * 46.0);
	to.y = dial_origin[dialnum].y + (int)(cos(-angle) * 46.0);
	pw_vector((int)dial_pixwin, dial_origin[dialnum].x,
		dial_origin[dialnum].y,
		to.x,
		to.y,
		PIX_SRC, color);
}

pw_circle(Pixwin *pw, int cx, int cy, int r, int color)
{
	int x, y, s;
	struct rect rect;
	
	x = 0;
	y = r;
	s = 3 - (2 * y);

	rect.r_left = cx - r;
	rect.r_top = cy - r;
	rect.r_width = rect.r_height = 2 * r;

	while(y > x) {
		put(pw, cx, cy, x, y, color);
		if(s < 0) s += 4 * (x++) + 6;
		else s += 4 *((x++) - (y--)) + 10;
	}
	if (x == y) put(pw, cx, cy, x, y, color);
}

put(Pixwin *pw, int cx, int cy, int x, int y, int color)
{
	int i, j, k, tmp;

	for(i = 0; i < 2; i++) 
	{
		for(j = 0; j < 2; j++) 
		{
			for(k = 0; k < 2; k++) 
			{
				pw_put((int)pw, x + cx, y + cy, color);
				x = (-x);
			}
			y = (-y);
		}
		tmp = x;
		x = y;
		y = tmp;
	}
}

