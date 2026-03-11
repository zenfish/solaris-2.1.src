#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.nfs/other/nfs/control/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/other/nfs/control
SUBDIRS = bin

# Files that are just installed.
APPLFILES =Menu.control Text.control Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0644
CLOBBERFILES = "Nothing to clobber"

include ../../../../Makefile.cmd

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

include ../../../../Makefile.targ
