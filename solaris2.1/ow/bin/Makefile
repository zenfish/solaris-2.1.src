##
#
# Makefile for the X11/NeWS executables
#
# @(#)Makefile	23.75 92/09/25 bin/Makefile SMI
#
#   +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ 
#  
#                       PROPRIETARY NOTICE
#  
#           This source code is unpublished proprietary 
#           information constituting, or derived under 
#           license from AT&T's UNIX(r) System V. 
#  
#                      Copyright Notice 
#  
#           Notice of copyright on this source code 
#           product does not indicate publication. 
#  
#           Copyright (C) 1986,1990  Sun Microsystems, Inc
#  
#                     All rights reserved. 
#  
#   +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ 
#  
#                   RESTRICTED RIGHTS LEGEND: 
#   Use, duplication, or disclosure by the Government is subject 
#   to restrictions as set forth in subparagraph (c)(1)(ii) of 
#   the Rights in Technical Data and Computer Software clause at 
#   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
#   FAR Supplement. 
#  
#   +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ 


SOURCEDIR	= ..

include ${SOURCEDIR}/config/Master.cfg

#
# The xnews server should be built first so failures in other parts of the build 
# don't break server builds.
#
SUBDIRS		= 			\
		xnews			\
					\
		${I18N_COMMANDS}	\
		${OW_COMMANDS}		\
		${NeWS_COMMANDS}	\
		${NeWS_DEMOS}		\
		${X11R4_COMMANDS}	\
		${X11R5_COMMANDS}	\
		${OLIT_COMMANDS}	\
		${OLIT_DEMOS}		\
		${XVIEW_COMMANDS}	\
		${XVIEW_DEMOS}

MAKE.install.target = notice
notice:
	@echo "WARNING: The following commands are not being built:"
	@for file in ${NOTBUILT} ; do \
		echo "	" $$file; \
	done

OW_COMMANDS   = 24to8		\
		cmap_alloc	\
		cmap_compact	\
		dsdm		\
		ico		\
		ico2		\
		maze		\
		mkcookie	\
		mkfontdir	\
		newsserverstr	\
		objectdiff	\
		olwm		\
		olwmslave	\
		owplaces	\
		redxblue	\
		reservecolors	\
		resize		\
		scripts		\
		svenv		\
		winsysck	\
		xcolor          \
		capitalize	\
		insert_brackets	\
		remove_brackets	\
		shift_lines	\
		align_equals	\
		toolwait

#moved to lib/online_help:
#		intro

X11R4_COMMANDS= appres		\
		atobm		\
		bdftosnf	\
		bitmap		\
		bmtoa		\
		constype	\
		imake		\
		kbd_mode	\
		listres		\
		makedepend	\
		muncher		\
		oclock		\
		plaid		\
		puzzle		\
		showsnf		\
		twm		\
		worm		\
		xauth		\
		xbiff		\
		xcalc		\
		xclipboard	\
		xclock		\
		xcolor 		\
		xcutsel		\
		xditview	\
		xdm		\
		xdpyinfo	\
		xedit		\
		xev		\
		xeyes		\
		xfd		\
		xfontsel	\
		xgc		\
		xhost		\
		xinit		\
		xkill		\
		xload		\
		xlock		\
		xlogo		\
		xlsatoms	\
		xlsclients	\
		xlsfonts	\
		xlswins		\
		xmac		\
		xmag		\
		xman		\
		xmh		\
		xmodmap		\
		xpr		\
		xprop		\
		xrdb		\
		xrefresh	\
		xscope		\
		xset		\
		xsetroot	\
		xsol		\
		xstdcmap	\
		xterm		\
		xwd 		\
		xwininfo	\
		xwud

NeWS_COMMANDS = newshost 	\
		ngettext	\
		pam 		\
		psh		\
		psindent	\
		psps		

NeWS_DEMOS    = jed		\
                jet             \
		lunar		\
                NeWSClock       \
                tntdemos	\
		chalktalk	\
		wire_demo


OLIT_COMMANDS =

OLIT_DEMOS    = olmh		\
		olbiff		\
		olittable	\
		olitsampler	

XVIEW_COMMANDS= cmdtool			\
		convert_to_Xdefaults	\
		convert_to_xview	\
		props			\
		sv_xv_sel_svc		\
		vkbd			\
		xv_sel_svc

XVIEW_DEMOS   = realxfishdb		\
		psping        		\
		spider

# The following need to be converted to TNT
#
NEED_TNT_CONV = imagedump \
		logo

NOTBUILT      = ${NEED_TNT_CONV} \
		owlogin \
		print_attr_names \
		test.serverext \
		xps \
		xvbench \
		xvbenchmark

MAKE.all.target	= warning
warning:
	@${ECHO} "WARNING:  Not all the commands are done - in particular,"
	@${ECHO} "          most NeWS clients are not here"

include ${RULESET.step}

