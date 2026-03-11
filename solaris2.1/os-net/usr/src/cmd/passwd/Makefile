#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= passwd
TXTS= $(PROG).mk $(PROG).dfl

include ../Makefile.cmd

DFLTD= $(ROOTETC)/default
DIRS= $(DFLTD)

ETCDFLTPROG = $(PROG:%=$(DFLTD)/%)
$(ETCDFLTPROG) := FILEMODE = $(LIBFILEMODE)

LDLIBS += -lcmd -lcrypt_i -lc2 -lintl
FILEMODE = 06555
OWNER = root
GROUP = sys
TMPDIR = ./tmp

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(DIRS) $(ROOTPROG) $(PROG).dfl $(ETCDFLTPROG)

$(DIRS):
	$(INS.dir)

$(DFLTD)/% : %
	$(MV) $(PROG) $(PROG).save
	$(LN) $(PROG).dfl $(PROG)
	$(INS.file)
	$(RM) $(PROG)
	$(MV) $(PROG).save $(PROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
