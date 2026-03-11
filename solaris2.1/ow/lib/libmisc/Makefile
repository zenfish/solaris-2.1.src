##
#
# Makefile for misc OpenWindows things
#
#	@(#)Makefile	23.22 92/08/13
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS			= ${FILES.lib.exe} \
			  ${FILES.share} \
			  ${FILES.lib}  \
			  ${FILES.lib.server} \
			  ${FILES.xdm} \
			  ${FILES.xdm.exe}


MAKE.install.target	= inst_everything

SUBDIRS			= checkOW

FILES.lib.exe		= openwin-init openwin-sys
FILES.lib		= openwin-menu Xinitrc Xdefaults xman.help \
			  openwin-menu-programs openwin-menu-utilities \
			  openwin-menu-demo-fulldemo openwin-menu-demo-nodemo \
			  C.ct pshrc
FILES.lib.server	= XNeWS_ExtnTbl 

FILES.share		= bugform

FILES.xdm		= Xresources Xservers xdm-config 
FILES.xdm.exe		= StartOW Xreset Xsession xrdb.sh

include ${RULESET.step}

inst_everything: inst_xdm_exe inst_xdm inst_lib_exe inst_lib inst_lib_server \
		 inst_share

inst_xdm_exe:	${FILES.xdm.exe}
	@for file in ${FILES.xdm.exe} ; do \
	  if cmp -s $$file ${DEST.lib}/xdm/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib}"/xdm ; \
		${BINSTALL} $$file ${DEST.lib}/xdm ; \
	  fi \
	done

inst_xdm:	${FILES.xdm}
	@for file in ${FILES.xdm} ; do \
	  if cmp -s $$file ${DEST.lib}/xdm/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib}"/xdm ; \
		${TINSTALL} $$file ${DEST.lib}/xdm ; \
	  fi \
	done

inst_lib_exe:	${FILES.lib.exe}
	@for file in ${FILES.lib.exe} ; do \
	  if cmp -s $$file ${DEST.lib}/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib}" ; \
		${BINSTALL} $$file ${DEST.lib} ; \
	  fi \
	done


inst_lib:	${FILES.lib}
	@for file in ${FILES.lib} ; do \
	  if cmp -s $$file ${DEST.lib}/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib}" ; \
		${TINSTALL} $$file ${DEST.lib} ; \
	  fi \
	done

inst_lib_server:	${FILES.lib.server}
	@for file in ${FILES.lib.server} ; do \
	  if cmp -s $$file ${DEST.lib.server}/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib.server}" ; \
		${TINSTALL} $$file ${DEST.lib.server} ; \
	  fi \
	done


inst_share:	${FILES.share}
	@for file in ${FILES.share} ; do \
	  if cmp -s $$file ${DEST.share}/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.share}" ; \
		${TINSTALL} $$file ${DEST.share} ; \
	  fi \
	done

