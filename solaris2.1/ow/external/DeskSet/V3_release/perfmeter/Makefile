#
# @(#)Makefile 2.15 91/10/29 SMI
#

CFILESALL =  perfmeter.c meter.c clockhands.c text.c xview.c
HDRS     = clockhands.h meter.h patchlevel.h xdefs.h
INFOFILE = perfmeter.info
ICONS    = dead.icon rspeedometer.icon perfmeter.icon perfmeter.mask.icon sick.icon
MANFILE  = perfmeter.1
MANSECT  = 1
CMDS     = perfmeter
BINARY   = perfmeter

.KEEP_STATE:

#
# 	Conditional macro to setup the g (symbols included) target
#
g := MYFLAGS += -g

#
# 	Make sure this is above the Makefile.master include
#
all g: $(CMDS)
	
PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master
include $(PATH_TO_SUBROOT)/Makefile.reorder
#
# For I18N string extraction (see Makefile.master)
#
TEXTDOMAIN   = perfmeter.error perfmeter.label perfmeter.message

$(CMDS): $(HDRS) $(ICONS) $(OFILES)
	$(ACC) $(LDFLAGS) $(CFLAGS_NOT_ROI_DATA) $(MYFLAGS) \
		$(OFILES) -o perfmeter $(LIBS)

all-reorder: $(RBIN)

fast_install: install_bins

install: install_bins install_subdir_info install_man strings_multi_domain
install-reorder: install_reorder_bins install_subdir_info install_man strings_multi_domain

install_man: $(MANFILE)
	install -d $(MANDIR)/man$(MANSECT)
	install -m 644 $(MANFILE) $(MANDIR)/man$(MANSECT)/$(MANFILE)

#
#	This is needed for the XView Makefile.master
#
install_sources:

clean clean-reorder: subdir_clean
	rm -f *.o *.pg core $(CMDS) *.orig *.rej
