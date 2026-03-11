#
# Makefile for pwdcmd
#
# @(#)Makefile	1.3 92/01/26
#

#  ----------------------------------------------------------------- 
#         Copyright (C) 1986,1990  Sun Microsystems, Inc
#                     All rights reserved. 
#           Notice of copyright on this source code 
#           product does not indicate publication. 
#  
#                   RESTRICTED RIGHTS LEGEND: 
#  Use, duplication, or disclosure by the Government is subject 
#  to restrictions as set forth in subparagraph (c)(1)(ii) of 
#  the Rights in Technical Data and Computer Software clause at 
#  DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
#  FAR Supplement. 
#  ----------------------------------------------------------------- 

#
# This Makefile does not use the flexable ruleset based
# build process because of the chicken/egg problem....
#

SOURCEDIR	= ../..
include ${SOURCEDIR}/config/Master.cfg

# the above pulls in definitions for CC ...

all install optimized galactic debug gprof deliverable production:: pwdcmd

CFLAGS = -g

clean::
	${RM} pwdcmd

pwdcmd:	pwdcmd.c
	${CC} ${CONFIG.XNeWS} ${CFLAGS} -o pwdcmd pwdcmd.c
	@${RMRECURSE} ${DIR.targetarch}

test::
	./pwdcmd
	./pwdcmd "" 
	./pwdcmd ""  ../..
	./pwdcmd bar
	./pwdcmd bar ../..
	./pwdcmd bar ../../
	./pwdcmd bar /../../

