#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devintf/groups/mbrship/Makefile
#

# include global definitions
include ../../../Makefile.cmd

SUBDIRS = add list remove

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/devices/groups/mbrship
TXTS = mbrship.mk

# files just installed.
APPLFILES = mbrship.menu Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)
$(APPLROOT) := FILEMODE = 0640
CLOBBERFILES = "Nothing to clobber"

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all: $(TXTS) $(SUBDIRS) $(APPLFILES)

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
