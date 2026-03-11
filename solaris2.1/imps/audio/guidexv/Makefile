#
# Makefile for audiotool - devguide support library
#

BASEDIR		= ..
include ${BASEDIR}/Makefile.cfg


TARGETS		= library

LIBRARY		= guidexv

GSRCS		= gfm.G

LIBSRCS		= \
		  gfm.c \
		  gfm_ui.c \
		  gfm_load_dir.c \
		  group.c \
		  group_data.c \
		  gutil.c

LIBHDRS		= \
		  gdd.h \
		  gfm.h \
		  group.h \
		  group_impl.h \
		  gutil.h \
		  gfm_app.pr \
		  gfm_data.pr \
		  gfm_folder.pr \
		  gfm_dotdot.pr \
		  gfm_system.pr \
		  gfm_unknown.pr \
		  black16.pr \
		  black32.pr \
		  black.pr



LIBOBJS		= ${LIBSRCS:%.c=%.o}

INCLUDE		= ${X11INC} ${GUIDEINC} -I.
DEFINES		= 

include ${BASEDIR}/Makefile.rules
