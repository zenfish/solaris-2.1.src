#
# ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/Makefile
#

include 	../Makefile.lp

SUBDIRS =	bsd lpadmin lpsched lpstat lpdata

BINPROG1 =	cancel lp

BINPROG2 =	disable enable

BINPROG =	$(BINPROG1) $(BINPROG2)

SBINPROG1 =	lpfilter lpforms lpmove lpshut \
		lpsystem lpusers dumpolp

SBINPROG2 =	accept reject

SBINPROG =	$(SBINPROG1) $(SBINPROG2)

PROG =		$(BINPROG1) $(BINPROG2) $(SBINPROG1) $(SBINPROG2)

COMMONOBJ=	comb.o
OTHEROBJS=	cancel.o lp.o $(SBINPROG1:=.o)

OBJS=		$(COMMONOBJ) $(OTHEROBJS)

ROOTBINPROG=	$(BINPROG:%=$(ROOTBIN)/%)
ROOTSBINPROG=	$(SBINPROG:%=$(ROOTUSRSBIN)/%)
ROOTSYMLINKS=	$(SBINPROG:%=$(ROOTLIB)/%)

TXTS=		cmd.mk

CPPFLAGS =	-I$(LPINC) $(CPPFLAGS.master)

# conditional assignments
#
$(BINPROG1):=	LDLIBS += -lintl
$(SBINPROG1):=	LDLIBS += -lintl
accept:=	LDLIBS += $(LIBMSG) $(LIBACC) $(LIBOAM) $(LIBLP) -lintl
cancel:=	LDLIBS += $(LIBREQ) $(LIBMSG) $(LIBOAM) $(LIBLP)
lp:=		LDLIBS += $(LIBPRT) $(LIBREQ) $(LIBMSG) $(LIBOAM) $(LIBLP)
lpfilter:=	LDLIBS += $(LIBFLT) $(LIBMSG) $(LIBACC) $(LIBOAM) $(LIBLP) \
		-lgen
lpforms:=	LDLIBS += $(LIBFRM) $(LIBMSG) $(LIBREQ) $(LIBOAM) \
		$(LIBACC) $(LIBLP)
lpmove:=	LDLIBS += $(LIBMSG) $(LIBACC) $(LIBOAM) $(LIBLP)
lpshut:=	LDLIBS += $(LIBMSG) $(LIBOAM) $(LIBLP)
lpsystem:=	LDLIBS += $(LIBSYS) $(LIBMSG) $(LIBOAM) $(LIBLP) -lnsl
lpusers:=	LDLIBS += $(LIBMSG) $(LIBACC) $(LIBOAM) $(LIBUSR) $(LIBLP)
dumpolp:=	LDLIBS += $(LIBLP)

.KEEP_STATE:

all:		$(TXTS) $(PROG) $(SUBDIRS)

accept:		$(COMMONOBJ)
		$(LINK.c) -o $@ $(COMMONOBJ) $(LDFLAGS) $(LDLIBS)
		$(POST_PROCESS)

disable:	accept
		$(RM) $@; $(CP) accept $@

enable:		disable
		$(RM) $@; $(LN) disable $@

reject:		accept
		$(RM) $@; $(LN) accept $@

install:	$(PROG) $(ROOTBINPROG) $(ROOTSBINPROG)	\
		$(ROOTSYMLINKS) $(SUBDIRS)

clean:		$(SUBDIRS)
		$(RM) $(OBJS)

clobber:	$(SUBDIRS)
		$(RM) $(OBJS) $(PROG)

strip:		$(SUBDIRS)
		$(STRIP) $(PROG)

lint:
		$(LINT.c) $(SRCS)

$(BINPROG1) $(SBINPROG1): $$@.o
		$(LINK.c) -o $@ $@.o $(LDFLAGS) $(LDLIBS)
		$(POST_PROCESS)

$(ROOTSYMLINKS):
		$(RM) $@; $(SYMLINK) ../sbin/$(@F) $@

$(SUBDIRS):	FRC
		@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
