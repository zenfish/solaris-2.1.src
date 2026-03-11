DESTDIR=

include unix.Makefile

# Programs that live in subdirectories, and have makefiles of their own.
# Order here is critical for make install.
#
#SUBDIR-3.4 = bin sccs sunpro sys
#SUBDIR-4.0 = bin sccs sunpro sys4.0
SUBDIR-4.1 = sccs 
SUBDIR-5.0 = sccs5.0 sunpro 
SUBDIR     = ${SUBDIR-${TARG_RELEASE}}

CODEMGR_SUBDIR-4.1 = sccs 
CODEMGR_SUBDIR-5.0 = sccs5.0
CODEMGR_SUBDIR     = ${CODEMGR_SUBDIR-${TARG_RELEASE}}

#
# Directories to visit for the rinstall target.
#
RSUBDIR	   = sccs sunpro

install_codemgr := TARGET = install_codemgr
install  := TARGET = install
rinstall := TARGET = rinstall
clean    := TARGET = clean
get_only := TARGET = get_only

all:	  ${SUBDIR}

install_codemgr get_only:	${CODEMGR_SUBDIR}

install:  ${SUBDIR}

rinstall: ${RSUBDIR}

clean:    ${SUBDIR}
	rm -f a.out core *.s *.o

${SUBDIR}: FRC
	cd $@; ${MAKE} ${MFLAGS} ${TARGET}

FRC:
