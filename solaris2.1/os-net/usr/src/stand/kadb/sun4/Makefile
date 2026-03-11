#
#ident	"@(#)Makefile	1.15	92/09/25 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# stand/kadb/sun4/Makefile
#
# a kernel-architecture-specific kadb Makefile
#

# include global definitions
include ../../../Makefile.master

MMU=	sunmmu

ARCHOBJ= $(SPECIAL) machdep.o map.o main.o support.o

# include common kadb definitions and initial targets
include ../common/Makefile.com

genassym: genassym.c
	$(NATIVECC) $(CFLAGS) $(CPPINCS) -o $@ genassym.c
