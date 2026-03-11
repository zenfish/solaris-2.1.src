#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/intf_remove/Makefile
#

PROG = intf_remove
OBJECTS = remove.o rm_err.o

include ../../Makefile.cmd

ROOTINS = $(ROOT)/usr/sadm/install

# text files - just installed.
APPLFILES = r.OAMintf
ROOTAPPL = $(ROOTINS)/scripts
ROOTAPPLFILE = $(APPLFILES:%=$(ROOTAPPL)/%)

ROOTBIN = $(ROOTINS)/bin
ROOTBINFILE = $(PROG:%=$(ROOTBIN)/%)

SRCS = $(OBJECTS:%.o=%.c)
CPPFLAGS = -I../intf_include $(CPPFLAGS.master)
LDLIBS += $(LOCALLIBS) -ladm
LOCALLIBS = ../libintf/libintf.a

TXTS = intf_remove.mk r.oam_intf Prototype

DIRS = $(ROOTINS) $(ROOTAPPL) $(ROOTBIN)
DIRMODE =	0755

# conditional assignments
$(ROOTAPPLFILE) := FILEMODE =	0644
$(ROOTBINFILE)	:= FILEMODE =	0755 

# install rule
$(ROOTAPPL)/% $(ROOTBIN)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(APPLFILES) $(PROG) $(TXTS)

$(PROG): $(OBJECTS) $(LOCALLIBS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

$(LOCALLIBS):
	@cd $(@D); pwd; $(MAKE) all

install: all $(DIRS) $(ROOTAPPLFILE) $(ROOTBINFILE)

$(DIRS):
	$(INS.dir)

clean:
	$(RM) $(OBJECTS)

lint: lint_PROG

include ../../Makefile.targ
