# @(#)Makefile	1.7 92/05/07 include/pixrect/Makefile SMI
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

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS =		\
			bw2var.h \
			cg12_var.h \
			cg12reg.h \
			gtreg.h \
			gtmcb.h \
			cg2reg.h \
			cg2var.h \
			cg3var.h \
			cg4var.h \
			cg8var.h \
			cg9var.h \
			cms.h \
			gp1cmds.h \
			gp1reg.h \
			gp1var.h \
			gpio.h \
			mem32_var.h \
			mem_rop_impl_ops.h \
			mem_rop_impl_util.h \
			memfb.h \
			memreg.h \
			memvar.h \
			pixfont.h \
			pixrect.h \
			pixrect_hs.h \
			pr_dblbuf.h \
			pr_impl_make.h \
			pr_impl_util.h \
			pr_io.h \
			pr_line.h \
			pr_planegroups.h \
			pr_util.h \
			traprop.h \
			tv1var.h \
			rasterfile.h

HEADERS.public =	${HEADERS}
MAKE.install.target     = install_h
INSTALL.headers.dir =	${DEST.include.pixrect}

include ${RULESET.include}

