#
# ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/model/Makefile
#

include			../Makefile.lp

PROG =			lp.set		\
			lp.cat		\
			lp.tell		\
			drain.output

SRCS =			$(PROG:%=%.c)

OBJS =			$(PROG:%=%.o)

MODELS =		standard

MISC =			alert.proto

TXTS =			model.mk

ROOTLIBLPMODEL=		$(ROOTLIBLP)/model
ROOTLIBLPBIN =		$(ROOTLIBLP)/bin

ROOTMISC =		$(MISC:%=$(ROOTLIBLPBIN)/%)
ROOTLPPROG =		$(PROG:%=$(ROOTLIBLPBIN)/%)
ROOTMODELS =		$(MODELS:%=$(ROOTLIBLPMODEL)/%)

CPPFLAGS =		-I$(LPINC) $(CPPFLAGS.master)

# conditional assignments
lp.tell :=		LDLIBS += $(LIBMSG) $(LIBLP) -lcurses
lp.set drain.output :=	LDLIBS += $(LIBLP) -lcurses
lp.cat :=		LDLIBS += $(LIBLP) -lcurses -lintl

$(ROOTMISC) :=		FILEMODE = 0444

.KEEP_STATE:

all:			$(TXTS) $(PROG) $(MODELS) $(MISC)

install:		all $(ROOTLPPROG) $(ROOTMODELS) $(ROOTMISC)

$(ROOTLIBLPMODEL)/% $(ROOTLIBLPBIN)/%:	%
			$(INS.file)

clean:
			$(RM) $(OBJS)

strip:
			$(STRIP) $(PROG)

lint :			lint_SRCS

include			../../Makefile.targ
