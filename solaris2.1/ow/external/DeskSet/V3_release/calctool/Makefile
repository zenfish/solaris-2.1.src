#
#
#  Makefile for calctool, a calculator program.
#
#  @(#)Makefile 2.13 91/10/29
#
CMDS	= calctool
SRCS	= calctool.c display.c get.c functions.c graphics.c mp.c text.c xview.c
OBJS	= calctool.o display.o get.o functions.o graphics.o mp.o text.o xview.o

HDRS    = calctool.h color.h extern.h patchlevel.h
IDIR    = .
BIMAGES = $(IDIR)/button.color.invert.icon \
	  $(IDIR)/button.color.normal.icon \
	  $(IDIR)/button.color.stencil.icon \
	  $(IDIR)/button.mono.invert.icon \
	  $(IDIR)/button.mono.normal.icon \
	  $(IDIR)/button.mono.stencil.icon
XIMAGES = $(IDIR)/calctool.icon \
	  $(IDIR)/calctool.mask.icon \
	  $(IDIR)/grey.icon \
	  $(IDIR)/menu.normal.icon \
	  $(IDIR)/menu.invert.icon \
	  $(IDIR)/menu.stencil.icon

MYFLAGS =
MYLIBS  = -lm
INFOFILE = calctool.info
MANSECT  = 1

#
# make sure this is above Makefile.master
#
all:		$(CMDS)

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = calctool.label calctool.message calctool.error
CFILESALL = ${SRCS}

$(CMDS):	$(OBJS)
		$(CC) $(LDFLAGS) $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) \
			-o calctool $(OBJS) $(LIBS) $(MYLIBS)

calctool.o:	calctool.c $(HDRS)
display.o:	display.c $(HDRS)
functions.o:	functions.c $(HDRS)
get.o:		get.c patchlevel.h $(HDRS)
graphics.o:	graphics.c $(HDRS) $(BIMAGES)
mp.o:		mp.c $(HDRS)
xview.o:	xview.c $(HDRS) $(XIMAGES)

install: install_bins install_man install_subdir_info strings_multi_domain

install_man: calctool.1
	install -d $(MANDIR)/man$(MANSECT)
	install -m 644 calctool.1 $(MANDIR)/man$(MANSECT)/calctool.$(MANSECT)

# 
# This is needed for the XView Makefile.master
# 
install_sources:

clean:
	rm -f core errs *.o *% *~ $(CMDS) *.pg *.orig *.rej
	sccs clean
