#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# The common Makefile does most of the work; this Makefile is here
# to give the NSE a private place to record dependencies.

KARCH =		sun4m
KARCHOBJS =	vm_srmmu.o

include ../Makefile.com

CPPFLAGS += -Dsun4m

install: all $(ROOTARCHKVMPROG) $(ROOTETCLINK) $(ROOTSBINLINK)
