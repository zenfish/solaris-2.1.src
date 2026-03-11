#
# @(#)Makefile	1.1	92/06/29 SMI
#

# Makefile for creating audio packages
#
#

BASEDIR		= ..

include ${BASEDIR}/Makefile.cfg
include ${BASEDIR}/Makefile.rules

# We're not using any targets from the generic Makefile ...

PACKAGES	= SUNWaudio SUNWaudmo
PKGINFO		= ${PACKAGES:%=%.pkginfo}
PKGPROTO	= ${PACKAGES:%=%.proto}
PKGDEP		= ${PACKAGES:%=%.depend}

PKGFILES	= ${PKGINFO} ${PKGPROTO} copyright

# methods for making packages
SUNOS_MAKEPKG.method	= @echo "SunOS 4.x does not have packages"
SVR4_MAKEPKG.method	= \
	for i in ${PACKAGES} ; do \
		echo "Creating package $$i ..." ; \
		pkgmk -o -d `pwd`  -f $$i.proto SRCDIR=${PROTODIR} $$i; \
	done
MAKEPKG.method		= $($(TARG_SYS)_MAKEPKG.method)

packages: ${PKGFILES}
	${MAKEPKG.method}
