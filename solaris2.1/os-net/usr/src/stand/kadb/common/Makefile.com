#
#ident	"@(#)Makefile.com	1.71	92/09/25 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# stand/kadb/common/Makefile.com
#
# kernel debugger (kadb) included common Makefile
# included by kernel-architecture specific makefiles
#
GREP=	egrep

SYSDIR=  	../../../uts
BOOTDIR= 	../..
COMDIR=  	../common
ARCHDIR= 	$(SYSDIR)/${ARCH}
MACHDIR= 	$(SYSDIR)/$(MACH)
PROMLIBDIR=	$(BOOTDIR)/lib/sun
MMUDIR=		$(SYSDIR)/$(MMU)

# references to cmd/adb source
ADBDIR=		../../../cmd/adb
ADBCOM=		$(ADBDIR)/common
# for NSE compatibility ADBOBJ has ARCH encoded in its name;
# this allows the ARCH value to be passed in the target name
ADBOBJ=		$(ADBDIR)/sparc/kadb/$(ARCH)-kadb.o

PROMLIB=	$(PROMLIBDIR)/libprom.a

OBJ=		kadb.o stubs.o fiximp.o
AOBJ=		debug.o
SPECIAL= 	locore.o

MACDIR=		$(SYSDIR)/adb
# returns the list of adb macro files to use as arguments to genpf
#
MACLIST=	`cd ${MACDIR}; $(MAKE) maclist-$(ARCH)`

LIBSA=		$(BOOTDIR)/lib/sun/libsadb.a
CPPDEFS=	$(ARCHOPTS) -DKADB -D$(ARCH) -D_KERNEL -D_MACHDEP -D__ELF
CPPINCS=	-I. -I${COMDIR} -I$(ARCHDIR) -I$(MMUDIR) -I$(MACHDIR) \
		-I$(SYSDIR)/common -I$(SYSDIR)/sun -I${ADBCOM} \
		-I$(SYSDIR)/sun/sys \
		-I$(ADBDIR)/${MACH}
CPPOPTS=  	$(CPPDEFS)
COPTS=
CFLAGS=		${COPTS} ${CPPOPTS}
ASFLAGS= 	-P -D_ASM $(CPPOPTS) -DLOCORE -D_LOCORE -D__STDC__
CPPFLAGS=	$(CPPINCS) $(CPPFLAGS.master)
AS_CPPFLAGS=	$(CPPINCS) $(CPPFLAGS.master)

# install values
ROOTDIR=	$(ROOT)/$(ARCH)
ROOTKADB=	$(ROOTDIR)/kadb
FILEMODE=	644
OWNER=		root
GROUP=		sys

# install rule
$(ROOTDIR)/%: %
	$(INS.file)

# build rule
%.o: $(COMDIR)/%.c
	$(COMPILE.c) $<

.KEEP_STATE:

ALL=		kadb
all:	$(ALL)

kadb:	ukadb.o pf.o mapfile
	${LD} -dn -M mapfile -e start -Bstatic -o $@ ukadb.o pf.o -lc

standalloc.o: $(BOOTDIR)/lib/common/standalloc.c
	${CC} -I${BOOTDIR} ${CPPOPTS} ${CPPFLAGS} -c $(BOOTDIR)/lib/common/standalloc.c

# ukadb.o is the a.out for all of kadb except the macro file pf.o,
# this makes it is easier to drop in a different set of macros.
#
ukadb.o: $(ADBOBJ) ${AOBJ} ${OBJ} standalloc.o $(LIBSA) $(PROMLIB)
	${LD} -r -o $@ ${AOBJ} ${OBJ} $(ADBOBJ) $(LIBSA) $(PROMLIB)

libsa:	$(LIBSA)

$(LIBSA): FRC
	@cd $(@D); pwd; $(MAKE) $(@F)
	@pwd

$(ADBOBJ): FRC
	@cd $(@D); pwd; $(MAKE) -e "ARCHOPTS=$(ARCHOPTS)" $(@F)
	@pwd

$(PROMLIB): FRC
	@cd $(@D); pwd; $(MAKE) $(@F)
	@pwd

$(AOBJ): $(ARCHOBJ)
	$(LD) -r -o $@ $(ARCHOBJ)

$(ARCHOBJ): assym.s

assym.s: genassym
	$(RM) $@; ./genassym > $@

# don't strip to make patching variables easier
#
install: $(ALL) ${ROOTDIR} $(ROOTKADB)

$(ROOTDIR):
	$(INS.dir)

clean:
	$(RM) genassym *.o genpf pf.c errs
	@cd $(ADBDIR)/sparc/kadb; pwd; $(MAKE) $@
	@cd $(SYSDIR)/adb; pwd; $(MAKE) $@
	@pwd

clobber: clean
	$(RM) kadb

pf.o:	pf.c
	$(COMPILE.c) pf.c

# pf.c is separately dependent upon MACDIR source and genpf.
# genpf need not be rebuilt when MACDIR source is touched.
# hence, first a target then a further dependency.
#
pf.c:	FRC
	@cd ${MACDIR}; pwd; \
		$(MAKE) "ARCHOPTS=$(ARCHOPTS)" "MMU=$(MMU)" all-$(ARCH)
	@pwd
	$(RM) $@; ./genpf ${MACLIST}

pf.c:	genpf

genpf:	${COMDIR}/genpf.c
	(unset LD_LIBRARY_PATH; \
	$(NATIVECC) -o $@ $(CFLAGS) $(CPPFLAGS) ${COMDIR}/genpf.c)

FRC:
