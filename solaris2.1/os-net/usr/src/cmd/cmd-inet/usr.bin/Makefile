#
#ident	"@(#)Makefile	1.14	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=		finger rdate ruptime rwho telnet whois
SUIDPROG=	rcp rlogin rsh
ALL=		$(PROG) $(SUIDPROG) $(STATPROG)
SRCS=		$(ALL:%=%.c)
STATPROG=	rcp
TXTS=		usr.bin.mk

SUBDIRS=	ftp netstat rdist talk tftp 

include ../../Makefile.cmd

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

ROOTSUIDPROG=	$(SUIDPROG:%=$(ROOTBIN)/%)
$(ROOTSUIDPROG)	:=	FILEMODE=	04555
$(ROOTSUIDPROG)	:=	OWNER=		root
$(ROOTSTATPROG)	:=	FILEMODE=	04555
$(ROOTSTATPROG)	:=	OWNER=		root

CPPFLAGS +=	-DSYSV -DSTRNET -DBSD_COMP
LDLIBS +=	-lsocket -lnsl

ROOTRSHSYMLINK=	$(ROOT)/usr/ucb/rsh

rlogin rsh := LDLIBS += -lintl
# A list of static libraries that use libdl_stubs which fakes the real
# dynamic linker by returning static symbols from the pre-linked libraries.
#
STATICLIBS = -ldl_stubs -lswitch -lnswfiles -lnswnis -lnswnisplus -lnswcompat -lsocket -ltcpip -lstraddr -lnsl
$(STATIC) := LDLIBS += -lsocket -lnsl -lintl -lc $(STATICLIBS)

.KEEP_STATE:

all: $(ALL) $(STATIC) $(TXTS) $(SUBDIRS)

$(STATIC): $(STATPROG).c
	$(LINK.c) -o $(STATIC) $(STATPROG).c $(LDLIBS)

install: all $(ROOTPROG) $(ROOTSUIDPROG) $(ROOTSTATPROG) $(SUBDIRS) $(ROOTRSHSYMLINK)

$(ROOTRSHSYMLINK):
	$(RM) $@; $(SYMLINK) ../bin/rsh $@

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(MFLAGS) $(TARGET)

FRC:

clean: $(SUBDIRS)

clobber: $(SUBDIRS)
	$(RM) $(ALL)

lint:	$(SUBDIRS)
	$(LINT.c) $(SRCS)
