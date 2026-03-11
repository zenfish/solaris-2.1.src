#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

#ident	"@(#)Makefile	1.4	92/09/03 SMI"

# The common Makefile does most of the work; this Makefile is here
# to give the NSE a private place to record dependencies.

KARCH =		sun4d
KARCHOBJS =	vm_srmmu.o

include ../Makefile.com

install: all $(ROOTARCHKVMPROG) $(ROOTETCLINK) $(ROOTSBINLINK)
