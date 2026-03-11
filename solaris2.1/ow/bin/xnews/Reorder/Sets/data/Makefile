##
#
#
# @(#)Makefile	1.2 91/10/18
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../../../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS-sun4	= 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 \
		  21 22 23
HEADERS-sun4-svr4	= 1.svr4 2.svr4 3.svr4 4.svr4 5.svr4 6.svr4 7.svr4 8.svr4 \
			9.svr4 10.svr4 11.svr4 12.svr4 13.svr4 14.svr4 15.svr4 \
			16.svr4 17.svr4 18.svr4 19.svr4 20.svr4 21.svr4 22.svr4 \
			23.svr4
HEADERS		= ${HEADERS${TARGET_ARCH}}

FILE-sun4	= pac
FILE-sun4-svr4	= pac.svr4
FILE		= ${FILE${TARGET_ARCH}}

INSTALL.file.dir	= ..
MAKE.install.target	= install_file

include ${RULESET.include}

install_tool: ${HEADERS} ${FILE}	
	@${ECHO} "Installing ${FILE}"
	@rm -f ${INSTALL.file.dir}/${FILE}
	@cp ${FILE} ${INSTALL.file.dir}
