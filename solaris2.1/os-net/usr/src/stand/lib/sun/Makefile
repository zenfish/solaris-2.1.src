#
#ident	"@(#)Makefile	1.27	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# stand/lib/sun/Makefile
#
# Sun/Sparc-architecture makefile for Standalone Library
#

include ../../../Makefile.master

# KARCH is used in place of KERNARCH to override the value in Makefile.master
KARCH=		sun4c
MMU=		sunmmu
ARCHDIR=	../sun
MACHDIR=	../sparc

ARCHOBJ= intreg.o map.o map_prog.o sm_io.o sm_mem.o netops.o

objs/sm_io.o :=		KARCH= sun4

# Arch-specific device configuration as listed in $(ARCHDIR)/conf.c
CONFOBJ=

all: alllibs

include ../sparc/Makefile.arch
include ../common/Makefile.com
include ../prom/Makefile.prom
include $(UFSDIR)/Makefile.ufs
include $(NFS_INETDIR)/Makefile.nfs_inet
