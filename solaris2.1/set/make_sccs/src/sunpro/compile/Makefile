# @(#)Makefile 1.39 88/05/12 SMI

#
# Makefile for /lib/compile (driver for cc, f77, pc, m2c, lint, ...)
# This Makefile can build an 386 version of /lib/compile or
# a regular version as well as a 3.x or 4.0 version.
#

# -----------------------------------------------------------------------------

#		RELEASE=32 		   for  Release 3.x version.
#		RELEASE=40		   for  Release 4.0 version.
RELEASE-3.4 = 32
RELEASE-Sys4-3.2 = 32
RELEASE-4.0 = 40
RELEASE = ${RELEASE-${TARGET_RELEASE}}

#		RELEASE_NAME=3.x	   for  Release 3.x version.
#		RELEASE_NAME=4.0	   for  Release 4.0 version.
#		RELEASE_NAME=4.1	   for  Release 4.1 version.
RELEASE_NAME = 4.0

#		SRCDIR=.                   for  Sys-V  version.
#		SRCDIR=../../lang/compile  for  UCB    version.
SRCDIR  = .

#		ORIENTATION=               for   default version (/lib/compile).
#		ORIENTATION=-DFORCE_SYS5   for forced Sys-V version.
#		ORIENTATION=-DFORCE_UCB	   for forced  UCB  version.
ORIENTATION  = 

#		VROOT=../vroot             for   Sys-V  version.
#		VROOT=../../lang/vroot     for   UCB    version.
VROOT	= ../vroot

#		INCLUDE=/usr/include 	   for  regular  3.x/4.0 version.
#		INCLUDE=/usr/5include	   for   Sys-V   3.x/4.0 version
#		INCLUDE=/usr/include	   for   Sys-V/UCB   4.1 version
INCLUDE	= /usr/include

#		LIB=/lib		   for  UCB     3.x  version
#		LIB=/usr/5lib		   for  Sys-V   3.x  version
#		LIB=/usr/lib		   for  UCB     4.0  version
#		LIB=/usr/5lib		   for  Sys-V   4.0  version
#		LIB=/usr/lib		   for  Sys-V   4.1  version
#		LIB=/usr/ucblib		   for  UCB     4.1  version
LIB-3.4	= /lib
LIB-Sys4-3.2 = /lib
LIB-4.0 = /usr/lib
LIB = ${LIB-${TARGET_RELEASE}}

#		BIN=/bin 		   for  Release 3.x version.
#		BIN=/usr/bin		   for  Release 4.x version.
BIN-3.4	= /bin
BIN-Sys4-3.2 = /bin
BIN-4.0	= /usr/bin
BIN = ${BIN-${TARGET_RELEASE}}

ARCH-sun2 = sun2
ARCH-sun3 = sun3
ARCH-sun4 = sun4
ARCH-sun386 = sun386
ARCH = ${ARCH${TARGET_ARCH}}

#
# Type of /lib/compile being built - 386 or regular
# This string is appended to the name to form compile-sun
# or compile-sun386
#
TYPE-sun2 = sun
TYPE-sun3 = sun
TYPE-sun4 = sun
TYPE-sun386 = sun386
TYPE = ${TYPE${TARGET_ARCH}}

#
# Object files
#
OBJS-sun2 = sun/ro_data.o sun/compile.o sun/rw_data.o \
	sun/run_pass.o sun/setup.o sun/setup_cc.o \
	sun/setup_f77.o sun/setup_lint.o sun/setup_m2c.o \
	sun/setup_pc.o sun/driver_version.o
OBJS-sun3 = ${OBJS-sun2}
OBJS-sun4 = ${OBJS-sun2}
OBJS-sun386 = sun386/ro_data.o sun386/compile.o sun386/rw_data.o \
	sun386/run_pass.o sun386/setup.o sun386/setup_cc.o \
	sun386/setup_f77.o sun386/setup_lint.o sun386/setup_m2c.o \
	sun386/setup_pc.o 

MAKEOBJ = compile

#
# These conditional macros are mainly for doing something like make -P of 
# compile-sun386 when you are not running on a 386.  The conditional
# macros pretend you are on a 386.
#
${MAKEOBJ}-sun := OBJS = ${OBJS-sun2}
${MAKEOBJ}-sun386 := OBJS = ${OBJS-sun386}

sun/ro_data.o sun386/ro_data.o := CFLAGS += -R

#
# Build the .o files into subdirectories.
#
.c.o:
	$(COMPILE.c) -o $@ $<

# -----------------------------------------------------------------------------

ROOT	=
DESTDIR	=
OWN	= bin
GRP	= bin
MODE	= 755
INSTALL	= install -c
INSTALL_CMD= ${INSTALL} -s -m ${MODE} -o ${OWN} -g ${GRP}
#CC	= /usr/ucb/cc

CPP	= /lib/cpp
LINT	= /usr/bin/lint

#
#		-DRELEASE=<n> is used for making a version to run natively
#		under SunOS release <n> (n=32 for 3.x, or 4x for 4.x).

# INCL_FLAGS are flags for preprocessor file-inclusion, typically -I<whatever>.
INCL_FLAGS= -I$(SRCDIR) -I$(VROOT) $(X_INC) -I${ROOT}${INCLUDE}

# FEATURES specify which features are to be compiled into the driver.
#
#   -DCROSS provides cross-compiler support.
#
#   -DNSE provides runtime support for NSE.
#	-DCROSS is a prerequisite for -DNSE.
#
#   -DBROWSER provides support for the Code Browser.
#	It has no prerequisite features.
#
# We include them all, by default.
FEATURES=  -DCROSS -DNSE -DBROWSER

