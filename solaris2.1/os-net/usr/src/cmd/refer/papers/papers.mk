#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#     Portions Copyright(c) 1988, Sun Microsystems, Inc.
#     All Rights Reserved

#ident	"@(#)papers.mk	1.2	92/07/14 SMI"

#     Makefile for refer/papers


ROOT= 
DESTDIR= $(ROOT)/usr/ucblib/reftools
DIR=$(DESTDIR)/papers
PAPERS= Rbstjissue runinv Rv7man

all: $(PAPERS)

$(DIR):
	-mkdir $@
	$(CH)-chmod 755 $@
	$(CH)-chgrp bin $@
	$(CH)-chown bin $@

install: all $(DIR)
	for i in $(PAPERS); do \
		(install -f $(DIR) -m 644 $$i); done
	cd $(DIR); chmod 755 runinv;
