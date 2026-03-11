#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/cfgintf/summary/Makefile
#


OAMBASE = $(ROOT)/usr/sadm/sysadm
SUMBIN = $(OAMBASE)/menu/machinemgmt/configmgmt/summary

# SUMMARY files
SUMFILES = Text.summary maxcol.awk Help
SUMROOT = $(SUMFILES:%=$(SUMBIN)/%)
$(SUMROOT) := FILEMODE = 0640

include ../../Makefile.cmd

TXTS = summary.mk

DIRMODE =	0755

.KEEP_STATE:

all: $(SUMFILES) $(TXTS)

install: all $(SUMBIN) $(SUMROOT)

$(SUMBIN):
	$(INS.dir)

$(SUMBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
