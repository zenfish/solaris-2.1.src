#
#ident	"@(#)Makefile	1.5	91/12/05 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= shutdown

PROGSRC= shutdown.c mountxdr.c

include ../Makefile.ucbcmd

INC1 = $(ROOT)/usr/ucbinclude

FILEMODE=	755

LDLIBS +=  -l socket -l nsl -L$(ROOT)/usr/ucblib -l ucb -l elf -lintl

#CPPFLAGS.master += -I$(INC1)
CPPFLAGS = -I$(INC1) $(CPPFLAGS.master)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG):	$(PROGSRC)
		$(SETRUNPATH) $(LINK.c) $(PROGSRC) -o $@ $(LDLIBS)
		$(POST_PROCESS)

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.ucbtarg
