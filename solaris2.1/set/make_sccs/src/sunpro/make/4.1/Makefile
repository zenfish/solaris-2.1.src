#
# @(#)Makefile 1.17 89/07/24 SMI; Remotely from S5R2 1.7
#
#
# MAKE needs to be /usr/bin/make because make is being built. If there
# is a copy already in either of the sub directories,  it will dump core
# when it tries to write over itself
MAKE-4.1 = /usr/bin/make
MAKE-5.0 = /usr/ccs/bin/make
MAKE = ${MAKE-${TARGET_RELEASE}}

#NSE 
#VROOT	= ../../lang/vroot
VROOT	= ../../vroot

LOCAL_HDRS=  defs.h $(VROOT)/report.h $(VROOT)/vroot.h

HDRS-5.0= default.mk.SYSV
HDRS-4.0= default.mk
HDRS-4.1= default.mk
HDRS	= ${HDRS-${TARGET_RELEASE}}

HDRDIR-5.0 = $(DESTDIR)/usr/share/lib/make
HDRDIR-4.1 = $(DESTDIR)/usr/include/make
HDRDIR-4.0 = $(DESTDIR)/usr/include/make
HDRDIR = ${HDRDIR-${TARGET_RELEASE}}

# The default.mk will be installed as $HDRDIR/$HDRFILE, this makes the install
# rules release independent
HDRFILE-4.0=default.mk
HDRFILE-4.1=default.mk
HDRFILE-5.0=make.rules
HDRFILE = ${HDRFILE-${TARGET_RELEASE}}

BINS	  = make
MAKEDIR-4.0  = $(DESTDIR)/usr/bin
MAKEDIR-4.1  = $(DESTDIR)/usr/bin
MAKEDIR-5.0  = $(DESTDIR)/usr/ccs/bin
MAKEDIR = ${MAKEDIR-${TARGET_RELEASE}}

MAKESHDIR = $(DESTDIR)/usr/lib
RMAKEDIR  = $(DESTDIR)/usr/nse/unix

LINK_LIBS	= $(VROOT)/vroot.a

# NSE, originally MAKE_SRCS was the only definition. It contained
# what are now the MK_SRCS
MAKE_SRCS = \
		ar.c \
		doname.c \
		dosys.c \
		files.c \
		globals.c \
		implicit.c \
		macro.c \
		main.c \
		misc.c \
		read.c \
		read2.c \
		rep.c \
		state.c

NSE_SRCS = 	depvar.c nse.c nse_printdep.c 

MAKE_OBJS = 	$(MAKE_SRCS:.c=.o)
NSE_OBJS = 	${NSE_SRCS:.c=.o}

# The NSE source files are found in $CMN_SRC_DIR
CMN_SRC_DIR = ../cmn.src
${NSE_OBJS} := CPPFLAGS += -I../4.1

# NSE, original commented out
#CPPFLAGS=-I$(VROOT)
# This isn't quite right,  the CPPFLAGS-4.1 should have the 4.1 flag. But,
# the NSE source for 4.1 isn't in it's own variant,  so we had to put it in
# it's own dir.  
CPPFLAGS-5.0=-I$(VROOT) -DSUNOS4_AND_AFTER -DSYSV ${LTEST}
CPPFLAGS-4.0=-I$(VROOT) -DNSE -DSUNOS4_AND_AFTER
CPPFLAGS-4.1=${CPPFLAGS-4.0}
CPPFLAGS=${CPPFLAGS-${TARGET_RELEASE}}

# NSE, added -g stuff
COPTS-g = -g
COPTS	= -O
CFLAGS	= $(COPTS${DBX})

.INIT: $(HDRS) $(LOCAL_HDRS)

all: make

#xmake target added for testing purposes
make: $$(MAKE_OBJS) ${NSE_OBJS} $(LINK_LIBS)
	$(LINK.c) -o $@ $(MAKE_OBJS) $(NSE_OBJS) $(LINK_LIBS) $(LIBS)

test_suites/xmake: $$(MAKE_OBJS) ${NSE_OBJS} $(LINK_LIBS)
	$(LINK.c) -o $@ $(MAKE_OBJS) $(NSE_OBJS) $(LINK_LIBS) $(LIBS)

%.o:  ${CMN_SRC_DIR}/%.c
	${COMPILE.c} $<

pmake:  makesh
	cd PMAKE; make
makesh:
	cd MAKESH; make


$(VROOT)/vroot.a: FRC
	cd $(@D); $(MAKE) $(@F)

nse_install: os_install_bins install_bins install_h
install:  os_install_bins install_h

rinstall: rinstall_bins

#
# For NSE install make in two places.  
# Once in the standrd Unix location and a second time
# in an NSE directory.
#
os_install_bins: $${BINS}
	install -d $(MAKEDIR)
	install -f $(MAKEDIR) make
	
install_bins: $$(BINS)
	install -d $(RMAKEDIR)
	install -f $(RMAKEDIR) make

rinstall_bins:	$$(BINS)
	install -d $(RMAKEDIR)
	/usr/sbin/install -f $(RMAKEDIR) make

install_h: $(HDRS)
	install -d $(HDRDIR)
	/usr/sbin/install -f $(HDRDIR) ${HDRS}
	mv ${HDRDIR}/${HDRS} ${HDRDIR}/${HDRFILE}

clean:
	$(RM) -r $(LOCAL_BINS) $(BINS) $(LOCAL_LIBS) $(LIBS) $(OBJS)

lint:	make.lint makesh.lint

make.lint: $$(MAKE_SRCS:.c=.ln)
	$(LINT.c) $(MAKE_SRCS:.c=.ln)

LINT = /usr/bin/lint
makesh.lint: $(MAKESH_SRCS:.c=.ln)
	$(LINT.c) $(MAKESH_SRCS:.c=.ln)

FRC:

#  Lines after this comment were added to use Soren's tests

test: test_suites/xmake
	cd test_suites; make test

test.%: test_suites/test.%.utar
	@cd test_suites; make $@

pack.test.%: test_suites/test.%.utar
	@cd test_suites; make $@

repack.test.%: test_suites/test.%.utar
	@cd test_suites; make $@

unpack.test.%: test_suites/test.%.utar
	@cd test_suites; make $@


