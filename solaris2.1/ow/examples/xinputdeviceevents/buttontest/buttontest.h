#ident	"@(#)buttontest.h 1.2 92/02/26 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#ifndef	_BUTTONTEST_H
#define	_BUTTONTEST_H

#include <stdio.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <sys/filio.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/xv_error.h>
#include <math.h>
#include <errno.h>
#include <sys/stropts.h>
#include <sys/bdio.h>

extern int		win_fd;
extern struct strioctl	strioctl_bdiobutlite;
extern struct strioctl	strioctl_vuid_format;
extern unsigned int	vuid_format;
extern unsigned int	led_mask;

/*
 * Prototypes for routines from x_diag.c
 */
void	diag_notify();
int	diag_test();

/*
 * Prototypes for routines from x_buttontest.c
 */
Notify_value	read_bb(Notify_client cli, int fd);
int	button_error_proc(Xv_object obj,
		Attr_attribute avlist[ATTR_STANDARD_SIZE]);
void	button_event_proc(Xv_Window window, Event *event, caddr_t arg);
void	init_buttons();
void	draw_buttons();
void	button_on(int but_num);
void	button_off(int but_num);
void	generic_alert(char *msg1, char *msg2);
void	debug_bdiobutlite();

/*
 * Defined constants
 */
#define BLACK	0
#define WHITE	255

#endif	_BUTTONTEST_H
