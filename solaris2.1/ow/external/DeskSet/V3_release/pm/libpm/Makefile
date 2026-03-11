#
# @(#)Makefile	3.16 12 Jun 1991
#
# Makefile to build the Process Manager client library, libpm
#

PM_ROOT_DIR = ..

include Makefile.conf

include ${PM_ROOT_DIR}/Makefile.master

LIBRARY = libpm
SOURCES.c = pm_client.c
SOURCES.h =
MANPAGES = pm.3

LIBRARY.optimized = ${LIBRARY}.a
LIBRARY.debug = ${LIBRARY}_g.a
INSTALL.libs = ${LIBRARY.optimized}

OBJECTS.build = ${SOURCES.c:%.c=${VARIANT.objects}%.o}
LIBRARY.build = ${LIBRARY}${VARIANT.library}.a

CPPFLAGS += -I${PM_INCLUDE} -I${TT_INCLUDE} ${INCLUDE_FLAGS}
CFLAGS += ${QPATH}

# Standard targets.

all::			build_optimized
clean::			local_clean
debug::			build_debug
install::		build_optimized install_libs install_man
sb::			build_optimized
release-source::	FRC

build_debug build_optimized::	$$(LIBRARY.build)

${LIBRARY.optimized} ${LIBRARY.debug}: $${OBJECTS.build}
	ar rv $@ $?
	${RANLIB} $@

$${LIBRARY.build}($${VARIANT.objects}%.o): $${VARIANT.objects}%.o
	@true

install_man:	${MANPAGES}
	install -d ${PM_INSTALL_MAN}/man3
	install -m 0644 ${MANPAGES} ${PM_INSTALL_MAN}/man3

install_debug:: debug
	install -d ${PM_INSTALL_LIB}
	install $(LIBRARY.debug) ${PM_INSTALL_LIB}
	${RANLIB} -t $(PM_INSTALL_LIB)/$(LIBRARY.debug)

sources:	$(SOURCES.c) $(SOURCES.h)

local_clean::	
		rm -f ${LIBRARY.optimized} ${LIBRARY.debug}
		rm -rf .debug .optimized

.INIT:	.debug .optimized

.debug .optimized:
	test -d $@ || mkdir $@
