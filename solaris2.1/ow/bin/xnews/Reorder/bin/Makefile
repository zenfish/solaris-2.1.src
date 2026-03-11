##
#
#
# @(#)Makefile	1.2 91/10/18
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../../..

include ${SOURCEDIR}/config/Master.cfg

FILE			= ToSet.awk

TOOL-sun4-svr4		= pacman-svr4
TOOL-sun4		= pacman reorder doreorder
SCRIPT			= ${TOOL${TARGET_ARCH}}
INSTALL.script.dir	= ${TOOL.bin}
#
# Really a tool or something. Should be installtool.target ??
#
MAKE.install.target	= install_tool 

include ${RULESET.include}

install_tool:	${TOOL.bin} ${SCRIPT} utility.prog
	@for file in ${SCRIPT} ; do \
		if  cmp -s $$file ${TOOL.bin}/$$file  ; then \
			echo "$$file already installed in ${TOOL.bin}" ; \
		else \
			echo " "$$file"     => "${TOOL.bin} ; \
			install -m 755 $$file ${TOOL.bin} ; \
		fi \
	done

utility.prog: fixnmlist
	@chmod 755 fixnmlist
