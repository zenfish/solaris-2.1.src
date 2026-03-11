#ident	"@(#)x_buttontest.c 1.1 92/09/23 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#include "buttontest.h"

/*
 * Declare the icons:
 */
unsigned short off_off_image[256] = {
#include "off_off_icon.h"
};
mpr_static(off_off_icon, 64, 64, 1, off_off_image);

unsigned short off_on_image[256] = {
#include "off_on_icon.h"
};
mpr_static(off_on_icon, 64, 64, 1, off_on_image);

unsigned short on_off_image[256] = {
#include "on_off_icon.h"
};
mpr_static(on_off_icon, 64, 64, 1, on_off_image);

unsigned short on_on_image[256] = {
#include "on_on_icon.h"
};
mpr_static(on_on_icon, 64, 64, 1, on_on_image);

unsigned short button_bits[] = {
#include "button_icon.h"
};

unsigned short button_mask_bits[] = {
#include "button_mask_icon.h"
};

Icon	button_icon;
Server_image icon_image, mask_image;

/*Global variables */

Xv_Window	frame = (Xv_Window) 0;
Xv_Window	panel;
Xv_Window	canvas;
Pixwin		*button_pixwin;
int		win_fd;
int		bb_fd;
struct strioctl	strioctl_bdiobutlite;
struct strioctl	strioctl_vuid_format;
unsigned int	vuid_format;
unsigned int	led_mask;

Display *dpy;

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
	else
	{
		fprintf(stderr, "read %d bytes\n", bytes_read);
	}
}

int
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
				"server error: %s", (char*)(attrs[1]));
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
	Notify_client client = (Notify_client) 0x1234;

	/* 
	 * Set up to do the BDIOBUTLITE ioctl:
	 * These three values need be set up only once. 
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_bdiobutlite.ic_cmd	= BDIOBUTLITE;
	strioctl_bdiobutlite.ic_timout	= 1;	/* 1 second */
	strioctl_bdiobutlite.ic_dp	= (char *)&led_mask;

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

	if((bb_fd = open("/dev/bd", O_RDWR)) == -1) 
	{
		perror("Open failed for /dev/bd:");
		fprintf(stderr, "Try running bdconfig.\n");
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
	window_main_loop(frame);
}

void
button_event_proc(Xv_Window window, Event *event, caddr_t arg)
{
	int button, down;

#ifdef BUTTONTEST_DEBUG
	printf("bep: c %04x f %04x m %04x x %04x y %04x\n",
		event -> ie_code, event -> ie_flags,
		event -> ie_shiftmask,
		event -> ie_locx, event -> ie_locy);
#endif BUTTONTEST_DEBUG

	if(event_is_32_button(event))
	{
		down = (int) event -> ie_locx & 1;
		button = BUTTON_MAP(
			(event->ie_code - (BUTTON_DEVID << 8)));

#ifdef BUTTONTEST_DEBUG
		printf("\td: %d b: %d\n", down, button);
#endif BUTTONTEST_DEBUG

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
#ifdef BUTTONTEST_DEBUG
	printf ("init_buttons: entering.\n");
#endif BUTTONTEST_DEBUG
	led_mask = 0;
	/* 
	 * Do the BDIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_bdiobutlite.ic_len = sizeof(led_mask);
#ifdef BUTTONTEST_DEBUG
	printf("doing BDIOBUTLITE: led_mask: 0x%x\n", *(&led_mask));
	debug_bdiobutlite();
#endif BUTTONTEST_DEBUG
	if(ioctl(bb_fd, I_STR, &strioctl_bdiobutlite) == -1)
	{
		if(errno == ENOTTY)
		{
			generic_alert("bdconfig has not been run ",
							"Continue?");
		}
		else perror("Ioctl(BDIOBUTLITE)");
	}	

	draw_buttons();
#ifdef BUTTONTEST_DEBUG
	printf ("init_buttons: leaving.\n");
#endif BUTTONTEST_DEBUG
}

void
button_on(int but_num)
{
#ifdef BUTTONTEST_DEBUG
	printf ("button_on: entering.\n");
#endif BUTTONTEST_DEBUG

	led_mask |= LED_MAP(but_num);
	/* 
	 * Do the BDIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_bdiobutlite.ic_len = sizeof(led_mask);
#ifdef BUTTONTEST_DEBUG
	printf("doing BDIOBUTLITE: led_mask: 0x%x\n", *(&led_mask));
	debug_bdiobutlite();
#endif BUTTONTEST_DEBUG
	if(ioctl(bb_fd, I_STR, &strioctl_bdiobutlite) == -1)
	{
		if(errno == ENOTTY)
		{
			generic_alert("bdconfig has not been run ",
				"Continue?");
		}
		else perror("Ioctl(BDIOBUTLITE)");
	}

	xv_rop( (Xv_opaque)button_pixwin,
		but_origin[but_num].x, but_origin[but_num].y,
		64, 64,
		PIX_SRC, 
		&on_on_icon, 0,
		0);

	XFlush(dpy);
#ifdef BUTTONTEST_DEBUG
	printf ("button_on: leaving.\n");
#endif BUTTONTEST_DEBUG
}

void
button_off(int but_num)
{
	int x1, y1, x2, y2;

#ifdef BUTTONTEST_DEBUG
	printf ("button_off: entering.\n");
#endif BUTTONTEST_DEBUG

	led_mask &= (~LED_MAP(but_num));
	/* 
	 * Do the BDIOBUTLITE ioctl:
	 * The ic_len member needs to be setup before every
	 * call because it is reset to 0 by the streams module.
	 */
	strioctl_bdiobutlite.ic_len = sizeof(led_mask);
#ifdef BUTTONTEST_DEBUG
	printf("doing BDIOBUTLITE: led_mask: 0x%x\n", *(&led_mask));
	debug_bdiobutlite();
#endif BUTTONTEST_DEBUG
	if(ioctl(bb_fd, I_STR, &strioctl_bdiobutlite) == -1)
	{
		perror("Ioctl(BDIOBUTLITE)");
	}
	xv_rop( (Xv_opaque)button_pixwin, but_origin[but_num].x,
		but_origin[but_num].y, 64, 64,
		PIX_SRC, &off_off_icon, 0, 0);
	XFlush(dpy);
#ifdef BUTTONTEST_DEBUG
	printf ("button_off: leaving.\n");
#endif BUTTONTEST_DEBUG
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

void
debug_bdiobutlite()
{
#ifdef BUTTONTEST_DEBUG
	printf("strioctl_bdiobutlite.ic_cmd: 0x%x\n", 
				strioctl_bdiobutlite.ic_cmd);
	printf("strioctl_bdiobutlite.ic_timout: 0x%x\n", 
				strioctl_bdiobutlite.ic_timout);
	printf("strioctl_bdiobutlite.ic_len: 0x%x\n", 
				strioctl_bdiobutlite.ic_len);
	printf("strioctl_bdiobutlite.ic_dp: 0x%x\n", 
				strioctl_bdiobutlite.ic_dp);
	printf("*(strioctl_bdiobutlite.ic_dp): 0x%x\n", 
				*(strioctl_bdiobutlite.ic_dp));
#endif BUTTONTEST_DEBUG
}
