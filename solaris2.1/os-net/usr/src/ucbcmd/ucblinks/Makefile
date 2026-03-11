#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.3	92/08/12 SMI"

SHFILES= ucblinks
SHLIBFILES= ucblinks.awk

include ../Makefile.ucbcmd

ROOTLIBFILES= $(ROOTLIB)/$(SHLIBFILES)
OWNER = root
GROUP = sys
$(ROOTSHFILES)		:= FILEMODE = 744
$(ROOTLIBFILES)		:= FILEMODE = 644
$(ROOTLIB)	:= OWNER = bin
$(ROOTLIB)	:= GROUP = bin

.KEEP_STATE:

all: $(SHFILES) $(SHLIBFILES)

install: all $(ROOTLIB) $(ROOTSHFILES) $(ROOTLIBFILES)

$(ROOTLIB):
	$(INS.dir)

clean:

clobber: clean

lint:

