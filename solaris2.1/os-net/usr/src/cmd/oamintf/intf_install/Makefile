#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/intf_install/Makefile
#

PROG = mod_menus
PROGSRC = $(PROG:%=%.c)

include ../../Makefile.cmd

DIR = intf_install
ROOTOAMINS = $(ROOT)/usr/sadm/install
DIRMODE =	0755

# text files installed - no building needed.
APPLFILES = i.OAMmif
ROOTADMAPPL = $(ROOTOAMINS)/scripts
ROOTADMFILE = $(APPLFILES:%=$(ROOTADMAPPL)/%)
$(ROOTADMFILE) := FILEMODE = 0644

# shell scripts - built and installed.
SHFILES = intf_inst
SHSRCS =  $(SHFILES:%=%.sh)
ROOTBIN = $(ROOTOAMINS)/bin
ROOTSHFILES = $(SHFILES:%=$(ROOTBIN)/%)
$(ROOTSHFILES) := FILEMODE = 0755

LOCALLIBS = ../libintf/libintf.a
LDLIBS += $(LOCALLIBS) -ladm
CPPFLAGS = -I../intf_include $(CPPFLAGS.master)
ROOTPROG = $(PROG:%=$(ROOTBIN)/%)

CLOBBERFILES += $(SHFILES)

TXTS = $(DIR).mk Prototype i.mif

# installed directories.
DIRS = $(ROOTOAMINS) $(ROOTADMAPPL) $(ROOTSHBIN)

# install rule
$(ROOTADMAPPL)/% $(ROOTBIN)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(APPLFILES) $(PROG) $(SHFILES) $(TXTS)

# PROG build rule
$(PROG): $(PROGSRC) $(LOCALLIBS)
	$(LINK.c) -o $@ $(PROGSRC) $(LDLIBS)
	$(POST_PROCESS)

$(LOCALLIBS):
	@cd $(@D); pwd; $(MAKE) all

install: all $(DIRS) $(ROOTADMFILE) $(ROOTSHFILES) $(ROOTPROG)

$(DIRS):
	$(INS.dir)

clean:
	$(RM) core

lint: lint_PROG

include ../../Makefile.targ
