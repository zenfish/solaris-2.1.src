#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"       /* SVr4.0 1.3.3.1 */
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devinfo/Makefile
#

PROG= devinfo
TXTS= $(PROG).mk

include ../Makefile.cmd

LDLIBS +=		-ladm 

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTUSRSBINPROG)

clean:

lint:   lint_PROG

include ../Makefile.targ

