# @(#)Makefile	1.25 09 Dec 1991

PM_ROOT_DIR	= ..

include		${PM_ROOT_DIR}/Makefile.master

SOURCES.c 	= psm.c pmwrap.c
SOURCES.h 	= psm.h
MANPAGES 	= psm.6 pmwrap.6

PROGRAMS	= ${SOURCES.c:%.c=%}

CPPFLAGS 	+= -I${PM_INCLUDE} -I${TT_INCLUDE} ${INCLUDE_FLAGS}
CFLAGS 		+= ${QPATH}

LDFLAGS 	+= -L${PM_LIB_LIBPM} -L${TT_LIB} ${LIB_FLAGS}

SUNOS_LDLIBS	= -lpm${VARIANT.library} -ltt -lce -lxview -lolgx -lX11
SVR4_LDLIBS	= -lpm${VARIANT.library} -ltt -lce -lxview -lolgx -lX11
JLE_LDLIBS	= -lpm${VARIANT.library} -ltt -lce -lxview -lolgx -lmltext \
					-lxim -lX11 -lmle
_LDLIBS		= ${SUNOS_LDLIBS}
LDLIBS		= ${${TARGET_SYS}_LDLIBS} ${SOCKET_LIB} ${RPCSVC_LIB} \
			${INTL_LIB}

# Standard targets.

all::			build_optimized
clean::			local_clean
debug::			build_debug
install::		build_optimized install_progs install_man
release-source::	FRC

build_optimized build_debug::	${PROGRAMS}

${PROGRAMS}:	$${VARIANT.objects}$${@F}.o
	$(LINK.c) -o $@ ${VARIANT.objects}${@F}.o $(LDLIBS)

install_progs::	build_optimized
	install -d ${PM_INSTALL_DEMO}
	install ${PROGRAMS} ${PM_INSTALL_DEMO}

install_man:: 	${MANPAGES}
	install -d ${PM_INSTALL_MAN}/man6
	install -m 0644 ${MANPAGES} ${PM_INSTALL_MAN}/man6

local_clean::
	rm -rf .optimized .debug
	rm -f ${PROGRAMS}

.INIT:		.debug .optimized ${SOURCES.h}

.debug .optimized:
	@test -d $@ || mkdir $@
