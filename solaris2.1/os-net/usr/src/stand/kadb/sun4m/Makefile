#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# stand/kadb/sun4m/Makefile
#
#ident	"@(#)Makefile	1.6	92/09/25 SMI" /* From SunOS 4.1.1 */
#
# a kernel-architecture-specific kadb Makefile
#

# include global definitions
include ../../../Makefile.master

# override global macros as necessary
#TARGET_ARCH = sun4m

TARGET_ARCH = sun4c
ARCH =	sun4m
MACH=	sparc
#
# XXX	-DVAC is provided by machparam.h .. but clearly this
#	isn't going to work too well on a PAC sun4m ..
#
ARCHOPTS= -DMP
MMU=	srmmu

ARCHOBJ= \
	$(SPECIAL) \
	machdep.o \
	map.o \
	main.o \
	support.o \
	module_conf.o \
	module.o \
	module_asm.o \
	module_ross.o \
	module_ross_asm.o \
	module_vik.o \
	module_tsu.o \
	module_srmmu_asm.o

CFILES= \
	machdep.c \
	$(COMDIR)/main.c \
	$(COMDIR)/support.c \
	module_conf.c \
	module.c \
	module_ross.c \
	module_vik.c \
	module_tsu.c

# include common kadb definitions and initial targets
include ../common/Makefile.com

genassym: genassym.c
	(unset LD_LIBRARY_PATH; \
	$(NATIVECC) $(CFLAGS) $(CPPINCS) -o $@ genassym.c)
