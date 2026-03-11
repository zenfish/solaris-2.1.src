#
# @(#)Makefile	3.35 03 Sep 1992
#
# Makefile to build the Process Manager.
#

# Parameters.

PM_ROOT_DIR = ..

TEXTDOMAINS = pm_errors pm_ui
SOURCES.c = pm_database.c pm_mgr.c pm_utils.c \
	    pm_view.c pm_view_xv.c pm_funcs.c pm_props.c \
	    pm_icons.c pm_stubs.c pm_ui.c pm_X.c pm_build.c
SOURCES.h = pm_database.h pm_globals.h \
	    pm_mgr.h pm_utils.h pm_ui.h pm_view.h pm_messages.h \
	    pm_X.h pm_version.h pm_view_xv.h pm_prototypes.h

INFOFILE =  pm.info
MANPAGES = pm.1

INSTALL.src_dir		= pm/pm
INSTALL.examples 	= Makefile Makefile.conf $(SOURCES) $(ICONS)

include ${PM_ROOT_DIR}/Makefile.master

PROGRAM =	pm

ICONS =	    RunGlyph.icon \
	    StopGlyph.icon \
	    CancelGlyph.icon \
	    Message-Mask.icon \
	    Message.icon \
	    InvMessage.icon \
	    Process-Mask.icon \
	    Process.icon

SOURCES = $(SOURCES.h) $(SOURCES.c) ${INFOFILE}

OBJECTS.build = \
	$(SOURCES.c:%.c=${VARIANT.objects}%.o) \
	$(DEBUGOBJS)

LINTLIBS = \
	$(OPENWINHOME)/lib/lint/llib-lX11.ln \
	$(OPENWINHOME)/lib/lint/llib-lxview.ln

PROGRAM.build = ${PROGRAM}${VARIANT.program}
PROGRAM.optimized = ${PROGRAM}
PROGRAM.debug = ${PROGRAM}-debug

# Compiler flags.

CPPFLAGS += -I${PM_INCLUDE} -I${TT_INCLUDE} ${INCLUDE_FLAGS}
CFLAGS += -DMAIN

LDFLAGS +=   -L${TT_LIB} ${LIB_FLAGS}

SVR4_LDLIBS	= -ltt -lce -lxview -lolgx -lX11 ${SOCKET_LIB} \
			${RPCSVC_LIB} ${INTL_LIB} 
SUNOS_LDLIBS	= -ltt -lce -lxview -lolgx -lX11 ${SOCKET_LIB} \
			${RPCSVC_LIB} ${INTL_LIB}
JLE_LDLIBS	= -ltt -lce -lxview -lolgx -lmltext -lxim -lX11 \
			${SOCKET_LIB} ${RPCSVC_LIB} -lmle

LDLIBS +=   ${${TARGET_SYS}_LDLIBS}

LIBRARIES = ${LDLIBS} 
LIBRARIES.debug = ${LDLIBS}

ETAGS = /usr/local/gnuemacs/etc/etags

# Standard targets.

all::			revise_build_time build_optimized
clean::			local_clean
debug::			build_debug
install::		build_optimized install_bins install_info install_man
prof::			build_optimized
sb::			build_optimized
release-source::	install_examples

build_optimized build_debug:: $$(PROGRAM.build) 
objects: $$(OBJECTS.build) 
sources: $(SOURCES)

$(PROGRAM.optimized): $$(OBJECTS.build)
	$(LINK.c) -o $@ $(OBJECTS.build) $(LIBRARIES)

$(PROGRAM.debug): $$(OBJECTS.build)
	$(LINK.c) -o $@ $(OBJECTS.build) $(LIBRARIES.debug)

testdb:  pm_database.o pm_test.o
	$(LINK.c) -o pm_test pm_database.o pm_test.o

revise_build_time:	FRC pm_build.c
	$(COMPILE.c) pm_build.c -o .optimized/pm_build.o

# Installation specific

INSTALL.bins = ${PROGRAM.optimized}
INSTALL.info = ${INFOFILE}

install_debug::	build_debug
	install -d $(PM_INSTALL_BIN)
	install $(PROGRAM.debug) $(PM_INSTALL_BIN)


install_man:	${MANPAGES}
	install -d ${PM_INSTALL_MAN}/man1
	install -m 0644 ${MANPAGES} ${PM_INSTALL_MAN}/man1

lint::
	lint $(CFLAGS) $(LINTLIBS) $(SOURCES.c)

tags::
	$(ETAGS) $(SOURCES.c) $(SOURCES.h)

local_clean::
	${RM} -rf .debug .optimized
	${RM} -f ${PROGRAM.debug} ${PROGRAM.optimized} core
	${RM} -f ${SOURCES.i}

.INIT:	.debug .optimized ${SOURCES.h} ${INFOFILE} ${ICONS}

.debug .optimized:
	test -d $@ || mkdir $@

FRC:
