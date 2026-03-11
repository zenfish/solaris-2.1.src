# @(#)Makefile	1.5 92/07/09 SMI

#         Copyright (C) 1991  Sun Microsystems, Inc
#                   All rights reserved.
#           Notice of copyright on this source code
#           product does not indicate publication.
# 
# RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
# the U.S. Government is subject to restrictions as set forth 
# in subparagraph (c)(1)(ii) of the Rights in Technical Data
# and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
# and FAR 52.227-19 (c) (June 1987).
#
# Sun Microsystems, Inc.
# 2550 Garcia Avenue
# Mountain View, California 94043

#	Makefile for external packages

SOURCEDIR		= ..

include ${SOURCEDIR}/config/Master.cfg

DESKSETDIR		= DeskSet
ENVIRONMENT		= DESTDIR="$$DESTDIR" \
			  OPENWINHOME="$$DESTDIR"
INSTALL_SCRIPT		= deskset-run-me

MAKE.install.target	= install_deskset

include ${RULESET.include}

install_deskset:: ${DESKSETDIR}/${INSTALL_SCRIPT}
	for i in . ${DESKSETDIR} ; do \
	 (if [ . != "$$i" ] ; then \
		cd $$i; \
		echo "----["`${PWDCMD}`"]----"; \
		${ENVIRONMENT} sh ${INSTALL_SCRIPT}; \
	 fi) \
	 done

