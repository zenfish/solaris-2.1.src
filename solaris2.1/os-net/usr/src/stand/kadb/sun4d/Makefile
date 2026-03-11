#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

#ident	"@(#)Makefile	1.7	92/10/07 SMI"

#
# a kernel-architecture-specific kadb Makefile
#

# include global definitions
include ../../../Makefile.master

# override global macros as necessary
#TARGET_ARCH = sun4d

TARGET_ARCH = sun4c
ARCH =	sun4d
MACH=	sparc
ARCHOPTS= -DMP
MMU=	srmmu

ARCHOBJ= \
	$(SPECIAL) \
	machdep.o \
	map.o \
	main.o \
	support.o

CFILES= \
	machdep.c \
	$(COMDIR)/main.c \
	$(COMDIR)/support.c

# include common kadb definitions and initial targets
include ../common/Makefile.com

genassym: genassym.c
	(unset LD_LIBRARY_PATH; \
	$(NATIVECC) $(CFLAGS) $(CPPINCS) -o $@ genassym.c)
