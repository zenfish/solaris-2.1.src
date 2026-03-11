# @(#)Makefile	1.1 91/02/21 online_intro SMI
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


SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

HELP			= README intro3_English.psix sample.txt
INSTALL.help.dir	= ${DEST.help.intro}

SCRIPT			= play
INSTALL.script.dir	= ${DEST.help.intro}

FILE			= cuckoo.au \
			  drip.au \
			  laugh.au \
			  rooster.au \
			  spacemusic.au \
			  train.au
INSTALL.file.dir	= ${DEST.help.intro.sounds}

MAKE.install.target	= install_help install_script install_file

include ${RULESET.include}
