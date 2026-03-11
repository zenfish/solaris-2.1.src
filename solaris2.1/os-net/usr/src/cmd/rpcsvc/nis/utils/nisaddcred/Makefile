#
# @(#)Makefile	1.4 92/04/24   Copyright 1992 Sun Microsystems Inc.
#
# Makefile for the nisaddcred program
#
PROG=	nisaddcred

SRCS= \
	nisaddcred.c   makelocalcred.c  makedescred.c \
	makersacred.c  makekerbcred.c
OBJS= \
	nisaddcred.o   makelocalcred.o  makedescred.o \
	makersacred.o  makekerbcred.o

include $(SRC)/cmd/Makefile.cmd

CFLAGS += -I$(ROOT)/usr/include 
LDLIBS += -lnsl -lmp ../util.a

.KEEP_STATE:

all: $(PROG)

install: all $(ROOTPROG)

clean:
	$(RM) $(OBJS)

$(PROG): $(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
	$(POST_PROCESS)

include $(SRC)/cmd/Makefile.targ
