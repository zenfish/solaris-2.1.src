#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libkvm/sun4m/Makefile
#
# The common makefile does all the work; this makefile is here to give the NSE
# a private place to record dependencies.
#

# this deliberately avoids macro names ARCH and KERNARCH for local control
KARCH= sun4m

include ../Makefile.com

# XXX - The links and/or library in /proto/usr are installed by the sun4c
#	Makefile. This whole thing needs to be worked on.
install: all $(ROOTARCHDIR) $(ROOTARCHUSRDIR) $(ROOTARCHKVMDIR) \
	$(ROOTKVMLIBS) $(ROOTKVMLINKS)


