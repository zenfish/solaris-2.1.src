#
#ident	"@(#)Makefile	1.10	92/08/06 SMI"
#
# Copyright (c) 1991, by Sun Microsystems, Inc.
#
# cmd/modload/Makefile
#
# makefile for loadable module utilities

PROG = modinfo modunload modload moddev drvconfig
SHFILES = add_drv rem_drv

include ../Makefile.cmd

# Generic

COMMONSRC = modsubr.c
COMMONOBJ = $(COMMONSRC:%.c=%.o)
SRCS = $(COMMONSRC) $(PROG:%=%.c)
AOBJS = inst_sync.o
OBJECTS = $(SRCS:%.c=%.o)

CLOBBERFILES = modconfig $(SHFILES)

# install specifics
ROOTSHFILES=$(SHFILES:%=$(ROOTUSRSBIN)/%)

ROOTUSRSBINPROG += $(ROOTSHFILES)

OWNER = root
$(ROOTSHFILES) := FILEMODE = 0544

# mod* specific
modinfo modunload modload moddev drvconfig:= LDLIBS += -lelf

ASFLAGS += -P -D_ASM $(CPPFLAGS)

.KEEP_STATE:

all: $(PROG) $(SHFILES)

$(PROG): $(COMMONOBJ)

%: %.c $(COMMONOBJ)
	$(LINK.c) -o $@ $< $(COMMONOBJ) $(LDLIBS)
	$(POST_PROCESS)

drvconfig:	drvconfig.o $(COMMONOBJ) $(AOBJS)
	$(LINK.c) -o $@ $< drvconfig.o $(COMMONOBJ) $(AOBJS) $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTUSRSBINPROG)

clean:
	$(RM) $(OBJECTS) core

lint: lint_SRCS

include ../Makefile.targ
