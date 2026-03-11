#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/printers/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/add-ons/lp/printers

SUBDIRS = classes filters forms operations printers priorities \
	reports requests systems

# Files that are just installed.
APPLFILES = Menu.lp Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0644

include ../../Makefile.cmd

CLOBBERFILES = "Nothing to clobber"
OWNER = root
GROUP = sys

all :=          TARGET = all
install :=      TARGET = install
clean :=        TARGET = clean
clobber :=      TARGET = clobber
lint :=         TARGET = lint

.KEEP_STATE:

all: $(APPLFILES) $(SUBDIRS)

install: all $(APPLDIR) $(APPLROOT) $(SUBDIRS)

$(APPLDIR):
	$(INS.dir)

$(APPLDIR)/%: %
	$(INS.file)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../../Makefile.targ
