#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= ctags
OTHERPROGS= fold cxref
SRCS= $(PROG).c fold.c mkstr.c xstr.c
TXTS= READ_ME del.h.cb misc.mk mkstr.c xstr.c

include ../../Makefile.cmd

CLOBBERFILES += $(OTHERPROGS)

ctags:= LDLIBS += -lintl

.KEEP_STATE:

all: $(PROG) $(OTHERPROGS) $(TXTS)

install: all $(ROOTPROG)

clean:

lint:	lint_SRCS

include ../../Makefile.targ
