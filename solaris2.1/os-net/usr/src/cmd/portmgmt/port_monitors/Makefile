#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/portmgmt/port_monitors/Makefile
#

include ../../Makefile.cmd

APPLDIR = $(ROOT)/usr/sadm/sysadm/menu/ports/port_monitors

# text files - not installed - just brought along w/ NSE
TXTS = pm.mk
CLOBBERFILES = "Nothing to clobber"

# files just installed. Hard links are made to subdirectories to Help
APPLFILES = pm.menu Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)

# ADD files
ADDFILES = Form.pm_add
ADDDIR = $(APPLDIR)/add
ADDROOT = $(ADDFILES:%=$(ADDDIR)/%)

# DISable files
DISFILES = Menu.pm_disabl
DISDIR = $(APPLDIR)/disable
DISROOT = $(DISFILES:%=$(DISDIR)/%)

# ENable files
ENFILES = Menu.pm_enable
ENDIR = $(APPLDIR)/enable
ENROOT = $(ENFILES:%=$(ENDIR)/%)

# LIST files
LISTFILES = Menu.pm_list Menu.pm_lstag Menu.pm_lstype Text.pm_list \
	Text.pm_lsall
LISTDIR = $(APPLDIR)/list
LISTROOT = $(LISTFILES:%=$(LISTDIR)/%)

# MODify files
MODFILES = Menu.pm_modify Form.pm_modify
MODDIR = $(APPLDIR)/modify
MODROOT = $(MODFILES:%=$(MODDIR)/%)

# REmove files
REFILES = Menu.pm_remove
REDIR = $(APPLDIR)/remove
REROOT = $(REFILES:%=$(REDIR)/%)

# START files
STARTFILES = Menu.pm_start
STARTDIR = $(APPLDIR)/start
STARTROOT = $(STARTFILES:%=$(STARTDIR)/%)

# STOP files
STOPFILES = Menu.pm_stop
STOPDIR = $(APPLDIR)/stop
STOPROOT = $(STOPFILES:%=$(STOPDIR)/%)

# all installation directories
DIRS = $(APPLDIR) $(ADDDIR) $(DISDIR) $(ENDIR) $(LISTDIR) \
	$(MODDIR) $(REDIR) $(STARTDIR) $(STOPDIR)

# Help hard links
HELPFILE = Help
HELPLINKS = $(HELPFILE:%=$(ADDDIR)/% $(DISDIR)/% $(ENDIR)/% \
$(LISTDIR)/% $(MODDIR)/% $(REDIR)/% $(STARTDIR)/% $(STOPDIR)/%)

# all installed files
ALLROOT = $(APPLROOT) $(ADDROOT) $(DISROOT) $(ENROOT) $(LISTROOT) \
	$(MODROOT) $(REROOT) $(STARTROOT) $(STOPROOT)

# all text files
ALLTEXT = $(APPLFILES) $(ADDFILES) $(DISFILES) $(ENFILES) \
	$(LISTFILES) $(MODFILES) $(REFILES) $(STARTFILES) \
	$(STOPFILES)

$(ALLROOT) := FILEMODE = 644

.KEEP_STATE:

all: $(TXTS) $(ALLTEXT)

install: all $(DIRS) $(ALLROOT) $(HELPLINKS)

# install Help hard links
$(HELPLINKS): $(APPLDIR)/Help
	$(RM) $@ && $(LN) $? $@

$(DIRS):
	$(INS.dir)

$(APPLDIR)/% $(ADDDIR)/% $(DISDIR)/% $(ENDIR)/% $(LISTDIR)/% \
$(MODDIR)/% $(REDIR)/% $(STARTDIR)/% $(STOPDIR)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
