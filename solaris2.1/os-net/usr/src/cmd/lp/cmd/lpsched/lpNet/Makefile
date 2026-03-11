#
# ident	"@(#)Makefile	1.9	92/07/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/lpsched/lpNet/Makefile
#

include		../../../Makefile.lp

PROG =		lpNet

SUBDIRS =	parent svChild bsdChild

OTHERPROG =	Systems

ROOTOTHERPROG =	$(OTHERPROG:%=$(ROOTETCLP)/%)

TXTS =		$(PROG).mk $(OTHERPROG)

$(ROOTLIBLPPROG) :=	GROUP=	tty

NETLIBS =	parent/parent.a \
		svChild/svChild.a \
		bsdChild/bsdChild.a

LPLIBS=		$(LIBNET) \
		$(LIBBSD) \
		$(LIBOAM) \
		$(LIBREQ) \
		$(LIBMSG) \
		$(LIBSEC) \
		$(LIBPRT) \
		$(LIBSYS) \
		$(LIBLP)

# XXX - this can't be optimal...
SYSLIBS=	-lnls -lnsl -lgen -lcurses -lintl

# for dl use
#SYSLIBS=	-lnsl -lnsl -ldl -lgen -lcurses

LDLIBS +=	$(NETLIBS) $(LPLIBS) $(SYSLIBS)

.KEEP_STATE:

all:		$(TXTS) $(PROG)

install:	all $(ROOTLIBLPPROG) $(ROOTOTHERPROG)

clean:		$(SUBDIRS)
		$(RM) $(OBJS)

clobber:	$(SUBDIRS)
		$(RM) $(OBJS) $(PROG)

strip:
		$(STRIP) $(PROG)

lint:		$(SUBDIRS)

$(PROG):	$(NETLIBS)
		$(LINK.c) -o $@ $(LDLIBS)
		$(POST_PROCESS)

$(NETLIBS) :	FRC
		@cd $(@D); $(MAKE) $(@F)

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
