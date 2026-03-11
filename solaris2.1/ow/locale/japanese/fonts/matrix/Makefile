# @(#)Makefile	1.6 91/07/02 locale SMI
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

FONTS.bdf = ${JFONTS}

CONVERTFONT.options	= -M

SOURCES = ${FONTS.bdf}

MAKE.install.target = install.FONTS.bdf
INSTALL.fonts.dir = ${DEST.font}

include ${RULESET.font}

JFONTS= \
	gotb12.bdf \
	gotb14.bdf \
	gotb16.bdf \
	gotb20.bdf \
	gotb24.bdf \
	gotm12.bdf \
	gotm14.bdf \
	gotm16.bdf \
	gotm20.bdf \
	gotm24.bdf \
	minb16.bdf \
	minb20.bdf \
	minb24.bdf \
	minm16.bdf \
	minm20.bdf \
	minm24.bdf

#
# Rules for reassembling files that are too large for SCCS to
# handle in one piece--
#

GOTB12PRT	= gotb12a.prt gotb12b.prt
gotb12.bdf:	${GOTB12PRT}
	@${RM} $@
	cat ${GOTB12PRT} > $@

GOTB14PRT	= gotb14a.prt gotb14b.prt
gotb14.bdf:	${GOTB14PRT}
	@${RM} $@
	cat ${GOTB14PRT} > $@

GOTB16PRT	= gotb16a.prt gotb16b.prt
gotb16.bdf:	${GOTB16PRT}
	@${RM} $@
	cat ${GOTB16PRT} > $@

GOTB20PRT	= gotb20a.prt gotb20b.prt gotb20c.prt
gotb20.bdf:	${GOTB20PRT}
	@${RM} $@
	cat ${GOTB20PRT} > $@

GOTB24PRT	= gotb24a.prt gotb24b.prt gotb24c.prt
gotb24.bdf:	${GOTB24PRT}
	@${RM} $@
	cat ${GOTB24PRT} > $@

GOTM12PRT	= gotm12a.prt gotm12b.prt
gotm12.bdf:	${GOTM12PRT}
	@${RM} $@
	cat ${GOTM12PRT} > $@

GOTM14PRT	= gotm14a.prt gotm14b.prt
gotm14.bdf:	${GOTM14PRT}
	@${RM} $@
	cat ${GOTM14PRT} > $@

GOTM16PRT	= gotm16a.prt gotm16b.prt
gotm16.bdf:	${GOTM16PRT}
	@${RM} $@
	cat ${GOTM16PRT} > $@

GOTM20PRT	= gotm20a.prt gotm20b.prt gotm20c.prt
gotm20.bdf:	${GOTM20PRT}
	@${RM} $@
	cat ${GOTM20PRT} > $@

GOTM24PRT	= gotm24a.prt gotm24b.prt gotm24c.prt
gotm24.bdf:	${GOTM24PRT}
	@${RM} $@
	cat ${GOTM24PRT} > $@

MINM16PRT	= minm16a.prt minm16b.prt
minm16.bdf:	${MINM16PRT}
	@${RM} $@
	cat ${MINM16PRT} > $@

MINM20PRT	= minm20a.prt minm20b.prt minm20c.prt
minm20.bdf:	${MINM20PRT}
	@${RM} $@
	cat ${MINM20PRT} > $@

MINM24PRT	= minm24a.prt minm24b.prt minm24c.prt
minm24.bdf:	${MINM24PRT}
	@${RM} $@
	cat ${MINM24PRT} > $@

MINB16PRT	= minb16a.prt minb16b.prt
minb16.bdf:	${MINB16PRT}
	@${RM} $@
	cat ${MINB16PRT} > $@

MINB20PRT	= minb20a.prt minb20b.prt minb20c.prt
minb20.bdf:	${MINB20PRT}
	@${RM} $@
	cat ${MINB20PRT} > $@

MINB24PRT	= minb24a.prt minb24b.prt minb24c.prt
minb24.bdf:	${MINB24PRT}
	@${RM} $@
	cat ${MINB24PRT} > $@
