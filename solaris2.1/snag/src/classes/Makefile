#
#ident	"@(#)Makefile	1.20	92/07/13 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# classes/Makefile
#
# include global definitions
include ./Makefile.classes

SUPERCLASS=	.superclass
TEXTDOMAINS=	.textdomains
TXTS=		$(SUPERCLASS) $(TEXTDOMAINS)

#
# Carefeul: lib must be first in SUBDIRS!
SUBDIRS= lib locale object database system printer user directory dbmgr

ROOTSUPERCLASS=	$(SUPERCLASS:%=$(ROOTADMINCLASS)/%)
ROOTTEXTDOMAINS=$(TEXTDOMAINS:%=$(ROOTADMINCLASS)/%)

ROOTINC=	$(ROOT)/usr/include
ROOTINCADMIN=	$(ROOTINC)/admin

all:=		TARGET= all
install:=	TARGET= install
install_h:=     TARGET= install_h
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

$(ROOTADMINCLASS) := DIRMODE = 755

.KEEP_STATE:

all clean clobber lint: $(TXTS) $(SUBDIRS)

install:	$(ROOTADMIN) $(ROOTADMINCLASS) $(ROOTSUPERCLASS) \
		$(ROOTTEXTDOMAINS) $(SUBDIRS)

install_h:	$(ROOTINCADMIN) $(SUBDIRS)

foo:		$(ROOTTEXTDOMAINS)

$(ROOTINCADMIN):
	$(INS.dir)

$(ROOTADMIN):
	$(INS.dir)

$(ROOTADMINCLASS):
	$(INS.dir)

$(ROOTADMINCLASS)/%: %
	$(INS.file)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
