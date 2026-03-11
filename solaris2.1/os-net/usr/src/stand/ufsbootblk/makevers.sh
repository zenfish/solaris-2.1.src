#!/bin/sh
#
# @(#)makevers.sh 1.1 91/08/16 SMI

#
# Copyright (c) 1991, Sun Microsystems, Inc.
#

#
# Expect the following from the environment... (See the calling Makefile)
#	DEV_CM - See Makefile.master
#	ECHO - Why?
#	BOOTER - Name of Booter
#	FILENAME - Name of file to create
#

BANNER="${BOOTER} 1.0 #"

test -f ${BOOTER}.version || echo 0 > ${BOOTER}.version
read OLDVERS < ${BOOTER}.version; export OLDVERS
VERS=`expr ${OLDVERS} + 1`
echo $VERS > ${BOOTER}.version

#
# Copied from /usr/src/uts/sun4c/unix/Makefile...
#

#
#	Generate vers.c to contain the current release and version. Specific
#	dependencies are required for "*/vers.*" since vers.c is a derived
#	file.
#
#		system name:	hardwired to SunOS
#		node name:	blank
#		release:	contents of $(RELEASE) (Spaces replaced by '_')
#		version:	contents of $(VERSION) (Spaces replaced by '_')
#		machine:	hardwired to sun4c
#
#	Build environment information is only contained in the comment section.
#
# 	The version string, normally the variable VERSION, has been set
#	to DEV_CM temporarily while in development becasue it provides
#	a little more useful information or until something
#	better comes along. For future reference, replace:
#	$(ECHO)	"\t\"`cat xx | sed -e \"s/ /_/g\"`\"," ; \
#	with:
#	$(ECHO)	"\t\"`$(ECHO) $(VERSION) | sed -e \"s/ /_/g\"`\"," ; \
#	and delete references to the file xx.
#

(
	SCCSSTRING="@(#)${FILENAME}\tDERIVED\t`date +%y/%m/%d` SMI"
	${ECHO} "/*" ; \
	${ECHO} " * This file is derived by stand/ufsbootblk/makevers.sh," ; \
	${ECHO} " * as invoked by stand/ufsbootblk/Makefile" ; \
	${ECHO} " */\n" ; \
	${ECHO} "#pragma\tident\t\"${SCCSSTRING}\"\n" ; \
	${ECHO} "char helloworld[] = \"${BANNER}${VERS} "`date +%D`"\\\r\\\n\";\n"
) > ${FILENAME}
