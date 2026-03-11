#	@(#)Makefile	1.19    92/05/13 bin SMI    /* OLIT	*/
#
# Makefile for the OpenWindows OLIT Sampler program
#

#
#        Copyright (C) 1986,1991  Sun Microsystems, Inc
#                    All rights reserved.
#          Notice of copyright on this source code 
#          product does not indicate publication. 
# 
# RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
# the U.S. Government is subject to restrictions as set forth 
# in subparagraph (c)(1)(ii) of the Rights in Technical Data
# and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
# and FAR 52.227-19 (c) (June 1987).
#
# This file is a product of Sun Microsystems, Inc. and is
# provided for unrestricted use provided that this legend is
# included on all media and as a part of the software
# program in whole or part.  Users may copy or modify this
# file without charge, but are not authorized to license or
# distribute it to anyone else except as part of a product or
# program developed by the user.
# 
# THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND
# INCLUDING THE WARRANTIES OF DESIGN, MERCHANTIBILITY AND
# FITNESS FOR A PARTICULAR PURPOSE, OR ARISING FROM A COURSE
# OF DEALING, USAGE OR TRADE PRACTICE.
# 
# This file is provided with no support and without any
# obligation on the part of Sun Microsystems, Inc. to assist
# in its use, correction, modification or enhancement.
# 
# SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT
# TO THE INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY
# PATENTS BY THIS FILE OR ANY PART THEREOF.
# 
# In no event will Sun Microsystems, Inc. be liable for any
# lost revenue or profits or other special, indirect and
# consequential damages, even if Sun has been advised of the
# possibility of such damages.
# 
#    Sun Microsystems, Inc., 2550 Garcia Avenue,
#    Mountain View, California 94043.
#


SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

SOURCES			= olitsampler.c
	  
OBJECTS                 = ${SOURCES:.c=.o}
OTHEROBJECTS		=

HEADERS.h 		= 
HEADERS			= ${BITMAPS}
BITMAPS			= 
SPOTHELP		= 
MANPAGE			= 

CUSTOMERMK-sun4-svr4	= customer-svr4.mk
CUSTOMERMK-		= customer.mk
CUSTOMERMAKEFILE	= ${CUSTOMERMK-${OPTARCH}}

MISC			= 

PUBLICSOURCE		= ${CUSTOMERMAKEFILE}	\
			  ${SOURCES}		\
			  ${HEADERS}		\
			  ${APPDEFAULTS.ad}	\
			  ${MANPAGE}		\
			  ${SPOTHELP}		\
			  ${MISC}
			  
COMMAND:sh		= basename `pwd`
DELIVERABLE		= deliverable
TOOL			= # None

OPTARCH-sun4-svr4       = ${TARGET_ARCH:-%=%}
OPTARCH                 = ${OPTARCH${TARGET_ARCH}}

DEFINES.any		= 
DEFINES-sun4-svr4	= -DSYSV
DEFINES-		=
DEFINES			= ${DEFINES.any} ${DEFINES-${OPTARCH}}

INCLUDE                 = -I${SOURCEDIR}/include

CFLAGS.any		= -Xa
CFLAGS-sun4-svr4	= -v
CFLAGS-			= -vc
CFLAGS		       += ${CFLAGS.any} ${CFLAGS-${OPTARCH}}

LIBRARIES		= -lXol -lXt -lX11 ${LIBXT}

SYSLIBS                 =  
DERIVEDFILES            = 

BINSTALL        	= ${local.INSTALL} -s
INSTALL.directory       = ${DEST.demo}
INSTALL.tool.directory  =
##INSTALL.appdef.dir	= ${DEST.locale.C.ad}
INSTALL.appdef.dir	= ${DEST.app-defaults}
HELP			= ${SPOTHELP}
INSTALL.help.dir	= ${DEST.help}
INSTALL.manpage.dir    	= ${DEST.man6}
INSTALL.publicsource.dir= ${DEST.source.olit}/${COMMAND}

MAKE.install.target	= \
			  install_appdef \
			  install_publicsources


TR_CMD-sun4-svr4	= tr [a-z] [A-Z]
TR_CMD-			= tr a-z A-Z
TR_CMD			= ${TR_CMD-${OPTARCH}}

APPDEFAULTS.sh		= echo \
	`expr ${COMMAND} : '\(.\).*' | ${TR_CMD}``expr ${COMMAND} : '.\(.*\)'`

APPDEFAULTS		= ${APPDEFAULTS.sh:sh}
APPDEFAULTS.ad		= ${APPDEFAULTS:%=%.ad}

#
# Local rulesets
#

this_make_files_first_target:
	#EMPTY#

#
# Install application defaults file
#
#	in:	APPDEFAULTS
#		INSTALL.appdef.dir	where to install
#
install_appdef:	${APPDEFAULTS.ad}
	@if [ ! -d ${INSTALL.appdef.dir} ]; then \
		echo "created [" ${INSTALL.appdef.dir} "]"; \
		${DINSTALL} ${INSTALL.appdef.dir}; \
	fi; \
	cmp -s ${APPDEFAULTS.ad} ${INSTALL.appdef.dir}/${APPDEFAULTS} || { \
		${ECHO} \
	"${APPDEFAULTS.ad} 	=> ${INSTALL.appdef.dir}/${APPDEFAULTS}"; \
		${TINSTALL} \
		    ${APPDEFAULTS.ad} ${INSTALL.appdef.dir}/${APPDEFAULTS}; \
	};

#
# Install source files
#
#	in:	PUBLICSOURCE
#		INSTALL.publicsource.dir	where to install
#
install_publicsources: ${PUBLICSOURCE}
	@if [ ! -d ${INSTALL.publicsource.dir} ]; then \
		echo "created [" ${INSTALL.publicsource.dir} "]"; \
		${DINSTALL} ${INSTALL.publicsource.dir}; \
	fi; \
	for file in ${PUBLICSOURCE}; do \
	  cmp -s $$file ${INSTALL.publicsource.dir}/$$file || { \
	      case "$$file" in \
	      customer*.mk) \
		${ECHO} \
		  "$$file 	=> ${INSTALL.publicsource.dir}/Makefile"; \
		${TINSTALL} $$file ${INSTALL.publicsource.dir}/Makefile; \
		;; \
	      *) \
		${ECHO} "$$file 	=> ${INSTALL.publicsource.dir}"; \
		${TINSTALL} $$file ${INSTALL.publicsource.dir}; \
		;; \
	      esac; \
	  }; \
	done


${DIR.lint}/%.ln: ${DIR.lint} %.c ${HEADERS}
	-@${LINT.c} -u ${ln.flag} $< 2>&1 && mv ${<:.c=.ln} $@ \
		| tee ${@:.ln=.lo} 
	@if [ -s ${@:.ln=.lo} ]; then \
		${ECHO} Warning: $< has lint. \
			See `${PWDCMD}`/${@:.ln=.lo}.; \
	else \
		${RM} ${@:.ln=.lo}; \
	fi

clobber:: local_clobber

local_clobber:
	-@[ -d .sb ] && ${RMRECURSE} .sb
	${RM} tags

#
# Import OW build rules, but with local overrides
#

include ${RULESET.command}
include ${RULESET.include}


# end of Makefile
