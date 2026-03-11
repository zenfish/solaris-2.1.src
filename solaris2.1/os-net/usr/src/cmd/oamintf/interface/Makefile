#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oamintf/interface/Makefile

PROG = object_gen sysadm ie_build itemhelp

include ../../Makefile.cmd

DIR = interface
OAMBASE = $(ROOT)/usr/sadm/sysadm
ROOTMENU = $(OAMBASE)/menu
ROOTOAMBIN = $(OAMBASE)/bin
ROOTINSBIN = $(ROOT)/usr/sadm/install/bin
DIRS = $(ROOTMENU) $(ROOTOAMBIN) $(ROOTINSBIN)

COMMONOBJ = print_err.o
OBJECTS =  get_desc.o interface.o sysadm.o ie_build.o $(COMMONOBJS)
SRCS = $(OBJECTS:%.o=%.c)
LOCALLIBS = ../libintf/libintf.a
CPPFLAGS = -I../intf_include $(CPPFLAGS.master)
LDLIBS += $(LOCALLIBS) -ladm

# hard links to sysadm.
SBINLINK = setup
HARDLINKS = checkfsys makefsys mountfsys umountfsys 
USBINHARDLINKS = $(SBINLINK:%=$(ROOTUSRSBIN)/%) \
	$(HARDLINKS:%=$(ROOTUSRSBIN)/%)
BINHARDLINKS = $(HARDLINKS:%=$(ROOTBIN)/%)

# text files - just installed.
INTFILES = Text.oamhelp main.menu express oam.init resrv.fs oam.cmd \
	Form.sysadm Menu.sysadm Text.sysadm Form.interface \
	Menu.interface Text.interface Text.itemhelp 

# text files - #ident strings removed. Then installed.
INTIDFILES = contmsg reptmsg form.msg display.msg conf.msg nodev.msg \
	trept.msg frept.msg ssmenu.msg msmenu.msg resrv.fs
INTIDSRCS = $(INTIDFILES:%=id.%)

# text files not installed.
TXTS = $(DIR).mk Prototype

# installed files.
ROOTINTFILE = $(INTFILES:%=$(ROOTMENU)/%) \
	$(INTIDFILES:%=$(ROOTMENU)/%)
ROOTBINFILE = $(ROOTOAMBIN)/object_gen $(ROOTOAMBIN)/itemhelp \
	$(ROOTINSBIN)/ie_build $(ROOTUSRSBIN)/sysadm

CLOBBERFILES = $(INTIDFILES) $(SHFILES)
GREP = grep -v

# conditional assignment
$(ROOTINTFILE) :=	FILEMODE = 0644

# implicit rules for id files.
%: id.%
	$(GREP) "^#ident" $< > $@

.KEEP_STATE:

all: $(TXTS) $(PROG) $(INTFILES) $(INTIDFILES)

# explicit dependencies for PROG - necessary for LOCALLIBS dep.
# itemhelp does not require explicit rules.
object_gen:  get_desc.o interface.o $(LOCALLIBS)
	$(LINK.c) -o $@ get_desc.o interface.o $(LDLIBS)
	$(POST_PROCESS)

sysadm: sysadm.o $(COMMONOBJ) $(LOCALLIBS)
	$(LINK.c) -o $@ sysadm.o $(COMMONOBJ) $(LDLIBS)
	$(POST_PROCESS)

ie_build: ie_build.o $(COMMONOBJ) $(LOCALLIBS)
	$(LINK.c) -o $@ ie_build.o $(COMMONOBJ) $(LDLIBS)
	$(POST_PROCESS)

$(LOCALLIBS):
	@cd $(@D); pwd; $(MAKE) all

install: all $(DIRS) $(ROOTBINFILE) $(ROOTINTFILE) $(USBINHARDLINKS) \
	$(BINHARDLINKS)

$(DIRS):
	$(INS.dir)

$(ROOTMENU)/% $(ROOTOAMBIN)/% $(ROOTINSBIN)/%: %
	$(INS.file)

$(USBINHARDLINKS) $(BINHARDLINKS): $(ROOTUSRSBIN)/sysadm
	$(RM) $@ && $(LN) $? $@

clean:
	$(RM) $(OBJECTS) core

lint: lint_SRCS

include ../../Makefile.targ
