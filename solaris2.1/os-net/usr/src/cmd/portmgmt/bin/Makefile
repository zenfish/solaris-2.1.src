#
# ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

include ../../Makefile.cmd

# shell scripts - built and installed.
SHFILES = ckbaud ckwcount ckfile findpmtype lsopts modifypm \
	pmadmopts pmgetpid psmod pstest sacopts settinglist \
	tmopts uniq_pmtag uniq_svctag uniq_label
ROOTSHBIN = $(ROOT)/usr/sadm/sysadm/bin
ROOTSHFILES = $(SHFILES:%=$(ROOTSHBIN)/%)
CLOBBERFILES += $(SHFILES)
$(ROOTSHFILES) := FILEMODE = 0755
DIRMODE =		0755

.KEEP_STATE:

all: $(SHFILES)

install: all $(ROOTSHBIN) $(ROOTSHFILES)

$(ROOTSHBIN):
	$(INS.dir)

$(ROOTSHBIN)/%: %
	$(INS.file)

clean:

lint:

include ../../Makefile.targ
