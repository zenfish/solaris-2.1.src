#
#ident	"@(#)Makefile	1.2	90/05/08 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/softwaremgmt/Makefile

# include global definitions
include ../../Makefile.cmd

DIR = softwaremgmt

OAMBASE= $(ROOT)/usr/sadm/sysadm
ROOTMENU= $(OAMBASE)/menu
ROOTDIR = $(ROOTMENU)/$(DIR)
TXTS = $(DIR).mk
CLOBBERFILES = "Nothing to clobber"

# Submakes
SUBDIRS = check defaults install.d interact list read_in remove

# text files - just installed
FILES = Menu.pkg software.menu Help
ROOTFILES = $(FILES:%=$(ROOTDIR)/%)
FILEMODE = 0644

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

# install rule
$(ROOTDIR)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(TXTS) $(FILES) $(SUBDIRS)

install: all $(ROOTMENU) $(ROOTDIR) $(ROOTFILES) $(SUBDIRS)

clean clobber: $(SUBDIRS)

lint: $(SUBDIRS)

$(ROOTMENU) $(ROOTDIR):
	$(INS.dir)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../../Makefile.targ
