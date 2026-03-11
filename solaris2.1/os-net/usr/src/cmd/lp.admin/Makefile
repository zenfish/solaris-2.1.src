#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp.admin/Makefile
#

include ../Makefile.cmd

SUBDIRS = printers
OWNER = root
GROUP = sys
TXTS = lp.admin.mk
CLOBBERFILES = "Nothing to clobber"

LPDIR = $(ROOT)/var/sadm/pkg/lp/sav/intf_install

# files just installed.
LPFILES = lp.mi
LPROOT = $(LPFILES:%=$(LPDIR)/%)
$(LPROOT) := FILEMODE = 0644

all :=		TARGET = all
install :=	TARGET = install
clean :=	TARGET = clean
clobber :=	TARGET = clobber
lint :=		TARGET = lint

.KEEP_STATE:

all: $(TXTS) $(SUBDIRS) $(LPFILES)

install: all $(LPDIR) $(LPROOT) $(SUBDIRS)

$(LPDIR):
	$(INS.dir)

$(LPDIR)/%: %
	$(INS.file)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../Makefile.targ
