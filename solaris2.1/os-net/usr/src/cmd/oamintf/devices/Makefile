#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/devices/Makefile

# include global definitions
include ../../Makefile.cmd

SUBDIRS = copy format erase display partition remove

# shell scripts - built and installed.
SHFILES = getdlst showgrp valdrive getdisk valdisk ckdisk devtabcmd \
	listtypes getdevice valdevice
ROOTSHBIN = $(ROOT)/usr/sadm/sysadm/bin
ROOTSHFILES = $(SHFILES:%=$(ROOTSHBIN)/%)
CLOBBERFILES = $(SHFILES)

# text files installed - no building needed.
FILES = Help Text.diskerr Text.nodev Menu.disk Menu.drive \
	Menu.device devices.menu
ROOTMENU = $(ROOT)/usr/sadm/sysadm/menu
ROOTADMDEV = $(ROOTMENU)/devices
ROOTFILES = $(FILES:%=$(ROOTADMDEV)/%)

# directories that must exist in ROOT
DIRS = $(ROOTSHBIN) $(ROOTMENU) $(ROOTADMDEV)

TXTS = devices.mk Prototype

$(ROOTFILES) :=		FILEMODE = 0644
$(ROOTSHFILES) :=	FILEMODE = 0555
DIRMODE =		0755

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all: $(SHFILES) $(FILES) $(TXTS) $(SUBDIRS)

install: all $(DIRS) $(ROOTFILES) $(ROOTSHFILES) $(SUBDIRS)

$(DIRS):
	$(INS.dir)

$(ROOTSHBIN)/% $(ROOTADMDEV)/%: %
	$(INS.file)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../../Makefile.targ
