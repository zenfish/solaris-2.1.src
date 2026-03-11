#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/nadmin.dfs/Makefile
#

# include global definitions
include ../Makefile.cmd

SUBDIRS = local other remote setup

OAMBASE = $(ROOT)/usr/sadm/sysadm
NETDIR =  $(OAMBASE)/menu/netservices
REMDIR = $(NETDIR)/remote_files
TXTS = nadmin.dfs.mk
CLOBBERFILES = "Nothing to clobber"

# files just installed.
NETFILES = netserve.menu
NETROOT = $(NETFILES:%=$(NETDIR)/%)

REMFILES = Menu.rfiles Help
REMROOT = $(REMFILES:%=$(REMDIR)/%)

$(NETROOT) $(REMROOT) := FILEMODE = 0644

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all: $(TXTS) $(SUBDIRS) $(NETFILES) $(REMFILES)

install: all $(NETDIR) $(REMDIR) $(NETROOT) $(REMROOT) $(SUBDIRS)

$(NETDIR) $(REMDIR):
	$(INS.dir)

$(NETDIR)/% $(REMDIR)/%: %
	$(INS.file)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../Makefile.targ
