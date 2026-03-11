#ident	"@(#)dialtest.h 1.2 92/02/26 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#ifndef	_DIALTEST_H
#define	_DIALTEST_H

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

extern struct strioctl  strioctl_vuid_format;
extern unsigned int     vuid_format;
extern int              win_fd;

/*
 * Prototypes for routines from x_pw_circle.c
 */
void	pw_circle(Pixwin *pw, int cx, int cy, int r, int color);

/*
 * Prototypes for routines from x_diag.c
 */
void	diag_notify();
int	diag_test();

/*
 * Prototypes for routines from x_dump.c
 */
void	dump_notify();
int	getdtablesize();
int	dump_test();

/*
 * Prototypes for routines from x_dialtest.c
 */
void	dial_reset();
void	dial_event_proc(Xv_Window window, Event *event, caddr_t arg);
void	draw_dials();
void	draw_dial(int dialnum, float angle, int color);
int	dial_error_proc( Xv_object obj, 
			Attr_attribute avlist[ATTR_STANDARD_SIZE]);
Notify_value	read_bd(Notify_client cli, int fd);

/*
 * Defined constants
 */
#define BLACK	0
#define WHITE	255

#endif	_DIALTEST_H
