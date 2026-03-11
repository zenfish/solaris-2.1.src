#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= rfuadmin

include ../Makefile.cmd

ETCRFSD= $(ROOT)/etc/rfs
NSERVED= $(ROOT)/usr/nserve
DIRS= $(ETCRFSD) $(NSERVED)

ETCRFSPROG= $(PROG:%=$(ETCRFSD)/%)

FILEMODE= 0544

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): $(PROG).sh
	$(SH) $(PROG).sh 

install: all $(ETCRFSPROG)

$(DIRS):
	$(INS.dir)

$(ETCRFSD)/% : %
	$(INS.file)

clean:

lint:

include ../Makefile.targ
