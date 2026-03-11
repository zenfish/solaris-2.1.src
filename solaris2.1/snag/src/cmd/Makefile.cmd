#
# @(#)Makefile.cmd 1.8 90/01/18 SMI
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
#	cmd/Makefile.cmd prototype with NSE compatibility in mind.
#	Definitions common to command source.
#
# include global definitions; SRC should be defined in the shell.
# SRC is needed until RFE 1026993 is implemented.
include $(SRC)/Makefile.master

FILEMODE=	0555
LIBFILEMODE=	0444
ROOTBIN=	$(ROOT)/usr/bin
ROOTLIB=	$(ROOT)/usr/lib
ROOTSBIN=	$(ROOT)/sbin
ROOTUSRSBIN=	$(ROOT)/usr/sbin
ROOTETC=	$(ROOT)/etc
ROOTADMIN=	$(ROOT)/usr/snadm
ROOTADMINCLASS=	$(ROOTADMIN)/classes
ROOTADMINCLASSLIB=	$(ROOTADMINCLASS)/lib

# storing LDLIBS in two macros allows reordering of options
LDFLAGS += -s
#LDFLAGS += -L$(ROOT)/usr/lib

ROOTPROG=	$(PROG:%=$(ROOTBIN)/%)
ROOTSHFILES=	$(SHFILES:%=$(ROOTBIN)/%)
ROOTLIBPROG=	$(PROG:%=$(ROOTLIB)/%)
ROOTSBINPROG=	$(PROG:%=$(ROOTSBIN)/%)
ROOTUSRSBINPROG=$(PROG:%=$(ROOTUSRSBIN)/%)
ROOTETCPROG=	$(PROG:%=$(ROOTETC)/%)

$(ROOTBIN)/%: %
	$(INS.file)

$(ROOTLIB)/%: %
	$(INS.file)

$(ROOTSBIN)/%: %
	$(INS.file)

$(ROOTUSRSBIN)/%: %
	$(INS.file)

$(ROOTETC)/%: %
	$(INS.file)
