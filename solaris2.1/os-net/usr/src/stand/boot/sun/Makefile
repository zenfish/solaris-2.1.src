#
#ident	"@(#)Makefile	1.26	92/06/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# Makefile for /boot

include ../../../Makefile.master

#
# KARCH defined as sun4c, but targets are all Sun architecture tolerant.
#

KARCH=		sun4c
MMU=		sunmmu
MACH=		sparc
ARCHDIR=	../sun
MACHDIR=	../sparc
ARCHOBJ=	cache.o confufs.o \
		fiximp_sun4.o fiximp_sun4c.o fiximp_sun4e.o fiximp_sun4m.o \
		bootops.o bootprop.o
TARGET_ARCH=	-$(KARCH)
ARCHOPTS=

include ../common/Makefile.com

fiximp_sun4.o :=	KARCH = sun4
fiximp_sun4e.o :=	KARCH = sun4e
