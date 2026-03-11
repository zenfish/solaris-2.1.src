#
#ident	"@(#)Makefile	1.17	92/09/25 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# stand/kadb/sun4c/Makefile
#
# a kernel-architecture-specific kadb Makefile
#

# include global definitions
include ../../../Makefile.master

# override global macros as necessary
TARGET_ARCH = sun4c
ARCH =	sun4c
MACH=	sparc
MMU=	sunmmu

ARCHOBJ= $(SPECIAL) machdep.o map.o main.o support.o

# include common kadb definitions and initial targets
include ../common/Makefile.com

genassym: genassym.c
	$(NATIVECC) $(CFLAGS) $(CPPINCS) -o $@ genassym.c
