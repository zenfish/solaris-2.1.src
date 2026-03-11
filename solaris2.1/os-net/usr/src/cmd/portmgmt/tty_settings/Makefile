#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/portmgmt/tty_settings/Makefile
#

include ../../Makefile.cmd

OAMBASE = $(ROOT)/usr/sadm/sysadm
APPLDIR = $(OAMBASE)/menu/ports/tty_settings

# text files - not installed - just brought along w/ NSE
TXTS = tty.mk

# compiled programs
PROG = ttylist
ROOTBIN = $(OAMBASE)/bin
$(ROOTPROG) := FILEMODE = 0755

# files just installed. Hard links are made to subdirectories to Help
APPLFILES = tty.menu ttyvalues Help
APPLROOT = $(APPLFILES:%=$(APPLDIR)/%)

# ADD files
ADDFILES = Form.tty_add Text.tty_add Menu.tty_baud Menu.c_labels
ADDDIR = $(APPLDIR)/add
ADDROOT = $(ADDFILES:%=$(ADDDIR)/%)

# LIST files
LISTFILES = Menu.tty_list Text.tty_list
LISTDIR = $(APPLDIR)/list
LISTROOT = $(LISTFILES:%=$(LISTDIR)/%)

# REmove files
REFILES = Menu.tty_remove
REDIR = $(APPLDIR)/remove
REROOT = $(REFILES:%=$(REDIR)/%)

# all installation directories
DIRS = $(APPLDIR) $(ADDDIR) $(LISTDIR) $(REDIR) $(ROOTBIN)

# Help hard links
HELPFILE = Help
HELPLINKS = $(HELPFILE:%=$(ADDDIR)/% $(LISTDIR)/% $(REDIR)/%)

# all installed text files
ALLROOT = $(APPLROOT) $(ADDROOT) $(LISTROOT) $(REROOT)

# all text files
ALLTEXT = $(APPLFILES) $(ADDFILES) $(LISTFILES) $(REFILES)

$(ALLROOT) := FILEMODE = 644

.KEEP_STATE:

all: $(TXTS) $(ALLTEXT) $(PROG)

install: all $(DIRS) $(ROOTPROG) $(ALLROOT) $(HELPLINKS)

# install Help hard links
$(HELPLINKS): $(APPLDIR)/Help
	$(RM) $@ && $(LN) $? $@

$(DIRS):
	$(INS.dir)

$(APPLDIR)/% $(ADDDIR)/% $(LISTDIR)/% $(REDIR)/% $(ROOTBIN)/%: %
	$(INS.file)

clean:

lint: lint_PROG

include ../../Makefile.targ
