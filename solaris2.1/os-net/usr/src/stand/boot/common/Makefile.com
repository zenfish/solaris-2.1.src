#
#	@(#)Makefile.com	1.68	92/09/25 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# stand/boot/common/Makefile.com
#
# This file is included by ../sun/Makefile.
# It defines the rules needed to build the standalone booters
#

# Certain symbols must be defined before this header file may be included:
#	$(KARCH)		target kernel architecture (e.g., sun2, sun4c)
#	$(ARCHOPTS)	CFLAGS specific to target kernel architecture
#	$(ARCHOBJ)	list of arch-dependent object files for libboot.a
#	$(MACHDIR)	directory in which to find Makefile.mach (eg, ../m68k)
#	$(BOOTBLOCKS)	list of machine-dependent targets
#
# All targets are built in ../sun

.KEEP_STATE:

AOUTBOOTERS=	inetboot
ELFBOOTERS=	ufsboot
BOOTERS=	$(AOUTBOOTERS) $(ELFBOOTERS)
C_UTILS=	stripalign
SH_UTILS=
UTILS=		$(C_UTILS) $(SH_UTILS)
NFSDIR=		$(ROOT)/usr/lib/fs/nfs

ALL	=	$(BOOTERS)

# Install definition section...
FILES=		$(BOOTERS)
ROOTFILES=	$(ELFBOOTERS:%=$(ROOT)/%)
NFSFILES=	$(AOUTBOOTERS:%=$(NFSDIR)/%)
OWNER=		root
GROUP=		sys

#
# Default "all" target (Needs to be the first target, so "make" works)
#

all:	$(ALL)

#
# utils target to allow NSE component decomposition
#

utils:	$(UTILS)

# Install (ROOTFILES) rules...
$(ROOT)/%: %
	$(INS.file)

$(ROOT)/usr/lib/fs/nfs:
	$(INS.dir)

$(NFSDIR)/%: % $(NFSDIR)
	$(INS.file)

install: all $(ROOTFILES) $(NFSFILES)

# CBOOT is the common object module to be linked with an fs-specific 
# library module (and perhaps other stuff).
CBOOT 	=	cboot.o

BOOTDIR	=	../..
SYSDIR	=	../../../uts
LIBDIR	=	../../lib
STANDDIR=	$(ROOT)/stand
ROOTDIR	=	$(STANDDIR)
SYSLIBDIR =	$(LIBDIR)/sun
SYSLIB	=	$(SYSLIBDIR)/libsa.a
UFSLIB	=	$(SYSLIBDIR)/libufs.a
NFS_INETLIB=	$(SYSLIBDIR)/libnfs_inet.a
LIBPROM	=	$(SYSLIBDIR)/libprom.a
SRT0	=	srt0.o
ISRT0	=	srt0inet.o
MAPFILE	=	mapfile
IN_MAPFILE =	mapfile.inet

COPTS	=	-O
CPPDEFS	=	$(ARCHOPTS) -D$(KARCH) -D_KERNEL -D_MACHDEP

CPPINCS	=	-I. -I$(BOOTDIR) -I$(SYSDIR)/$(KARCH) -I$(SYSDIR)/$(MMU) \
		-I$(SYSDIR)/sparc -I$(SYSDIR)/sun -I$(SYSDIR)/common

AOUTINCS=	$(CPPINCS) -I$(ROOT)/usr/include

CPPFLAGS=	$(CPPDEFS) $(CPPINCS) $(CPPFLAGS.master)
AS_CPPFLAGS=	$(CPPDEFS) $(CPPINCS) $(CPPFLAGS.master)
CFLAGS	=	$(COPTS)
ASFLAGS =	-P -D__STDC__ -D_ASM
LDFLAGS	=	-dn -M $(MAPFILE) -e _start
LDFLAGS_IN = 	-dn -M $(IN_MAPFILE) -e _start

LDIR	=	/usr/lib/lint
LINT1	=	$(LDIR)/lint1
LCOPTS	=	-C -Dlint $(CPPOPTS)
LOPTS	=	-hxbn
LTAIL	=	egrep -v 'genassym\.c' | \
		egrep -v 'struct/union .* never defined' | \
		egrep -v 'possible pointer alignment problem' ; true

.PRECIOUS: $(SYSLIB) $(UFSLIB) $(NFS_INETLIB) $(LIBPROM)

#
# The following is not really needed with NSE.
#
HDIR=	../../sys
HSRC=	conf.h filep.h iob.h sainet.h saio.h
HDRS=	$(HSRC:%h=$(HDIR)/%h)

# The boot library targets and specific rules for building them are
# in Makefiles that are included by this one.  The following symbols
# must be defined:
#	$(SYSOBJ)	list of kernel object files for libboot.a
#	$(CMNOBJ)	list of common object files for libboot.a
#	$(MACHOBJ)	list of machine-dependent object files for libboot.a
#

include $(MACHDIR)/Makefile.mach

#
# Default rule for converting an elf file to an a.out file...
#
%: %.elf stripalign
	$(RM) $@; ./stripalign $< $@

#
# Make a.out booters from their repective elf format files:
#

$(AOUTBOOTERS):	$$(@).elf

BOOT_OBJ = boot.o fiximp.o readfile.o heap_kmem.o $(ARCHOBJ)

$(CBOOT): $(BOOT_OBJ) 
	$(LD) -r -o $@ $(BOOT_OBJ) 

# ufsboot: ELF format Standalone UFS filesystem specific boot program.
ufsboot: $(SRT0) $(CBOOT) $(SYSLIB) $(UFSLIB) $(MAPFILE) $(LIBPROM)
	$(LD) $(LDFLAGS) -o $@ $(SRT0) $(CBOOT) $(UFSLIB) $(SYSLIB) \
		$(LIBPROM)

# inetboot: a.out Standalone NFS specific boot program. Uses internet protocols.
inetboot.elf: $(ISRT0) $(BOOT_OBJ) $(NFS_INETLIB) $(SYSLIB) $(LIBPROM) \
	$(IN_MAPFILE)
	$(LD) $(LDFLAGS_IN) -o $@ $(ISRT0) $(BOOT_OBJ) $(NFS_INETLIB) \
		$(SYSLIB) $(LIBPROM)

stripalign:	../common/stripalign.c
	$(NATIVECC) $(CPPDEFS) $(AOUTINCS) -o stripalign ../common/stripalign.c

# Libraries which live in other directories
$(SYSLIB) $(LIBPROM) $(NFS_INETLIB) $(UFSLIB) : FRC
	cd $(@D); pwd; $(MAKE) $(MFLAGS) $(@F)

# Rules for files whose sources live here in the ./common directory
BDIR= ../common
%.o: $(BDIR)/%.c
	$(COMPILE.c) $<
	$(POST_PROCESS_O)

# Rule for shell scripts (e.g., sizecheck)
%: $(BDIR)/%.sh
	${RM} $@
	cat $< > $@; chmod +x $@

clean:
	$(RM) *.elf *.a *.o *.i core a.out assym.s make.out
	cd $(SYSLIBDIR); pwd; $(MAKE) $(MFLAGS) $@

clobber: clean
	$(RM) $(ALL) $(UTILS)
	cd $(SYSLIBDIR); pwd; $(MAKE) $(MFLAGS) $@

lint:
	cd $(SYSLIBDIR); pwd; $(MAKE) $(MFLAGS) lint

FRC:
