#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/portmgmt/Makefile
#

include ../Makefile.cmd

SUBDIRS = bin port_monitors port_services tty_settings

OAMBASE = $(ROOT)/usr/sadm/sysadm

# text files just installed.
APPLFILES = ports.menu Help
APPLBIN = $(OAMBASE)/menu/ports
APPLROOT = $(APPLFILES:%=$(APPLBIN)/%)
TXTS = portmgmt.mk
CLOBBERFILES = "Nothing to clobber"
$(APPLROOT) := FILEMODE = 0644

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all: $(TXTS) $(APPLFILES) $(SUBDIRS)

install: all $(APPLBIN) $(APPLROOT) $(SUBDIRS)

$(APPLBIN):
	$(INS.dir)

$(APPLBIN)/%: %
	$(INS.file)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../Makefile.targ
