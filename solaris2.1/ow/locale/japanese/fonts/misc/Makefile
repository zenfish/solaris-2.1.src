# @(#)Makefile	1.5 91/01/29 locale SMI
#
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
#


SOURCEDIR=../../../..

include ${SOURCEDIR}/config/Master.cfg

SOURCES		= ${COMPAT_LIST}

FILE		= ${FONTSETDB}
INSTALL.file.dir = ${DEST.locale.japanese.FS}

MAKE.install.target = install_file install.special

include ${RULESET.font}

FONTSETDB	= OpenWindows.fs

COMPAT_LIST	= Compat.list.japanese

install.special: ${DEST.font} ${COMPAT_LIST} ${TOOL.bin}/bldfamily ${FONTSETDB}
	cat ${COMPAT_LIST} >> ${DEST.font}/Compat.list
	${TOOL.bin}/bldfamily -d${DEST.font}

#
# Rules for reassembling files that are too large for SCCS to
# handle in one piece--
#

FONTSET_FILES	= core.fs XView.fs
${FONTSETDB}:  ${FONTSET_FILES}	
	@${RM} $@
	cat ${FONTSET_FILES} > $@
