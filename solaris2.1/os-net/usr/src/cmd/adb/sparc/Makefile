#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/adb/sparc/Makefile
#

PROG= adb

COMMON=		../common
ARCHDIR=	../$(ARCHITECTURE)

OBJ_TARGET=	accesssr.o disasm.o fpasciisr.o ixtbls.o \
        	opcodetable.o opsetsr.o printsr.o setupsr.o ptrace.o
OBJ_COM=	access.o command.o expr.o fio.o format.o \
        	input.o main.o output.o pcs.o print.o \
        	runpcs.o sym.o ttycontrol.o	
OBJS=		$(OBJ_COM) $(OBJ_TARGET)

SRC_TARGET=	$(OBJ_TARGET:%.o=%.c)
SRC_COM=	$(OBJ_COM:%.o=$(COMMON)/%.c)
SRCS=		$(SRC_TARGET) $(SRC_COM)

include ../../Makefile.cmd

ROOTLINK=	$(ROOTBIN)/$(PROG)

ROOTMACH=	$(ROOT)/$(MACHINE)
ROOTMACHUSR=	$(ROOTMACH)/usr
ROOTMACHKVM=	$(ROOTMACHUSR)/kvm
ROOTMACHPROG=	$(ROOTMACHKVM)/$(PROG)

#
#	All ownerships are the default bin/bin except for the machine
#	base directories. Default directory modes throughout.
#
$(ROOTMACH) := OWNER = root
$(ROOTMACH) := GROUP = sys

TXTS =		$(ARCHDIR)/sparc.mk

INCS =		-I$(ARCHDIR) -I$(COMMON) -I$(ROOT)/usr/share/src/uts/$(MACHINE)
DEFINES =	-DADB -D__ELF -D_KMEMUSER -D_MACHDEP
CPPFLAGS +=	$(DEFINES) $(INCS)
LDLIBS +=	-lkvm -lelf

# build rules
%.o : $(ARCHDIR)/%.c
	$(COMPILE.c) $<

%.o : $(COMMON)/%.c
	$(COMPILE.c) $<

.KEEP_STATE:

all: $(PROG) $(TXTS)

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: $(ROOTMACHPROG) $(ROOTLINK)

$(ROOTLINK):
	$(RM) $@; $(SYMLINK) ../kvm/$(PROG) $@

$(ROOTMACH):
	$(INS.dir)

$(ROOTMACHUSR):		$(ROOTMACH)
	$(INS.dir)

$(ROOTMACHKVM):		$(ROOTMACHUSR)
	$(INS.dir)

$(ROOTMACHKVM)/%:	% $(ROOTMACHKVM)
	$(INS.file)

$(ROOTMACHPROG):	$(PROG)

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include ../../Makefile.targ
