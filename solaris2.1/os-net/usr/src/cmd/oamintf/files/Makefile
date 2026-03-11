#
#ident	"@(#)Makefile	1.3	90/05/07 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/files/Makefile

# include global definitions
include ../../Makefile.cmd

OAMBASE= $(ROOT)/usr/sadm/sysadm
ROOTDIR = $(OAMBASE)/menu/files
ROOTBIN = $(OAMBASE)/bin
TXTS = files.mk
CLOBBERFILES = "Nothing to clobber"

# Submakes
SUBDIRS = bin check defaults diskuse display fileage filesize \
	identify list make mount unmount

# text files - just installed
FILES = Help file.menu
ROOTFILES = $(FILES:%=$(ROOTDIR)/%)

# install directories
DIRS = $(ROOTDIR) $(ROOTBIN)

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

# installation information.
$(ROOTFILES) :=	FILEMODE = 0644

.KEEP_STATE:

all: $(TXTS) $(FILES) $(SUBDIRS)

install: all $(DIRS) $(ROOTFILES) $(SUBDIRS)

clean clobber: $(SUBDIRS)

lint: $(SUBDIRS)

$(DIRS):
	$(INS.dir)

$(ROOTDIR)/%: %
	$(INS.file)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../../Makefile.targ
