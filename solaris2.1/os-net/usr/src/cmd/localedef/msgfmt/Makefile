#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)Makefile	1.5	92/07/14 SMI"

# cmd/localedef/msgfmt/Makefile

include ../../Makefile.cmd

OBJS= xgettext.o xgettext.lx.o

PROG=  msgfmt read_mo xgettext
SRCS= $(PROG:%=%.c)

CFLAGS += -Xa

.KEEP_STATE:

all: $(PROG) 

xgettext: $(OBJS)
	$(LINK.c) $(OBJS) -o $@
	$(POST_PROCESS)

install: all  $(ROOTPROG)

clean: 

lint: lint_SRC
	
include ../Makefile.target
include ../../Makefile.targ
