#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.nfs/remote/nfs/Makefile
#

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/netservices/remote_files/remote/nfs
SUBDIRS = bin

# Files that are just installed.
APPLFILES = Form.list Form.modify Form.modify2 Form.modify3 Form.mount \
	Form.unmnt2 Form.unmnt3 Form.unmount Help Text.generic Text.list
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0644
CLOBBERFILES = "Nothing to clobber"

include ../../../Makefile.cmd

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

include ../../../Makefile.targ