# xCPPFLAGS are our flags for /lib/cpp.
xCPPFLAGS = ${INCL_FLAGS} -D$(ARCH) -DRELEASE=$(RELEASE) $(ORIENTATION) $(FEATURES) $(X_DEF)
CFLAGS	+= $(xCPPFLAGS) $(DBX)
LIBS	=
LINTFLAGS = -x $(xCPPFLAGS)
xLINKS	= xcc xm2c xf77 xpc xlint
XLINKS	= Xcc Xm2c Xf77 Xpc Xlint

TEST2	= build
TESTDIR2= test_dir2
TESTDIR	= test_dir
SUBTESTDIR=`/bin/arch`

#
#  Production rules for driver.
#
all:	${MAKEOBJ}-${TYPE}

#
# Here the TYPEs are explicitly enumerated.
#
${MAKEOBJ}-sun ${MAKEOBJ}-sun386:	$${OBJS} ${VROOT}/vroot.a
	${CC} ${LDFLAGS} -o $@ ${OBJS} ${LIBS} ${VROOT}/vroot.a

$(XLINKS) $(xLINKS):
	rm -f $@;  ln -s compile $@ 

xlinks:	$(xLINKS)

Xlinks:	$(XLINKS)

$(VROOT)/vroot.a: FRC
	cd $(@D); $(MAKE) $(@F)

FRC:

.c.ln:
	$(LINT) $(LINTFLAGS) -i $*.c

lint:	$(LINTS)
	lint $(LINTS) $(LINTFLAGS)

lang_info:	Makefile
	rm -f lang_info; \
	echo "# For use by compiler drivers."		 > lang_info; \
	echo "# prod	version	OS-version"		 >>lang_info; \
	echo "c	${RELEASE_NAME}	${RELEASE_NAME}"	 >>lang_info; \
	echo "lint	${RELEASE_NAME}	${RELEASE_NAME}" >>lang_info

#install: ${MAKEOBJ}-${TYPE}  install_lang_info
install: ${MAKEOBJ}-${TYPE}
	-mkdir ${DESTDIR}${LIB}
	$(INSTALL_CMD) -s ${MAKEOBJ}-${TYPE} $(DESTDIR)$(LIB)/compile

rinstall: ${MAKEOBJ}-${TYPE}
	-mkdir $(DESTDIR)$(LIB)
	$(INSTALL_CMD) ${MAKEOBJ}-${TYPE} $(DESTDIR)$(LIB)/compile

install_lang_info:  lang_info
	-mkdir ${DESTDIR}${LIB}
	$(INSTALL) -m 644 -o ${OWN} -g ${GRP} lang_info \
			$(DESTDIR)/usr/lib/lang_info

install_cc: ${MAKEOBJ}-${TYPE}  install_lang_info
	$(INSTALL_CMD) -s ${MAKEOBJ}-${TYPE} $(DESTDIR)$(BIN)/cc

install_lint: ${MAKEOBJ}-${TYPE}  install_lang_info
	$(INSTALL_CMD) -s ${MAKEOBJ}-${TYPE} $(DESTDIR)/usr/bin/lint

install_f77: ${MAKEOBJ}-${TYPE}  install_lang_info
	$(INSTALL_CMD) -s ${MAKEOBJ}-${TYPE} $(DESTDIR)/usr/bin/f77
	@echo "**Must add \"fortran\" entry to $(DESTDIR)/usr/lib/lang_info**"

install_m2c: ${MAKEOBJ}-${TYPE}  install_lang_info
	$(INSTALL_CMD) -s ${MAKEOBJ}-${TYPE} $(DESTDIR)/usr/bin/m2c
	@echo "**Must add \"modula2\" entry to $(DESTDIR)/usr/lib/lang_info**"

install_pc: ${MAKEOBJ}-${TYPE}  install_lang_info
	$(INSTALL_CMD) -s ${MAKEOBJ}-${TYPE} $(DESTDIR)/usr/ucb/pc
	@echo "**Must add \"pascal\" entry to $(DESTDIR)/usr/lib/lang_info**"

#tags:  $(SRCS) $(VROOT)/*.c
#	ctags $(SRCS) $(VROOT)/*.c


test2:	
	@if [ ! -d ${TESTDIR2} ] ; then mkdir ${TESTDIR2} ; fi
	@if [ ! -h ${TESTDIR2}/SCCS ] ; then ln -s ../SCCS/../${TESTDIR2}/SCCS ${TESTDIR2}/SCCS ; fi
	@cd ${TESTDIR2} ; \
	make RELEASE=${RELEASE} ${TEST2}


${TESTDIR}:
	mkdir ${TESTDIR} ; \
	ln -s  ../SCCS/../${TESTDIR}/SCCS  ${TESTDIR}/SCCS

test:	${MAKEOBJ}-${TYPE} ${TESTDIR}
	cd ${TESTDIR}; \
	make TESTDIR=${TESTDIR} SUBTESTDIR=${SUBTESTDIR} test

test_rebuild:	${MAKEOBJ}-${TYPE} ${TESTDIR}
	cd ${TESTDIR}; \
	make TESTDIR=${TESTDIR} SUBTESTDIR=${SUBTESTDIR} rebuild

#
# Miscellaneous production rules.
#

clean:
	rm -f $(OBJS) ${MAKEOBJ}-${TYPE} ocompile $(LINTS) *.BAK tags ${AUX}
	rm -f gen gen.o syscall.a
# leave the links in for testing, they don't cause problems
#	rm -f $(xLINKS) $(XLINKS)
