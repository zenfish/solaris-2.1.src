#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/filter/postscript/postreverse/Makefile
#

include         ../../../Makefile.lp

PROG =           postreverse

SRCS =		postreverse.c

OBJS =		$(SRCS:%.c=%.o)

COMMONDIR =	../common

COMMONOBJS =	$(COMMONDIR)/glob.o	\
		$(COMMONDIR)/misc.o	\
		$(COMMONDIR)/tempnam.o

TXTS=		README postreverse.mk

ENCODING =	2
CPPFLAGS =	-DDFLTENCODING=$(ENCODING)	\
		-I. -I$(COMMONDIR) 		\
		$(CPPFLAGS.master)

.KEEP_STATE :

all :		$(TXTS) $(PROG)

$(PROG) : 	$(OBJS) $(COMMONOBJS)
		$(LINK.c) -o $@ $(OBJS) $(COMMONOBJS)
		$(POST_PROCESS)

$(COMMONOBJS):	$$(@:%.o=%.c)
		cd $(@D); $(MAKE) $(@F)

install :	all $(ROOTLIBLPPOSTPROG)

clean :
		$(RM) $(OBJS)

strip :
		$(STRIP) $(PROG)

lint :		lint_SRCS

include		../../../../Makefile.targ
