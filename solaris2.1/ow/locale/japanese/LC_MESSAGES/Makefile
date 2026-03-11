# @(#)Makefile	1.3 91/01/29 locale SMI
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

PSFFM_FILES		= binder.messages.po \
			  calctool.messages.po \
			  clock.messages.po \
			  cm.err_msgs.po \
			  cm.headers.po \
			  cm.labels.po \
			  cmdtool.po \
			  fm.error.po \
			  fm.label.po \
			  fm.message.po \
			  fontedit_labels.po \
			  iconedit.messages.po \
			  mailtool.text.po \
			  olwm_messages.po \
			  perfmeter.messages.po \
			  printtool.messages.po \
			  props.po \
			  snapshot.messages.po \
			  tapetool.messages.po \
			  textedit.po \
			  xv_messages.po

MESSAGE_FILES		= ${PSFFM_FILES:%.po=%.mo}

FILE			= ${MESSAGE_FILES}
DERIVEDFILES		= ${MESSAGE_FILES}

MAKE.install.target	= install_file
INSTALL.file.dir	= ${DEST.locale.japanese.LC}

include ${RULESET.include}
