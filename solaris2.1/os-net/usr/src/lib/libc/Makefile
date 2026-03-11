#
#ident	"@(#)Makefile	1.18	92/09/06 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libc/Makefile
#
LIBRARY= libc.a
VERS = .1
LIB_PIC= libc_pic.a

# values deliverables
VALUES = values-Xa.o values-Xc.o values-Xs.o values-Xt.o
INCLIST= -Iinc
ROOTCCSLIB= $(ROOT)/usr/ccs/lib
ROOTVALUES= $(VALUES:%=$(ROOTCCSLIB)/%)
ROOTPICSDIR=	$(ROOT)/usr/lib/pics
ROOTPICS=	$(LIB_PIC:%=$(ROOTPICSDIR)/%)

# include common library definitions
include ../Makefile.lib

#
# message catalogue file
#
TEXT_DOMAIN= SYS_OSLIB

CPPFLAGS= $(INCLIST) $(CPPFLAGS.master)
LIBS += $(DYNLIB) $(LINTLIB)

LINTSRC= $(LINTLIB:%.ln=%)
ROOTLINTDIR= $(ROOTLIBDIR)
ROOTLINT= $(LINTSRC:%=$(ROOTLINTDIR)/%)

$(ROOTLIBDIR)/$(DYNLIB):=	FILEMODE = 755

# build rule for VALUES
%.o: port/gen/%.c
	$(COMPILE.c) $<
	$(POST_PROCESS_O)

.KEEP_STATE:

all: values $(TXTS) $(MACHLIBS) $(MACH)/$(LIB_PIC) $(MACHPLIB)

values: $(VALUES)

install: all insvalues $(ROOTLIBS) $(ROOTLINKS) $(ROOTPICSDIR) \
	$(ROOTPICS) $(ROOTPLIB) $(ROOTLINT)

insvalues: values $(ROOTVALUES)

# install rule for VALUES
$(ROOTCCSLIB)/%: %
	$(INS.file)

# install rules for lib_pic.a
$(ROOTPICSDIR):
	$(INS.dir)

# install rule for lint library target
$(ROOTLINTDIR)/%: $(MACH)/%
	$(INS.file)

$(LINTLIB):
	@cd $(MACH); pwd; $(MAKE) $@

$(ROOTPICSDIR)/%: $(MACH)/%
	$(INS.file)

$(MACH)/$(LIB_PIC): FRC
	@cd $(MACH); pwd; $(MAKE) $(LIB_PIC)

clean clobber: FRC
	@cd $(MACH); pwd; $(MAKE) $@

links:
	-$(RM) $(MACH)
	$(SYMLINK) `mach` $(MACH)

_msg:	$(MSGDOMAIN) catalog

catalog: 
	sh ./makelibccatalog.sh $(MSGDOMAIN)

$(MSGDOMAIN):
	$(INS.dir)

# include MACH-specific library targets
include ../Makefile.mach

