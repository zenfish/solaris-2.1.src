#
#ident	"@(#)Makefile	1.13	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/awk/Makefile
#

# NOTE: awk is oawk.

PROG= nawk

OBJ1= b.o lib.o main.o parse.o proctab.o run.o tran.o
OBJ2= awk.g.o awk.lx.o
OBJS= $(OBJ2) $(OBJ1)
SRCS= $(OBJ1:%.o=%.c)

include ../Makefile.cmd

YFLAGS += -d
LDLIBS += -lm -ll -lintl
CLEANFILES= maketab proctab.c awk.g.c awk.lx.c prevy.tab.h y.tab.h

.KEEP_STATE:

all: $(PROG) awk.mk

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

proctab.c: maketab
	rm -f $@; ./maketab > $@

maketab: maketab.c
	$(NATIVECC) maketab.c -o $@

install: all $(ROOTPROG) $(ROOTLINK)

clean:
	$(RM) $(OBJS) $(CLEANFILES)

lint: lint_SRCS

# NSE needs these explicit dependencies
y.tab.c y.tab.h: awk.g.y
	:

awk.g.o: $(ROOT)/usr/include/malloc.h $(ROOT)/usr/include/memory.h \
	 $(ROOT)/usr/include/values.h

proctab.o: proctab.c
	$(COMPILE.c) proctab.c
	$(POST_PROCESS_O)

include ../Makefile.targ
