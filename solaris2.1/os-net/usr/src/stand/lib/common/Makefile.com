#
#ident	"@(#)Makefile.com	1.45	92/09/25 SMI"
#
# Copyright (c) 1990,1991 by Sun Microsystems, Inc.
#
# stand/lib/common/Makefile.com
#
# Standalone Library common makefile
#
# This file is included by ../sun/Makefile and the target libraries
# are built in ../sun
# 
# Certain symbols must be defined before this Makefile may be included:
#
#	KARCH		The target architecture (eg, "sun4c")
#			KARCH is used in place of KERNARCH to override the
#			value in Makefile.master.
#	ARCHOBJ		architecture-specific objects in ../sun
#	CONFOBJ		Common devices as listed in ../sun/conf.c

LIBSA=		libsa.a
LIBKADB=	libsadb.a
LIBNFS_INET=	libnfs_inet.a
LIBUFS=		libufs.a
LIBPROM=	libprom.a
LIBS=		$(LIBSA)
ALLLIBS=	$(LIBSA) $(LIBPROM) $(LIBKADB) $(LIBUFS) $(LIBNFS_INET)

SPRINTF=	sprintf.o
LOC_CPP=

# Common object files
CMNOBJ=	common.o get.o memlist.o printf.o $(SPRINTF) standalloc.o subr_xxx.o

# The library also includes files in ../$(KARCH) and ../$(MACH)
OBJECTS= $(ARCHOBJ) $(MACHOBJ) $(CMNOBJ) $(CONFOBJ)

# include global library definitions
include ../../../lib/Makefile.lib

AROBJS=		$(OBJS)

STANDDIR=	../..
SYSDIR=		../../../uts

FSDIR=		../fs
UFSDIR=		$(FSDIR)/ufs
NFS_INETDIR=	$(FSDIR)/nfs_inet

CPPDEFS= 	$(ARCHOPTS) -D$(KARCH) -D_KERNEL -D_MACHDEP
CPPINCS= 	$(LOC_CPP) -I. -I$(STANDDIR) -I$(SYSDIR)/$(KARCH) \
		-I$(SYSDIR)/$(MMU) \
		-I$(SYSDIR)/sparc -I$(SYSDIR)/sun -I$(SYSDIR)/common

CPPFLAGS=	$(CPPDEFS) $(CPPINCS) $(CPPBOOT) $(CPPFLAGS.master)
AS_CPPFLAGS=	$(CPPDEFS) $(CPPINCS) $(CPPBOOT) $(CPPFLAGS.master)
ASFLAGS=	-P -D__STDC__ -D_ASM

LINTOBJ= 	../llib-lsa.ln
LINT1=		lint1
LCOPTS=		-C -Dlint $(CPPOPTS)
LOPTS=		-hxbn
LTAIL=	egrep -v 'genassym\.c' | \
	egrep -v 'struct/union .* never defined' | \
	egrep -v 'possible pointer alignment problem' ; true

CMNDIR=	../common
CMNSRC=	$(CMNOBJ:%.o=$(CMNDIR)/%.c)

# conditional assignments, affecting the lists of OBJECTS used by targets
#
$(LIBKADB)	:=	SPRINTF =
$(LIBKADB)	:=	CONFOBJ =

# Rules for common .c files
objs/%.o: $(CMNDIR)/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

.PRECIOUS: $(ALLLIBS)

.KEEP_STATE:

alllibs: $(ALLLIBS)

$(ALLLIBS): objs $$(OBJS)
	$(BUILD.AR)

objs:
	-@mkdir $@

clobber: clean
	$(RM) $(LINTOBJ) $(ALLLIBS)

clean:
	$(RM) objs/*.o *.a a.out *.i core make.out

lint: $(LINTOBJ)

$(LINTOBJ): $(CMNDIR)/llib-lsa.c
	@-$(RM) $@
	@-(for i in $(CMNSRC) $(CONFSRC) $(CMNDIR)/llib-lsa.c ; do \
		$(CC) -E $(LCOPTS) $$i | \
		$(LINT1) $(LOPTS) >> $@; done ) 2>&1 | $(LTAIL)

install:
