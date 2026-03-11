#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/portmgmt/port_services/Makefile
#

include ../../Makefile.cmd

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/ports/port_services

# text files - not installed - just brought along w/ NSE
TXTS = ps.mk

# compiled programs
PROG = pmckmod
ROOTBIN = $(OAMBASE)/bin
$(ROOTPROG) := FILEMODE = 0755

# files just installed. Hard links are made to subdirectories to Help
APPLFILES = ps.menu Menu.c_labels Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)

# ADD files
ADDFILES = Menu.ps_add Form.ps_add Menu.ps_atag Menu.ps_atype \
	Form.ps_addls Form.ps_addtm Form.ps_adduk Text.ps_msg
ADDDIR = $(APPLDIR)/add
ADDROOT = $(ADDFILES:%=$(ADDDIR)/%)

# DISable files
DISFILES = Menu.ps_disabl
DISDIR = $(APPLDIR)/disable
DISROOT = $(DISFILES:%=$(DISDIR)/%)

# ENable files
ENFILES = Menu.ps_enable
ENDIR = $(APPLDIR)/enable
ENROOT = $(ENFILES:%=$(ENDIR)/%)

# LIST files
LISTFILES = Menu.ps_list Menu.ps_lstag Menu.ps_lstype Text.ps_list \
	Text.ps_lsall
LISTDIR = $(APPLDIR)/list
LISTROOT = $(LISTFILES:%=$(LISTDIR)/%)

# MODify files
MODFILES = Menu.ps_modify Form.ps_modls Form.ps_modtm
MODDIR = $(APPLDIR)/modify
MODROOT = $(MODFILES:%=$(MODDIR)/%)

# REmove files
REFILES = Menu.ps_remove
REDIR = $(APPLDIR)/remove
REROOT = $(REFILES:%=$(REDIR)/%)

# all installation directories
DIRS = $(APPLDIR) $(ADDDIR) $(DISDIR) $(ENDIR) $(LISTDIR) \
	$(MODDIR) $(REDIR) $(ROOTBIN)

# Help hard links
HELPFILE = Help
HELPLINKS = $(HELPFILE:%=$(ADDDIR)/% $(DISDIR)/% $(ENDIR)/% \
$(LISTDIR)/% $(MODDIR)/% $(REDIR)/%)

# all installed text files
ALLROOT = $(APPLROOT) $(ADDROOT) $(DISROOT) $(ENROOT) $(LISTROOT) \
	$(MODROOT) $(REROOT)

# all text files
ALLTEXT = $(APPLFILES) $(ADDFILES) $(DISFILES) $(ENFILES) \
	$(LISTFILES) $(MODFILES) $(REFILES)

$(ALLROOT) := FILEMODE = 644

.KEEP_STATE:

all: $(TXTS) $(ALLTEXT) $(PROG)

install: all $(DIRS) $(ROOTPROG) $(ALLROOT) $(HELPLINKS)

# install Help hard links
$(HELPLINKS): $(APPLDIR)/Help
	$(RM) $@ && $(LN) $? $@

$(DIRS):
	$(INS.dir)

$(APPLDIR)/% $(ADDDIR)/% $(DISDIR)/% $(ENDIR)/% $(LISTDIR)/% \
$(MODDIR)/% $(REDIR)/% $(ROOTBIN)/%: %
	$(INS.file)

clean:

lint: lint_PROG

include ../../Makefile.targ
