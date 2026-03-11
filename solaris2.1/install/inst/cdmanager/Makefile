#
# @(#)Makefile.master 15.34 90/02/22 SMI
#
# @(#)Makefile 1.22 92/05/29
#

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -O 
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

TOUCH=touch -cf
CC=cc
LD=ld
AR=ar
RANLIB=ranlib
CHOWN=/etc/chown -f
MAKE=make
LINT=lint
CFLAGS= ${OPTFLAG} -c -DXVIEW -DSVR4 -Xt
OPENWIN=${OPENWINHOME}
LDFLAGS= ${OPTFLAG} -L${OPENWIN}/lib
#BUILD_STATIC = -Bstatic if want static libs
BUILD_STATIC=
INCLUDE=        -I. -I${OPENWIN}/include
LIBS=           -lxview -lolgx -lX11 -lsocket -lrpcsvc -lintl
DESTDIR=${DESTDIR}

HEADERFILES= \
instb_app.h \
instb_category.h \
instb_defs.h \
instb_errs.h \
instb_extern.h \
instb_info_file.h \
instb_strings.h \
instb_types.h \
instb_ui.h \
instb_xview.h \
instb_xview_extern.h

CFILES= \
instb_app_menu.c \
instb_application.c \
instb_canvas.c \
instb_cat_popup.c \
instb_category.c \
instb_color.c \
instb_curapp_pu.c \
instb_directory.c \
instb_display_array.c \
instb_font.c \
instb_genprop_pu.c \
instb_info_file.c \
instb_init.c \
instb_panel.c \
instb_space.c \
instb_text_pu.c \
instb_util.c \
instb_xview_util.c \
xview_space.c


OBJFILES= \
instb_app_menu.o \
instb_application.o \
instb_canvas.o \
instb_cat_popup.o \
instb_category.o \
instb_color.o \
instb_curapp_pu.o \
instb_directory.o \
instb_display_array.o \
instb_font.o \
instb_genprop_pu.o \
instb_info_file.o \
instb_init.o \
instb_panel.o \
instb_space.o \
instb_text_pu.o \
instb_util.o \
instb_xview_util.o \
xview_space.o

		
HDRSALL=	${HEADERFILES}
SRCSALL=	$(CFILESALL) $(HDRSALL) Makefile
CMDS = cdmanager

all: ${HDRSALL} ${OBJFILES} ${CMDS}

${OBJFILES}:  ${HDRSALL} $<
	${CC} ${CFLAGS} ${INCLUDE} $<

${CMDS}:  ${HDRSALL} ${OBJFILES}
	${CC} ${LDFLAGS} -o cdmanager ${OBJFILES} ${BUILD_STATIC} ${LIBS}

strip::
	strip cdmanager
	mcs -d cdmanager
	mcs -a ${MCSSTRING} cdmanager

install: 
	sccs get Session.icon
	sccs get extract_unbundled
	install -d ${DESTDIR}
	install -m 0755 cdmanager ${DESTDIR}
	install -d ${DESTDIR}/bin
	install -m 0755 Session.icon extract_unbundled ${DESTDIR}/bin

clean::
	-rm -f core errs *.o *.BAK cdmanager
