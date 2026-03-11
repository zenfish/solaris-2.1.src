#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/intf_reloc/Makefile
#

PROG = reloc_menus
OBJECTS = reloc.o oldmenu.o

include ../../Makefile.cmd

ROOTBIN = $(ROOT)/usr/sadm/install/bin
ROOTBINFILE = $(PROG:%=$(ROOTBIN)/%)

# shell scripts - built and installed.
SHFILES = intf_reloc
ROOTSHFILE = $(SHFILES:%=$(ROOTBIN)/%)

SRCS = $(OBJECTS:%.o=%.c)
CPPFLAGS = -I../intf_include $(CPPFLAGS.master)
LDLIBS += $(LOCALLIBS) -ladm
LOCALLIBS = ../libintf/libintf.a

CLOBBERFILES = $(SHFILES)
TXTS = intf_reloc.mk Prototype

FILEMODE =	0755 
DIRMODE =	0755

# install rule
$(ROOTBIN)/%: %
	$(INS.file)

.KEEP_STATE:

all: $(SHFILES) $(PROG) $(TXTS)

$(PROG): $(OBJECTS) $(LOCALLIBS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

$(LOCALLIBS):
	@cd $(@D); pwd; $(MAKE) all

install: all $(ROOTBIN) $(ROOTSHFILE) $(ROOTBINFILE)

$(ROOTBIN):
	$(INS.dir)

clean:
	$(RM) $(OBJECTS)

lint: lint_PROG

include ../../Makefile.targ
