##
#
# Makefile for the textsw2 package of xview
#
# @(#)Makefile	1.17 91/09/18
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBPARENT		= xview
LIBPART			= textsw2
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
SOURCES			= tty2_actions.c	\
			  tty2_buffer.c	\
			  tty2_init.c	\
			  tty2_master.c	\
			  tty2_menu.c	\
			  tty2_misc.c	\
			  tty2_mode.c	\
			  tty2_rc.c	\
			  tty2_slave.c	\
			  txt2_caret.c	\
			  txt2_cmd_go.c	\
			  txt2_cmd_scr.c	\
			  txt2_cmd_tty.c	\
			  txt2_cmds.c	\
			  txt2_core.c	\
			  txt2_debug.c	\
			  txt2_defaults.c	\
			  txt2_dispatch.c	\
			  txt2_e_menu.c	\
			  txt2_file.c	\
			  txt2_find.c	\
			  txt2_get.c	\
			  txt2_idata.c	\
			  txt2_init.c	\
			  txt2_mark.c	\
			  txt2_menu.c	\
			  txt2_misc.c	\
			  txt2_notify.c	\
			  txt2_paint.c	\
			  txt2_proc.c	\
			  txt2_rc.c	\
			  txt2_scroll.c	\
			  txt2_sel.c	\
			  txt2_set.c	\
			  txt2_stubs.c	\
			  txt2_table.c	\
			  txt2_tty.c	\
			  txt2_ttysup.c	\
			  txt2_ui.c	\
			  txt2_win.c	\
			  txt2_wrap.c	\
			  txt2_xview.c
SOURCES.sa		= txt2_data.c
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		= textsw2.h	\
			  tty2.h
HEADERS.private		= tty2_actions.h	\
			  txt2_actions.h	\
			  txt2_ctype.h	\
			  txt2_impl.h	\
			  txt2_ui.h
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

MAKE.install.target	= install_h

INSTALL.headers.dir	= ${DEST.include.xview}

PIC			= ${BIGPIC}

include ${RULESET.libchild}

