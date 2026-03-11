#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/netsel.adm/Makefile
#

OAMBASE = $(ROOT)/usr/sadm/sysadm
MENUDIR = $(OAMBASE)/menu/netservices/selection
INSTDIR = $(OAMBASE)/add-ons/nsu/netservices/selection
INTFDIR = $(ROOT)/var/sadm/pkg/nsu/save/intf_install
DISDIR =  $(INSTDIR)/display
MODDIR =  $(INSTDIR)/modify

include ../Makefile.cmd

FILEMODE = 0644
CLOBBERFILES = "Nothing to clobber"
SUBDIRS = bin
TXTS = netsel.adm.mk

# Files that are just installed.
INSFILES = Help
INSTROOT = $(INSFILES:%=$(INSTDIR)/%)

# display
DISFILES = Text.ns_list
DISROOT = $(DISFILES:%=$(DISDIR)/%)

# modify
MODFILES = Menu.ns_nid Form.ns_modify Text.ns_modify
MODROOT = $(MODFILES:%=$(MODDIR)/%)

# pkg.
INTFFILES = selection.mi
INTFROOT = $(INTFFILES:%=$(INTFDIR)/%)

# menu
MENUFILES = selection.menu
MENUROOT = $(MENUFILES:%=$(MENUDIR)/%)

# Help hard links.
HELPLINKS = $(DISDIR)/Help $(MODDIR)/Help

# All directories
DIRS = $(MENUDIR) $(INSTDIR) $(INTFDIR) $(DISDIR) $(MODDIR)

# All text files - installed or otherwise:
TEXTS = $(TXTS) $(DISFILES) $(MODFILES) $(INSFILES) $(INTFFILES) \
	$(MENUFILES)

# All text files in their installed locations.
INSTTEXTS = $(DISROOT) $(MODROOT) $(INSTROOT) $(INTFROOT) $(MENUROOT)

all :=          TARGET = all
install :=      TARGET = install
clean :=        TARGET = clean
clobber :=      TARGET = clobber
lint :=         TARGET = lint

.KEEP_STATE:

all: $(TEXTS) $(SUBDIRS)

install: all $(DIRS) $(INSTTEXTS) $(HELPLINKS) $(SUBDIRS)

# install hard links to $(INSTDIR)/Help...
$(HELPLINKS): $(INSTDIR)/Help
	$(RM) $@ && $(LN) $? $@

$(DIRS):
	$(INS.dir)

$(DISDIR)/% $(MODDIR)/% $(INSTDIR)/% $(INTFDIR)/% $(MENUDIR)/%: %
	$(INS.file)

clean clobber lint: $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

include ../Makefile.targ
