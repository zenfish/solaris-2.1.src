
#
# @(#)Makefile	1.26 18 Feb 1992 Copyright (c) 1989-1991 Sun Microsystems, Inc.
#

SOURCES.c = \
	ds_listbx.c 	\
	ds_abi.c 	\
	ds_popup.c 	\
	ds_bind.c 	\
	ds_pathname.c 	\
	ds_item.c 	\
	ds_dblclick.c	\
	ds_colors.c 	\
	ds_tooltalk.c	\
	XCrPFData.c 	\
	XRdPixF.c 	\
	XWrPixF.c 	\
	XRdPixD.c 	\
	XWrPixD.c 	\
	xpm.c		\
	ds_template.c	\
	ds_hostname.c  \
	ds_relname.c	\
	ds_print.c

SOURCES_SA.c =		\
	ds_relname.c

SOURCES.h = \
	ds_listbx.h 	\
	ds_bind.h 	\
	ds_popup.h 	\
	ds_item.h 	\
	ds_colors.h 	\
	ds_tooltalk.h	\
	xpm.h 	\
	xpmP.h

all:

PROJECTDIR = ../..
include ../../Makefile.master
include Makefile.include

clean:
	$(RM) .o ,* *~ *% *.BAK foo* tmp*
	$(RM) $(OBJECTS)
	$(RM) $(DESKSET.a) $(DESKSET.so) $(ARCH) $(ARCH)-pic
	sccs clean
