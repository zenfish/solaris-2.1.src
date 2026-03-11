##
#
#
# @(#)Makefile	1.6 91/11/12
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

TOOLS-sun4			= as pacman pacorder
TOOLS-sun4-svr4			= pacman-svr4
SCRIPT				= ${TOOLS${TARGET_ARCH}}

INSTALL.script.dir	= ${TOOL.bin}

MAKE.install.target	= install_tool

include ${RULESET.include}

install_tool:	${TOOL.bin} ${SCRIPT} utility.prog
	@for file in ${SCRIPT} ; do \
		if  cmp -s $$file ${TOOL.bin}/$$file  ; \
			then : ; \
		else \
			echo " "$$file"     => "${TOOL.bin} ; \
			if [ ${TARGET_ARCH} = "-sun4-svr4" ] ; then \
				/usr/sbin/install -c ${TOOL.bin} $$file ; \
			else \
				/usr/bin/install -m 755 $$file ${TOOL.bin} ; \
			fi \
		fi \
	done

utility.prog:	fixnmlist
	@chmod 755 fixnmlist
