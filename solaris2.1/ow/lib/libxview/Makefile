##
#
# Makefile for the XView Client Library
#
# @(#)Makefile	1.19 92/10/01
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
##

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

CURRDIR                       = ${PWDCMD:sh}
PIC                           = -PIC
LDOPTS			= -lintl ${LIBS.i18nx} -lc

LIBPARENT		= xview
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 3
LIBMINORVER		= 1

INSTALL.directory	= ${DEST.lib}
MAKE.install.target	= strings

# Macros for string extraction

MSG_PATH                = ${SOURCEDIR}/locale/templates/LC_MESSAGES
TEXTDOMAIN              = SUNW_WST_LIBXVIEW

SUBDIRS			= attr		\
			  base		\
			  canvas	\
			  color		\
			  cursor	\
			  defaults	\
			  dnd		\
			  filter	\
			  font		\
			  frame		\
			  fullscreen	\
			  help		\
			  icon		\
			  io_stream	\
			  menu		\
			  misc		\
			  notice	\
			  notify	\
			  openwin	\
			  panel		\
			  pw		\
			  rect		\
			  screen	\
			  scrollbar	\
			  sel		\
			  selection	\
			  server	\
			  server_image	\
			  string_utils	\
			  textsw	\
			  ttysw		\
			  win		\
			  window	\
			  wmgr		\
			  ${SUBDIR.sundae}

include ${RULESET.libparent}

# String extraction stuff

strings: misc/xv_version.h
	-@${AWK} '/XV_VERSION_NUMBER/ {print $$3}' < misc/xv_version.h >/tmp/xv_ver
	-@echo "${TEXTDOMAIN}_`cat /tmp/xv_ver`" > /tmp/xv_domain
	-@echo "Extracting Strings: `cat /tmp/xv_domain`"
	-@${RM} ${MSG_PATH}/${TEXTDOMAIN}.po ${MSG_PATH}/`cat /tmp/xv_domain`
	-@for i in ${SUBDIRS}; do \
		cd $$i; \
		${MAKE} $@; \
		cd ..; \
	done
	-@${SED} /\^domain/s/${TEXTDOMAIN}/\&_`cat /tmp/xv_ver`/ < ${MSG_PATH}/${TEXTDOMAIN}.po > ${MSG_PATH}/`cat /tmp/xv_domain`.po
	-@${RM} /tmp/xv_ver /tmp/xv_domain ${MSG_PATH}/${TEXTDOMAIN}.po
