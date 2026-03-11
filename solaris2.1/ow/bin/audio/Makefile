##
#
# Makefile for the audio demo programs
#
# @(#)Makefile	1.1 91/01/14 audio SMI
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


SOURCEDIR	= ../..

include ${SOURCEDIR}/config/Master.cfg

SUBDIR_LIST-sun4-svr4	= include libaudio gaintool soundtool \
			  play record raw2audio radio sounds
SUBDIR_LIST-sun4-4.1	=
SUBDIR_LIST		=
SUBDIRS			= ${SUBDIR_LIST${TARGET_ARCH}}

include ${RULESET.step}
