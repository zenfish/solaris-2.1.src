#
# @(#)Makefile 1.36 90/11/21 SMI
#

.KEEP_STATE:

#
# Interesting targets and descriptions
#
# g		makes a iconedit with -g on
#

HEADERFILES=	base_ui.h base.h file_ui.h text_ui.h gcm.h c_varieties.h gdd.h xpm.h tooltalk.h resources.h

CFILESALL= base.c file.c text.c base_ui.c file_ui.c text_ui.c select.c line.c box.c ellipse.c circle.c draw.c print.c dragdrop.c gcm.c tooltalk.c resources.c


OBJFILES= $(CFILESALL:.c=.o)

ICONS= \
	box.icon \
	box.icon16 \
	circle.icon \
	circle.icon16 \
	clock_rot.icon \
	counter_rot.icon \
	down_arrow.icon \
	ellipse.icon \
	ellipse.icon16 \
	eraser.icon \
	horzflip_arrow.icon \
	iconedit.icon \
	iconedit.mask \
	left_arrow.icon \
	line.icon \
	line.icon16 \
	lucida.icon \
	lucida.icon16 \
	point.icon \
	point.icon16 \
	right_arrow.icon \
	select_box.icon \
	select_box1.icon \
	select_box2.icon \
	select_box3.icon \
	select_box4.icon \
	select_box4.icon16 \
	swatch_17.icon \
	swatch_17.icon16 \
	swatch_20.icon \
	swatch_20.icon16 \
	swatch_25.icon \
	swatch_25.icon16 \
	swatch_50.icon \
	swatch_50.icon16 \
	swatch_75.icon \
	swatch_75.icon16 \
	swatch_80.icon \
	swatch_80.icon16 \
	swatch_83.icon \
	swatch_83.icon16 \
	swatch_black.icon \
	swatch_black.icon16 \
	swatch_root.icon \
	swatch_root.icon16 \
	swatch_white.icon \
	swatch_white.icon16 \
	up_arrow.icon \
	vertflip_arrow.icon \
	dupedoc_drag.icon \
	dupedoc_drop.icon 


INFOFILE = iconedit.info
HDRSALL += $(HEADERFILES)
SRCSALL= $(CFILESALL) $(HDRSALL) $(ICONS) Makefile
MANSECT= 1
CMDS = iconedit 

#
# Use conditional macros to setup the g (symbols included) target
#
g := MYFLAGS += -g

#
# Make sure this is above Makefile.master
#
all g: $(CMDS)

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = iconedit.messages

MY_LIBS += -L${DESTDIR}/lib -ltt -lm

.c.o:
	$(CC) $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) -c $<

$(CMDS):  $(HDRSALL) $(ICONS) $(OBJFILES) $(CELIB)
	@echo ""; echo "--- Linking iconedit ---"; echo ""
	$(CC) $(LDFLAGS) $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS)  \
		-o iconedit $(OBJFILES) $(MY_LIBS) $(LIBS) 

clean::
	-rm -f core errs *.o *% $(CMDS) *.orig *.rej .make.state .nse*
	-sccs clean

#
# install_subdir_info installs the info file
#
install: install_bins install_man install_subdir_info strings_single_domain

install_man:: iconedit.1
	@echo ""; echo "--- Installing DeskSet iconedit man page ---"; echo ""
	@set -x ; \
	install -d $(MANDIR)/man$(MANSECT)
	install -m 644 iconedit.1 $(MANDIR)/man$(MANSECT)/iconedit.$(MANSECT)

# 
# This is needed for the XView Makefile.master
# 
install_sources:
